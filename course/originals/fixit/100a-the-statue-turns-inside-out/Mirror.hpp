// A colleague's mirror test, for Lesson 100's front faces: whether an object's transform mirrors it, so that its front
// face must be turned round before it is drawn with back faces culled. Transforms are column-major 4 x 4 matrices:
// element (row r, column c) is m[c * 4 + r].
#pragma once

#include <array>

namespace colleague
{

// Whether `m` mirrors: a mirror flips the sign of x.
inline bool Mirrors(const std::array<float, 16>& m)
{
    return m[0] < 0.0f;
}

} // namespace colleague
