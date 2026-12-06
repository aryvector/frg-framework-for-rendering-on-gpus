//@@ step 9
#include "Sparkle.hpp"

//@@ step 9 until 14
#include <Common/Colour.hpp>
//@@ step 10
#include <Core/Log.hpp>
#include <Devices/FeatureChain.hpp>
#include <Devices/PhysicalDevice.hpp>
//@@ step 9
#include <Framework/Steps.hpp>
//@@ step 11
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 9

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 11
constexpr uint32_t kSkyWidth  = 512u;   // 8 tiles of 64 pixels
constexpr uint32_t kSkyHeight = 512u;   // 7 rows of tiles, then the legend's 64 rows
//@@ step 10
constexpr uint32_t kTileLanes = 64u;    // the shader's local size: one lane a cell, 8 x 8 cells a tile
//@@ step 9 until 14
constexpr uint32_t kNight = 0x050814u;  // until the sky is drawn, the target is cleared to the night, stored as it is
//@@ step 9
} // namespace

Sparkle::Sparkle() : App("Sparkle", "A sky of tiles: in each, the subgroups find the brightest star")
{
//@@ step 10
    AddOption("seed", "Which sky: the stars' brightness is a hash of the cell and this", seed_);
//@@ step 9
}

Result<void> Sparkle::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 10
        {"subgroups", [&] { return AskSubgroups(); }},
//@@ step 11
        {"sky", [&] { return MakeSky(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 9
    });
}
//@@ step 10

Result<void> Sparkle::AskSubgroups()
{
    // Two structures of properties, chained behind VkPhysicalDeviceProperties2: what the device's subgroups can do,
    // and the sizes they may have.
    VkPhysicalDeviceSubgroupProperties subgroups{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES};
    VkPhysicalDeviceSubgroupSizeControlProperties sizes{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_PROPERTIES};
    VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = Devices::LinkExtensionStructs({&subgroups, &sizes});
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);

    const Devices::SubgroupOps needed = Devices::SubgroupOp::Basic | Devices::SubgroupOp::Vote | Devices::SubgroupOp::Arithmetic;
    if ((subgroups.supportedStages & VK_SHADER_STAGE_COMPUTE_BIT) == 0u)
        return Failed(ErrorCode::NotSupported, "this GPU has no subgroup operations in compute shaders");
    if (!Devices::SubgroupOps::FromMask(subgroups.supportedOperations).Contains(needed))
        return Failed(ErrorCode::NotSupported, "this GPU's compute shaders lack the subgroup operations basic, vote and arithmetic");
    if (sizes.maxSubgroupSize > kTileLanes)
        return Failed(ErrorCode::NotSupported, "this GPU's subgroups may be " + std::to_string(sizes.maxSubgroupSize) +
                                                   " lanes wide: a tile of 64 lanes would not hold whole subgroups");
    lanes_ = {sizes.minSubgroupSize, sizes.maxSubgroupSize, seed_};
    LogInfo() << LogCategory() << "subgroups: " << subgroups.subgroupSize << " lanes, between " << sizes.minSubgroupSize
              << " and " << sizes.maxSubgroupSize << End();
    return Ok();
}
//@@ step 11

Result<void> Sparkle::MakeSky()
{
    return Resources::ImageBuilder()
        .SetExtent(kSkyWidth, kSkyHeight)
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("sky")
        .Build(Device(), Allocator())
        .MoveInto(sky_);
}

Result<void> Sparkle::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, sky_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Sparkle::MakePipeline()
{
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/sparkle.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Lanes))
        .Build(Device())
        .MoveInto(pipeline_);
}
//@@ step 9

Result<void> Sparkle::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 14

    // The shader paints the sky: one group a tile, 8 x 7 tiles, and a row of 8 groups for the legend.
    const VkImage sky = sky_->Handle();
    Resources::TransitionImage(cb, sky, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Lanes), &lanes_);
    vkCmdDispatch(cb, kSkyWidth / 64u, kSkyHeight / 64u, 1u);
    Resources::TransitionImage(cb, sky, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 9

//@@ step 9 until 14
    // The target: cleared to the night, then left as the framework expects.
//@@ step 14
    // The target: the sky blitted over all of it, then left as the framework expects.
//@@ step 9
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 9 until 14
    const VkClearColorValue night = Common::Colour::FromHex(kNight).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &night, 1u, &all);
//@@ step 14
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {static_cast<int32_t>(kSkyWidth), static_cast<int32_t>(kSkyHeight), 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = {static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    vkCmdBlitImage(cb, sky, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
//@@ step 9
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
