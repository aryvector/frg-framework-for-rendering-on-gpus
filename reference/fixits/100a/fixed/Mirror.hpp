// A colleague's mirror test, for Lesson 100's front faces: whether an object's transform mirrors it, so that its front
// face must be turned round before it is drawn with back faces culled. Transforms are column-major 4 x 4 matrices:
// element (row r, column c) is m[c * 4 + r].
#pragma once

#include <array>

namespace colleague
{

// Whether `m` mirrors: the determinant of its upper 3 x 3 is negative.
inline bool Mirrors(const std::array<float, 16>& m)
{
    const float a = m[0], b = m[4], c = m[8];
    const float d = m[1], e = m[5], f = m[9];
    const float g = m[2], h = m[6], i = m[10];
    return a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g) < 0.0f;
}

} // namespace colleague
