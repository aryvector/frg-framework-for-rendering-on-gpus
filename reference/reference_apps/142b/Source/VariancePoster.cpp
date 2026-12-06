#include "VariancePoster.hpp"

#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Sync/Sync.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kBands = 4u, kBandWidth = 128u;   // four bands of 128 columns
constexpr uint32_t kWidth = 512u, kHeight = 320u;    // 128 rows of paths, 128 of standard errors, 64 of bars
constexpr uint32_t kWhole = kBands;                  // the timer's region of the four bands together
constexpr char     kBandName[kBands] = {'A', 'B', 'C', 'D'};

constexpr uint32_t kGroup = 8u;   // poster.comp's local size, 8 x 8
static_assert(sizeof(VariancePoster::Push) == 24u, "the shader's push block is 24 bytes");
} // namespace

VariancePoster::VariancePoster()
    : App("VariancePoster", "Four ways to end a path in a furnace: their noise, their standard errors and their times")
{
    AddOption("samples", "Paths a pixel", samples_);
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
}

Result<void> VariancePoster::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
        {"picture", [&] { return MakePicture(); }},
        {"pipeline", [&] { return MakePipeline(); }},
        {"timer", [&] { return MakeTimer(); }},
    });
}

Result<void> VariancePoster::MakePicture()
{
    if (TargetWidth() != kWidth || TargetHeight() != kHeight)
        return Failed(ErrorCode::InvalidArgument, "the poster is 512 by 320: --width 512 --height 320");
    if (samples_ < 2u)
        return Failed(ErrorCode::InvalidArgument, "--samples must be at least 2: a standard error needs two paths");
    // The picture: poster.comp writes it, the frame blits it onto the target.
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> VariancePoster::MakePipeline()
{
    // The set: the picture at binding 0.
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
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .Update(Device(), set_);

    // One dispatch a band: one invocation for each of its 128 columns and of the poster's 320 rows (Lesson 55).
    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({kBandWidth, TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << groups_.x << " x " << groups_.y << " groups of 8 x 8 a band; " << samples_
              << " paths a pixel" << End();

    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/poster.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
        .Build(Device())
        .MoveInto(poster_);
}

Result<void> VariancePoster::MakeTimer()
{
    // The timer of the queue the frames run on: one region a band, and one of the four together.
    auto props = Profiling::QueryTimestampProperties(Device().PhysicalHandle(), Device().GraphicsQueue().FamilyIndex());
    if (!props)
        return props.GetError();
    LogInfo() << LogCategory() << "the timer: " << props->period << " ns a tick, " << props->validBits << " valid bits"
              << End();
    return Profiling::GpuTimer::Create(Device(), kBands + 1u, *props).MoveInto(timer_);
}

// The frame before's times: its work has run, since the framework waited for its fence, and this frame has not yet
// reset the queries.
Result<void> VariancePoster::ReadTimes()
{
    auto times = timer_->Read();
    if (!times)
        return times.GetError();
    const std::optional<double>& whole = (*times)[kWhole];
    double longest = 0.0;
    for (uint32_t b = 0; b < kBands; ++b)
    {
        const std::optional<double>& took = (*times)[b];
        const std::string            name = std::string("band ") + kBandName[b];
        timed_[b] = took && whole && Profiling::ValidateTimings({{name, *took}}, *whole).empty() ? 1u : 0u;
        if (timed_[b])
            longest = std::max(longest, *took);
        LogInfo() << LogCategory() << name << ": "
                  << (took ? std::to_string(*took / 1e6) + " ms" : std::string("no time"))
                  << (took && !timed_[b] ? ", not a time" : "") << End();
    }
    for (uint32_t b = 0; b < kBands; ++b)
        share_[b] = timed_[b] ? static_cast<float>(*(*times)[b] / longest) : 1.f;
    return Ok();
}

Result<void> VariancePoster::ExecuteIteration(Frame& frame)
{
    if (frame.Index() > 0u)
        if (auto read = ReadTimes(); !read)
            return read;

    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    // The four bands, one dispatch each, each timed, and the four together.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    poster_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, poster_->Layout(), 0, 1, &set_, 0, nullptr);
    timer_->Reset(cb);
    timer_->Begin(cb, kWhole);
    for (uint32_t b = 0; b < kBands; ++b)
    {
        const Push push{b, samples_, seed_, static_cast<uint32_t>(frame.Index()), share_[b], timed_[b]};
        timer_->Begin(cb, b);
        vkCmdPushConstants(cb, poster_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
        vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
        timer_->End(cb, b);
        // The next band writes the same picture: its writes wait for this band's.
        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    }
    timer_->End(cb, kWhole);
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
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
