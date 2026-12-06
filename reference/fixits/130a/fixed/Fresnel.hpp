// A colleague's CPU copy of Lesson 130's Fresnel: how much of what a reflection ray sees shows on a polished floor,
// Schlick's approximation with F0 = 0.3, F = F0 + (1 - F0) * (1 - cos)^5. Looking down at the floor it should be about
// a third, and rise towards 1 at grazing angles; the colleague's is 1 everywhere (Lesson 130, Step 2).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace colleague
{

using Vec3 = std::array<float, 3>;

inline float Dot(Vec3 a, Vec3 b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

// dir: the camera ray's direction, towards the floor; n: the floor's normal, up.
inline float Fresnel(Vec3 dir, Vec3 n)
{
    const float cosine = std::max(-Dot(dir, n), 0.0f);               // the way back to the camera, -dir, against n
    return 0.3f + 0.7f * std::pow(1.0f - cosine, 5.0f);
}

} // namespace colleague
