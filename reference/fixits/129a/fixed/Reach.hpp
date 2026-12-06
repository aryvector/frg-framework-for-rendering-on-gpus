// A colleague's check of how far a scene may reach before the shadow-ray offset swallows a contact shadow, as Lesson 129
// works it out: the offset moves a coordinate 256 float steps along the normal, and Reach(gap) is the largest power of
// two under which every coordinate moves less than the gap. For a gap of 0.1 it says 4,096; but just under 4,096 the
// offset moves a coordinate further than 0.1 (Lesson 129, Step 5).
#pragma once

#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>

namespace colleague
{

// How far 256 float steps move a coordinate of this magnitude, away from zero.
inline float Lift(float magnitude)
{
    const float m = std::fabs(magnitude);
    return std::bit_cast<float>(std::bit_cast<int32_t>(m) + 256) - m;   // the steps themselves, across a power of two too
}

// The largest power of two, from 1/32, under which every coordinate lifts less than the gap: the lift only grows, so
// under a power of two it is largest just under it.
inline float Reach(float gap)
{
    float p = 1.0f / 32.0f;
    while (p < 1e30f && Lift(std::nextafter(2.0f * p, 0.0f)) < gap) p *= 2.0f;
    return p;
}

} // namespace colleague
