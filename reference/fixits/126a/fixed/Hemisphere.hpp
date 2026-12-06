// A colleague's CPU copy of Lesson 126's occlusion directions, cosine-weighted around the normal +z, for a test that
// predicts which rays reach the arrow. A ray query's tmin and tmax are distances along the direction as given, in
// units of its length: a direction shorter than 1 makes a ray shorter than the radius. The colleague's rays stop short.
#pragma once

#include <cmath>

namespace colleague
{

struct Vec3 { float x, y, z; };

// The direction for the two numbers u, v in [0, 1): r = sqrt(u) out from the normal, at the angle 2 pi v.
inline Vec3 Direction(float u, float v)
{
    const float r = std::sqrt(u), phi = 6.2831853f * v;
    return {r * std::cos(phi), r * std::sin(phi), std::sqrt(1.f - u)};   // r squared plus z squared is 1
}

} // namespace colleague
