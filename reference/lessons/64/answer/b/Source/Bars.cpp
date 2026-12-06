//@@ step 15
#include "Bars.hpp"

#include <Common/Colour.hpp>
#include <Common/CpuRandom.hpp>
#include <Core/Log.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Framework/Steps.hpp>
//@@ step 16
#include <Pipelines/Compute.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Sync/Sync.hpp>
//@@ step 15

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kBars     = 256u;   // one workgroup, one invocation a bar: the shader's local size
//@@ step 16
constexpr uint32_t kBands    = 9u;     // the bars as given, then after each of the 8 passes
constexpr uint32_t kBand     = 52u;    // pixels a band is tall
constexpr uint32_t kPictureW = 2u * kBars;
constexpr uint32_t kPictureH = kBands * kBand;
//@@ step 15
// The frame around the picture says what the check found: grey before it runs, green for a match, red for a mismatch.
constexpr uint32_t kNotChecked = 0x4C566Au;
//@@ step 20
constexpr uint32_t kMatch      = 0x2E9E5Bu;
constexpr uint32_t kMismatch   = 0xD62828u;
//@@ step 15
} // namespace

Bars::Bars() : App("Bars", "256 bars sorted by a radix sort of ballots, checked against the CPU")
{
    AddOption("seed", "Which heights the bars are given", seed_);
}

Result<void> Bars::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
        {"subgroups", [&] { return CheckSubgroups(); }},
        {"keys", [&] { return MakeKeys(); }},
//@@ step 16
        {"resources", [&] { return MakeResources(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 15
    });
}

Result<void> Bars::CheckSubgroups()
{
    const Devices::DeviceDescription gpu = Devices::DescribePhysicalDevice(Device().PhysicalHandle(), VK_NULL_HANDLE);
    if (!gpu.subgroupOps.Contains(Devices::SubgroupOp::Basic | Devices::SubgroupOp::Ballot))
        return Failed(ErrorCode::NotSupported, "this GPU's subgroups cannot take a ballot");
    LogInfo() << LogCategory() << "subgroups of " << gpu.subgroupSize << ": " << kBars / gpu.subgroupSize
              << " in the group of 256" << End();
    return Ok();
}

Result<void> Bars::MakeKeys()
{
    // The heights: 8 bits each, the same every run for a seed.
    Common::CpuRandom random(seed_);
    keys_.resize(kBars);
    for (uint32_t& key : keys_)
        key = random.Below(256u);
//@@ step 20
    // The reference, written apart from the shader: the places in order of their keys, equal keys in the order they
    // had (std::stable_sort), then each place's key and the place it came from.
    std::vector<uint32_t> order(kBars);
    std::iota(order.begin(), order.end(), 0u);
    std::stable_sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) { return keys_[a] < keys_[b]; });
    expected_.clear();
    for (const uint32_t from : order)
    {
        expected_.push_back(keys_[from]);
        expected_.push_back(from);
    }
//@@ step 15
    return Ok();
}
//@@ step 16

Result<void> Bars::MakeResources()
{
    if (TargetWidth() < kPictureW || TargetHeight() < kPictureH)
        return Failed(ErrorCode::InvalidArgument, "the target must be at least " + std::to_string(kPictureW) + " x " +
                                                      std::to_string(kPictureH) + " to hold the picture");
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(keys_),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "keys")
                        .MoveInto(keyBuffer_);
        !made)
        return made;
    // The sorted bars: written by the shader, read by the CPU after the frame's fence.
    if (auto made = Resources::BufferBuilder()
                        .SetSize(kBars * 2u * sizeof(uint32_t))
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::HostCached)
                        .SetDebugName("sorted")
                        .Build(Device(), Allocator())
                        .MoveInto(sorted_);
        !made)
        return made;
    return Resources::ImageBuilder()
        .SetExtent(kPictureW, kPictureH)
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Bars::MakePipeline()
{
    const auto problems = Pipelines::ValidateDispatch({1u, 1u, 1u}, {kBars, 1u, 1u},
                                                      Pipelines::QueryComputeLimits(Device().PhysicalHandle()));
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, keyBuffer_->Handle(), 0, keyBuffer_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1, sorted_->Handle(), 0, sorted_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteImage(2, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .Update(Device(), set_);
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/bars.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .Build(Device())
        .MoveInto(pipeline_);
}
//@@ step 20

Result<void> Bars::Check()
{
    // The frame before sorted, and the framework has waited for its fence.
    if (auto ready = sorted_->Invalidate(); !ready)
        return ready;
    std::vector<uint32_t> gpu(kBars * 2u);
    std::memcpy(gpu.data(), sorted_->MappedData(), gpu.size() * sizeof(uint32_t));
    uint32_t keysDiffer = 0u, fromsDiffer = 0u;
    for (uint32_t i = 0; i < kBars; ++i)
    {
        keysDiffer += gpu[2u * i] != expected_[2u * i] ? 1u : 0u;
        fromsDiffer += gpu[2u * i + 1u] != expected_[2u * i + 1u] ? 1u : 0u;
    }
    verdict_ = keysDiffer == 0u && fromsDiffer == 0u ? Verdict::Match : Verdict::Mismatch;
    LogInfo() << LogCategory() << "the GPU's sort against the CPU's stable sort: " << keysDiffer << " of 256 keys and "
              << fromsDiffer << " of 256 places differ" << End();
    return Ok();
}
//@@ step 15

Result<void> Bars::ExecuteIteration(Frame& frame)
{
//@@ step 20
    // Frame 1 checks what frame 0 sorted.
    if (frame.Index() == 1u)
        if (auto checked = Check(); !checked)
            return checked;

//@@ step 15
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 17

    // The sort: one group of 256, every pass drawn into the picture, the result into the sorted buffer.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDispatch(cb, 1u, 1u, 1u);
//@@ step 20
    // The CPU reads the sorted buffer after the fence.
    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 17
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 15

//@@ step 15 until 17
    // The target: cleared to the grey of "not checked"; the picture comes at Step 17.
//@@ step 17 until 20
    // The target: cleared to the grey of "not checked", then the picture blitted onto its middle.
//@@ step 20
    // The target: cleared to the verdict's colour, then the picture blitted onto its middle.
//@@ step 15
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 15 until 20
    const uint32_t frameColour = kNotChecked;
//@@ step 20
    const uint32_t frameColour = verdict_ == Verdict::Match ? kMatch : verdict_ == Verdict::Mismatch ? kMismatch : kNotChecked;
//@@ step 15
    const VkClearColorValue clear = Common::Colour::FromHex(frameColour).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1u, &all);
//@@ step 17
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_BLIT_BIT,
                              VK_ACCESS_2_TRANSFER_WRITE_BIT);
    const int32_t x0 = static_cast<int32_t>((TargetWidth() - kPictureW) / 2u);
    const int32_t y0 = static_cast<int32_t>((TargetHeight() - kPictureH) / 2u);
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {static_cast<int32_t>(kPictureW), static_cast<int32_t>(kPictureH), 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[0]  = {x0, y0, 0};
    blit.dstOffsets[1]  = {x0 + static_cast<int32_t>(kPictureW), y0 + static_cast<int32_t>(kPictureH), 1};
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u,
                   &blit, VK_FILTER_NEAREST);
//@@ step 15
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
