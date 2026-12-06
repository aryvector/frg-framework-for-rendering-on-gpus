// Part 3 catalogue — what the engine can do after Part 3. Compiled by tools/make_catalogues.py --check.
#include <Commands/Command.hpp>
#include <Commands/CommandPoolSet.hpp>
#include <Commands/Recording.hpp>
#include <Pipelines/Compute.hpp>
#include <Devices/Device.hpp>
#include <Devices/Queues.hpp>
#include <FrameGraph/RenderGraph.hpp>
#include <GpuMemory/Sparse.hpp>
#include <GpuMemory/ExternalMemory.hpp>
#include <Profiling/Queries.hpp>
#include <Descriptors/Robustness.hpp>
#include <GpuMemory/Streaming.hpp>
#include <Sync/Sync.hpp>
#include <Profiling/Timestamps.hpp>

#include <optional>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Commands;
using namespace FRG::Sync;
using namespace FRG::Profiling;
using namespace FRG::Descriptors;
using namespace FRG::Pipelines;
using namespace FRG::FrameGraph;

/// @component Dispatch sizing
/// @lesson 55
/// @header Pipelines/Compute.hpp
/// @what How many workgroups a problem needs — rounded up, never short — and whether the device allows them and their
/// @what shared memory, checked before the dispatch rather than discovered as missing pixels.
void DispatchExample(VkCommandBuffer cmd, const ComputeLimits& limits)
{
    // [show]
    const DispatchSize local{16u, 16u, 1u};                   // the shader's local_size
    const DispatchSize groups = DispatchFor({1920u, 1080u, 1u}, local);   // 120 x 68 x 1
    for (const std::string& problem : ValidateDispatch(groups, local, limits))
        LogError() << LogCategoryName{"Compute"} << problem << End();
    if (SharedMemoryFits(16u * 16u * sizeof(float), limits))
        vkCmdDispatch(cmd, groups.x, groups.y, groups.z);
    // [/show]
}

/// @component Recording helpers
/// @lesson 55
/// @header Commands/Recording.hpp
/// @what One vkCmd... command each, with the sizes, counts and layouts that are easy to get wrong checked first: push
/// @what constants sized from their type, buffer fills and small updates, clears, a blit and a resolve. Given, not written.
void RecordingExample(VkCommandBuffer cmd, VkPipelineLayout layout, VkBuffer counters, VkImage target)
{
    // [show]
    struct Push { float time; uint32_t frame; };   // 8 bytes: sizeof(T) is the size pushed
    RecordPushConstants(cmd, layout, VK_SHADER_STAGE_COMPUTE_BIT, Push{0.5f, 12u});
    RecordFillBuffer(cmd, counters, 0u, VK_WHOLE_SIZE, 0u);   // every counter back to 0
    VkClearColorValue black{};
    // target is in TRANSFER_DST_OPTIMAL; any other layout is asserted, nothing recorded
    RecordClearColorImage(cmd, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, black);
    // [/show]
}

/// @component Queue families
/// @lesson 59
/// @header Devices/Queues.hpp
/// @what Which family runs what: graphics and present together, compute on a dedicated family when there is one, uploads on
/// @what a transfer family — and whether a resource must change ownership to move between them.
bool QueueExample(const std::vector<QueueFamily>& families)
{
    // [show]
    const auto graphics = FindGraphicsFamily(families);
    const auto compute = FindAsyncComputeFamily(families);   // falls back to graphics
    const auto transfer = FindTransferFamily(families);
    const bool transferOwnership = graphics && compute &&
        NeedsOwnershipTransfer(*compute, *graphics, VK_SHARING_MODE_EXCLUSIVE);
    // [/show]
    return transferOwnership && transfer.has_value();
}

