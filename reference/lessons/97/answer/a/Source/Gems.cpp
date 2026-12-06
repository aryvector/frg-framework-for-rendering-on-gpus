//@@ step 9
#include "Gems.hpp"

#include <Common/Colour.hpp>
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
#include <Core/Log.hpp>
//@@ step 10
#include <Formats/FormatTable.hpp>
#include <FrameGraph/RenderTargets.hpp>
//@@ step 9
#include <Framework/Steps.hpp>
//@@ step 11
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 10
#include <Rasterizer/Multisample.hpp>
//@@ step 9

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;
//@@ step 10
using FrameGraph::TargetUse;
//@@ step 9

namespace Apps
{

namespace
{
//@@ step 10
constexpr VkFormat kAlbedoFormat = VK_FORMAT_R8G8B8A8_UNORM;        // 4 bytes
constexpr VkFormat kNormalFormat = VK_FORMAT_R16G16B16A16_SFLOAT;   // 8 bytes
constexpr VkFormat kIdFormat     = VK_FORMAT_R32_UINT;              // 4 bytes
constexpr VkFormat kDepthFormat  = VK_FORMAT_D32_SFLOAT;
//@@ step 9
static_assert(sizeof(Gems::Facet) == 32u, "the shaders' Facet is 32 bytes");
//@@ step 10
static_assert(sizeof(Gems::Counts) == 8u, "the shaders' push block is 8 bytes");
//@@ step 9
constexpr Common::Colour kVelvet{0.035f, 0.020f, 0.070f, 1.f};   // where no gem is

// ---- The gems (given in the README). ----

// One triangle of a gem, its corners turned so that its front faces out of the gem, and its Facet.
void AppendTriangle(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 centre, glm::vec3 colour,
                    std::vector<glm::vec3>& corners, std::vector<Gems::Facet>& facets)
{
    glm::vec3 normal = glm::normalize(glm::cross(b - a, c - a));
    if (glm::dot(normal, (a + b + c) / 3.f - centre) < 0.f)
    {
        std::swap(b, c);
        normal = -normal;
    }
    corners.insert(corners.end(), {a, b, c});
    facets.push_back({glm::vec4{normal, 0.f}, glm::vec4{colour, 1.f}});
}

// One gem of `sides` sides: a flat table on top, a crown sloping down to the girdle, a pavilion down to a point.
// 4 x sides - 2 triangles. `turn` takes the gem's own axes to the world's; its table faces its own +y.
void AppendGem(glm::vec3 centre, float radius, const glm::mat3& turn, glm::vec3 colour, uint32_t sides,
               std::vector<glm::vec3>& corners, std::vector<Gems::Facet>& facets)
{
    const auto ring = [&](uint32_t i, float r, float y) {
        const float angle = 2.f * Common::kPi * static_cast<float>(i % sides) / static_cast<float>(sides);
        return centre + turn * (radius * glm::vec3{r * std::cos(angle), y, r * std::sin(angle)});
    };
    const auto table  = [&](uint32_t i) { return ring(i, 0.55f, 0.42f); };
    const auto girdle = [&](uint32_t i) { return ring(i, 1.00f, 0.12f); };
    const glm::vec3 point = centre + turn * (radius * glm::vec3{0.f, -0.90f, 0.f});
    for (uint32_t i = 0u; i < sides; ++i)
    {
        if (i >= 1u && i + 1u < sides)
            AppendTriangle(table(0u), table(i), table(i + 1u), centre, colour, corners, facets);    // the table, a fan
        AppendTriangle(table(i), girdle(i), girdle(i + 1u), centre, colour, corners, facets);       // the crown: two
        AppendTriangle(table(i), girdle(i + 1u), table(i + 1u), centre, colour, corners, facets);   // triangles a side
        AppendTriangle(girdle(i), point, girdle(i + 1u), centre, colour, corners, facets);          // the pavilion
    }
}

// The tray: one large gem in the middle and six around it, a little behind, each turned its own way by the seed.
void BuildGems(uint32_t seed, std::vector<glm::vec3>& corners, std::vector<Gems::Facet>& facets)
{
    constexpr std::array<glm::vec3, 7> kColours{{
        {0.85f, 0.92f, 1.00f},   // the diamond, in the middle
        {0.86f, 0.10f, 0.22f}, {0.98f, 0.62f, 0.12f}, {0.10f, 0.72f, 0.38f},
        {0.13f, 0.33f, 0.92f}, {0.62f, 0.30f, 0.88f}, {0.15f, 0.80f, 0.85f},
    }};
    Common::CpuRandom random(seed);
    for (uint32_t gem = 0u; gem < 7u; ++gem)
    {
        const float yaw   = random.Range(-0.45f, 0.45f);
        const float pitch = 0.5f * Common::kPi + random.Range(-0.45f, 0.45f);   // the table towards the camera, or nearly
        const float spin  = random.Range(0.f, 2.f * Common::kPi);
        glm::mat4 turn{1.f};
        turn = glm::rotate(turn, yaw, glm::vec3{0.f, 1.f, 0.f});
        turn = glm::rotate(turn, pitch, glm::vec3{1.f, 0.f, 0.f});
        turn = glm::rotate(turn, spin, glm::vec3{0.f, 1.f, 0.f});
        if (gem == 0u)
        {
            AppendGem({0.f, 0.f, 0.f}, 0.95f, glm::mat3{turn}, kColours[gem], 10u, corners, facets);
            continue;
        }
        const float around = Common::kPi / 6.f + Common::kPi / 3.f * static_cast<float>(gem - 1u);
        AppendGem({1.55f * std::cos(around), 1.55f * std::sin(around), -0.5f}, 0.62f, glm::mat3{turn}, kColours[gem], 8u,
                  corners, facets);
    }
}

// ---- End of the given part. ----

//@@ step 10
uint32_t BytesOf(VkFormat format) { return Formats::FindFormat(format)->blockBytes; }

//@@ step 9
VkRenderingAttachmentInfo Cleared(VkImageView view, VkImageLayout layout, VkAttachmentStoreOp store, VkClearValue clear)
{
    VkRenderingAttachmentInfo attachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    attachment.imageView   = view;
    attachment.imageLayout = layout;
    attachment.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachment.storeOp     = store;
    attachment.clearValue  = clear;
    return attachment;
}
} // namespace

Gems::Gems() : App("Gems", "A tray of gems deferred two ways: a G-buffer beside a visibility buffer, and their bytes")
{
//@@ step 10
    AddOption("samples", "The most samples a pixel to draw with: 2, 4, 8 ...", wanted_);
//@@ step 9
    AddOption("seed", "How the gems are turned", seed_);
}

Result<void> Gems::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
//@@ step 9 until 11
             features.GraphicsOperations();
//@@ step 11
             features.GraphicsOperations().Require(&VkPhysicalDeviceFeatures::geometryShader);   // for gl_PrimitiveID
//@@ step 9
             return CreateDevice(std::move(features));
         }},
        {"gems", [&] { return MakeGems(); }},
