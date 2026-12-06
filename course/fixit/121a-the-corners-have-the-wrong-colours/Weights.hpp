// A colleague's CPU copy of Lesson 121's closest-hit colour, for a test that predicts a pixel from the hit attributes:
// the two barycentrics Vulkan reports, the weights of vertices 1 and 2, made into three, one a vertex. Every corner of
// every triangle comes out in another corner's colour.
#pragma once

namespace colleague
{

struct Weights { float v0, v1, v2; };

// The weights of vertices 0, 1 and 2 at a hit, from the two Vulkan reports.
inline Weights FromHit(float baryX, float baryY)
{
    return {baryX, baryY, 1.f - baryX - baryY};
}

} // namespace colleague
