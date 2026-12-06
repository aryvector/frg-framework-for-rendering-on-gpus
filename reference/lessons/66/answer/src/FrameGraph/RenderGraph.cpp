#include "Pch.hpp"   // the standard library, for this module (frg/src/FrameGraph/Pch.hpp)
#include <FrameGraph/RenderGraph.hpp>



namespace FRG::FrameGraph
{
// Lesson 65's functions, as you wrote them there, are the first part of this file. Lesson 66 adds part two after them.

namespace
{
bool Writes(Access access) noexcept
{
    return access != Access::Read;                               // Write and ReadWrite
}
} // namespace

std::vector<uint32_t> DependenciesOf(const std::vector<PassDescription>& passes, uint32_t pass)
{
    std::vector<uint32_t> dependencies;
    for (uint32_t earlier = 0; earlier < pass; ++earlier)        // only earlier passes: every edge points forward
    {
        bool edge = false;
        for (const ResourceUse& mine : passes[pass].uses)
            for (const ResourceUse& theirs : passes[earlier].uses)
                if (mine.resource == theirs.resource && (Writes(mine.access) || Writes(theirs.access)))
                    edge = true;                                 // one resource, and at least one write
        if (edge)
            dependencies.push_back(earlier);
    }
    return dependencies;                                         // ascending, as they were found
}

std::vector<uint32_t> TopologicalOrder(const std::vector<PassDescription>& passes)
{
    const uint32_t count = static_cast<uint32_t>(passes.size());
    std::vector<std::vector<uint32_t>> after(count);             // after[d]: the passes that depend on d
    std::vector<uint32_t> waitingFor(count, 0u);                 // how many of a pass's dependencies have not run
    for (uint32_t pass = 0; pass < count; ++pass)
        for (uint32_t d : DependenciesOf(passes, pass))
        {
            after[d].push_back(pass);
            ++waitingFor[pass];
        }
    std::vector<uint32_t> ready, order;
    for (uint32_t pass = 0; pass < count; ++pass)
        if (waitingFor[pass] == 0u)
            ready.push_back(pass);
    while (!ready.empty())                                       // Kahn's algorithm
    {
        const uint32_t pass = ready.back();
        ready.pop_back();
        order.push_back(pass);
        for (uint32_t next : after[pass])
            if (--waitingFor[next] == 0u)
                ready.push_back(next);
    }
    return order;                                                // every pass: the graph has no cycle (the header)
}

bool OrderIsValid(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& order)
{
    if (order.size() != passes.size())                           // every pass, once
        return false;
    std::vector<uint32_t> position(passes.size(), 0u);
    std::vector<bool> seen(passes.size(), false);
    for (uint32_t i = 0; i < order.size(); ++i)
    {
        if (order[i] >= passes.size() || seen[order[i]])
            return false;
        seen[order[i]] = true;
        position[order[i]] = i;
    }
    for (uint32_t pass = 0; pass < passes.size(); ++pass)
        for (uint32_t d : DependenciesOf(passes, pass))
            if (position[d] >= position[pass])                   // a dependency at or after the pass
                return false;
    return true;
}

std::vector<bool> PassesNeeded(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& outputs)
{
    std::vector<bool> needed(passes.size(), false);
    std::vector<uint32_t> live(outputs.begin(), outputs.end()); // resources whose current value is still needed
    auto isLive = [&](uint32_t resource) { return std::find(live.begin(), live.end(), resource) != live.end(); };
    for (size_t i = passes.size(); i-- > 0;)                     // from the last pass back
    {
        bool need = false;
        for (const ResourceUse& use : passes[i].uses)
            if (Writes(use.access) && isLive(use.resource))
                need = true;
        if (!need)
            continue;                                            // not needed: it changes nothing
        needed[i] = true;
        for (const ResourceUse& use : passes[i].uses)            // overwritten here: the value before is not needed
            if (use.access == Access::Write)
                live.erase(std::remove(live.begin(), live.end(), use.resource), live.end());
        for (const ResourceUse& use : passes[i].uses)            // read here: the value before is needed
            if (use.access != Access::Write && !isLive(use.resource))
                live.push_back(use.resource);
    }
    return needed;
}

std::vector<std::optional<Lifetime>> ResourceLifetimes(const std::vector<PassDescription>& passes,
                                                       const std::vector<uint32_t>& order)
{
    uint32_t largest = 0u;
    for (const PassDescription& pass : passes)
        for (const ResourceUse& use : pass.uses)
            largest = std::max(largest, use.resource);
    std::vector<std::optional<Lifetime>> lifetimes(largest + 1u);
    for (uint32_t position = 0; position < order.size(); ++position)    // positions in the order, not pass indices
        for (const ResourceUse& use : passes[order[position]].uses)
        {
            std::optional<Lifetime>& lifetime = lifetimes[use.resource];
            if (!lifetime)
                lifetime = Lifetime{position, position};
            else
                lifetime->last = position;
        }
    return lifetimes;
}

std::vector<std::optional<uint32_t>> AssignMemorySlots(const std::vector<std::optional<Lifetime>>& lifetimes)
{
    std::vector<uint32_t> resources;
    for (uint32_t r = 0; r < lifetimes.size(); ++r)
        if (lifetimes[r])
            resources.push_back(r);
    std::stable_sort(resources.begin(), resources.end(),        // by first use; by id for a tie
                     [&](uint32_t a, uint32_t b) { return lifetimes[a]->first < lifetimes[b]->first; });
    std::vector<std::optional<uint32_t>> slotOf(lifetimes.size());
    std::vector<std::vector<uint32_t>> slots;                    // the resources in each slot
    for (uint32_t r : resources)
    {
        uint32_t slot = 0u;
        for (; slot < slots.size(); ++slot)                      // the lowest slot it fits
        {
            bool fits = true;
            for (uint32_t other : slots[slot])
                fits = fits && CanAlias(*lifetimes[r], *lifetimes[other]);
            if (fits)
                break;
        }
        if (slot == slots.size())
            slots.emplace_back();                                // none: a new one
        slots[slot].push_back(r);
        slotOf[r] = slot;
    }
    return slotOf;
}

//@@ step 7
StageAccess StageAccessFor(Usage usage) noexcept
{
    switch (usage)
    {
    case Usage::ColourAttachment:                                // loaded, blended onto, stored
        return {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    case Usage::DepthAttachment:                                 // tested at both stages; the store at the late one
        return {VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    case Usage::SampledTexture:
        return {VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    case Usage::StorageRead:
        return {VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_IMAGE_LAYOUT_GENERAL};
    case Usage::StorageWrite:
        return {VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_IMAGE_LAYOUT_GENERAL};
    case Usage::TransferSource:
        return {VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL};
    case Usage::TransferDest:
        return {VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL};
    case Usage::Present:                                         // a real stage, inside the signal; no access
        return {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 0u, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR};
    }
    return {};
}
//@@ end

//@@ step 8
bool NeedsBarrier(Usage before, Usage after) noexcept
{
    const StageAccess a = StageAccessFor(before);
    const StageAccess b = StageAccessFor(after);
    const bool writes = ((a.access | b.access) & kWriteAccesses) != 0u;
    return writes || a.layout != b.layout;                       // a write on either side, or a change of layout
}
//@@ end

//@@ step 9
std::optional<Barrier> BarrierFor(Usage before, Usage after) noexcept
{
    if (!NeedsBarrier(before, after))
        return std::nullopt;                                     // none, said in the type
    const StageAccess a = StageAccessFor(before);
    const StageAccess b = StageAccessFor(after);
    return Barrier{a.stage, a.access & kWriteAccesses, b.stage, b.access, a.layout, b.layout};   // a read: nothing to make available
}
//@@ end

//@@ step 10
namespace
{
bool StageCovers(VkPipelineStageFlags2 wide, VkPipelineStageFlags2 need) noexcept
{
    if ((wide & VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT) != 0u)
        return true;                                             // a bit of its own, not the others ORed together
    if ((wide & VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT) != 0u)     // the graphics stages the table gives
        need &= ~(VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
                  VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);
    if ((wide & VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT) != 0u)
        need &= ~VK_PIPELINE_STAGE_2_COPY_BIT;
    return (wide & need) == need;
}

bool AccessCovers(VkAccessFlags2 wide, VkAccessFlags2 need) noexcept
{
    if ((wide & VK_ACCESS_2_MEMORY_READ_BIT) != 0u)
        need &= ~kReadAccesses;                                  // every read: none left to look for
    if ((wide & VK_ACCESS_2_MEMORY_WRITE_BIT) != 0u)
        need &= ~kWriteAccesses;
    if ((wide & VK_ACCESS_2_SHADER_READ_BIT) != 0u)              // the shader reads the table gives
        need &= ~(VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
    if ((wide & VK_ACCESS_2_SHADER_WRITE_BIT) != 0u)
        need &= ~VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
    return (wide & need) == need;
}
} // namespace

bool BarrierIsOverbroad(const Barrier& proposed, const Barrier& required) noexcept
{
    const bool covers = StageCovers(proposed.srcStage, required.srcStage) &&
                        StageCovers(proposed.dstStage, required.dstStage) &&
                        AccessCovers(proposed.srcAccess, required.srcAccess) &&
                        AccessCovers(proposed.dstAccess, required.dstAccess);
    const bool differs = proposed.srcStage != required.srcStage || proposed.dstStage != required.dstStage ||
                         proposed.srcAccess != required.srcAccess || proposed.dstAccess != required.dstAccess;
    return covers && differs;                                    // more than required, and nothing missing
}
//@@ end
} // namespace FRG::FrameGraph
