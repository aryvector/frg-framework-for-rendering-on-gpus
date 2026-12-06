// fixit 65a - "A forward frame, and the passes it needs." Run it, read what it reports, and fix Frame.hpp; leave
// main.cpp as it is.
// main.cpp asks your Lesson 65 PassesNeeded which of the colleague's passes the frame needs for its picture, and your
// TopologicalOrder for an order. Every pass contributes to what ends up on screen, so it passes when all four are
// needed and the order is valid.
#include "Frame.hpp"

#include <cstdio>
#include <vector>

int main()
{
    const std::vector<FRG::FrameGraph::PassDescription> passes = frame::ForwardFrame();
    const std::vector<bool> needed = FRG::FrameGraph::PassesNeeded(passes, {frame::Final});
    bool all = needed.size() == passes.size();
    for (size_t i = 0; i < passes.size() && i < needed.size(); ++i)
    {
        std::printf("%-14s %s\n", passes[i].name.c_str(), needed[i] ? "needed" : "NOT needed: it would not run");
        all = all && needed[i];
    }
    const std::vector<uint32_t> order = FRG::FrameGraph::TopologicalOrder(passes);
    const bool valid = FRG::FrameGraph::OrderIsValid(passes, order);
    std::printf("TopologicalOrder: %s\n", valid ? "valid" : "not valid");
    if (all && valid) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %s%s%s\n", all ? "" : "a pass that draws what is on screen is not needed",
                !all && !valid ? "; " : "", valid ? "" : "the order is not valid");
    return 1;
}
