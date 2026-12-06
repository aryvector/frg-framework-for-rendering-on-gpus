//@@ step 14
#include "Footprints.hpp"

//@@ step 15
#include <Common/Maths.hpp>
//@@ step 14
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 15
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 19
#include <Rasterizer/Multisample.hpp>
//@@ step 14
#include <Resources/Image.hpp>
//@@ step 15
#include <Sync/Sync.hpp>
//@@ step 14

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 15

namespace
{
constexpr uint32_t kGroup  = 8u;    // the compute shaders' local size, 8 x 8
constexpr uint32_t kPanels = 3u;    // the average over time, the filtered picture, the footprints
//@@ step 16
constexpr uint32_t kPasses = 5u;    // a-trous passes, gaps 1, 2, 4, 8, 16
//@@ step 19
constexpr uint32_t kRingVertices = 64u * 6u;   // ring.vert: 64 segments, two triangles each
//@@ step 15
static_assert(sizeof(Footprints::View) == 224u, "the shaders' View block is 224 bytes");

// The camera, still: above the floor, looking down at the balls.
const glm::vec3 kEye{0.0f, 4.2f, 3.6f};
const glm::vec3 kLookAt{0.0f, 0.0f, 0.2f};
constexpr float kFovY = 45.0f;   // degrees
constexpr float kNear = 0.1f, kFar = 100.0f;

// The four sparks, each a pixel of a panel: on the lit floor, on the orange ball, on the floor beside the teal ball, and
// in the orange ball's shadow.
constexpr glm::vec4 kSparkPixels[Footprints::kSparks] = {
    {44.f, 44.f, 0.f, 0.f}, {96.f, 96.f, 0.f, 0.f}, {150.f, 150.f, 0.f, 0.f}, {80.f, 175.f, 0.f, 0.f}};
} // namespace
//@@ step 14

Footprints::Footprints()
    : App("Footprints", "Where a spatiotemporal filter takes each pixel from: four sparks carried through its passes")
{
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
}

Result<void> Footprints::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 15
        {"images", [&] { return MakeImages(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 14
    });
}
//@@ step 15

Result<void> Footprints::MakeImages()
{
    if (TargetWidth() != kPanels * TargetHeight())
        return Failed(ErrorCode::InvalidArgument, "the width must be three times the height: three square panels");
    const uint32_t size = TargetHeight();
//@@ step 16
    // A pass's workgroup takes 8 x 8 pixels spaced by the gap, so a panel must hold a whole number of them at gap 16.
    if (size % (kGroup << (kPasses - 1u)) != 0u)
        return Failed(ErrorCode::InvalidArgument, "the height must be a multiple of 128");
//@@ step 15
    auto image = [&](uint32_t width, VkFormat format, VkImageUsageFlags usage, const char* name,
                     std::optional<Resources::Image>& out, VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT) {
        return Resources::ImageBuilder()
            .SetExtent(width, size)
            .SetFormat(format)
            .SetSamples(samples)
            .AddUsage(usage)
            .SetDebugName(name)
            .Build(Device(), Allocator())
            .MoveInto(out);
    };
    const VkImageUsageFlags storage = VK_IMAGE_USAGE_STORAGE_BIT;
    if (auto made = image(TargetWidth(), VK_FORMAT_R8G8B8A8_UNORM, storage | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, "picture",
                          picture_);
        !made)
        return made;
    if (auto made = image(size, VK_FORMAT_R16G16B16A16_SFLOAT, storage, "mean", mean_); !made)
        return made;
    if (auto made = image(size, VK_FORMAT_R32G32_SFLOAT, storage, "moments", moments_); !made)
        return made;
    if (auto made = image(size, VK_FORMAT_R32G32_SFLOAT, storage, "depth", depth_); !made)
        return made;
    if (auto made = image(size, VK_FORMAT_R16G16B16A16_SFLOAT, storage, "normal", normal_); !made)
        return made;
//@@ step 16
    if (auto made = image(size, VK_FORMAT_R16G16B16A16_SFLOAT, storage, "ping", ping_); !made)
        return made;
    if (auto made = image(size, VK_FORMAT_R16G16B16A16_SFLOAT, storage, "pong", pong_); !made)
        return made;
//@@ step 17
    if (auto made = image(size, VK_FORMAT_R32_SFLOAT, storage, "spark ping", sparkPing_); !made)
        return made;
    if (auto made = image(size, VK_FORMAT_R32_SFLOAT, storage, "spark pong", sparkPong_); !made)
        return made;
//@@ step 19

    // The rings: drawn into 4 samples a pixel, resolved into one image the compose pass reads.
    const std::array<VkFormat, 1> formats{VK_FORMAT_R8G8B8A8_UNORM};
    if (auto chosen = Rasterizer::ChooseSampleCount(Device().PhysicalHandle(), formats, VK_SAMPLE_COUNT_4_BIT)
                          .MoveInto(samples_);
        !chosen)
        return chosen;
    if (samples_ != VK_SAMPLE_COUNT_4_BIT)
        return Failed(ErrorCode::NotSupported, "this GPU cannot draw the rings with 4 samples a pixel");
    if (auto made = image(TargetWidth(), VK_FORMAT_R8G8B8A8_UNORM,
                          VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT, "ring samples",
                          ringSamples_, samples_);
        !made)
        return made;
    if (auto made = image(TargetWidth(), VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | storage, "rings",
                          rings_);
        !made)
        return made;
//@@ step 15

    View view{};
    view.viewProjection        = Common::Perspective(glm::radians(kFovY), 1.0f, kNear, kFar) * Common::LookAt(kEye, kLookAt);
    view.inverseViewProjection = glm::inverse(view.viewProjection);
    view.eye                   = glm::vec4(kEye, 1.0f);
    for (uint32_t i = 0u; i < kSparks; ++i)
        view.sparks[i] = kSparkPixels[i];
    view.seed = seed_;
    return Resources::HostBuffer(Device(), Allocator(), std::span<const View>(&view, 1), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, "view")
        .MoveInto(view_);
}

