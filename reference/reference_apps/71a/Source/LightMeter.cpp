#include "LightMeter.hpp"

#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Sync/Sync.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kSize  = 512u;   // the scene and the picture, 512 x 512
constexpr uint32_t kTiles = 256u;   // 16 x 16 tiles of 32 x 32 pixels: one group of the meter each
constexpr uint32_t kGroup = 16u;    // the scene's and the exposure's local size, 16 x 16
} // namespace

LightMeter::LightMeter() : App("LightMeter", "A harbour at dusk, exposed by a light meter: --mistake drops a barrier")
{
    AddChoiceOption("mistake", "The one barrier to leave out, to see the race it lets in",
                    ChoiceTable<Mistake>{{"none", Mistake::None},
                                         {"scene", Mistake::Scene},
                                         {"tiles", Mistake::Tiles},
                                         {"mean", Mistake::Mean},
                                         {"tree", Mistake::Tree}},
                    mistake_, "none");
}

Result<void> LightMeter::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
        {"images", [&] { return MakeImages(); }},
        {"buffers", [&] { return MakeBuffers(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipelines", [&] { return MakePipelines(); }},
    });
}

Result<void> LightMeter::MakeImages()
{
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(kSize, kSize)
                        .SetFormat(VK_FORMAT_R16G16B16A16_SFLOAT)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT)
                        .SetDebugName("hdr")
                        .Build(Device(), Allocator())
                        .MoveInto(hdr_);
        !made)
        return made;
    return Resources::ImageBuilder()
        .SetExtent(kSize, kSize)
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> LightMeter::MakeBuffers()
{
    if (auto made = Resources::BufferBuilder()
                        .SetSize(kTiles * sizeof(float))
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                        .SetDebugName("tiles")
                        .Build(Device(), Allocator())
                        .MoveInto(tiles_);
        !made)
        return made;
    return Resources::BufferBuilder()
        .SetSize(sizeof(float))
        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
        .SetDebugName("mean")
        .Build(Device(), Allocator())
        .MoveInto(mean_);
}

Result<void> LightMeter::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, hdr_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(1, tiles_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(2, mean_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteImage(3, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .Update(Device(), set_);
    return Ok();
}

Result<void> LightMeter::MakePipelines()
{
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/scene.comp"))
                        .AddDescriptorSetLayout(*setLayout_)
                        .SetDebugName("scene")
                        .Build(Device())
                        .MoveInto(scene_);
        !made)
        return made;
    // --mistake tree: the meter's shader is compiled without the barrier at the end of each round of its tree.
    std::vector<Shaders::ShaderDefine> defines;
    if (mistake_ == Mistake::Tree)
        defines.push_back({"DROP_TREE_BARRIER", "1"});
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/meter.comp"), defines)
                        .AddDescriptorSetLayout(*setLayout_)
                        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(uint32_t))
                        .SetDebugName("meter")
                        .Build(Device())
                        .MoveInto(meter_);
        !made)
        return made;
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/expose.comp"))
                        .AddDescriptorSetLayout(*setLayout_)
                        .SetDebugName("expose")
                        .Build(Device())
                        .MoveInto(expose_);
        !made)
        return made;
    if (mistake_ != Mistake::None)
        LogInfo() << LogCategory() << "a race on purpose: --mistake leaves one barrier out" << End();
    return Ok();
}

Result<void> LightMeter::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    const VkImage hdr = hdr_->Handle();
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, hdr, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);

    // The scene, in light.
    scene_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, scene_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDispatch(cb, kSize / kGroup, kSize / kGroup, 1u);
    if (mistake_ != Mistake::Scene)   // the scene's writes, before anything reads them
        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);

    // The meter, level 0: one group a tile.
    meter_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, meter_->Layout(), 0, 1, &set_, 0, nullptr);
    uint32_t level = 0u;
    vkCmdPushConstants(cb, meter_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(level), &level);
    vkCmdDispatch(cb, kTiles, 1u, 1u);
    if (mistake_ != Mistake::Tiles)   // the tiles' sums, before level 1 reads them (and writes beside them)
        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // The meter, level 1: one group for the 256 tiles.
    level = 1u;
    vkCmdPushConstants(cb, meter_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(level), &level);
    vkCmdDispatch(cb, 1u, 1u, 1u);
    if (mistake_ != Mistake::Mean)    // the mean, before the exposure reads it
        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);

    // The exposure, into the picture.
    expose_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, expose_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDispatch(cb, kSize / kGroup, kSize / kGroup, 1u);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

    // The picture onto the whole target.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {static_cast<int32_t>(kSize), static_cast<int32_t>(kSize), 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = {static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u,
                   &blit, VK_FILTER_LINEAR);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
