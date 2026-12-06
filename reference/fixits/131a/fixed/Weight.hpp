// A colleague's CPU copy of Lesson 131's edge-aware weight: how much neighbour j counts in pixel k's average, a
// Gaussian of the distance, 0 for another surface, and a fall with the depth difference, as Lesson 131's filter weighs them.
// On a floor seen at an angle, the neighbours nearer the camera counted more than the pixel itself: that was the bug.
// Lesson 131, Step 2, gives the weight as it should be.
#pragma once

#include <cmath>
#include <cstdint>

namespace colleague
{

// dx, dy: where j is from k, in pixels; sigma: the Gaussian's width; idJ, idK: which surface; depthJ, depthK: along the
// camera ray.
inline float Weight(int dx, int dy, float sigma, uint32_t idJ, uint32_t idK, float depthJ, float depthK)
{
    float w = std::exp(-float(dx * dx + dy * dy) / (2.0f * sigma * sigma));
    if (idJ != idK) return 0.0f;                                         // another surface
    w *= std::exp(-std::fabs(depthJ - depthK) / (0.02f * depthK));     // a depth step, either way
    return w;
}

} // namespace colleague
