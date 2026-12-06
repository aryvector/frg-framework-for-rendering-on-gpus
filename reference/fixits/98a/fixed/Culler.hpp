// A colleague's pass culler: "the engine's LivePasses in one loop over each pass's uses, not two". Their frame's blur, an
// in-place filter, reads an image that holds nothing.
#pragma once

#include <FrameGraph/RenderGraph.hpp>

#include <cstdint>
#include <set>
#include <vector>

namespace colleague
{

inline std::vector<uint32_t> Live(const std::vector<FRG::FrameGraph::PassDescription>& passes, const std::vector<uint32_t>& outputs)
{
    std::set<uint32_t> needed(outputs.begin(), outputs.end());
    std::vector<bool> live(passes.size(), false);
    for (size_t i = passes.size(); i-- > 0;)
    {
        bool isLive = false;
        for (const FRG::FrameGraph::ResourceUse& u : passes[i].uses)
            if (u.access != FRG::FrameGraph::Access::Read && needed.count(u.resource)) isLive = true;
        if (!isLive) continue;
        live[i] = true;
        for (const FRG::FrameGraph::ResourceUse& u : passes[i].uses)   // first what it overwrites
            if (u.access == FRG::FrameGraph::Access::Write) needed.erase(u.resource);
        for (const FRG::FrameGraph::ResourceUse& u : passes[i].uses)   // then what it reads, needed from before it
            if (u.access != FRG::FrameGraph::Access::Write) needed.insert(u.resource);
    }
    std::vector<uint32_t> order;
    for (uint32_t i = 0; i < passes.size(); ++i)
        if (live[i]) order.push_back(i);
    return order;
}

} // namespace colleague
