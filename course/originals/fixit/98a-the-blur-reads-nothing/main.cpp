// fixit 98a - "The blur reads nothing." Run it, read what it reports, and fix Culler.hpp; leave main.cpp as it is.
// main.cpp describes a frame of three passes, the blur an in-place filter that declares a read and a write of the lit
// image, and asks the colleague's Live and your Lesson 98 LivePasses which passes run. It passes when they agree.
#include "Culler.hpp"

#include <FrameGraph/FramePlan.hpp>

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

int main()
{
    using FRG::FrameGraph::Access;
    // resources: 0 the lit image, 1 the picture
    const std::vector<FRG::FrameGraph::PassDescription> passes = {
        {"light", {{0u, Access::Write}}},
        {"blur", {{0u, Access::Read}, {0u, Access::Write}}},   // in place: reads the lit image, writes it back
        {"tonemap", {{0u, Access::Read}, {1u, Access::Write}}}};
    auto names = [&](const std::vector<uint32_t>& order) {
        std::string s;
        for (uint32_t p : order) s += (s.empty() ? "" : ", ") + passes[p].name;
        return s;
    };
    const std::vector<uint32_t> theirs = colleague::Live(passes, {1u});
    const std::vector<uint32_t> mine = FRG::FrameGraph::LivePasses(passes, {1u}, {});
    std::printf("the colleague's passes: %s\n", names(theirs).c_str());
    std::printf("LivePasses:             %s\n", names(mine).c_str());
    if (theirs == mine) { std::printf("PASS\n"); return 0; }
    for (const uint32_t p : mine)   // the first pass LivePasses runs and the colleague's leaves out
        if (std::find(theirs.begin(), theirs.end(), p) == theirs.end())
        {
            std::printf("FAIL: the frame would run without '%s'\n", passes[p].name.c_str());
            return 1;
        }
    std::printf("FAIL: the colleague's passes differ from LivePasses'\n");
    return 1;
}
