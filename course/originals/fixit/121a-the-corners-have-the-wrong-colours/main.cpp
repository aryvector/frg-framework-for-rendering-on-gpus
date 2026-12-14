// fixit 121a - "The corners have the wrong colours." Run it, read what it reports, and fix Weights.hpp; leave main.cpp as
// it is. main.cpp asks the colleague's FromHit about the three corners of a triangle, where Vulkan reports
// (0, 0) at vertex 0, (1, 0) at vertex 1 and (0, 1) at vertex 2, and passes when each corner's own weight is 1.
#include "Weights.hpp"

#include <cstdio>

int main()
{
    const float at[3][2] = {{0.f, 0.f}, {1.f, 0.f}, {0.f, 1.f}};
    int wrong = 0;
    for (int k = 0; k < 3; ++k)
    {
        const colleague::Weights w = colleague::FromHit(at[k][0], at[k][1]);
        const float own = k == 0 ? w.v0 : (k == 1 ? w.v1 : w.v2);
        std::printf("vertex %d, bary (%.0f, %.0f): weights %.0f %.0f %.0f; its own: %.0f\n", k, at[k][0], at[k][1], w.v0, w.v1, w.v2, own);
        wrong += own != 1.f;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d corners are not their own vertex's\n", wrong);
    return 1;
}
