#include "Pch.hpp"   // the standard library, for this module (frg/src/Sync/Pch.hpp)
#include <Sync/Events.hpp>
#include <Devices/Device.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::FrameGraph;

namespace FRG::Sync
{
//@@ step 8
FRG_LOG_CATEGORY_FILE(Event)

void Event::EventDeleter::operator()(VkEvent handle) const noexcept
{
    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE)
        vkDestroyEvent(owner, handle, nullptr);
}

VkEvent Event::Handle() const noexcept
{
    return event_.Get();
}

Result<Event> Event::Create(const Device& device)
{
    VkEventCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_EVENT_CREATE_INFO;
    info.flags = VK_EVENT_CREATE_DEVICE_ONLY_BIT;               // commands only: never set by the host
    VkEvent handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateEvent(device.Handle(), &info, nullptr, &handle); result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkCreateEvent", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    Event event;
    event.event_ = UniqueHandle<VkEvent, EventDeleter>(handle, EventDeleter{device.Handle()});
    return event;
}
//@@ end

//@@ step 9
VkImageMemoryBarrier2 ImageBarrierFor(const Barrier& barrier, VkImage image, VkImageAspectFlags aspect) noexcept
{
    VkImageMemoryBarrier2 m{};
    m.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    m.srcStageMask = barrier.srcStage;
    m.srcAccessMask = barrier.srcAccess;
    m.dstStageMask = barrier.dstStage;
    m.dstAccessMask = barrier.dstAccess;
    m.oldLayout = barrier.oldLayout;
    m.newLayout = barrier.newLayout;
    m.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;             // no queue family transfer
    m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    m.image = image;
    m.subresourceRange = {aspect, 0u, VK_REMAINING_MIP_LEVELS, 0u, VK_REMAINING_ARRAY_LAYERS};
    return m;
}

VkDependencyInfo MakeDependencyInfo(std::span<const VkImageMemoryBarrier2> barriers) noexcept
{
    VkDependencyInfo info{};
    info.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    info.imageMemoryBarrierCount = static_cast<uint32_t>(barriers.size());
    info.pImageMemoryBarriers = barriers.data();
    return info;
}

void RecordSetEvent(VkCommandBuffer commandBuffer, const Event& event, const VkDependencyInfo& info) noexcept
{
    vkCmdSetEvent2(commandBuffer, event.Handle(), &info);
}

void RecordWaitEvent(VkCommandBuffer commandBuffer, const Event& event, const VkDependencyInfo& info) noexcept
{
    const VkEvent handle = event.Handle();
    vkCmdWaitEvents2(commandBuffer, 1u, &handle, &info);       // the same info as the set's
}

void RecordResetEvent(VkCommandBuffer commandBuffer, const Event& event, VkPipelineStageFlags2 stage) noexcept
{
    vkCmdResetEvent2(commandBuffer, event.Handle(), stage);
}
//@@ end

//@@ step 10
std::vector<std::string> CheckEventSteps(const std::vector<EventStep>& steps, bool resubmitted)
{
    struct State
    {
        bool     set{false};
        uint32_t info{0u};
    };
    std::map<uint32_t, State> events;                            // one flag for each event, in event order
    std::vector<std::string> messages;
    for (const EventStep& step : steps)
    {
        State& e = events[step.event];
        const std::string n = std::to_string(step.event);
        switch (step.command)
        {
        case EventCommand::Wait:
            if (!e.set)
                messages.push_back("waits for event " + n + ", which nothing set before it: the GPU waits for ever");
            else if (e.info != step.info)
                messages.push_back("waits for event " + n + " with another dependency info than its set's");
            break;
        case EventCommand::Set:
            if (e.set)                                           // a set of an event already set has no effect:
                messages.push_back("sets event " + n + " again before a reset");
            else                                                 // the event keeps the info of the set that set it
            {
                e.set = true;
                e.info = step.info;
            }
            break;
        case EventCommand::Reset:
            e.set = false;
            break;
        }
    }
    if (resubmitted)
        for (const auto& [id, e] : events)
            if (e.set)
                messages.push_back("event " + std::to_string(id) +
                                   " is still set at the end: the next submission's wait finds it set, and waits for nothing");
    return messages;
}
//@@ end

//@@ step 11
std::vector<SplitPoint> PlanSplits(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& order)
{
    std::vector<uint32_t> position(passes.size(), 0u);
    for (uint32_t i = 0; i < order.size(); ++i)
        position[order[i]] = i;
    std::vector<SplitPoint> plan;
    for (uint32_t i = 0; i < order.size(); ++i)
    {
        const uint32_t reader = order[i];
        std::vector<uint32_t> writers = DependenciesOf(passes, reader);   // Lesson 65's edges
        std::sort(writers.begin(), writers.end(), [&](uint32_t x, uint32_t y) { return position[x] < position[y]; });
        for (uint32_t writer : writers)
        {
            std::vector<uint32_t> shared;                        // the resources this edge is on
            for (const ResourceUse& r : passes[reader].uses)
                for (const ResourceUse& w : passes[writer].uses)
                    if (r.resource == w.resource && (r.access != Access::Read || w.access != Access::Read) &&
                        std::find(shared.begin(), shared.end(), r.resource) == shared.end())
                        shared.push_back(r.resource);
            std::sort(shared.begin(), shared.end());
            for (uint32_t resource : shared)
            {
                bool room = position[reader] > position[writer] + 1u;   // a pass between the two; never, out of order
                for (uint32_t k = position[writer] + 1u; room && k < position[reader]; ++k)
                    for (const ResourceUse& use : passes[order[k]].uses)
                        if (use.resource == resource)
                            room = false;                        // work between touches what the event guards
                plan.push_back(SplitPoint{writer, reader, resource, room});
            }
        }
    }
    return plan;
}
//@@ end
} // namespace FRG::Sync
