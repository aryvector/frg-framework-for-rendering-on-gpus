// A colleague's model of overestimating rasterization, for checking a GPU's pixels against, as Lesson 104's
// OverestimateCovers does: whether a triangle touches a pixel's square, edges and corners included. By separating axes:
// the square's two axes, then the normals of the triangle's three edges.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

namespace colleague
{

// Whether the triangle's corners and the square's, projected on (ax, ay), are apart.
inline bool Apart(const std::array<double, 6>& v, double x0, double y0, double x1, double y1, double ax, double ay)
{
    double tmin = 1e300, tmax = -1e300;
    for (int k = 0; k < 3; ++k)
    {
        const double p = v[2 * k] * ax + v[2 * k + 1] * ay;
        tmin = std::min(tmin, p);
        tmax = std::max(tmax, p);
    }
    const double c[4] = {x0 * ax + y0 * ay, x1 * ax + y0 * ay, x0 * ax + y1 * ay, x1 * ax + y1 * ay};
    const double smin = *std::min_element(c, c + 4), smax = *std::max_element(c, c + 4);
    return tmax < smin || smax < tmin;   // a gap, not a touch
}

// Whether triangle v touches pixel (x, y).
inline bool Touches(const std::array<double, 6>& v, uint32_t x, uint32_t y)
{
    const double x0 = x, y0 = y, x1 = x + 1.0, y1 = y + 1.0;
    if (Apart(v, x0, y0, x1, y1, 1.0, 0.0) || Apart(v, x0, y0, x1, y1, 0.0, 1.0)) return false;
    for (int e = 0; e < 3; ++e)
    {
        const double ex = v[(2 * e + 2) % 6] - v[2 * e], ey = v[(2 * e + 3) % 6] - v[2 * e + 1];
        if (Apart(v, x0, y0, x1, y1, -ey, ex)) return false;
    }
    return true;
}

} // namespace colleague
