// A colleague's barrier plan for one top-level structure, rebuilt each frame and read by ray queries from a fragment
// pass and a compute pass, as Lesson 128 plans it: one barrier after a build, shared by the queries after it; and,
// before each rebuild, one that waits for the build before it and for every query since. In a frame of a fragment
// query then a compute query, the second build does not wait for the fragment query (Lesson 128, Step 4).
#pragma once

#include <cstdint>
#include <vector>

namespace colleague
{

enum Stage : uint32_t { kBuild = 1u, kFragment = 2u, kCompute = 4u };     // pipeline stages, one bit each

enum class Step { Build, FragmentQuery, ComputeQuery };

// A barrier recorded immediately before step `before`: the stages it waits for, and the stages that wait.
struct Barrier
{
    uint32_t before = 0u;
    uint32_t waitsFor = 0u;
    uint32_t blocks = 0u;
};

inline uint32_t StageOf(Step step)
{
    return step == Step::Build ? kBuild : step == Step::FragmentQuery ? kFragment : kCompute;
}

// The barriers the steps need, in step order.
inline std::vector<Barrier> PlanTopLevel(const std::vector<Step>& steps)
{
    std::vector<Barrier> barriers;
    int lastBuild = -1;              // the step that last wrote the top level; -1 for none yet
    uint32_t readStages = 0u;        // the stages that read it since that build
    for (uint32_t i = 0; i < steps.size(); ++i)
    {
        if (steps[i] == Step::Build)
        {
            if (lastBuild >= 0 || readStages)                   // a rewrite: wait for the build before, and the reads since
                barriers.push_back({i, readStages | (lastBuild >= 0 ? uint32_t(kBuild) : 0u), kBuild});
            lastBuild = int(i);
            readStages = 0u;
            continue;
        }
        if (lastBuild < 0) continue;                             // nothing built yet: nothing to wait for
        Barrier* since = nullptr;                                // the latest barrier since the build, up to this step
        for (Barrier& b : barriers)
            if (int(b.before) > lastBuild && b.before <= i) since = &b;
        if (!since)
        {
            barriers.push_back({i, 0u, 0u});
            since = &barriers.back();
        }
        since->waitsFor |= kBuild;
        since->blocks |= StageOf(steps[i]);
        readStages |= StageOf(steps[i]);                         // every query's stage since the build, for the next to wait for
    }
    return barriers;
}

} // namespace colleague
