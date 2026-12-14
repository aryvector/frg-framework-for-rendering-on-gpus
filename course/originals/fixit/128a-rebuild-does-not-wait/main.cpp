// fixit 128a - "The rebuild does not wait for the fragment pass." Run it, read what it reports, and fix Plan.hpp; leave
// main.cpp as it is. main.cpp asks the colleague's PlanTopLevel for two frames of {build, fragment query, compute query},
// prints the plan, then checks every build after the first: each query since the build before must be waited for by a
// barrier between them.
#include "Plan.hpp"

#include <cstdio>
#include <string>

namespace
{
std::string Stages(uint32_t s)
{
    std::string out;
    const char* names[3] = {"BUILD", "FRAGMENT_SHADER", "COMPUTE_SHADER"};
    for (uint32_t k = 0; k < 3u; ++k)
        if (s & (1u << k)) out += (out.empty() ? "" : " | ") + std::string(names[k]);
    return out.empty() ? "nothing" : out;
}
const char* Name(colleague::Step s)
{
    return s == colleague::Step::Build ? "build" : s == colleague::Step::FragmentQuery ? "fragment query" : "compute query";
}
} // namespace

int main()
{
    using colleague::Step;
    const std::vector<Step> steps = {Step::Build, Step::FragmentQuery, Step::ComputeQuery,
                                     Step::Build, Step::FragmentQuery, Step::ComputeQuery};
    const std::vector<colleague::Barrier> plan = colleague::PlanTopLevel(steps);
    for (const colleague::Barrier& b : plan)
        std::printf("before step %u: waits for %s; blocks %s\n", b.before, Stages(b.waitsFor).c_str(), Stages(b.blocks).c_str());
    int missed = 0;
    int lastBuild = -1;
    for (uint32_t i = 0; i < steps.size(); ++i)
    {
        if (steps[i] != Step::Build) continue;
        for (int q = lastBuild + 1; lastBuild >= 0 && q < int(i); ++q)
        {
            const uint32_t stage = colleague::StageOf(steps[size_t(q)]);
            bool waited = false;
            for (const colleague::Barrier& b : plan)
                waited = waited || (int(b.before) > q && b.before <= i && (b.waitsFor & stage) && (b.blocks & colleague::kBuild));
            if (!waited)
            {
                std::printf("step %u (build) rewrites the top level after step %d (%s), and no barrier between them waits for %s\n",
                            i, q, Name(steps[size_t(q)]), Stages(stage).c_str());
                ++missed;
            }
        }
        lastBuild = int(i);
    }
    if (missed == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d %s read the top level before a rebuild that does not wait for %s\n", missed,
                missed == 1 ? "query" : "queries", missed == 1 ? "it" : "them");
    return 1;
}
