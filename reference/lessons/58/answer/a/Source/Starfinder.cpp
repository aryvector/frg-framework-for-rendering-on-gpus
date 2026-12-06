//@@ step 9
#include "Starfinder.hpp"

#include <Common/Colour.hpp>
//@@ step 10
#include <Common/CpuRandom.hpp>
#include <Core/Log.hpp>
//@@ step 9
#include <Framework/Steps.hpp>
//@@ step 14
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Sync/Sync.hpp>
//@@ step 9

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 10
constexpr uint32_t kSky   = 484u;   // the sky is 484 x 484 pixels: not a multiple of 16
//@@ step 14
constexpr uint32_t kGroup = 16u;    // both shaders' local size, 16 x 16
//@@ step 10
// Two stars placed by hand: the brightest, in the last column of groups, which only rounding up reaches; and a decoy,
// the next brightest, in a full group, where a reduction that misses the brightest lands instead.
constexpr uint32_t kBrightestX = 482u, kBrightestY = 141u, kBrightestPeak = 16383u;
constexpr uint32_t kDecoyX = 97u, kDecoyY = 352u, kDecoyPeak = 15000u;
//@@ step 9 until 16
// The frame around the sky: grey, the colour of "not checked yet".
//@@ step 16
// The frame around the sky says what the check found: grey before it runs, green for a match, red for a mismatch.
//@@ step 9
constexpr uint32_t kNotChecked = 0x4C566Au;
//@@ step 16
constexpr uint32_t kMatch      = 0x2E9E5Bu;
constexpr uint32_t kMismatch   = 0xD62828u;
//@@ step 9
} // namespace

Starfinder::Starfinder() : App("Starfinder", "The brightest star of a generated sky, found by a parallel max reduction")
{
//@@ step 10
    AddOption("seed", "The random seed of the sky's stars", seed_);
    AddOption("stars", "How many random stars the sky has, besides the two placed by hand", stars_);
//@@ step 9
}

Result<void> Starfinder::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 10
        {"sky", [&] { return MakeSky(); }},
//@@ step 11
        {"buffers", [&] { return MakeBuffers(); }},
//@@ step 14
        {"set", [&] { return MakeSet(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 9
    });
}
//@@ step 10

Result<void> Starfinder::MakeSky()
{
    if (TargetWidth() < kSky || TargetHeight() < kSky)
        return Failed(ErrorCode::InvalidArgument,
                      "the target must be at least " + std::to_string(kSky) + " pixels each way to hold the sky");
    sky_.assign(kSky * kSky, 0u);
    // The Milky Way: a band along the diagonal from the bottom left to the top right, brightest on its middle line.
    for (uint32_t y = 0; y < kSky; ++y)
        for (uint32_t x = 0; x < kSky; ++x)
        {
            const uint32_t sum = x + y, middle = kSky - 1u;
            const uint32_t d = sum > middle ? sum - middle : middle - sum;
            sky_[y * kSky + x] = d < 150u ? (150u - d) * 6u : 0u;
        }
    // A star: its peak at its centre, fading as 4 / (4 + 3 d^2) out to 3 pixels (d^2 = dx^2 + dy^2 up to 9); where
    // two overlap, the brighter wins.
    auto star = [&](uint32_t x, uint32_t y, uint32_t peak) {
        for (int dy = -3; dy <= 3; ++dy)
            for (int dx = -3; dx <= 3; ++dx)
            {
                const int px = static_cast<int>(x) + dx, py = static_cast<int>(y) + dy;
                const uint32_t d2 = static_cast<uint32_t>(dx * dx + dy * dy);
                if (d2 > 9u || px < 0 || py < 0 || px >= static_cast<int>(kSky) || py >= static_cast<int>(kSky))
                    continue;
                uint32_t& v = sky_[static_cast<uint32_t>(py) * kSky + static_cast<uint32_t>(px)];
                v = std::max(v, peak * 4u / (4u + 3u * d2));
            }
    };
    Common::CpuRandom random(seed_);
    for (uint32_t s = 0; s < stars_; ++s)
    {
        const uint32_t x = random.Below(kSky);
        const uint32_t y = random.Below(kSky);
        const uint32_t u = random.Below(1000u);
        star(x, y, 400u + u * u * u / 80000u);   // most stars faint, a few bright: at most 12862
    }
    star(kDecoyX, kDecoyY, kDecoyPeak);
    star(kBrightestX, kBrightestY, kBrightestPeak);

    // The reference: the same largest key, by a plain loop over every pixel, written apart from the shader.
    expected_ = 0u;
    for (uint32_t i = 0; i < sky_.size(); ++i)
        expected_ = std::max(expected_, Key(sky_[i], i));
    LogInfo() << LogCategory() << "the CPU's brightest: brightness " << (expected_ >> 18u) << " at ("
              << (expected_ & 0x3FFFFu) % kSky << ", " << (expected_ & 0x3FFFFu) / kSky << ")" << End();
    return Ok();
}
//@@ step 11

