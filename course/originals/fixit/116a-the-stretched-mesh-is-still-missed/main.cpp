// fixit 116a - "The stretched mesh is still missed." Run it, read what it reports, and fix Plan.hpp; leave main.cpp as
// it is. main.cpp asks the colleague's PlanUpdates about three frames, and compares each plan with the one Lesson 116
// measured to work. It passes when all three agree.
#include "Plan.hpp"

#include <cstdio>

int main()
{
    struct Frame { const char* what; bool changed, moved; std::vector<std::string> want; };
    const Frame frames[3] = {{"a mesh stretched", true, false, {"refit the BLAS", "update the TLAS"}},
                             {"an instance moved", false, true, {"update the TLAS"}},
                             {"both", true, true, {"refit the BLAS", "update the TLAS"}}};
    int wrong = 0;
    for (const Frame& f : frames)
    {
        const std::vector<std::string> got = colleague::PlanUpdates(f.changed, f.moved);
        std::string a, b;
        for (const auto& s : got) a += (a.empty() ? "" : ", ") + s;
        for (const auto& s : f.want) b += (b.empty() ? "" : ", ") + s;
        std::printf("%-18s the colleague: %s\n%-18s wanted:        %s\n", f.what, a.empty() ? "nothing" : a.c_str(), "", b.c_str());
        wrong += got != f.want;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 3 plans differ\n", wrong);
    return 1;
}
