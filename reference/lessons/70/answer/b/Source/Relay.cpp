//@@ step 12
#include "Relay.hpp"

#include <Common/Colour.hpp>
//@@ step 13
#include <Core/Log.hpp>
//@@ step 12
#include <Framework/Steps.hpp>
//@@ step 14
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 12

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 13
constexpr uint32_t kLaps   = 6u;     // hand-overs to the graphics side and back, each frame
constexpr uint32_t kPoints = 512u;   // points of one curve
//@@ step 15
constexpr uint32_t kGroup  = 64u;    // relay.comp's local size
//@@ step 13

// The baton, four parts: the trail's positions, the echo's (so the 1024 positions are in a row: the trail is points 0
// to 511, the echo 512 to 1023), then the trail's colours and the echo's.
constexpr VkDeviceSize kPositionBytes  = kPoints * 2u * sizeof(float);   // vec2 each
constexpr VkDeviceSize kColourBytes    = kPoints * 4u * sizeof(float);   // vec4 each
constexpr VkDeviceSize kTrailPositions = 0u;
constexpr VkDeviceSize kEchoPositions  = kTrailPositions + kPositionBytes;
constexpr VkDeviceSize kTrailColours   = kEchoPositions + kPositionBytes;
constexpr VkDeviceSize kEchoColours    = kTrailColours + kColourBytes;
constexpr VkDeviceSize kBatonBytes     = kEchoColours + kColourBytes;
//@@ step 12

constexpr uint32_t kNight = 0x0B1026u;   // the canvas
//@@ step 15

// What relay.comp is given in each dispatch.
struct Push final
{
    uint32_t lap;
    uint32_t laps;
};
//@@ step 17

// The timeline's values in frame k: lap j's compute leg signals Traced, its graphics leg Drawn.
constexpr uint64_t Traced(uint64_t frame, uint32_t lap) { return 2u * kLaps * frame + 2u * lap + 1u; }
constexpr uint64_t Drawn(uint64_t frame, uint32_t lap) { return 2u * kLaps * frame + 2u * lap + 2u; }
//@@ step 13

// One barrier on bytes [offset, offset + size) of the buffer; families as given: different families make it a release
// (on the queue of srcFamily) or an acquire (on the queue of dstFamily).
VkBufferMemoryBarrier2 BufferBarrier(VkBuffer buffer, VkDeviceSize offset, VkDeviceSize size,
                                     VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
                                     VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess, uint32_t srcFamily,
                                     uint32_t dstFamily)
{
    VkBufferMemoryBarrier2 b{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2};
    b.srcStageMask        = srcStage;
    b.srcAccessMask       = srcAccess;
    b.dstStageMask        = dstStage;
    b.dstAccessMask       = dstAccess;
    b.srcQueueFamilyIndex = srcFamily;
    b.dstQueueFamilyIndex = dstFamily;
    b.buffer              = buffer;
    b.offset              = offset;
    b.size                = size;
    return b;
}

VkDependencyInfo Dependency(const VkBufferMemoryBarrier2& barrier)
{
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.bufferMemoryBarrierCount = 1u;
    d.pBufferMemoryBarriers    = &barrier;
    return d;
}

void Record(VkCommandBuffer cb, const VkBufferMemoryBarrier2& barrier)
{
    const VkDependencyInfo d = Dependency(barrier);
    vkCmdPipelineBarrier2(cb, &d);
}
//@@ step 16

void Record(VkCommandBuffer cb, const VkImageMemoryBarrier2& barrier)
{
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.imageMemoryBarrierCount = 1u;
    d.pImageMemoryBarriers    = &barrier;
    vkCmdPipelineBarrier2(cb, &d);
}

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
//@@ step 15

// Begins a command buffer that is recorded once and submitted every frame (so not one-time), records, ends.
Result<void> Recorded(VkCommandBuffer handle, const std::function<void(VkCommandBuffer)>& record)
{
    Commands::CommandBuffer cb(handle);
    if (auto begun = cb.Begin(0u); !begun)
        return begun;
    record(cb.Handle());
    return cb.End();
}
//@@ step 12
} // namespace

Relay::Relay() : App("Relay", "One buffer handed between a compute side and a graphics side, six laps a frame") {}

