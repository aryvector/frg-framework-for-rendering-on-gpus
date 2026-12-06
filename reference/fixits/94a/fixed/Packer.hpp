// A colleague's memory packer for render targets: "the engine's PlanAliases, without the sort, since our frames list
// their targets in pass order anyway, and a slot is free again as soon as its last pass comes". It saves more memory
// than the engine's plan.
#pragma once

#include <FrameGraph/RenderTargets.hpp>

#include <algorithm>
#include <cstdint>
#include <vector>

namespace colleague
{

inline FRG::FrameGraph::AliasPlan Pack(const std::vector<FRG::FrameGraph::TargetLifetime>& targets)
{
    FRG::FrameGraph::AliasPlan plan;
    std::vector<uint32_t> busyUntil;   // per slot: its last occupant's last pass
    std::vector<bool> own;             // per slot: held for good by a target that loads its contents
    for (const FRG::FrameGraph::TargetLifetime& t : targets)
    {
        size_t slot = busyUntil.size();
        if (!t.loadsPreviousContents)
            for (size_t s = 0; s < busyUntil.size() && slot == busyUntil.size(); ++s)
                if (!own[s] && busyUntil[s] < t.firstPass) slot = s;   // free after its last pass: in it, both are live
        if (slot == busyUntil.size())
        {
            busyUntil.push_back(0u);
            own.push_back(t.loadsPreviousContents);
            plan.slotBytes.push_back(0u);
        }
        busyUntil[slot] = t.lastPass;
        plan.slotBytes[slot] = std::max(plan.slotBytes[slot], t.bytes);
        plan.slotOf.push_back(uint32_t(slot));
    }
    for (const VkDeviceSize bytes : plan.slotBytes) plan.totalBytes += bytes;
    return plan;
}

} // namespace colleague