//@@ step 10
        {"targets", [&] { return MakeTargets(); }},
//@@ step 11
        {"facets", [&] { return MakeFacetSet(); }},
        {"first passes", [&] { return MakeFirstPasses(); }},
//@@ step 12
        {"lighting", [&] { return MakeLighting(); }},
//@@ step 13
        {"resolve", [&] { return MakeResolve(); }},
//@@ step 9
    });
}

Result<void> Gems::MakeGems()
{
    std::vector<glm::vec3> corners;
    std::vector<Facet>     facets;
    BuildGems(seed_, corners, facets);
    triangles_ = static_cast<uint32_t>(facets.size());
    LogInfo() << LogCategory() << "the gems: 7, " << triangles_ << " triangles" << End();
    viewProjection_ = Common::Perspective(glm::radians(40.f), 1.f, 1.f, 20.f) *
                      Common::LookAt({0.f, 0.f, 6.2f}, {0.f, 0.f, 0.f});
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const glm::vec3>(corners),
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "corners")
                        .MoveInto(corners_);
        !made)
        return made;
    return Resources::HostBuffer(Device(), Allocator(), std::span<const Facet>(facets), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                 "facets")
        .MoveInto(facets_);
}

//@@ step 10
Result<void> Gems::MakeTargets()
{
    // The size: each pipeline draws the tray once, into targets half the output's width and half its height.
    FrameGraph::TargetSize half;
    half.mode  = FrameGraph::TargetSize::Mode::RelativeToOutput;
    half.scale = 0.5f;
    extent_    = FrameGraph::ResolveExtent(half, TargetExtent());

    // The sample count: the most, up to what was asked, that every attachment's format can be drawn with.
    if (!std::has_single_bit(wanted_) || wanted_ < 2u || wanted_ > 64u)
        return Failed(ErrorCode::InvalidArgument, "--samples must be 2, 4, 8, 16, 32 or 64, got " + std::to_string(wanted_));
    const std::array<VkFormat, 4> formats{kAlbedoFormat, kNormalFormat, kIdFormat, kDepthFormat};
    if (auto chosen = Rasterizer::ChooseSampleCount(Device().PhysicalHandle(), formats,
                                                    static_cast<VkSampleCountFlagBits>(wanted_))
                          .MoveInto(samples_);
        !chosen)
        return chosen;
    // The second passes read their targets sample by sample: a target of one sample is not such a target.
    if (samples_ == VK_SAMPLE_COUNT_1_BIT)
        return Failed(ErrorCode::NotSupported, "these targets can have 1 sample a pixel only, with --samples " +
                                                   std::to_string(wanted_) + ": the second passes need several");

    // The usage: every way the frame uses a target, and no other.
    const std::vector<TargetUse> drawnThenRead{TargetUse::ColourWrite, TargetUse::Sampled};
    const std::vector<TargetUse> depthOnly{TargetUse::DepthWrite};
    for (const auto* uses : {&drawnThenRead, &depthOnly})
        for (const std::string& problem : FrameGraph::ValidateUses(*uses))
            return Failed(ErrorCode::InvalidArgument, problem);
    const auto target = [&](VkFormat format, const std::vector<TargetUse>& uses, const char* name,
                            std::optional<Resources::Image>& out) {
        return Resources::ImageBuilder()
            .SetExtent(extent_.width, extent_.height)
            .SetFormat(format)
            .SetSamples(samples_)
            .AddUsage(FrameGraph::RequiredUsage(uses))
            .SetDebugName(name)
            .Build(Device(), Allocator())
            .MoveInto(out);
    };
    if (auto made = target(kAlbedoFormat, drawnThenRead, "albedo", albedo_); !made)
        return made;
    if (auto made = target(kNormalFormat, drawnThenRead, "normal", normal_); !made)
        return made;
    if (auto made = target(kIdFormat, drawnThenRead, "ids", ids_); !made)
        return made;
    if (auto made = target(kDepthFormat, depthOnly, "depth", depth_); !made)
        return made;

    // The bytes: a sample of the G-buffer is its two targets' texels, a sample of the visibility buffer one id.
    gCounts_ = {static_cast<uint32_t>(samples_), BytesOf(kAlbedoFormat) + BytesOf(kNormalFormat)};
    vCounts_ = {static_cast<uint32_t>(samples_), BytesOf(kIdFormat)};
    const uint64_t pixels = uint64_t{extent_.width} * extent_.height;
    LogInfo() << LogCategory() << "the targets: " << extent_.width << " x " << extent_.height << ", " << gCounts_.samples
              << " samples a pixel" << End();
    for (const auto& [name, counts] : {std::pair{"the G-buffer", gCounts_}, std::pair{"the visibility buffer", vCounts_}})
        LogInfo() << LogCategory() << name << ": " << counts.bytesPerSample << " bytes a sample, "
                  << counts.bytesPerSample * counts.samples << " a pixel, "
                  << pixels * counts.bytesPerSample * counts.samples << " in all" << End();
    return Ok();
}

