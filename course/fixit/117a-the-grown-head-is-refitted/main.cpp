// fixit 117a - "The grown head is refitted." Run it, read what it reports, and fix Mode.hpp; leave main.cpp as it is.
// main.cpp asks the colleague's ModeFor about App A's sixteen frames (80 seeds, then 80 more every second frame, up to
// 640) and keeps what the bottom level holds: a build holds the frame's seeds; a refit keeps the triangles of the last
// build. It passes when every frame's structure holds that frame's seeds and every frame that could refit does.
#include "Mode.hpp"

#include <algorithm>
#include <cstdio>

int main()
{
    uint32_t builtSeeds = 0u;   // the colleague's memory of the last build
    uint32_t held = 0u;         // the seeds whose triangles the bottom level holds
    int missing = 0, wasted = 0;
    std::printf("frame  seeds  mode    the structure holds\n");
    for (uint64_t frame = 0u; frame < 16u; ++frame)
    {
        const uint32_t seeds = 80u * static_cast<uint32_t>(std::min<uint64_t>(frame / 2u + 1u, 8u));
        const uint32_t before = held;
        const colleague::Mode mode = colleague::ModeFor(seeds, builtSeeds);
        const bool build = mode == colleague::Mode::Build;
        if (build) held = seeds;  // a refit keeps the triangles of the last build
        std::printf("%5llu  %5u  %-6s  %u seeds\n", (unsigned long long)frame, seeds, build ? "BUILD" : "UPDATE", held);
        if (held != seeds) ++missing;
        if (build && before == seeds) ++wasted;
    }
    std::printf("frames whose structure lacks seeds the frame has: %d\n", missing);
    std::printf("frames rebuilt with the same seeds as the last build: %d\n", wasted);
    if (missing == 0 && wasted == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL\n");
    return 1;
}
