//@@ step 14
#include "Lanterns.hpp"

//@@ step 14 until 19
#include <Common/Colour.hpp>
//@@ step 14
#include <Core/Log.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Framework/Steps.hpp>
//@@ step 16
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Shaders/ShaderModule.hpp>
//@@ step 19
#include <Sync/Sync.hpp>
//@@ step 14

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 16
constexpr uint32_t kGroups = 4u;     // four rings: three run the subject, one is the control
constexpr uint32_t kLanes  = 64u;    // the detector's local size: one lane a lantern
//@@ step 18
constexpr uint32_t kSize   = 512u;   // the picture, 512 x 512: four rings of 256 x 256
//@@ step 19
constexpr uint32_t kGroup  = 16u;    // the rings' local size, 16 x 16
//@@ step 14 until 19
constexpr uint32_t kNight  = 0x141A2Eu;   // the target's colour until the rings cover it
//@@ step 16

/// What the detector writes and the rings read: each lane's wrong reads and subgroup, and each group's count.
struct Record final
{
    uint32_t wrong[kGroups * kLanes];
    uint32_t subgroup[kGroups * kLanes];
    uint32_t total[kGroups];
};
//@@ step 14
} // namespace

Lanterns::Lanterns() : App("Lanterns", "Rings of lanterns and a race detector: --mistake drops a barrier()")
{
    AddChoiceOption("mistake", "The one barrier() to leave out of the detector's shader, to see the race it lets in",
                    ChoiceTable<Mistake>{{"none", Mistake::None},
                                         {"subject", Mistake::Subject},
                                         {"detector", Mistake::Detector},
                                         {"total", Mistake::Total}},
                    mistake_, "none");
}

Result<void> Lanterns::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
        {"subgroups", [&] {
             // subgroupAdd and subgroupElect in a compute shader: the device must say it has them.
             VkPhysicalDeviceSubgroupProperties subgroups{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES};
             VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
             properties.pNext = &subgroups;
             vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
             const Devices::SubgroupOps needed = Devices::SubgroupOp::Basic | Devices::SubgroupOp::Arithmetic;
             if ((subgroups.supportedStages & VK_SHADER_STAGE_COMPUTE_BIT) == 0u ||
                 !Devices::SubgroupOps::FromMask(subgroups.supportedOperations).Contains(needed))
                 return Failed(ErrorCode::NotSupported, "this GPU's compute shaders lack the subgroup operations basic and arithmetic");
             LogInfo() << LogCategory() << "subgroups of " << subgroups.subgroupSize << " lanes" << End();
             return Ok();
         }},
//@@ step 16
        {"resources", [&] { return MakeResources(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 14
    });
}
//@@ step 16

Result<void> Lanterns::MakeResources()
{
    if (auto made = Resources::BufferBuilder()
                        .SetSize(sizeof(Record))
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
//@@ step 20
                        .SetMemory(GpuMemory::MemoryUsage::HostCached)   // the report reads it on the CPU
//@@ step 16
                        .SetDebugName("record")
                        .Build(Device(), Allocator())
                        .MoveInto(record_);
        !made)
        return made;
//@@ step 18
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(kSize, kSize)
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("picture")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;
//@@ step 16
    return Ok();
}

Result<void> Lanterns::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
//@@ step 18
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
//@@ step 16
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
//@@ step 18
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
//@@ step 16
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, record_->Handle(), 0, sizeof(Record), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
//@@ step 18
        .WriteImage(1, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
//@@ step 16
        .Update(Device(), set_);
    return Ok();
}

Result<void> Lanterns::MakePipelines()
{
    // --mistake: the detector's shader is compiled without one of its barrier() calls.
    std::vector<Shaders::ShaderDefine> defines;
    switch (mistake_)
    {
    case Mistake::None: break;
    case Mistake::Subject: defines.push_back({"DROP_SUBJECT_BARRIER", "1"}); break;
    case Mistake::Detector: defines.push_back({"DROP_DETECTOR_BARRIER", "1"}); break;
    case Mistake::Total: defines.push_back({"DROP_TOTAL_BARRIER", "1"}); break;
    }
    if (!defines.empty())
        LogInfo() << LogCategory() << "a race on purpose: the detector is built with " << defines.front().name << End();
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/detector.comp"), defines)
                        .AddDescriptorSetLayout(*setLayout_)
                        .SetDebugName("detector")
                        .Build(Device())
                        .MoveInto(detector_);
        !made)
        return made;
//@@ step 18
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/rings.comp"))
                        .AddDescriptorSetLayout(*setLayout_)
                        .SetDebugName("rings")
                        .Build(Device())
                        .MoveInto(rings_);
        !made)
        return made;
//@@ step 16
    return Ok();
}
//@@ step 14

Result<void> Lanterns::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 16

    // The detector: one group a ring.
    detector_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, detector_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDispatch(cb, kGroups, 1u, 1u);
//@@ step 19
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);

    // The rings, from the record.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    rings_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, rings_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDispatch(cb, kSize / kGroup, kSize / kGroup, 1u);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 14

//@@ step 14 until 19
    // The target: the night all over, until the rings cover it.
//@@ step 19
    // The picture onto the whole target.
//@@ step 14
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 14 until 19
    const VkClearColorValue night = Common::Colour::FromHex(kNight).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &night, 1u, &all);
//@@ step 19
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {static_cast<int32_t>(kSize), static_cast<int32_t>(kSize), 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = {static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u,
                   &blit, VK_FILTER_LINEAR);
//@@ step 14
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 20

    // The record, for the report: the detector's writes made available to the CPU's reads.
    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 14

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}
//@@ step 20

Result<void> Lanterns::Cleanup()
{
    // The report: after the last frame, with the device idle, what the detector counted, ring by ring.
    if (!record_ || record_->MappedData() == nullptr)
        return Ok();
    if (auto read = record_->Invalidate(); !read)
        return read;
    const auto* record = static_cast<const Record*>(record_->MappedData());
    for (uint32_t group = 0; group < kGroups; ++group)
    {
        std::string lanes;
        uint32_t readers = 0u;
        for (uint32_t lane = 0; lane < kLanes; ++lane)
            if (record->wrong[group * kLanes + lane] != 0u)
            {
                ++readers;
                lanes += " " + std::to_string(lane);
            }
        LogInfo() << LogCategory() << "ring " << group << (group == kGroups - 1u ? ", the control: " : ", the subject: ")
                  << record->total[group] << " wrong reads, by " << readers << (readers == 1u ? " lane" : " lanes")
                  << (readers > 0u && readers <= 16u ? ":" + lanes : std::string()) << End();
    }
    return Ok();
}
//@@ step 14

} // namespace Apps
//@@ end