//@@ step 11
Result<void> Gems::MakeFacetSet()
{
    // Room for the three sets the app will have: this one, and one for each second pass.
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(3)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .Build(Device())
                        .MoveInto(facetLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*facetLayout_).MoveInto(facetSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, facets_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), facetSet_);
    return Ok();
}

Result<void> Gems::MakeFirstPasses()
{
    // The two differ in what they write, and in nothing else: the same corners, camera, depth test and sample count.
    const auto first = [&](const char* fragment) {
        Pipelines::GraphicsPipelineBuilder builder;
        builder.AddShader(ShaderPath("Shaders/gems.vert"))
            .AddShader(ShaderPath(fragment))
            .AddVertexBinding(0u, sizeof(glm::vec3))
            .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u)
            .SetDepthTest(true, VK_COMPARE_OP_LESS)
            .SetDepthWrite(true)
            .SetDepthFormat(kDepthFormat)
            .SetSampleCount(samples_)
            .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4));
        return builder;
    };
    if (auto made = first("Shaders/gbuffer.frag")
                        .AddColorAttachment(kAlbedoFormat)
                        .AddColorAttachment(kNormalFormat)
                        .AddDescriptorSetLayout(*facetLayout_)
                        .SetDebugName("G-buffer first pass")
                        .Build(Device())
                        .MoveInto(gFirst_);
        !made)
        return made;
    return first("Shaders/vis.frag")
        .AddColorAttachment(kIdFormat)
        .SetDebugName("visibility first pass")
        .Build(Device())
        .MoveInto(vFirst_);
}