Result<void> Relay::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations()
                 .ComputeOperations()
                 .AsyncCompute()
                 .Require(&VkPhysicalDeviceTimelineSemaphoreFeatures::timelineSemaphore)
                 .Require(&VkPhysicalDeviceFeatures::wideLines);
             return CreateDevice(std::move(features));
         }},
//@@ step 13
        {"sides", [&] { return MakeSides(); }},
        {"baton", [&] { return MakeBaton(); }},
//@@ step 14
        {"canvas", [&] { return MakeCanvas(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 15
        {"event", [&] { return MakeEvent(); }},
        {"laps", [&] { return RecordLaps(); }},
//@@ step 12
    });
}
//@@ step 13

Result<void> Relay::MakeSides()
{
    // The compute side on the device's compute queue: a queue of its own, of another family, where the GPU has one
    // (AsyncCompute, in "device"); the graphics queue itself where it has not.
    computeQueue_  = &Device().ComputeQueue();
    graphicsQueue_ = &Device().GraphicsQueue();
    LogInfo() << LogCategory() << "the compute side: queue family " << computeQueue_->FamilyIndex()
              << "; the graphics side: queue family " << graphicsQueue_->FamilyIndex() << End();
    if (auto made = Commands::CommandPoolBuilder()
                        .SetQueueFamily(computeQueue_->FamilyIndex())
                        .SetDebugName("compute pool")
                        .Build(Device())
                        .MoveInto(computePool_);
        !made)
        return made;
    if (auto made = Commands::CommandPoolBuilder()
                        .SetQueueFamily(graphicsQueue_->FamilyIndex())
                        .SetDebugName("graphics pool")
                        .Build(Device())
                        .MoveInto(graphicsPool_);
        !made)
        return made;
    if (auto made = computePool_->AllocatePrimary(kLaps).MoveInto(computeLegs_); !made)
        return made;
    if (auto made = graphicsPool_->AllocatePrimary(kLaps).MoveInto(graphicsLegs_); !made)
        return made;
    return Sync::TimelineSemaphore::Create(Device(), 0u).MoveInto(timeline_);
}

Result<void> Relay::MakeBaton()
{
    // One family owns it at a time (EXCLUSIVE): no AddQueueFamily.
    if (auto made = Resources::BufferBuilder()
                        .SetSize(kBatonBytes)
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT)
                        .SetDebugName("baton")
                        .Build(Device(), Allocator())
                        .MoveInto(baton_);
        !made)
        return made;
    // Before the first lap: the graphics side releases it to the compute side, as the end of every frame does.
    const VkBuffer baton = baton_->Handle();
    const uint32_t from  = graphicsQueue_->FamilyIndex();
    const uint32_t to    = computeQueue_->FamilyIndex();
    return Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
        Record(cb, BufferBarrier(baton, 0u, VK_WHOLE_SIZE, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                                 VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, from, to));
    });
}
//@@ step 14

Result<void> Relay::MakeCanvas()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("canvas")
        .Build(Device(), Allocator())
        .MoveInto(canvas_);
}

Result<void> Relay::MakePipelines()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    // Each part of the baton its own binding, of exactly its bytes.
    const VkBuffer baton = baton_->Handle();
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, baton, kTrailPositions, kPositionBytes, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1, baton, kEchoPositions, kPositionBytes, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(2, baton, kTrailColours, kColourBytes, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, baton, kEchoColours, kColourBytes, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    // relay.comp three times, one pass each.
    for (auto [define, pipeline] : {std::pair{"TRACE", &trace_}, std::pair{"ECHO", &echo_}, std::pair{"TINT", &tint_}})
    {
        if (auto made = Pipelines::ComputePipelineBuilder()
                            .SetShader(ShaderPath("Shaders/relay.comp"), {{define, "1"}})
                            .AddDescriptorSetLayout(*setLayout_)
                            .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 2u * sizeof(uint32_t))
                            .Build(Device())
                            .MoveInto(*pipeline);
            !made)
            return made;
    }
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/trail.vert"))
        .AddShader(ShaderPath("Shaders/trail.frag"))
        .AddVertexBinding(0, 2u * sizeof(float))
        .AddVertexAttribute(0, 0, VK_FORMAT_R32G32_SFLOAT, 0u)
        .AddVertexBinding(1, 4u * sizeof(float))
        .AddVertexAttribute(1, 1, VK_FORMAT_R32G32B32A32_SFLOAT, 0u)
        .SetTopology(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP)
        .SetLineWidth(3.f)
        .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM)
        .Build(Device())
        .MoveInto(trail_);
}
//@@ step 15

