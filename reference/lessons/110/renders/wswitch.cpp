// Lesson 110, Step 7's hint: Tally with the case for DrawIndirect left out and no default. What does the compiler say?
#include <Profiling/CommandTally.hpp>

namespace FRG::Profiling
{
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
            case CmdOp::PushConstants: t.pushConstantBytes += c.arg; break;
            case CmdOp::Draw: ++t.draws; break;
            case CmdOp::Dispatch: ++t.dispatches; break;
        }
    }
    return t;
}
} // namespace FRG::Profiling
