// A colleague's CPU-driven recording, for a tool that estimates a frame's commands: "the engine's RecordCpuDriven, with
// one variable fewer: the bound material starts at 0, so a change from it is all there is to check". A frame whose first
// objects are of material 0 draws them with no pipeline bound.
#pragma once

#include <Profiling/CommandTally.hpp>

#include <cstdint>
#include <vector>

namespace colleague
{

inline std::vector<FRG::Profiling::RecordedCmd> Record(const std::vector<FRG::Profiling::ObjectDraw>& visible, uint32_t pushBytes)
{
    std::vector<FRG::Profiling::RecordedCmd> cmds;
    bool anyBound = false;                                       // nothing is bound before the first object
    uint32_t bound = 0u;
    for (const FRG::Profiling::ObjectDraw& o : visible)
    {
        if (!anyBound || o.material != bound)
        {
            cmds.push_back({FRG::Profiling::CmdOp::BindPipeline, o.material});
            cmds.push_back({FRG::Profiling::CmdOp::BindDescriptors, o.material});
            bound = o.material;
            anyBound = true;
        }
        cmds.push_back({FRG::Profiling::CmdOp::PushConstants, pushBytes});
        cmds.push_back({FRG::Profiling::CmdOp::Draw, 1u});
    }
    return cmds;
}

} // namespace colleague