Result<void> Relay::MakeEvent()
{
    // The compute leg's event commands, as data: set, wait, reset, on event 0 with dependency 0. The legs are recorded
    // once and submitted every frame, so the event must be unset again at the end.
    const std::vector<Sync::EventStep> steps{{Sync::EventCommand::Set, 0u, 0u},
                                             {Sync::EventCommand::Wait, 0u, 0u},
                                             {Sync::EventCommand::Reset, 0u, 0u}};
    if (const auto problems = Sync::CheckEventSteps(steps, true); !problems.empty())
        return Failed(ErrorCode::InvalidArgument, "the compute leg's events: " + problems.front());
    return Sync::Event::Create(Device()).MoveInto(traced_);
}

Result<void> Relay::RecordLaps()
{
    for (uint32_t lap = 0; lap < kLaps; ++lap)
    {
        if (auto done = Recorded(computeLegs_[lap], [&](VkCommandBuffer cb) { RecordComputeLeg(cb, lap); }); !done)
            return done;
//@@ step 16
        if (auto done = Recorded(graphicsLegs_[lap], [&](VkCommandBuffer cb) { RecordGraphicsLeg(cb, lap); }); !done)
            return done;
//@@ step 15
    }
    return Ok();
}

// Lap j's compute leg: take the baton, trace the trail, the echo while the trail's writes finish, the trail's colours,
// give the baton back.
void Relay::RecordComputeLeg(VkCommandBuffer cb, uint32_t lap) const
{
    const VkBuffer baton    = baton_->Handle();
    const uint32_t compute  = computeQueue_->FamilyIndex();
    const uint32_t graphics = graphicsQueue_->FamilyIndex();
    // Acquire: the second half of the graphics side's release.
    Record(cb, BufferBarrier(baton, 0u, VK_WHOLE_SIZE, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                             VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                             VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, graphics, compute));
    // The three pipelines share the set's layout and the push range: bound once, pushed once.
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, trace_->Layout(), 0, 1, &set_, 0, nullptr);
    const Push push{lap, kLaps};
    vkCmdPushConstants(cb, trace_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(push), &push);
    const uint32_t groups = kPoints / kGroup;

    trace_->Bind(cb);
    vkCmdDispatch(cb, groups, 1u, 1u);

    // The tint reads what the trace wrote: a barrier on the trail's positions, split around the echo.
    const VkBufferMemoryBarrier2 written =
        BufferBarrier(baton, kTrailPositions, kPositionBytes, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                      VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                      VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED);
    const VkDependencyInfo dependency = Dependency(written);
    Sync::RecordSetEvent(cb, *traced_, dependency);

    echo_->Bind(cb);
    vkCmdDispatch(cb, groups, 1u, 1u);

    Sync::RecordWaitEvent(cb, *traced_, dependency);
    tint_->Bind(cb);
    vkCmdDispatch(cb, groups, 1u, 1u);
    Sync::RecordResetEvent(cb, *traced_, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
    // The next leg's set must come after this reset, by another execution dependency, and the layer counts only one from
    // ALL_COMMANDS (to it, an event's operations happen at no stage). The semaphores between the legs are one, but the
    // layer does not follow them from one queue to another for an event: this barrier is one on the compute queue.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_NONE,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE);

    // Release: the first half; the graphics side's acquire is the second.
    Record(cb, BufferBarrier(baton, 0u, VK_WHOLE_SIZE, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                             VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, compute,
                             graphics));
}
//@@ step 16