Result<void> Footprints::MakePipelines()
{
//@@ step 15 until 16
    // One set for every pass: the view, then five images.
//@@ step 16 until 17
    // One set for every pass: the view, then seven images.
//@@ step 17 until 19
    // One set for every pass: the view, then nine images.
//@@ step 19
    // One set for every pass: the view, then ten images.
//@@ step 15
    Descriptors::DescriptorSetLayoutBuilder layout;
//@@ step 15 until 19
    layout.AddBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
//@@ step 19
    layout.AddBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT);
//@@ step 15 until 16
    for (uint32_t binding = 1u; binding <= 5u; ++binding)
//@@ step 16 until 17
    for (uint32_t binding = 1u; binding <= 7u; ++binding)
//@@ step 17 until 19
    for (uint32_t binding = 1u; binding <= 9u; ++binding)
//@@ step 19
    for (uint32_t binding = 1u; binding <= 10u; ++binding)
//@@ step 15
        layout.AddBinding(binding, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT);
    if (auto made = layout.Build(Device()).MoveInto(setLayout_); !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1)
//@@ step 15 until 16
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 5)
//@@ step 16 until 17
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 7)
//@@ step 17 until 19
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 9)
//@@ step 19
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 10)
//@@ step 15
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter writer;
    writer.WriteBuffer(0, view_->Handle(), 0u, sizeof(View), VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
    uint32_t binding = 1u;
    for (const std::optional<Resources::Image>* image :
//@@ step 15 until 16
         {&picture_, &mean_, &moments_, &depth_, &normal_})
//@@ step 16 until 17
         {&picture_, &mean_, &moments_, &depth_, &normal_, &ping_, &pong_})
//@@ step 17 until 19
         {&picture_, &mean_, &moments_, &depth_, &normal_, &ping_, &pong_, &sparkPing_, &sparkPong_})
//@@ step 19
         {&picture_, &mean_, &moments_, &depth_, &normal_, &ping_, &pong_, &sparkPing_, &sparkPong_, &rings_})
