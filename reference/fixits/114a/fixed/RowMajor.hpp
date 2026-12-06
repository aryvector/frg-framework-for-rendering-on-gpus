// A colleague's conversion of a column-major 4x4 matrix, as GLSL keeps it, into the 3x4 row-major matrix an
// acceleration structure instance wants, for a tool that writes instance records. Each row of the 3x4 is the
// same row of the 4x4, so every instance sits and turns as its matrix says.
#pragma once

#include <array>

namespace colleague
{

struct RowMajor3x4 { float m[3][4]; };

inline RowMajor3x4 ToRowMajor(const std::array<float, 16>& columnMajor)
{
    RowMajor3x4 t{};
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c) t.m[r][c] = columnMajor[c * 4 + r];
    return t;
}

} // namespace colleague