void Gems::RecordFirstPasses(VkCommandBuffer cb) const
{
    const VkImageLayout colour = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    const VkImageLayout depth  = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    for (const auto* image : {&*albedo_, &*normal_, &*ids_})
        Resources::TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, colour);
    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, depth);

    const VkRect2D   area{{0, 0}, extent_};
    const VkViewport viewport{0.f, 0.f, static_cast<float>(extent_.width), static_cast<float>(extent_.height), 0.f, 1.f};
    VkClearValue farthest{};
    farthest.depthStencil = {1.f, 0u};
    // The samples of the colour targets are stored: the second passes read every one. Depth is needed only here.
    const VkRenderingAttachmentInfo depthAttachment =
        Cleared(depth_->View(), depth, VK_ATTACHMENT_STORE_OP_DONT_CARE, farthest);
    const auto draw = [&](std::span<const VkRenderingAttachmentInfo> colours, const Pipelines::Pipeline& pipeline,
                          VkDescriptorSet set) {
        VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
        rendering.renderArea           = area;
        rendering.layerCount           = 1u;
        rendering.colorAttachmentCount = static_cast<uint32_t>(colours.size());
        rendering.pColorAttachments    = colours.data();
        rendering.pDepthAttachment     = &depthAttachment;
        vkCmdBeginRendering(cb, &rendering);
        pipeline.Bind(cb);
        vkCmdSetViewport(cb, 0u, 1u, &viewport);
        vkCmdSetScissor(cb, 0u, 1u, &area);
        if (set != VK_NULL_HANDLE)
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.Layout(), 0u, 1u, &set, 0u, nullptr);
        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4), &viewProjection_);
        const VkBuffer     corners = corners_->Handle();
        const VkDeviceSize offset  = 0u;
        vkCmdBindVertexBuffers(cb, 0u, 1u, &corners, &offset);
        vkCmdDraw(cb, 3u * triangles_, 1u, 0u, 0u);
        vkCmdEndRendering(cb);
    };

    // The G-buffer: albedo and normal, both cleared to 0. A normal of 0 is "nothing here".
    const std::array<VkRenderingAttachmentInfo, 2> gTargets{
        Cleared(albedo_->View(), colour, VK_ATTACHMENT_STORE_OP_STORE, {}),
        Cleared(normal_->View(), colour, VK_ATTACHMENT_STORE_OP_STORE, {})};
    draw(gTargets, *gFirst_, facetSet_);
    // The second first pass clears and writes the depth the first one wrote: its writes are waited for.
    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, depth, depth);
    // The visibility buffer: ids, cleared to 0, which no triangle writes.
    const std::array<VkRenderingAttachmentInfo, 1> vTargets{Cleared(ids_->View(), colour, VK_ATTACHMENT_STORE_OP_STORE, {})};
    draw(vTargets, *vFirst_, VK_NULL_HANDLE);

    // The hand-over: written as attachments, read by the second passes.
    for (const auto* image : {&*albedo_, &*normal_, &*ids_})
        Resources::TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, colour,
                                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}

