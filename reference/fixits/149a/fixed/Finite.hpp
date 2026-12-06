// A colleague's test for one number of a reservoir, the first of Lesson 149's five rules: is it finite, neither NaN nor
// infinite? Their ValidateReservoirs counts a reservoir notFinite when its W or its weight sum fails this test.
#pragma once

#include <cmath>

namespace colleague
{

// Whether x is finite: std::isfinite, because NaN compares false with everything, so no comparison can catch it.
inline bool Finite(float x) { return std::isfinite(x); }

} // namespace colleague
