// A colleague's CPU copy of Lesson 135's two estimators: a matte floor, albedo 0.75, under a sky whose radiance is
// cos(theta). One sample is f x L_i x cos(theta) / pdf for a direction chosen at random; the average of many is the
// light the floor sends up, 0.5 exactly. Here the "random" draws are evenly spaced, so the answer comes out the same
// every run.
#pragma once

#include <cmath>

namespace colleague
{

constexpr double kPi = 3.14159265358979323846;
constexpr double kAlbedo = 0.75;

// The average of n samples. Uniform directions: cos(theta) uniform in [0, 1). Cosine-weighted: cos(theta) is the
// square root of a uniform draw, more directions near the normal.
inline double Estimate(int n, bool cosineWeighted)
{
    const double f = kAlbedo / kPi;                       // the BRDF of a matte floor
    double sum = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const double u = (i + 0.5) / n;                   // the draw
        const double cosTheta = cosineWeighted ? std::sqrt(u) : u;
        const double incoming = cosTheta;                 // the sky's radiance along that direction
        // How likely the direction was: the uniform one is spread over the hemisphere, 2 pi of solid angle.
        const double pdf = cosineWeighted ? cosTheta / kPi : 1.0 / (2.0 * kPi);
        sum += f * incoming * cosTheta / pdf;
    }
    return sum / n;
}

} // namespace colleague
