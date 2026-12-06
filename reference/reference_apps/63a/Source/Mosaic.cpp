#include "Mosaic.hpp"

#include <Core/Log.hpp>
#include <Descriptors/DescriptorCommands.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Framework/Steps.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kGroup = 8u;   // the shader's local size, 8 x 8: one tile, each invocation a block of 2 x 2 pixels
constexpr uint32_t kBlock = 2u;
} // namespace

Mosaic::Mosaic() : App("Mosaic", "Three circles as a mosaic: each tile coloured by a ballot's count")
{
    AddOption("radius", "Each circle's radius, in pixels", radius_);
    AddOption("spread", "How far each circle's centre is from the middle, in pixels", spread_);
    AddOption("spin", "Degrees the three circles turn each frame", spin_);
}

Result<void> Mosaic::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations().RequireExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME);
             return CreateDevice(std::move(features));
         }},
        {"subgroups", [&] { return CheckSubgroups(); }},
        {"mosaic", [&] { return MakeMosaic(); }},
        {"pipeline", [&] { return MakePipeline(); }},
    });
}

Result<void> Mosaic::CheckSubgroups()
{
    const Devices::DeviceDescription gpu = Devices::DescribePhysicalDevice(Device().PhysicalHandle(), VK_NULL_HANDLE);
    const Devices::SubgroupOps needed = Devices::SubgroupOp::Basic | Devices::SubgroupOp::Ballot;
    if (!gpu.subgroupOps.Contains(needed))
        return Failed(ErrorCode::NotSupported, "this GPU's subgroups cannot take a ballot");
    LogInfo() << LogCategory() << "subgroups of " << gpu.subgroupSize << ": " << (kGroup * kGroup) / gpu.subgroupSize
              << " in a tile of 64" << End();
    return Ok();
}

Result<void> Mosaic::MakeMosaic()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("mosaic")
        .Build(Device(), Allocator())
        .MoveInto(mosaic_);
}

Result<void> Mosaic::MakePipeline()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kGroup * kBlock, kGroup * kBlock, 1u});
    LogInfo() << LogCategory() << "the mosaic: " << groups_.x << " x " << groups_.y << " tiles" << End();
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/mosaic.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Circles))
        .Build(Device())
        .MoveInto(pipeline_);
}

Mosaic::Circles Mosaic::CirclesFor(uint64_t frameIndex) const
{
    Circles circles{};
    const float middleX = 0.5f * static_cast<float>(TargetWidth());
    const float middleY = 0.5f * static_cast<float>(TargetHeight());
    for (int k = 0; k < 3; ++k)
    {
        const float degrees = spin_ * static_cast<float>(frameIndex) + 120.f * static_cast<float>(k);
        const float a = degrees * 3.14159265f / 180.f;
        // Whole pixels: the shader's test is then exact, and the same on every GPU.
        circles.circle[k].centre = {std::round(middleX + spread_ * std::sin(a)), std::round(middleY - spread_ * std::cos(a))};
        circles.circle[k].radius = radius_;
    }
    return circles;
}

Result<void> Mosaic::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    // The mosaic: in GENERAL, the layout a storage image is written in; its image and the circles pushed, no set.
    const VkImage mosaic = mosaic_->Handle();
    Resources::TransitionImage(cb, mosaic, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    Descriptors::DescriptorWriter writer;
    writer.WriteImage(0, mosaic_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
    if (auto pushed = Descriptors::PushDescriptors(Device(), cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_->Layout(), 0u,
                                                   writer);
        !pushed)
        return pushed;
    const Circles circles = CirclesFor(frame.Index());
    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Circles), &circles);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    Resources::TransitionImage(cb, mosaic, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

    // The target: the mosaic blitted over the whole of it, then left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const int32_t w = static_cast<int32_t>(TargetWidth());
    const int32_t h = static_cast<int32_t>(TargetHeight());
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {w, h, 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = {w, h, 1};
    vkCmdBlitImage(cb, mosaic, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