//@@ step 15
        writer.WriteImage(binding++, (*image)->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
    writer.Update(Device(), set_);

    // One invocation a pixel of one panel.
    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({TargetHeight(), TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());

    const auto build = [&](const char* shader, uint32_t pushBytes, std::optional<Pipelines::Pipeline>& out) {
        Pipelines::ComputePipelineBuilder builder;
        builder.SetShader(ShaderPath(shader)).AddDescriptorSetLayout(*setLayout_);
        if (pushBytes > 0u)
            builder.AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, pushBytes);
        return builder.Build(Device()).MoveInto(out);
    };
//@@ step 15 until 16
    return build("Shaders/scene.comp", 0u, scene_) && build("Shaders/compose.comp", 0u, compose_);
//@@ step 16 until 19
    return build("Shaders/scene.comp", 0u, scene_) && build("Shaders/footprint.comp", sizeof(FilterPass), filter_) &&
           build("Shaders/compose.comp", 0u, compose_);
//@@ step 19
    if (auto built = build("Shaders/scene.comp", 0u, scene_) && build("Shaders/footprint.comp", sizeof(FilterPass), filter_) &&
                     build("Shaders/compose.comp", 0u, compose_);
        !built)
        return built;
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/ring.vert"))
        .AddShader(ShaderPath("Shaders/ring.frag"))
        .SetColorFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .SetSampleCount(samples_)
        .SetCullMode(Pipelines::CullMode::None)
        .AddDescriptorSetLayout(*setLayout_)
        .Build(Device())
        .MoveInto(ring_);
//@@ step 15
}
//@@ step 14

Result<void> Footprints::ExecuteIteration(Frame& frame)
{
//@@ step 15
    const uint32_t index = static_cast<uint32_t>(frame.Index());
    if (auto written = view_->Write(std::as_bytes(std::span(&index, 1)), offsetof(View, frame)); !written)
        return written;
    if (auto flushed = view_->Flush(); !flushed)
        return flushed;

//@@ step 14
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

//@@ step 14 until 15
    // For now the target is cleared to one dark grey, and left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &grey, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 15
    // The images go to GENERAL once, on the first frame: the average and the moments must keep what they hold.
    if (frame.Index() == 0u)
        for (const std::optional<Resources::Image>* image :
//@@ step 15 until 16
             {&mean_, &moments_, &depth_, &normal_})
//@@ step 16 until 17
             {&mean_, &moments_, &depth_, &normal_, &ping_, &pong_})
//@@ step 17
             {&mean_, &moments_, &depth_, &normal_, &ping_, &pong_, &sparkPing_, &sparkPong_})
//@@ step 15
            Resources::TransitionImage(cb, (*image)->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                       VK_IMAGE_LAYOUT_GENERAL);
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);

    const auto between = [&] {
        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    };
    const auto run = [&](const Pipelines::Pipeline& pipeline) {
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set_, 0, nullptr);
    };
    between();   // last frame's passes before this frame's

    // The scene: one sample a pixel, averaged; the guides; the filter's input and the sparks.
    run(*scene_);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    between();
//@@ step 16

    // Five passes, ping to pong, pong to ping, ..., gaps 1 to 16.
    run(*filter_);
    for (uint32_t i = 0u; i < kPasses; ++i)
    {
        const FilterPass pass{i, 1u << i};
        vkCmdPushConstants(cb, filter_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(pass), &pass);
        vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
        between();
    }
//@@ step 19

    // The rings: 4 samples a pixel, resolved into one when the rendering ends.
    const VkImage rings = rings_->Handle();
    Resources::TransitionImage(cb, ringSamples_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, rings, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    const VkRenderingAttachmentInfo colour =
        Rasterizer::MakeResolvingColorAttachment(ringSamples_->View(), rings_->View(), VkClearColorValue{{0.f, 0.f, 0.f, 0.f}});
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
    ring_->Bind(cb);
    frame.SetViewportAndScissor(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, ring_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDraw(cb, kRingVertices, kSparks, 0u, 0u);
    vkCmdEndRendering(cb);
    // The resolve's writes before the compose pass reads them.
    Resources::TransitionImage(cb, rings, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               VK_IMAGE_LAYOUT_GENERAL);
//@@ step 15

    // The three panels, then the picture onto the target.
    run(*compose_);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkOffset3D corner{static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = corner;
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = corner;
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 14
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