//@@ step 12
// A second pass: one triangle over its column, reading its set, pushed its counts.
Result<Pipelines::Pipeline> Gems::MakeSecondPass(const char* fragment, const Descriptors::DescriptorSetLayout& layout) const
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/fullscreen.vert"))
        .AddShader(ShaderPath(fragment))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .AddDescriptorSetLayout(layout)
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Counts))
        .SetDebugName(fragment)
        .Build(Device());
}

Result<void> Gems::MakeLighting()
{
    // texelFetch reads a texel by its address: the sampler filters nothing, and an integer format allows nearest only.
    if (auto made = Resources::SamplerBuilder()
                        .SetFilter(Resources::Filter::Nearest)
                        .SetMipmapMode(Resources::MipmapMode::Nearest)
                        .SetDebugName("targets")
                        .Build(Device())
                        .MoveInto(sampler_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .Build(Device())
                        .MoveInto(lightLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*lightLayout_).MoveInto(lightSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, albedo_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
        .WriteImage(1, normal_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
        .Update(Device(), lightSet_);
    return MakeSecondPass("Shaders/lighting.frag", *lightLayout_).MoveInto(gLight_);
}

//@@ step 13
Result<void> Gems::MakeResolve()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .Build(Device())
                        .MoveInto(resolveLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*resolveLayout_).MoveInto(resolveSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, ids_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
        .WriteBuffer(1, facets_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), resolveSet_);
    return MakeSecondPass("Shaders/resolve.frag", *resolveLayout_).MoveInto(vResolve_);
}

//@@ step 9
Result<void> Gems::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

//@@ step 11
    RecordFirstPasses(cb);

//@@ step 9
    // The second passes draw into the frame's target, cleared to the velvet first.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkClearValue velvet{};
    velvet.color = kVelvet.AsClearColor();
    const VkRenderingAttachmentInfo colour =
        Cleared(frame.Target().View(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ATTACHMENT_STORE_OP_STORE, velvet);
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
//@@ step 12
    // Each pipeline's column: its targets' width, the target's whole height. Lit above, what is stored below.
    const auto column = [&](uint32_t x, const Pipelines::Pipeline& pipeline, VkDescriptorSet set, const Counts& counts) {
        const VkRect2D   area{{static_cast<int32_t>(x), 0}, {extent_.width, TargetHeight()}};
        const VkViewport viewport{static_cast<float>(x), 0.f, static_cast<float>(extent_.width),
                                  static_cast<float>(TargetHeight()), 0.f, 1.f};
        pipeline.Bind(cb);
        vkCmdSetViewport(cb, 0u, 1u, &viewport);
        vkCmdSetScissor(cb, 0u, 1u, &area);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.Layout(), 0u, 1u, &set, 0u, nullptr);
        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Counts), &counts);
        vkCmdDraw(cb, 3u, 1u, 0u, 0u);
    };
    column(0u, *gLight_, lightSet_, gCounts_);
//@@ step 13
    column(extent_.width, *vResolve_, resolveSet_, vCounts_);
//@@ step 9
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