// Lap j's graphics leg: take the baton, draw the trail and its echo onto the canvas, give the baton back.
void Relay::RecordGraphicsLeg(VkCommandBuffer cb, uint32_t lap) const
{
    const VkBuffer baton    = baton_->Handle();
    const uint32_t compute  = computeQueue_->FamilyIndex();
    const uint32_t graphics = graphicsQueue_->FamilyIndex();
    // Acquire: the second half of the compute side's release.
    Record(cb, BufferBarrier(baton, 0u, VK_WHOLE_SIZE, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                             VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT, VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT,
                             compute, graphics));
    // The first lap starts the canvas afresh; the others draw over it.
    if (lap == 0u)
        Record(cb, Whole(canvas_->Handle(), VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                         VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                         VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL));
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView        = canvas_->View();
    colour.imageLayout      = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp           = lap == 0u ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
    colour.clearValue.color = Common::Colour::FromHex(kNight).AsClearColor();
    colour.storeOp          = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = TargetScissor();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
    trail_->Bind(cb);
    const VkViewport viewport = TargetViewport();
    const VkRect2D   scissor  = TargetScissor();
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &scissor);
    const std::array<VkBuffer, 2>     buffers{baton, baton};
    const std::array<VkDeviceSize, 2> offsets{kTrailPositions, kTrailColours};
    vkCmdBindVertexBuffers(cb, 0u, 2u, buffers.data(), offsets.data());
    vkCmdDraw(cb, kPoints, 1u, 0u, 0u);        // the trail
    vkCmdDraw(cb, kPoints, 1u, kPoints, 0u);   // its echo
    vkCmdEndRendering(cb);
    // Release: the first half; the next compute leg's acquire is the second.
    Record(cb, BufferBarrier(baton, 0u, VK_WHOLE_SIZE, VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT, VK_ACCESS_2_NONE,
                             VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, graphics, compute));
}
//@@ step 12

Result<void> Relay::ExecuteIteration(Frame& frame)
{
    return RunSteps("Frame " + std::to_string(frame.Index()), {
//@@ step 17
        {"laps", [&] { return SubmitLaps(frame.Index()); }},
//@@ step 12
        {"target", [&] { return SubmitTarget(frame); }},
    });
}
//@@ step 17

// Each lap: the compute leg waits for the last graphics leg and signals Traced; the graphics leg waits for that. Every
// wait and signal is at ALL_COMMANDS: a release and an acquire happen at no stage of their own.
Result<void> Relay::SubmitLaps(uint64_t k)
{
    for (uint32_t lap = 0; lap < kLaps; ++lap)
    {
        const uint64_t before = lap == 0u ? (k == 0u ? 0u : Drawn(k - 1u, kLaps - 1u)) : Drawn(k, lap - 1u);
        if (auto submitted = Sync::SubmitBuilder()
                                 .AddWait(timeline_->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, before)
                                 .AddCommandBuffer(computeLegs_[lap])
                                 .AddSignal(timeline_->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, Traced(k, lap))
                                 .Submit(*computeQueue_);
            !submitted)
            return submitted;
        if (auto submitted = Sync::SubmitBuilder()
                                 .AddWait(timeline_->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, Traced(k, lap))
                                 .AddCommandBuffer(graphicsLegs_[lap])
                                 .AddSignal(timeline_->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, Drawn(k, lap))
                                 .Submit(*graphicsQueue_);
            !submitted)
            return submitted;
    }
    return Ok();
}
//@@ step 12 until 17

// The frame's own submission: until the laps run, the target cleared to the night.
//@@ step 17

// The frame's own submission, on the graphics queue after the last graphics leg: the canvas blitted onto the target.
//@@ step 12
Result<void> Relay::SubmitTarget(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
    const VkImage target = frame.Target().Image();
//@@ step 12 until 17
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue night = Common::Colour::FromHex(kNight).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &night, 1u, &all);
//@@ step 17
    const VkImage canvas = canvas_->Handle();
    // The same queue as the last graphics leg: a barrier orders the blit after its drawing.
    Record(cb, Whole(canvas, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                     VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,
                     VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL));
    Record(cb, Whole(target, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, VK_PIPELINE_STAGE_2_BLIT_BIT,
                     VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL));
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = blit.srcOffsets[1];
    vkCmdBlitImage(cb, canvas, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u,
                   &blit, VK_FILTER_NEAREST);
//@@ step 12
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
