// A colleague's CPU copy of Lesson 105's sample mask, for a test that predicts the resolved frame: "the samples to keep
// are alpha times the sample count; a cast to int is all the rounding it needs". Their prediction of the fade's outer
// band is the plane, where Lesson 105's frame shows a quarter of the foliage.
#pragma once

#include <cmath>
#include <cstdint>

namespace colleague
{

// The mask of the samples to keep, of `samples`, at this alpha: the lowest n bits.
inline uint32_t MaskFor(float alpha, uint32_t samples)
{
    const uint32_t n = uint32_t(std::lround(alpha * float(samples)));   // the nearest whole number of samples
    return (1u << n) - 1u;
}

} // namespace colleague
