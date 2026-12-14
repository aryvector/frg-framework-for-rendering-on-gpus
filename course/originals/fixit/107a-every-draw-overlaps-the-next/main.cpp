// fixit 107a - "Every draw overlaps the next." Run it, read what it reports, and fix Overlap.hpp; leave main.cpp as it
// is. main.cpp takes the three commands Lesson 93's generation made, which sit side by side in the instance list,
// triangles in slots 0 to 9, quads in 10 to 20, diamonds in 21 to 31, and one pair that does share slots, and asks the
// colleague's Overlap of each pair. It passes when it answers as the slots do.
#include "Overlap.hpp"

#include <cstdio>

int main()
{
    using colleague::Command;
    struct Pair { const char* what; Command a, b; bool shares; };
    const Pair pairs[4] = {
        {"triangles and quads", {10u, 0u}, {11u, 10u}, false},
        {"quads and diamonds", {11u, 10u}, {11u, 21u}, false},
        {"triangles and diamonds", {10u, 0u}, {11u, 21u}, false},
        {"two commands over slots 5 and 6", {3u, 4u}, {2u, 5u}, true},
    };
    int wrong = 0;
    for (const Pair& p : pairs)
    {
        const bool got = colleague::Overlap(p.a, p.b);
        std::printf("%-32s slots %2u to %2u and %2u to %2u: %s%s\n", p.what, p.a.firstInstance, p.a.firstInstance + p.a.instanceCount - 1u,
                    p.b.firstInstance, p.b.firstInstance + p.b.instanceCount - 1u, got ? "overlap" : "apart",
                    got == p.shares ? "" : "   <- wrong");
        wrong += got == p.shares ? 0 : 1;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 4 pairs answered wrongly\n", wrong);
    return 1;
}
