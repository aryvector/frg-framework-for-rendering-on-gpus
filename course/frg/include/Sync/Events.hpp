/**
 * @file    Events.hpp
 * @brief   Events: a barrier split in two, its first half recorded after the work it waits for, its second before the
 *          work that waits, with other work free to run between them.
 * @details Design discussion: lessons/69-events-and-split-barriers.html
 */
#pragma once

#include <FrameGraph/RenderGraph.hpp>
#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::Sync
{

/// @brief A VkEvent, owned; device-only: set, waited for and reset by commands, never by the host.
class Event final
{
public:
    /**
     * @brief   A new event, unset.
     * @par What must hold
     * The event is made with VK_EVENT_CREATE_DEVICE_ONLY_BIT: Lesson 69 measured the host setting one a dispatch waits
     * for, which the specification forbids for vkCmdWaitEvents2 with device stages. A failure of vkCreateEvent is
     * VulkanCallFailed, logged once.
     */
    [[nodiscard]] static Core::Result<Event> Create(const Devices::Device& device);

    ~Event() = default;
    Event(const Event&)            = delete;
    Event& operator=(const Event&) = delete;
    Event(Event&&) noexcept        = default;
    Event& operator=(Event&&) noexcept = default;

    [[nodiscard]] VkEvent Handle() const noexcept;

private:
    Event() = default;

    struct EventDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkEvent handle) const noexcept;
    };

    Core::UniqueHandle<VkEvent, EventDeleter> event_;
};

/**
 * @brief   One image barrier: Lesson 66's @p barrier, on the whole of @p image, through @p aspect.
 * @par What must hold
 * The six fields (the two stages, the two accesses, the two layouts) are @p barrier's; there is no queue family
 * transfer (IGNORED on both sides); the range is every mip level and layer of @p image, through @p aspect.
 */
[[nodiscard]] VkImageMemoryBarrier2 ImageBarrierFor(const FrameGraph::Barrier& barrier, VkImage image, VkImageAspectFlags aspect) noexcept;

/// @brief A dependency info of @p barriers, pointing at them: they must outlive it.
[[nodiscard]] VkDependencyInfo MakeDependencyInfo(std::span<const VkImageMemoryBarrier2> barriers) noexcept;

/**
 * @brief   The three commands of a split barrier.
 * @par What must hold
 * Each records one command, on the one event: vkCmdSetEvent2 and vkCmdWaitEvents2 with @p info; vkCmdResetEvent2 with
 * @p stage, the stage of the work after which the event is reset. The wait's @p info must be the set's, exactly: the
 * specification's words, which the validation layer carries, "that command's dependencyInfo parameter must be exactly
 * equal to the ith element of pDependencyInfos".
 */
void RecordSetEvent(VkCommandBuffer commandBuffer, const Event& event, const VkDependencyInfo& info) noexcept;
void RecordWaitEvent(VkCommandBuffer commandBuffer, const Event& event, const VkDependencyInfo& info) noexcept;
void RecordResetEvent(VkCommandBuffer commandBuffer, const Event& event, VkPipelineStageFlags2 stage) noexcept;

/// @brief One event command of a recording, as data, to check before it is recorded.
enum class EventCommand
{
    Set,
    Wait,
    Reset,
};

struct EventStep final
{
    EventCommand command{EventCommand::Set};
    uint32_t     event{0u};   ///< which event: any number that names it
    uint32_t     info{0u};    ///< which dependency info a Set or Wait uses: any number that names it
};

/**
 * @brief   What is wrong with an order of event commands, recorded once and submitted, perhaps more than once.
 *
 * @par What must hold
 * Each step is judged by the state its event is in after the steps before it: set or not, and set with which info. An
 * event no step has named yet is not set; a Reset makes it not set. A Set of an event that is not set sets it, with
 * that step's info. A Set of an event already set changes nothing: the event keeps the info of the Set that set it (the
 * specification: such a set "has no effect, no event signal operation occurs, and no dependency is generated"). A step
 * adds at most one message, the first that applies, in this order of checks:
 * - a Wait for an event not set since it was made or last reset: "waits for event N, which nothing set before it: the
 *   GPU waits for ever" (Lesson 69 measured the fence time out);
 * - a Wait whose info is not that of the Set that set the event: "waits for event N with another dependency info than
 *   its set's";
 * - a Set of an event already set: "sets event N again before a reset" (Lesson 69 measured it: the layer reports the
 *   two sets as a race).
 * Then, when @p resubmitted, after the steps' messages, in order of the event's number: each event still set at the
 * end, "event N is still set at the end: the next submission's wait finds it set, and waits for nothing". An event is
 * one flag: left set, the next run's wait can find it set by the run before, ahead of this run's set (Lesson 69
 * submitted one twice: the layer did not report it).
 */
[[nodiscard]] std::vector<std::string> CheckEventSteps(const std::vector<EventStep>& steps, bool resubmitted);

/// @brief One edge of Lesson 65's graph, on one resource, and whether an event can split its barrier.
struct SplitPoint final
{
    uint32_t writer{0u};     ///< the pass whose work must finish first: the earlier pass of the edge (a pass index, as in
                             ///< DependenciesOf). Usually it writes; on a write-after-read edge it only reads.
    uint32_t reader{0u};     ///< the pass that waits: the later one, which may write rather than read
    uint32_t resource{0u};
    bool     split{false};   ///< true: set after writer, wait before reader; false: one barrier before reader
};

/**
 * @brief   For each edge of @p passes in @p order, on each resource the two passes share where one writes, whether its
 *          barrier can be split.
 *
 * @par What must hold
 * One SplitPoint for each pass in @p order, each of its DependenciesOf, each resource both touch with at least one
 * write. It is split when at least one pass runs between the two in @p order and none of the passes between uses that
 * resource: that work need not wait, so the barrier's first half goes after the writer and its second before the
 * reader. Adjacent, there is nothing to run between: one barrier. A pass between that uses the resource is work between
 * a set and its wait touching what the event guards: no split. Lesson 69 measured a write there: the read after the
 * wait saw the wrong values. A pass between that only reads is kept out as well: a split barrier changes the image's
 * layout at its set (the specification), before that pass runs.
 * In order of the reader's position, then the writer's, then the resource.
 *
 * @p order must be valid (Lesson 65's OrderIsValid): a pass after one it depends on. An edge whose two passes are the
 * wrong way round is still planned, and never split.
 *
 * Only where to split is decided here, not which barrier: an edge's barrier is Lesson 66's BarrierFor of the uses on
 * each side, and a resource used by a pass between has that pass's own edges, whose barriers say the layout it is in.
 */
[[nodiscard]] std::vector<SplitPoint> PlanSplits(const std::vector<FrameGraph::PassDescription>& passes,
                                                 const std::vector<uint32_t>& order);

} // namespace FRG::Sync