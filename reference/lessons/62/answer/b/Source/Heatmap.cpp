//@@ step 16
#include "Heatmap.hpp"

#include <Common/Colour.hpp>
//@@ step 17
#include <Core/Log.hpp>
//@@ step 16
#include <Framework/Steps.hpp>
//@@ step 19
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 17
#include <Rasterizer/Multisample.hpp>
//@@ step 20
#include <Sync/Sync.hpp>
//@@ step 16

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 18
constexpr uint32_t kTilesX = 8u, kTilesY = 7u;   // 56 tiles of 64 x 64 cells
//@@ step 20
constexpr uint32_t kTile   = 64u;
constexpr uint32_t kGroup  = 8u;                   // the counting shader's local size, 8 x 8: a group never spans two tiles
//@@ step 18
// The ramp as a designer writes it, sRGB bytes: from an empty tile (t = 0) to a full one (t = 1).
constexpr std::array<uint32_t, 5> kRamp{0x1B1A3Au, 0x5E2A7Eu, 0xC23B5Bu, 0xF2903Eu, 0xF9E88Bu};
//@@ step 16
constexpr uint32_t kBackground = 0x0E1018u;
//@@ step 17

// The _SRGB format whose bytes are laid out as @p format's: the copy to the target moves bytes as they are.
VkFormat SrgbTwin(VkFormat format)
{
    switch (format)
    {
    case VK_FORMAT_R8G8B8A8_UNORM: return VK_FORMAT_R8G8B8A8_SRGB;
    case VK_FORMAT_B8G8R8A8_UNORM: return VK_FORMAT_B8G8R8A8_SRGB;
    default: return VK_FORMAT_UNDEFINED;
    }
}
//@@ step 18

// A colour written as sRGB bytes, as light: what a shader mixes, and what an _SRGB attachment is given.
glm::vec4 Linear(uint32_t hex)
{
    const Common::Colour c = Common::Colour::FromHex(hex);
    return {Common::SrgbToLinear(c.r), Common::SrgbToLinear(c.g), Common::SrgbToLinear(c.b), 1.f};
}
//@@ step 16
} // namespace

Heatmap::Heatmap() : App("Heatmap", "How full each tile of a field is, counted a subgroup at a time")
{
//@@ step 19
    AddOption("seed", "Which field: whether a cell is full is a hash of the cell and this", seed_);
//@@ step 16
}

Result<void> Heatmap::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 17
        {"images", [&] { return MakeImages(); }},
//@@ step 18
        {"counts", [&] { return MakeCounts(); }},
        {"set", [&] { return MakeSet(); }},
//@@ step 19
        {"counting", [&] { return MakeCounting(); }},
//@@ step 21
        {"drawing", [&] { return MakeDrawing(); }},
//@@ step 16
    });
}
//@@ step 17

Result<void> Heatmap::MakeImages()
{
    format_ = SrgbTwin(TargetFormat());
    if (format_ == VK_FORMAT_UNDEFINED)
        return Failed(ErrorCode::NotSupported, "the target's format has no _SRGB twin here");
    const std::array<VkFormat, 1> formats{format_};
    if (auto chosen = Rasterizer::ChooseSampleCount(Device().PhysicalHandle(), formats, VK_SAMPLE_COUNT_4_BIT)
                          .MoveInto(samples_);
        !chosen)
        return chosen;
    if (samples_ != VK_SAMPLE_COUNT_4_BIT)
        return Failed(ErrorCode::NotSupported, "this GPU cannot draw the heat map with 4 samples a pixel");
    LogInfo() << LogCategory() << "drawing with " << static_cast<uint32_t>(samples_) << " samples a pixel" << End();
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(format_)
                        .SetSamples(samples_)
                        .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT)
                        .SetDebugName("samples")
                        .Build(Device(), Allocator())
                        .MoveInto(samplesImage_);
        !made)
        return made;
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(format_)
        .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("resolved")
        .Build(Device(), Allocator())
        .MoveInto(resolved_);
}
//@@ step 18

Result<void> Heatmap::MakeCounts()
{
    for (size_t i = 0; i < kRamp.size(); ++i)
        ramp_.stops[i] = Linear(kRamp[i]);
    return Resources::BufferBuilder()
        .SetSize(kTilesX * kTilesY * sizeof(uint32_t))
        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT)
        .SetDebugName("counts")
        .Build(Device(), Allocator())
        .MoveInto(counts_);
}

Result<void> Heatmap::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, counts_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}
//@@ step 19

Result<void> Heatmap::MakeCounting()
{
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/occupancy.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(uint32_t))
        .Build(Device())
        .MoveInto(count_);
}
//@@ step 21

Result<void> Heatmap::MakeDrawing()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/heat.vert"))
        .AddShader(ShaderPath("Shaders/heat.frag"))
        .SetColorFormat(format_)
        .SetSampleCount(samples_)
        .SetCullMode(Pipelines::CullMode::None)
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Ramp))
        .Build(Device())
        .MoveInto(draw_);
}
//@@ step 16

Result<void> Heatmap::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 20

    // Count: every tile's count from 0, then one lane a cell, one atomic add a subgroup.
    vkCmdFillBuffer(cb, counts_->Handle(), 0, VK_WHOLE_SIZE, 0u);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    count_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, count_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, count_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(uint32_t), &seed_);
    vkCmdDispatch(cb, kTilesX * kTile / kGroup, kTilesY * kTile / kGroup, 1u);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
//@@ step 22

    // Draw: 56 diamonds and the ramp's bar into 4 samples a pixel, resolved when the rendering ends.
    const VkImage samples = samplesImage_->Handle();
    const VkImage resolved = resolved_->Handle();
    Resources::TransitionImage(cb, samples, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, resolved, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    const glm::vec4 background = Linear(kBackground);
    const VkClearColorValue clear{{background.r, background.g, background.b, 1.f}};
    const VkRenderingAttachmentInfo colour =
        Rasterizer::MakeResolvingColorAttachment(samplesImage_->View(), resolved_->View(), clear);
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
    draw_->Bind(cb);
    frame.SetViewportAndScissor(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, draw_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, draw_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Ramp), &ramp_);
    vkCmdDraw(cb, 6u, kTilesX * kTilesY + 1u, 0u, 0u);
    vkCmdEndRendering(cb);

    // The resolved picture onto the target, byte for byte.
    Resources::TransitionImage(cb, resolved, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 16
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 16 until 22
    // Until the heat map is drawn: the target cleared to the background, stored as it is (the target is UNORM).
    const VkClearColorValue clear = Common::Colour::FromHex(kBackground).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1u, &all);
//@@ step 22
    VkImageCopy copy{};
    copy.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    copy.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    copy.extent         = {TargetWidth(), TargetHeight(), 1u};
    vkCmdCopyImage(cb, resolved, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u,
                   &copy);
//@@ step 16
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