/// @component CommandPoolBuilder
/// @lesson 59
/// @header Commands/Command.hpp
/// @what Command pools described by what they allow — buffers reset one at a time, short-lived buffers, protected work — and
/// @what primary or secondary buffers from them, begun with the usage they need.
Result<void> PoolExample(const Device& device, uint32_t graphicsFamily)
{
    // [show]
    auto pool = CommandPoolBuilder()
                    .SetQueueFamily(graphicsFamily)
                    .SetTransient(true)     // short-lived buffers
                    .Build(device);
    if (!pool) return pool.GetError();
    auto buffers = pool->AllocatePrimary(2u);
    if (!buffers) return buffers.GetError();
    CommandBuffer cmd((*buffers)[0]);
    Result<void> begun = cmd.Begin(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
    if (!begun) return begun;
    // ... record ...
    return cmd.End();
    // [/show]
}

/// @component Fences and semaphores
/// @lesson 59
/// @header Sync/Sync.hpp
/// @what A fence the CPU waits on — created signalled, so the first frame's wait returns at once — and semaphores the GPU
/// @what waits on: binary, or a timeline counting up with a value for every step.
Result<void> SyncExample(const Device& device)
{
    // [show]
    auto frameDone = FenceBuilder().SetSignalled(true).Build(device);
    if (!frameDone) return frameDone.GetError();
    auto imageReady = SemaphoreBuilder().Build(device);
    if (!imageReady) return imageReady.GetError();
    auto computeDone = SemaphoreBuilder().SetTimeline(0u).Build(device);
    if (!computeDone) return computeDone.GetError();
    return frameDone->Wait();
    // [/show]
}

/// @component SubmitBuilder
/// @lesson 59
/// @header Sync/Sync.hpp
/// @what One submission as what it waits for, runs and signals — each wait blocking only the stages that need it, timeline
/// @what values where they apply — so a frame's dependencies read as a list rather than three arrays.
Result<void> SubmitExample(const Queue& graphics, VkSemaphore imageReady, VkSemaphore computeDone,
                           VkSemaphore renderDone, VkCommandBuffer frameCommands, VkFence frameFence,
                           uint64_t frameNumber)
{
    // [show]
    return SubmitBuilder()
        .AddWait(imageReady, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT)
        .AddWait(computeDone, VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, frameNumber)
        .AddCommandBuffer(frameCommands)
        .AddSignal(renderDone, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT)
        .Submit(graphics, frameFence);
    // [/show]
}

/// @component CommandPoolSet
/// @lesson 60
/// @header Commands/CommandPoolSet.hpp
/// @what One command pool per recording thread per frame in flight, because a pool must never be used by two threads at
/// @what once — and a check that a recording plan honours that.
uint32_t PoolSetExample()
{
    // [show]
    const CommandPoolSet pools(4u, 2u);                  // 4 threads, 2 frames: 8 pools
    const uint32_t mine = pools.IndexFor(2u, 1u);        // thread 2, frame 1
    const std::vector<PlannedRecording> plan{{0u, 0u, pools.IndexFor(0u, 0u)},
                                             {1u, 0u, pools.IndexFor(1u, 0u)}};
    for (const std::string& problem : ValidateRecordingPlan(plan))
        LogError() << LogCategoryName{"Recording"} << problem << End();
    // [/show]
    return mine;
}

/// @component Render graph: order and lifetimes
/// @lesson 65
/// @header FrameGraph/RenderGraph.hpp
/// @what Passes declare what they read and write; the graph finds an order that respects every dependency, and when each
/// @what resource is first and last used — so two resources never alive at once can share memory.
bool GraphExample()
{
    // [show]
    enum : uint32_t { GBuffer, Lighting, Bloom, Final };      // resources
    const std::vector<PassDescription> passes{
        {"geometry", {{GBuffer, Access::Write}}},
        {"lighting", {{GBuffer, Access::Read}, {Lighting, Access::Write}}},
        {"bloom",    {{Lighting, Access::Read}, {Bloom, Access::Write}}},
        {"compose",  {{Lighting, Access::Read}, {Bloom, Access::Read},
                      {Final, Access::Write}}}};
    const std::vector<uint32_t> order = TopologicalOrder(passes);
    const auto lives = ResourceLifetimes(passes, order);
    // the G-buffer is dead before bloom is born: they can share memory
    const bool share = lives[GBuffer] && lives[Bloom]
                    && CanAlias(*lives[GBuffer], *lives[Bloom]);
    // [/show]
    return share;
}

/// @component Render graph: barriers
/// @lesson 66
/// @header FrameGraph/RenderGraph.hpp
/// @what The barrier between two uses of a resource, worked out from what each use is — stages, access and layout — and no
/// @what barrier at all where none is needed, such as two reads.
void BarrierExample(VkCommandBuffer cmd, VkImage lighting)
{
    // [show]
    if (const auto b = BarrierFor(Usage::ColourAttachment, Usage::SampledTexture)) {
        VkImageMemoryBarrier2 barrier{};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
        barrier.srcStageMask = b->srcStage;   barrier.srcAccessMask = b->srcAccess;
        barrier.dstStageMask = b->dstStage;   barrier.dstAccessMask = b->dstAccess;
        barrier.oldLayout = b->oldLayout;     barrier.newLayout = b->newLayout;
        barrier.image = lighting;
        barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        VkDependencyInfo dependency{};
        dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
        dependency.imageMemoryBarrierCount = 1u;
        dependency.pImageMemoryBarriers = &barrier;
        vkCmdPipelineBarrier2(cmd, &dependency);
    }
    // [/show]
}

/// @component Sparse textures
/// @lesson 73
/// @header GpuMemory/Sparse.hpp
/// @what An image at its full size from the start, memory bound to it one tile at a time: the device's tiles and page,
/// @what each tile's bind with the last one cut at the level's edge, and a check of the binds the validation layer misses.
Result<void> SparseExample(const Device& device, VkImage image, VkDeviceMemory memory, VkDeviceSize memoryBytes)
{
    // [show]
    // The device's tiles and page, for a 1000 x 600 image of 10 levels.
    Result<SparseImageLayout> layout = QuerySparseLayout(device, image, {1000u, 600u}, 10u);
    if (!layout) return layout.GetError();
    const VkExtent2D tiles = TilesInLevel(*layout, 0u);   // 8 x 5 at 128 x 128
    const TileCoord last{tiles.width - 1u, tiles.height - 1u, 0u};
    const std::vector<TileBinding> plan = {{{0u, 0u, 0u}, 0u}, {last, layout->pageBytes}};
    for (const std::string& problem :
         ValidateTileBindings(*layout, plan, memoryBytes, false))   // what the layer misses
        LogError() << LogCategoryName{"Sparse"} << problem << End();
    const VkSparseImageMemoryBind binds[2] = {
        MakeTileBind(*layout, {0u, 0u, 0u}, memory, 0u),
        MakeTileBind(*layout, last, memory, layout->pageBytes)};   // cut at the edge
    return BindSparse(device, image, binds, {});
    // [/show]
}

/// @component Streaming
/// @lesson 74
/// @header GpuMemory/Streaming.hpp
/// @what A memory budget for streamed resources: what to evict to make room (least recently used first, never anything a
/// @what frame in flight still uses), a load refused before it evicts anything when it cannot fit, and the level worth
/// @what loading for the size a texture is seen on screen.
uint32_t StreamingExample(const std::vector<Streamable>& resident, uint64_t frame)
{
    // [show]
    const uint64_t budget = 512ull << 20;
    const uint32_t level = DesiredMip(180u, 2048u, 12u);   // 180 pixels: level 3
    const uint64_t needed = (2048ull >> level) * (2048ull >> level) * 4u;
    const EvictionPlan plan = ChooseEvictions(resident, budget, needed, frame, 2u);
    if (!plan.fits)
        return 0u;   // refused: nothing was evicted for it
    // [/show]
    return static_cast<uint32_t>(plan.evict.size()) + level;
}

/// @component Robustness
/// @lesson 78
/// @header Descriptors/Robustness.hpp
/// @what Reads past the end of a descriptor's range as 0 and writes there dropped, asked of the device only when it
/// @what has them; and descriptors written with no resource on purpose, checked before Vulkan sees them.
Result<void> RobustnessExample(DeviceBuilder& builder, VkPhysicalDevice physical, RobustnessChain& chain)
{
    // [show]
    RobustnessRequest request;
    request.bufferAccess2 = true;    // brings robustBufferAccess with it
    request.nullDescriptor = true;   // empty slots on purpose
    Result<RobustnessPlan> plan = PlanRobustness(QueryRobustness(physical), request);
    if (!plan) return plan.GetError();   // "the device lacks nullDescriptor"
    ApplyRobustness(builder, *plan, chain);   // chain lives until Build returns
    const VkDescriptorBufferInfo empty = NullBufferInfo();   // offset 0, VK_WHOLE_SIZE
    VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    write.descriptorCount = 1u;
    write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    write.pBufferInfo = &empty;
    const auto problems =
        ValidateNullDescriptors(std::span(&write, 1u), plan->nullDescriptor);
    for (const std::string& problem : problems)
        LogError() << LogCategoryName{"Robustness"} << problem << End();
    // [/show]
    return {};
}

/// @component External memory
/// @lesson 79
/// @header GpuMemory/ExternalMemory.hpp
/// @what Memory one device exports as a file descriptor and another, in this process or another, imports: the
/// @what size, type and identifiers travel with the handle, and the import is checked before Vulkan sees it.
Result<VkDeviceMemory> ExternalMemoryExample(const Device& exporter, const Device& importer,
                                             VkBuffer from, VkExternalMemoryHandleTypeFlags toTypes)
{
    // [show]
    // from: made with VkExternalMemoryBufferCreateInfo naming OPAQUE_FD
    Result<ExportableMemory> memory = AllocateExportable(
        exporter, from, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, false);
    if (!memory) return memory.GetError();
    vkBindBufferMemory(exporter.Handle(), from, memory->memory, 0u);
    Result<ExportedMemory> exported = ExportMemoryFd(exporter, *memory);
    if (!exported) return exported.GetError();
    // fd, size, type and identifiers go to the importer together
    return ImportMemoryFd(importer, *exported, toTypes);   // exported->fd is now -1
    // [/show]
}

/// @component Timestamps
/// @lesson 80
/// @header Profiling/Timestamps.hpp
/// @what GPU time from timestamp queries: a timer of regions written around work in a command buffer, read back
/// @what without waiting, ticks to nanoseconds across a wrap, and a smoothed estimate that does not jump every frame.
double TimestampExample(const Device& device, VkCommandBuffer cmd, std::optional<double> lastEstimate)
{
    // [show]
    auto props = QueryTimestampProperties(device.PhysicalHandle(),
                                          device.GraphicsQueue().FamilyIndex());
    if (!props) return 0.0;   // this queue writes no timestamps
    auto timer = GpuTimer::Create(device, 1u, *props);   // one region: 2 queries
    if (!timer) return 0.0;
    timer->Reset(cmd);
    timer->Begin(cmd, 0u);   // TOP_OF_PIPE
    // ... the shadow pass ...
    timer->End(cmd, 0u);     // BOTTOM_OF_PIPE
    // after the submission has run: nullopt for a region not yet written
    auto times = timer->Read();
    if (!times || !(*times)[0]) return lastEstimate.value_or(0.0);
    return SmoothedEstimate(lastEstimate, *(*times)[0], 0.1);
    // [/show]
}

/// @component Queries
/// @lesson 81
/// @header Profiling/Queries.hpp
/// @what Occlusion queries that count the samples a draw passed, and pipeline statistics queries that count each
/// @what stage's work; read without waiting, and occlusion culling's decision from last frame's answers.
uint64_t QueriesExample(const QueryPool& occlusion, const QueryPool& statistics, uint32_t object)
{
    // [show]
    // last frame: occlusion.Begin(cmd, object), the bounding box, occlusion.End
    auto answers = occlusion.Read();   // no wait: nullopt where there is no answer yet
    if (!answers) return 0u;
    const auto& samples = (*answers)[object];
    const bool draw = IsVisible(samples ? std::optional((*samples)[0]) : std::nullopt);
    // statistics: values in the order of their bits
    const VkQueryPipelineStatisticFlags asked =
        VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT |
        VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT;
    auto stats = statistics.Read();
    if (!draw || !stats || !(*stats)[0]) return 0u;
    return (*(*stats)[0])[*StatisticIndex(asked,
        VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT)];   // value 1
    // [/show]
}
