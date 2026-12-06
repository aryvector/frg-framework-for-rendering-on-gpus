//@@ step 14
#include "Ghosts.hpp"

#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 15
#include <Pipelines/GraphicsPipelineBuilder.hpp>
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
constexpr uint32_t kPanels = 3u;   // Lesson 138's, reprojected with no test, reprojected with the depth test
constexpr uint32_t kGroup = 8u;    // accumulate.comp's local size, 8 x 8
static_assert(sizeof(Ghosts::Camera) == 224u, "the shader's Camera block is 224 bytes");

// The camera: frame f's eye slides along kSlide from kStart, looking at kLookAt.
const glm::vec3 kStart{-1.2f, 1.7f, 4.2f};
const glm::vec3 kSlide{1.0f, 0.25f, 0.0f};
const glm::vec3 kLookAt{0.0f, 0.5f, 0.0f};
constexpr float kFovY = 50.0f;   // degrees
constexpr float kNear = 0.1f, kFar = 100.0f;
} // namespace
//@@ step 14

Ghosts::Ghosts() : App("Ghosts", "Accumulation, reprojected: the ghost, and the depth test that removes it")
{
    AddOption("step", "How far the camera slides each frame", step_);
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
}

Result<void> Ghosts::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 15
        {"images", [&] { return MakeImages(); }},
        {"camera", [&] { return MakeCamera(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 14
    });
}
//@@ step 15

Result<void> Ghosts::MakeImages()
{
    if (TargetWidth() != kPanels * TargetHeight())
        return Failed(ErrorCode::InvalidArgument, "the width must be three times the height: three square panels");
    const uint32_t side = TargetHeight();
    const auto make = [&](uint32_t width, VkFormat format, VkImageUsageFlags usage, std::string name,
                          std::optional<Resources::Image>& out) {
        return Resources::ImageBuilder()
            .SetExtent(width, side)
            .SetFormat(format)
            .AddUsage(usage)
            .SetDebugName(std::move(name))
            .Build(Device(), Allocator())
            .MoveInto(out);
    };
    for (uint32_t k = 0u; k < 2u; ++k)
    {
        // The depth a depth buffer would hold, z / w, in 32-bit floats (Lesson 43).
        if (auto made = make(side, VK_FORMAT_R32_SFLOAT, VK_IMAGE_USAGE_STORAGE_BIT, "depth " + std::to_string(k), depth_[k]);
            !made)
            return made;
        // Each panel's average so far, and how many frames it holds, in 32-bit floats (Lesson 138).
        if (auto made = make(kPanels * side, VK_FORMAT_R32G32B32A32_SFLOAT, VK_IMAGE_USAGE_STORAGE_BIT,
                             "average " + std::to_string(k), average_[k]);
            !made)
            return made;
    }
    return make(kPanels * side, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                "picture", picture_);
}

Result<void> Ghosts::MakeCamera()
{
    const Camera first{};
    return Resources::HostBuffer(Device(), Allocator(), std::span(&first, 1), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, "camera")
        .MoveInto(camera_);
}

Result<void> Ghosts::MakePipeline()
{
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)   // depth, this frame
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)   // depth, last frame
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)   // averages, this frame
                        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)   // averages, last frame
                        .AddBinding(5, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)   // the picture
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 5)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    // Set k is for the frames that write pair k: this frame's images are pair k, last frame's the other pair.
    for (uint32_t k = 0u; k < 2u; ++k)
    {
        if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_[k]); !made)
            return made;
        const uint32_t last = 1u - k;
        Descriptors::DescriptorWriter()
            .WriteBuffer(0, camera_->Handle(), 0u, sizeof(Camera), VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)
            .WriteImage(1, depth_[k]->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteImage(2, depth_[last]->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteImage(3, average_[k]->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteImage(4, average_[last]->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteImage(5, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .Update(Device(), set_[k]);
    }

    // One invocation a pixel of one panel: each does all three panels, with the same sample.
    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({TargetHeight(), TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << groups_.x << " x " << groups_.y << " groups of 8 x 8, " << step_ << " a frame"
              << End();

    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/accumulate.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .Build(Device())
        .MoveInto(accumulate_);
}
//@@ step 14

Result<void> Ghosts::ExecuteIteration(Frame& frame)
{
//@@ step 15
    // This frame's camera, and last frame's, which the motion vectors come from.
    const float     f   = static_cast<float>(frame.Index());
    const glm::vec3 eye = kStart + f * step_ * kSlide;
    const glm::mat4 viewProjection = Common::Perspective(glm::radians(kFovY), 1.0f, kNear, kFar) * Common::LookAt(eye, kLookAt);
//@@ step 16

    // The left panel is Lesson 138's accumulation: its key holds the camera, so a camera that moves starts it over.
    PathTracing::AccumulationKey key{};
    std::memcpy(key.viewProjection.data(), glm::value_ptr(viewProjection), sizeof(key.viewProjection));
    key.extent     = {TargetHeight(), TargetHeight()};
    key.maxBounces = 1u;
    const PathTracing::AccumulationStep still = PathTracing::NextAccumulationFrame(still_, key, 1u);
//@@ step 15

    Camera camera{};
    camera.viewProjection         = viewProjection;
    camera.inverseViewProjection  = glm::inverse(viewProjection);
//@@ step 17
    camera.previousViewProjection = frame.Index() == 0u ? viewProjection : previousViewProjection_;
//@@ step 15
    camera.eye                    = glm::vec4(eye, 1.0f);
    camera.frame                  = static_cast<uint32_t>(frame.Index());
    camera.seed                   = seed_;
//@@ step 17
    camera.hasHistory             = frame.Index() == 0u ? 0u : 1u;
//@@ step 16
    camera.stillWeight            = still.weight;
//@@ step 15
    if (auto written = camera_->Write(std::as_bytes(std::span(&camera, 1))); !written)
        return written;
    if (auto flushed = camera_->Flush(); !flushed)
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

    // The depths and averages go to GENERAL once, on the first frame, and stay there: they must keep what they hold.
    if (frame.Index() == 0u)
        for (const auto* image : {&depth_[0], &depth_[1], &average_[0], &average_[1]})
            Resources::TransitionImage(cb, (*image)->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                       VK_IMAGE_LAYOUT_GENERAL);
    // Last frame's writes before this frame reads them, and its reads before this frame writes over them.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);

    const VkDescriptorSet set = set_[frame.Index() % 2u];
    accumulate_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, accumulate_->Layout(), 0, 1, &set, 0, nullptr);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

    // The picture onto the target, which is then left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkOffset3D corner{static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = corner;
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = corner;
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u,
                   &blit, VK_FILTER_NEAREST);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 14

    vkEndCommandBuffer(cb);
//@@ step 17
    previousViewProjection_ = viewProjection;   // next frame's "last frame"
//@@ step 14
    return frame.Submit(cb);
}

} // namespace Apps
