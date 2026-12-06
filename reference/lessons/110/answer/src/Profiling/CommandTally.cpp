#include "Pch.hpp"   // the standard library, for this module (frg/src/Profiling/Pch.hpp)
#include <Profiling/CommandTally.hpp>



namespace FRG::Profiling
{

//@@ step 7
CommandTally Tally(const std::vector<RecordedCmd>& cmds) noexcept
{
    CommandTally t;
    for (const RecordedCmd& c : cmds)
    {
        ++t.commands;
        switch (c.op)
        {
            case CmdOp::BindPipeline: ++t.pipelineBinds; break;
            case CmdOp::BindDescriptors: ++t.descriptorBinds; break;
            case CmdOp::PushConstants: t.pushConstantBytes += c.arg; break;   // bytes, not calls
            case CmdOp::Draw: ++t.draws; break;
            case CmdOp::Dispatch: ++t.dispatches; break;
            case CmdOp::DrawIndirect: ++t.indirectDraws; break;               // calls; arg is the draws in each
        }
    }
    return t;
}
//@@ end

//@@ step 8
std::vector<RecordedCmd> RecordCpuDriven(const std::vector<ObjectDraw>& visible, uint32_t pushBytes)
{
    std::vector<RecordedCmd> cmds;
    bool anyBound = false;                                       // nothing is bound before the first object
    uint32_t bound = 0u;
    for (const ObjectDraw& o : visible)
    {
        if (!anyBound || o.material != bound)
        {
            cmds.push_back({CmdOp::BindPipeline, o.material});
            cmds.push_back({CmdOp::BindDescriptors, o.material});
            bound = o.material;
            anyBound = true;
        }
        cmds.push_back({CmdOp::PushConstants, pushBytes});
        cmds.push_back({CmdOp::Draw, 1u});
    }
    return cmds;
}

std::vector<ObjectDraw> SortForState(std::vector<ObjectDraw> objects)
{
    std::stable_sort(objects.begin(), objects.end(), [](const ObjectDraw& a, const ObjectDraw& b) {
        return a.material != b.material ? a.material < b.material : a.mesh < b.mesh;
    });
    return objects;
}
//@@ end

//@@ step 9
std::vector<RecordedCmd> RecordGpuDriven(uint32_t materialCount, uint32_t meshCount)
{
    std::vector<RecordedCmd> cmds{{CmdOp::BindPipeline, UINT32_MAX}, {CmdOp::BindDescriptors, UINT32_MAX}, {CmdOp::Dispatch, 1u}};
    for (uint32_t m = 0; m < materialCount; ++m)
    {
        cmds.push_back({CmdOp::BindPipeline, m});
        cmds.push_back({CmdOp::BindDescriptors, m});
        cmds.push_back({CmdOp::DrawIndirect, meshCount});
    }
    return cmds;
}
//@@ end

} // namespace FRG::Profiling
