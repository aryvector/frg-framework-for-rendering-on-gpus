// A colleague's CPU copy of Lesson 103's overlap test, for binning decals to tiles: "our meshes are wound one way, so
// the sign of the area is one multiplication we can drop". A decal on a mirrored mesh is binned to no tile at all.
#pragma once

#include <algorithm>

namespace colleague
{

struct Vec2 { float x, y; };

// Whether triangle a, b, c and the square lo to hi overlap by more than an edge or a corner.
inline bool Overlaps(Vec2 a, Vec2 b, Vec2 c, Vec2 lo, Vec2 hi)
{
    if (std::max({a.x, b.x, c.x}) <= lo.x || std::min({a.x, b.x, c.x}) >= hi.x) return false;
    if (std::max({a.y, b.y, c.y}) <= lo.y || std::min({a.y, b.y, c.y}) >= hi.y) return false;
    const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    const float s = area > 0.0f ? 1.0f : -1.0f;                 // the winding: which side of each edge is inside
    const Vec2 p[3] = {a, b, c};
    for (int k = 0; k < 3; ++k)
    {
        const Vec2 e0 = p[k], e1 = p[(k + 1) % 3];
        const Vec2 inward{s * -(e1.y - e0.y), s * (e1.x - e0.x)};
        const Vec2 q{inward.x > 0.0f ? hi.x : lo.x, inward.y > 0.0f ? hi.y : lo.y};
        if ((q.x - e0.x) * inward.x + (q.y - e0.y) * inward.y <= 0.0f) return false;
    }
    return true;
}

} // namespace colleague
