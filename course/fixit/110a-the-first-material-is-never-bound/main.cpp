// fixit 110a - "The first material is never bound." Run it, read what it reports, and fix Recorder.hpp; leave main.cpp
// as it is. main.cpp takes six visible objects, sorted, two of each of materials 0, 1 and 2, and records them with the
// colleague's Record and with your Lesson 110 RecordCpuDriven, then checks that every draw has a material bound before
// it. It passes when the two recordings agree.
#include "Recorder.hpp"

#include <Profiling/CommandTally.hpp>

#include <cstdio>
#include <vector>

int main()
{
    const std::vector<FRG::Profiling::ObjectDraw> visible = FRG::Profiling::SortForState({{0u, 0u, 0u}, {1u, 1u, 1u}, {2u, 2u, 2u}, {3u, 0u, 0u}, {4u, 1u, 1u}, {5u, 2u, 2u}});
    const std::vector<FRG::Profiling::RecordedCmd> theirs = colleague::Record(visible, 4u);
    const std::vector<FRG::Profiling::RecordedCmd> mine = FRG::Profiling::RecordCpuDriven(visible, 4u);
    const FRG::Profiling::CommandTally t = FRG::Profiling::Tally(theirs), m = FRG::Profiling::Tally(mine);
    std::printf("the colleague's recording: %u commands, %u pipeline binds\n", t.commands, t.pipelineBinds);
    std::printf("RecordCpuDriven:           %u commands, %u pipeline binds\n", m.commands, m.pipelineBinds);
    int unbound = 0;
    bool any = false;
    for (const FRG::Profiling::RecordedCmd& c : theirs)
    {
        if (c.op == FRG::Profiling::CmdOp::BindPipeline) any = true;
        if (c.op == FRG::Profiling::CmdOp::Draw && !any) ++unbound;
    }
    std::printf("draws the colleague records before any pipeline is bound: %d\n", unbound);
    if (t.commands == m.commands && t.pipelineBinds == m.pipelineBinds && unbound == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: the recordings differ\n");
    return 1;
}
