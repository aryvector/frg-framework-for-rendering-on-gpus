//@@ step 7
#include "Clouds.hpp"

//@@ step 7 until 10
#include <Common/Colour.hpp>
//@@ step 8
#include <Core/Log.hpp>
//@@ step 7
#include <Framework/Steps.hpp>
//@@ step 9
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 7

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 7 until 10
constexpr uint32_t kDeep = 0x0D1F40u;   // until the sky is drawn, the target is the deep sea's colour
//@@ step 9
constexpr uint32_t kNoise = 256u;   // the clouds' image: 256 x 256 texels, repeated over the sky
constexpr uint32_t kGroup = 8u;     // clouds.comp's local size, 8 x 8

// One image barrier on the whole of a colour image of one level and one layer, in the queue's own family.
VkImageMemoryBarrier2 Whole(VkImage image, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
                            VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess, VkImageLayout from,
                            VkImageLayout to)
{
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    b.srcStageMask        = srcStage;
    b.srcAccessMask       = srcAccess;
    b.dstStageMask        = dstStage;
    b.dstAccessMask       = dstAccess;
    b.oldLayout           = from;
    b.newLayout           = to;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image               = image;
    b.subresourceRange    = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    return b;
}

void Record(VkCommandBuffer cb, const VkImageMemoryBarrier2& barrier)
{
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.imageMemoryBarrierCount = 1u;
    dependency.pImageMemoryBarriers    = &barrier;
    vkCmdPipelineBarrier2(cb, &dependency);
}

// The timeline's values in frame k: the clouds are written at 2k + 1, the sky has drawn at 2k + 2.
constexpr uint64_t CloudsWritten(uint64_t frame) { return 2u * frame + 1u; }
//@@ step 10
constexpr uint64_t SkyDrawn(uint64_t frame) { return 2u * frame + 2u; }
//@@ step 7
} // namespace

Clouds::Clouds() : App("Clouds", "Clouds made on a compute submission, a sky drawn on a graphics one, a timeline between")
{
//@@ step 9
    AddOption("speed", "How far the clouds move each frame", speed_);
//@@ step 7
}

Result<void> Clouds::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations().ComputeOperations().AsyncCompute().Require(
                 &VkPhysicalDeviceTimelineSemaphoreFeatures::timelineSemaphore);
             return CreateDevice(std::move(features));
         }},
//@@ step 8
        {"queues", [&] { return MakeQueues(); }},
//@@ step 9
        {"images", [&] { return MakeImages(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 7
    });
}
//@@ step 8

Result<void> Clouds::MakeQueues()
{
    // The compute side on the device's compute queue: a queue of its own, of another family, where the GPU has one
    // (AsyncCompute, in "device"); the graphics queue itself where it has not.
    computeQueue_  = &Device().ComputeQueue();
    graphicsQueue_ = &Device().GraphicsQueue();
    LogInfo() << LogCategory() << "the clouds go to queue family " << computeQueue_->FamilyIndex()
              << ", the sky to queue family " << graphicsQueue_->FamilyIndex()
              << (Device().HasAsyncComputeQueue() ? ": two queues" : ": one queue") << End();

    if (auto made = Commands::CommandPoolBuilder()
                        .SetQueueFamily(computeQueue_->FamilyIndex())
                        .SetResettable(true)
                        .SetDebugName("compute pool")
                        .Build(Device())
                        .MoveInto(computePool_);
        !made)
        return made;
    if (auto made = Commands::CommandPoolBuilder()
                        .SetQueueFamily(graphicsQueue_->FamilyIndex())
                        .SetResettable(true)
                        .SetDebugName("graphics pool")
                        .Build(Device())
                        .MoveInto(graphicsPool_);
        !made)
        return made;
    auto clouds = computePool_->AllocatePrimary();
    if (!clouds)
        return clouds.GetError();
    cloudsCb_ = Commands::CommandBuffer(*clouds);
    auto sky = graphicsPool_->AllocatePrimary();
    if (!sky)
        return sky.GetError();
    skyCb_ = Commands::CommandBuffer(*sky);
    return Sync::TimelineSemaphore::Create(Device(), 0u).MoveInto(timeline_);
}
//@@ step 9

Result<void> Clouds::MakeImages()
{
    // The clouds are used by both sides: on two families, shared by both (CONCURRENT); on one, that family's alone.
    Resources::ImageBuilder clouds;
    clouds.SetExtent(kNoise, kNoise)
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)
        .SetDebugName("clouds");
    if (computeQueue_->FamilyIndex() != graphicsQueue_->FamilyIndex())
        clouds.AddQueueFamily(computeQueue_->FamilyIndex()).AddQueueFamily(graphicsQueue_->FamilyIndex());
    if (auto made = clouds.Build(Device(), Allocator()).MoveInto(clouds_); !made)
        return made;
//@@ step 10
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("sky")
                        .Build(Device(), Allocator())
                        .MoveInto(sky_);
        !made)
        return made;
//@@ step 9
    return Ok();
}

