// fixit 96a - "The far floor is too sharp." Run it, read what it reports, and fix Level.hpp; leave main.cpp as it is.
// main.cpp asks the colleague's Level for the level of Lesson 96's 64 x 64 checker, 7 levels, at five pixels of a floor
// seen from above, against the level Vulkan's sampler takes: log2 of the larger rate in texels, held to 0 and 6. It passes
// when every one agrees within a hundredth of a level.
#include "Level.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    struct Case { const char* where; colleague::Rate ddx, ddy; float want; };
    // On a floor seen from above, a pixel down goes further into the distance than a pixel right goes across.
    const Case cases[] = {{"near, in the middle", {1.0f / 64.0f, 0.0f}, {0.0f, 2.0f / 64.0f}, 1.0f},
                          {"halfway back", {2.0f / 64.0f, 0.0f}, {0.0f, 8.0f / 64.0f}, 3.0f},
                          {"far back", {4.0f / 64.0f, 0.0f}, {0.0f, 32.0f / 64.0f}, 5.0f},
                          {"at the horizon", {8.0f / 64.0f, 0.0f}, {0.0f, 512.0f / 64.0f}, 6.0f},
                          {"near, both one texel", {1.0f / 64.0f, 0.0f}, {0.0f, 1.0f / 64.0f}, 0.0f}};
    int wrong = 0;
    for (const Case& c : cases)
    {
        const float got = colleague::Level(c.ddx, c.ddy, 64.0f, 7.0f);
        const bool ok = std::abs(got - c.want) < 0.01f;
        wrong += ok ? 0 : 1;
        std::printf("%-22s level %.2f, the sampler's %.2f%s\n", c.where, got, c.want, ok ? "" : "   <- wrong");
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 5 levels wrong\n", wrong);
    return 1;
}
