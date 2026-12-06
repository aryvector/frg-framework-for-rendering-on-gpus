// A colleague's CPU copy of Lesson 120's camera, for a test that predicts which way each pixel's ray points: one ray
// through each pixel's centre, a 60-degree field of view, the camera looking down -z. The top row's rays point down.
#pragma once

#include <cmath>

namespace colleague
{

struct Dir { float x, y, z; };

// The direction of the ray through launch pixel (x, y) of a frame width x height, normalised.
inline Dir RayDirection(int x, int y, int width, int height)
{
    const float px = (float(x) + 0.5f) / float(width) * 2.f - 1.f;
    const float py = (float(y) + 0.5f) / float(height) * 2.f - 1.f;
    const float k = 0.57735027f;                                // tan(30 degrees)
    const Dir d{px * k, -py * k, -1.f};                         // launch y runs down, world y up
    const float n = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    return {d.x / n, d.y / n, d.z / n};
}

} // namespace colleague