Result<void> Clouds::MakeSet()
{
//@@ step 10
    if (auto made = Resources::SamplerBuilder()
                        .SetFilter(Resources::Filter::Linear)
                        .SetAddressMode(Resources::AddressMode::Repeat)
                        .SetDebugName("clouds sampler")
                        .Build(Device())
                        .MoveInto(sampler_);
        !made)
        return made;
//@@ step 9
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
//@@ step 10
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
//@@ step 9
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
//@@ step 10
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
//@@ step 9
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    // The clouds stay in GENERAL: written there as a storage image, sampled there by the sky.
    Descriptors::DescriptorWriter()
        .WriteImage(0, clouds_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
//@@ step 10
        .WriteImage(1, clouds_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_GENERAL,
                    VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
//@@ step 9
        .Update(Device(), set_);
    return Ok();
}

Result<void> Clouds::MakePipelines()
{
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/clouds.comp"))
                        .AddDescriptorSetLayout(*setLayout_)
                        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(float))
                        .Build(Device())
                        .MoveInto(noise_);
        !made)
        return made;
//@@ step 10
    if (auto made = Pipelines::GraphicsPipelineBuilder()
                        .AddShader(ShaderPath("Shaders/sky.vert"))
                        .AddShader(ShaderPath("Shaders/sky.frag"))
                        .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddDescriptorSetLayout(*setLayout_)
                        .Build(Device())
                        .MoveInto(skyPipeline_);
        !made)
        return made;
//@@ step 9
    return Ok();
}
//@@ step 7

Result<void> Clouds::ExecuteIteration(Frame& frame)
{
    const uint64_t k = frame.Index();
    return RunSteps("Frame " + std::to_string(k), {
//@@ step 11
        {"last frame", [&] { return FinishLastFrame(k); }},
//@@ step 9
        {"clouds", [&] { return SubmitClouds(k); }},
//@@ step 10
        {"sky", [&] { return SubmitSky(k); }},
//@@ step 7
        {"target", [&] { return SubmitTarget(frame); }},
    });
}
//@@ step 11

// Before anything is recorded again: the last frame's two submissions have run.
Result<void> Clouds::FinishLastFrame(uint64_t k)
{
    if (k == 0u)
        return Ok();
    // The sky signals after everything in it, and it waited for the clouds: at its value, both have run.
    if (auto waited = timeline_->WaitFor(SkyDrawn(k - 1u)); !waited)
        return waited;
    cloudsCb_.MarkComplete();
    skyCb_.MarkComplete();
    return Ok();
}
//@@ step 9

// 1. The clouds, on the compute side: recorded, then submitted to signal when the shader has written them.
Result<void> Clouds::SubmitClouds(uint64_t k)
{
    if (auto reset = cloudsCb_.Reset(); !reset)
        return reset;
    if (auto begun = cloudsCb_.Begin(); !begun)
        return begun;
    const VkCommandBuffer cb = cloudsCb_.Handle();
    // What the image held is not needed: from UNDEFINED to where the shader writes it.
    Record(cb, Whole(clouds_->Handle(), VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                     VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL));
    noise_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, noise_->Layout(), 0, 1, &set_, 0, nullptr);
    const float time = speed_ * static_cast<float>(k);
    vkCmdPushConstants(cb, noise_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(time), &time);
    vkCmdDispatch(cb, kNoise / kGroup, kNoise / kGroup, 1u);
    if (auto ended = cloudsCb_.End(); !ended)
        return ended;

    if (auto submitted = Sync::SubmitBuilder()
                             .AddCommandBuffer(cloudsCb_.Handle())
                             .AddSignal(timeline_->Handle(), VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, CloudsWritten(k))
                             .Submit(*computeQueue_);
        !submitted)
        return submitted;
    cloudsCb_.MarkSubmitted();
    return Ok();
}
//@@ step 10

// 2. The sky, on the graphics side: its fragment shader waits for the clouds; it signals when all of it has run.
Result<void> Clouds::SubmitSky(uint64_t k)
{
    if (auto reset = skyCb_.Reset(); !reset)
        return reset;
    if (auto begun = skyCb_.Begin(); !begun)
        return begun;
    const VkCommandBuffer cb = skyCb_.Handle();
    Record(cb, Whole(sky_->Handle(), VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                     VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                     VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL));
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = sky_->View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_DONT_CARE;   // the triangle covers every pixel
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = TargetScissor();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
    skyPipeline_->Bind(cb);
    const VkViewport viewport = TargetViewport();
    const VkRect2D   scissor  = TargetScissor();
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &scissor);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, skyPipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
    vkCmdEndRendering(cb);
    if (auto ended = skyCb_.End(); !ended)
        return ended;

    if (auto submitted = Sync::SubmitBuilder()
                             .AddWait(timeline_->Handle(), VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, CloudsWritten(k))
                             .AddCommandBuffer(skyCb_.Handle())
                             .AddSignal(timeline_->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, SkyDrawn(k))
                             .Submit(*graphicsQueue_);
        !submitted)
        return submitted;
    skyCb_.MarkSubmitted();
    return Ok();
}
//@@ step 7 until 10

// The frame's own submission: until the sky is drawn, the target cleared to the deep sea's colour.
//@@ step 10

// 3. The frame's own submission, on the graphics queue after the sky's: the sky blitted onto the target.
//@@ step 7
Result<void> Clouds::SubmitTarget(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 10
    const VkImage sky    = sky_->Handle();
//@@ step 7
    const VkImage target = frame.Target().Image();
//@@ step 7 until 10
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue deep = Common::Colour::FromHex(kDeep).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &deep, 1u, &all);
//@@ step 10
    // The same queue as the sky's submission: a barrier orders the blit after its writes.
    Record(cb, Whole(sky, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                     VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,
                     VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL));
    Record(cb, Whole(target, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, VK_PIPELINE_STAGE_2_BLIT_BIT,
                     VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL));
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = blit.srcOffsets[1];
    vkCmdBlitImage(cb, sky, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
//@@ step 7
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}
//@@ step 11

Result<void> Clouds::Cleanup()
{
    if (!timeline_)
        return Ok();
    auto value = timeline_->Value();
    if (!value)
        return value.GetError();
    LogInfo() << LogCategory() << "the timeline ends at " << *value << End();
    return Ok();
}
//@@ step 7

} // namespace Apps
//@@ end
