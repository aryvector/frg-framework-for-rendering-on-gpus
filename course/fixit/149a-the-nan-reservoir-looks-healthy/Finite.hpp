// A colleague's test for one number of a reservoir, the first of Lesson 149's five rules: is it finite, neither NaN nor
// infinite? Their ValidateReservoirs counts a reservoir notFinite when its W or its weight sum fails this test.
#pragma once

#include <limits>

namespace colleague
{

// Whether x is finite: not past the largest float, either way.
inline bool Finite(float x)
{
    const float largest = std::numeric_limits<float>::max();
    return !(x > largest || x < -largest);
}

} // namespace colleague