Result<void> Starfinder::MakeBuffers()
{
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(sky_),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "sky")
                        .MoveInto(skyBuffer_);
        !made)
        return made;
    // The result: one key, cleared by each frame, written by the reduction's atomics, read by the paint shader and by
    // the CPU. Host-visible, so the CPU can read it after the frame's fence. It starts as 0xFFFFFFFF, a key larger
    // than any pixel's, which no atomic max can lower: a frame that forgets to clear it shows.
    const uint32_t unset = 0xFFFFFFFFu;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(&unset, 1u),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, "result")
                        .MoveInto(result_);
        !made)
        return made;
    return Resources::ImageBuilder()
        .SetExtent(kSky, kSky)
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}
//@@ step 14

Result<void> Starfinder::MakeSet()
{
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
        .WriteBuffer(0, skyBuffer_->Handle(), 0, skyBuffer_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1, result_->Handle(), 0, sizeof(uint32_t), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteImage(2, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Starfinder::MakePipelines()
{
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    groups_ = Pipelines::DispatchFor({kSky, kSky, 1u}, {kGroup, kGroup, 1u});
    const auto problems = Pipelines::ValidateDispatch(groups_, {kGroup, kGroup, 1u}, limits);
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << "the sky: " << groups_.x << " x " << groups_.y << " groups of 16 x 16" << End();
//@@ step 15
    // The reduction's tree: one key an invocation, 256 of them, in shared memory.
    if (!Pipelines::SharedMemoryFits(kGroup * kGroup * sizeof(uint32_t), limits))
        return Failed(ErrorCode::NotSupported, "the reduction's 1024 bytes of shared memory do not fit this GPU");
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/brightest.comp"))
                        .AddDescriptorSetLayout(*setLayout_)
                        .Build(Device())
                        .MoveInto(brightest_);
        !made)
        return made;
//@@ step 14
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/sky.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .Build(Device())
        .MoveInto(paint_);
}
//@@ step 16

Result<void> Starfinder::Check()
{
    // The frame before wrote the result, and the framework has waited for its fence.
    if (auto ready = result_->Invalidate(); !ready)
        return ready;
    uint32_t gpu = 0u;
    std::memcpy(&gpu, result_->MappedData(), sizeof gpu);
    verdict_ = gpu == expected_ ? Verdict::Match : Verdict::Mismatch;
    const uint32_t index = gpu & 0x3FFFFu;
    LogInfo() << LogCategory() << "the GPU's brightest: brightness " << (gpu >> 18u) << " at (" << index % kSky << ", "
              << index / kSky << "), " << (verdict_ == Verdict::Match ? "the same as the CPU's" : "not the CPU's")
              << End();
    return Ok();
}
//@@ step 9

Result<void> Starfinder::ExecuteIteration(Frame& frame)
{
//@@ step 16
    // Frame k (from 1) checks what frame k - 1 found.
    if (frame.Index() >= 1u)
        if (auto checked = Check(); !checked)
            return checked;

//@@ step 9
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 15

    // The result starts at 0, the key no pixel is below; the atomics may then only raise it.
    vkCmdFillBuffer(cb, result_->Handle(), 0u, sizeof(uint32_t), 0u);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // The reduction: each group's brightest by a tree in shared memory, then one atomic max per group.
    brightest_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, brightest_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    // The paint shader reads the result, and so does the CPU, after the fence.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 14

    // The picture: the sky, and a gold ring round the pixel the reduction found.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    paint_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, paint_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 9

//@@ step 9 until 14
    // The target: cleared to the frame's colour, then left as the framework expects.
//@@ step 14
    // The target: cleared to the verdict's colour, then the picture blitted onto its middle.
//@@ step 9
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 9 until 16
    const uint32_t frameColour = kNotChecked;
//@@ step 16
    const uint32_t frameColour = verdict_ == Verdict::Match ? kMatch : verdict_ == Verdict::Mismatch ? kMismatch : kNotChecked;
//@@ step 9
    const VkClearColorValue clear = Common::Colour::FromHex(frameColour).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1u, &all);
//@@ step 14
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_BLIT_BIT,
                              VK_ACCESS_2_TRANSFER_WRITE_BIT);
    const int32_t x0 = static_cast<int32_t>((TargetWidth() - kSky) / 2u);
    const int32_t y0 = static_cast<int32_t>((TargetHeight() - kSky) / 2u);
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {static_cast<int32_t>(kSky), static_cast<int32_t>(kSky), 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[0]  = {x0, y0, 0};
    blit.dstOffsets[1]  = {x0 + static_cast<int32_t>(kSky), y0 + static_cast<int32_t>(kSky), 1};
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
//@@ step 9
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
