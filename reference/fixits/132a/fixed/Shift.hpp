// A colleague's CPU copy of Lesson 132's Hanika shift: a point on a flat triangle moved towards the round surface its
// vertex normals describe. For each vertex, the point is lifted onto that vertex's tangent plane if it lies below it;
// the three lifted points are blended by the barycentrics. The colleague's leaves the point where it was, on the facet
// (Lesson 132, Step 2).
#pragma once

#include <algorithm>
#include <array>

namespace colleague
{

using Vec3 = std::array<float, 3>;

inline float Dot(Vec3 a, Vec3 b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

// p on the triangle A, B, C, at barycentrics w0, w1, w2; nA, nB, nC the vertex normals.
inline Vec3 Shift(Vec3 p, Vec3 A, Vec3 B, Vec3 C, Vec3 nA, Vec3 nB, Vec3 nC, float w0, float w1, float w2)
{
    const Vec3 corner[3] = {A, B, C}, normal[3] = {nA, nB, nC};
    const float w[3] = {w0, w1, w2};
    Vec3 out{0.0f, 0.0f, 0.0f};
    for (int v = 0; v < 3; ++v)
    {
        Vec3 t{p[0] - corner[v][0], p[1] - corner[v][1], p[2] - corner[v][2]};      // from the vertex to p
        const float below = std::min(Dot(t, normal[v]), 0.0f);                       // how far p is below the plane, as a negative
        for (int k = 0; k < 3; ++k) t[k] -= below * normal[v][k];
        for (int k = 0; k < 3; ++k) out[k] += w[v] * (corner[v][k] + t[k]);
    }
    return out;
}

} // namespace colleague
