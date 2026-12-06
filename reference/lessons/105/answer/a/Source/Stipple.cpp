//@@ step 8
#include "Stipple.hpp"

#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Rasterizer/Multisample.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;
//@@ step 9
static_assert(sizeof(Stipple::Pane) == 40u, "the shaders' push block is 40 bytes");

// One pane: where it is in a half (pixels of a 512 x 256 half), its colour, how see-through, how far.
struct PaneDesc final
{
    float     x, y, radius;
    glm::vec3 colour;
    float     alpha, depth;
    uint32_t  first;   // the sample its mask starts from
};
// In the list's order, nearest first: the order the stippled half draws them in.
constexpr std::array<PaneDesc, 3> kPanes{{
    {210.f, 105.f, 80.f, {0.90f, 0.15f, 0.20f}, 0.500f, 0.3f, 2u},   // ruby, the nearest
    {302.f, 105.f, 80.f, {0.15f, 0.75f, 0.30f}, 0.750f, 0.5f, 1u},   // emerald
    {256.f, 170.f, 80.f, {0.15f, 0.35f, 0.90f}, 0.375f, 0.7f, 0u},   // sapphire, the farthest
}};

Stipple::Pane ToPush(const PaneDesc& p)
{
    return {{p.x / 256.f - 1.f, p.y / 128.f - 1.f}, {p.radius / 256.f, p.radius / 128.f}, {p.colour, p.alpha}, p.depth,
            p.first};
}
//@@ step 8
} // namespace

Stipple::Stipple() : App("Stipple", "Three panes of glass, blended above and cut into samples below, at four samples a pixel")
{
}

Result<void> Stipple::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations();
             return CreateDevice(std::move(features));
         }},
        {"samples", [&] { return MakeSamples(); }},
        {"backdrop", [&] { return MakeBackdrop(); }},
//@@ step 11
        {"blended panes", [&] { return MakeBlended(); }},
//@@ step 9
        {"stippled panes", [&] { return MakeStippled(); }},
//@@ step 8
    });
}

Result<void> Stipple::MakeSamples()
{
    // Four samples a pixel, if the target's format and the depth format can both be drawn with four.
    const std::array<VkFormat, 2> formats{TargetFormat(), kDepthFormat};
    if (auto chosen = Rasterizer::ChooseSampleCount(Device().PhysicalHandle(), formats, VK_SAMPLE_COUNT_4_BIT)
                          .MoveInto(samples_);
        !chosen)
        return chosen;
    if (samples_ != VK_SAMPLE_COUNT_4_BIT)
        return Failed(ErrorCode::NotSupported, "this GPU cannot draw the target's format and D32_SFLOAT with 4 samples");
    LogInfo() << LogCategory() << "4 samples a pixel, resolved into the target" << End();
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(TargetFormat())
                        .SetSamples(samples_)
                        .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)
                        .SetDebugName("samples")
                        .Build(Device(), Allocator())
                        .MoveInto(colour_);
        !made)
        return made;
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(kDepthFormat)
        .SetSamples(samples_)
        .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
        .SetDebugName("depth")
        .Build(Device(), Allocator())
        .MoveInto(depth_);
}

Result<void> Stipple::MakeBackdrop()
{
    // The checkered backdrop: one triangle over the whole target, under everything, with no depth of its own.
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/fullscreen.vert"))
        .AddShader(ShaderPath("Shaders/backdrop.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .SetDepthFormat(kDepthFormat)
        .SetSampleCount(samples_)
        .SetDebugName("backdrop")
        .Build(Device())
        .MoveInto(backdrop_);
}

//@@ step 11
Result<void> Stipple::MakeBlended()
{
    // Blended glass: each pane mixed over what is already there, so the order of the draws is the answer.
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/pane.vert"))
        .AddShader(ShaderPath("Shaders/blend.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .AddColorAttachment(TargetFormat(), Pipelines::BlendMode::AlphaBlend)
        .SetDepthFormat(kDepthFormat)
        .SetSampleCount(samples_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Pane))
        .SetDebugName("blended panes")
        .Build(Device())
        .MoveInto(blended_);
}

//@@ step 9
Result<void> Stipple::MakeStippled()
{
    // Stippled glass: opaque samples, as many as the alpha says, ordered by the depth test.
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/pane.vert"))
        .AddShader(ShaderPath("Shaders/stipple.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .SetDepthTest(true, VK_COMPARE_OP_LESS)
        .SetDepthWrite(true)
        .SetDepthFormat(kDepthFormat)
        .SetSampleCount(samples_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Pane))
        .SetDebugName("stippled panes")
        .Build(Device())
        .MoveInto(stippled_);
}

//@@ step 9 until 11
// The three panes into one half of the target: its rows from top, half the target's height, in the list's order.
void Stipple::DrawPanes(VkCommandBuffer cb, const Pipelines::Pipeline& pipeline, uint32_t top) const
{
//@@ step 11
// The three panes into one half of the target: its rows from top, half the target's height. Far to near, or in the
// list's order.
void Stipple::DrawPanes(VkCommandBuffer cb, const Pipelines::Pipeline& pipeline, uint32_t top, bool farFirst) const
{
//@@ step 9
    const uint32_t   height = TargetHeight() / 2u;
    const VkRect2D   area{{0, static_cast<int32_t>(top)}, {TargetWidth(), height}};
    const VkViewport viewport{0.f, static_cast<float>(top), static_cast<float>(TargetWidth()), static_cast<float>(height),
                              0.f, 1.f};
    pipeline.Bind(cb);
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &area);
//@@ step 9 until 11
    const std::array<PaneDesc, 3>& panes = kPanes;
//@@ step 11
    std::array<PaneDesc, 3> panes = kPanes;
    if (farFirst)
        std::sort(panes.begin(), panes.end(), [](const PaneDesc& a, const PaneDesc& b) { return a.depth > b.depth; });
//@@ step 9
    for (const PaneDesc& pane : panes)
    {
        const Pane push = ToPush(pane);
        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u,
                           sizeof(Pane), &push);
        vkCmdDraw(cb, 3u * 64u, 1u, 0u, 0u);   // a disc: 64 triangles round its centre
    }
}

//@@ step 8
Result<void> Stipple::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    // Drawn into four samples a pixel and resolved into the target when the rendering ends.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, colour_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    const VkRenderingAttachmentInfo colour =
        Rasterizer::MakeResolvingColorAttachment(colour_->View(), frame.Target().View(), VkClearColorValue{});
    VkRenderingAttachmentInfo depth{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    depth.imageView               = depth_->View();
    depth.imageLayout             = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depth.loadOp                  = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth.storeOp                 = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.clearValue.depthStencil = {1.f, 0u};
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    rendering.pDepthAttachment     = &depth;
    vkCmdBeginRendering(cb, &rendering);

    // The backdrop over the whole target.
    frame.SetViewportAndScissor(cb);
    backdrop_->Bind(cb);
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
//@@ step 9 until 11
    // Below: stippled, in the list's order, nearest first.
    DrawPanes(cb, *stippled_, TargetHeight() / 2u);
//@@ step 11
    // Above: blended, far to near. Below: stippled, in the list's order, nearest first.
    DrawPanes(cb, *blended_, 0u, true);
    DrawPanes(cb, *stippled_, TargetHeight() / 2u, false);
//@@ step 8

    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
