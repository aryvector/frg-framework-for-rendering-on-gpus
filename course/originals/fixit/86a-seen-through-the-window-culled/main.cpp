// fixit 86a - "Seen through the window, culled." Run it, read what it reports, and fix DepthPyramid.hpp; leave main.cpp
// as it is. main.cpp builds the colleague's pyramid from a 32 x 32 reverse-Z depth buffer (1 near, 0 far): a wall at
// 0.7 over texels 8 to 23, with a window of 2 x 2 texels at 15 and 16, the far plane 0 around it. Five objects are
// tested, as in Lesson 86: two behind the wall, one in front of it, one behind the window, one in the open. It passes
// when each verdict is the one the scene gives.
#include "DepthPyramid.hpp"

#include <cstdio>
#include <vector>

int main()
{
    std::vector<float> depth(32u * 32u);
    for (uint32_t y = 0; y < 32u; ++y)
        for (uint32_t x = 0; x < 32u; ++x)
        {
            const bool wall = x >= 8u && x < 24u && y >= 8u && y < 24u;
            const bool window = x >= 15u && x < 17u && y >= 15u && y < 17u;
            depth[size_t(y) * 32u + x] = (wall && !window) ? 0.7f : 0.0f;
        }
    const colleague::Pyramid p = colleague::Build(depth, 32u);
    const char* name[5] = {"A, behind the wall", "B, in front of it", "C, behind the window", "D, in the open", "E, behind the wall"};
    const colleague::Rect rect[5] = {{10, 10, 13, 13}, {10, 18, 13, 21}, {14, 14, 17, 17}, {0, 0, 3, 3}, {18, 10, 21, 13}};
    const float nearest[5] = {0.4f, 0.8f, 0.4f, 0.1f, 0.5f};
    const bool shouldCull[5] = {true, false, false, false, true};
    uint32_t wrong = 0u;
    for (uint32_t k = 0; k < 5u; ++k)
    {
        const colleague::Read read = colleague::ReadFor(p, rect[k]);
        const bool culled = colleague::Culled(nearest[k], read);
        std::printf("%-20s at %.1f: level %u, %u texels, farthest %.1f: %s%s\n", name[k], nearest[k], read.level, read.texels,
                    read.farthest, culled ? "culled" : "kept", culled == shouldCull[k] ? "" : "  (wrong)");
        wrong += culled == shouldCull[k] ? 0u : 1u;
    }
    if (wrong == 0u) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %u of 5 objects %s wrongly\n", wrong, wrong == 1u ? "is culled or kept" : "are culled or kept");
    return 1;
}
