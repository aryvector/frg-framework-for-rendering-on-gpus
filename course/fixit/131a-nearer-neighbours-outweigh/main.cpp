// fixit 131a - "The nearer neighbours outweigh the pixel itself." Run it, read what it reports, and fix Weight.hpp;
// leave main.cpp as it is. main.cpp asks the colleague's Weight for the neighbours of one pixel along a row of floor
// seen at an angle, its depth 2.0 and 1% more each pixel to the right, and passes when no neighbour counts more than
// the pixel itself and the two at the same distance either side count alike.
#include "Weight.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    const float sigma = 2.0f, depthK = 2.0f;
    int wrong = 0;
    const float self = colleague::Weight(0, 0, sigma, 0u, 0u, depthK, depthK);
    std::printf("the pixel itself: %.3f\n", self);
    for (int dx = 1; dx <= 4; ++dx)
    {
        const float right = colleague::Weight(dx, 0, sigma, 0u, 0u, depthK * (1.0f + 0.01f * float(dx)), depthK);
        const float left = colleague::Weight(-dx, 0, sigma, 0u, 0u, depthK * (1.0f - 0.01f * float(dx)), depthK);
        std::printf("%d to the left, nearer: %.3f; %d to the right, further: %.3f\n", dx, left, dx, right);
        // More than the pixel by more than float rounding: 4 to the left, the colleague's weight is 1.000001.
        if (left > self * 1.0001f || right > self * 1.0001f) { std::printf("  a neighbour counts more than the pixel itself\n"); ++wrong; }
        if (std::fabs(left - right) > 0.01f * self) { std::printf("  nearer and further, the same step, count differently\n"); ++wrong; }
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the weights are not the filter's\n", wrong);
    return 1;
}
