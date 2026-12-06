//@@ step 14
#include "Poster.hpp"

#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 15
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 14
#include <Resources/Image.hpp>
//@@ step 18
#include <Sync/Sync.hpp>
//@@ step 14

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 15

namespace
{
constexpr uint32_t kPanels = 6u;   // 1, 4, 16, 64 and 256 samples, then the exact answer
constexpr uint32_t kGroup = 8u;    // balls.comp's and bars.comp's local size, 8 x 8
static_assert(sizeof(Poster::Push) == 12u, "the shaders' push block is 12 bytes");
} // namespace
//@@ step 14

Poster::Poster() : App("Poster", "Noise against samples: one ball six times, its error measured on the GPU and drawn as bars")
{
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
}

Result<void> Poster::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 15
        {"resources", [&] { return MakeResources(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 14
    });
}
//@@ step 15

Result<void> Poster::MakeResources()
{
    if (TargetWidth() % kPanels != 0u || TargetHeight() <= TargetWidth() / kPanels)
        return Failed(ErrorCode::InvalidArgument, "the width must be six panels, and the height more than a panel");
    push_ = {TargetWidth(), TargetWidth() / kPanels, seed_};

    // The picture: the shaders write it, the frame blits it onto the target.
//@@ step 15 until 18
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
//@@ step 18
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("picture")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;
    // The errors: one float a pixel of the balls' row, the squared error on a ball, 0 off it.
    if (auto made = Resources::BufferBuilder()
                        .SetSize(VkDeviceSize{TargetWidth()} * push_.panel * sizeof(float))
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
                        .SetDebugName("errors")
                        .Build(Device(), Allocator())
                        .MoveInto(errors_);
        !made)
        return made;
    // The results: one float a panel, the root mean square error over its pixels; read by the CPU at the end.
    const std::array<float, kPanels> zeros{};
    return Resources::HostBuffer(Device(), Allocator(), std::span<const float>(zeros), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                 "results")
        .MoveInto(results_);
//@@ step 15
}

Result<void> Poster::MakePipelines()
{
//@@ step 15 until 18
    // The set: the picture at binding 0 (bindings 1 and 2 are for Step 18's buffers).
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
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
//@@ step 18
    // One set for the three shaders: the picture at binding 0, the errors at 1, the results at 2.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(1, errors_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(2, results_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
//@@ step 15

    // One invocation a pixel, the groups rounded up (Lesson 55).
    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());

    // Every pipeline of the app: one shader, the one set, the push constants.
    auto make = [&](const char* shader, std::optional<Pipelines::Pipeline>& out) {
        return Pipelines::ComputePipelineBuilder()
            .SetShader(ShaderPath(shader))
            .AddDescriptorSetLayout(*setLayout_)
            .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
            .Build(Device())
            .MoveInto(out);
    };
//@@ step 15 until 18
    return make("Shaders/balls.comp", balls_);
//@@ step 18
    if (auto made = make("Shaders/balls.comp", balls_); !made)
        return made;
//@@ step 18 until 19
    return make("Shaders/reduce.comp", reduce_);
//@@ step 19
    if (auto made = make("Shaders/reduce.comp", reduce_); !made)
        return made;
    return make("Shaders/bars.comp", bars_);
//@@ step 15
}
//@@ step 14

Result<void> Poster::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 14 until 15

    // For now the target is cleared to one dark grey, and left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &grey, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 15

    auto run = [&](const Pipelines::Pipeline& pipeline, uint32_t x, uint32_t y) {
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set_, 0, nullptr);
        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push_);
        vkCmdDispatch(cb, x, y, 1u);
    };
//@@ step 18
    const VkPipelineStageFlags2 shader = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    const VkAccessFlags2 write = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
    const VkAccessFlags2 readWrite = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
//@@ step 15

    // The balls, and each pixel's squared error.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    run(*balls_, groups_.x, groups_.y);
//@@ step 18
    Sync::RecordMemoryBarrier(cb, shader, write, shader, readWrite);
    // One group a panel: the reduction of its errors to one number.
    run(*reduce_, kPanels, 1u);
//@@ step 19
    Sync::RecordMemoryBarrier(cb, shader, write, shader, readWrite);
    // The bars, under the balls.
    run(*bars_, groups_.x, groups_.y);
//@@ step 18
    // The results, made visible to the CPU, which reads them in Cleanup.
    Resources::RecordHostReadBarrier(cb, shader, write);
//@@ step 15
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
//@@ step 14

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}
//@@ step 18

Result<void> Poster::Cleanup()
{
    // The last frame's fence has been waited for: its results are in memory. Log them.
    if (!results_ || !results_->MappedData())
        return Ok();
    if (auto read = results_->Invalidate(); !read)
        return read;
    std::array<float, kPanels> rms{};
    std::memcpy(rms.data(), results_->MappedData(), sizeof(rms));
    LogInfo() << LogCategory() << "the error of each panel: " << rms[0] << " " << rms[1] << " " << rms[2] << " " << rms[3]
              << " " << rms[4] << " " << rms[5] << End();
    return Ok();
}
//@@ step 14

} // namespace Apps
