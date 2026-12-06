// A colleague's matrix access for Lesson 153's product, on the CPU: matrices kept row-major, as the shaders keep A, B and
// C, one row after another, `columns` values a row.
#pragma once

#include <vector>

namespace colleague
{

// The element at (row, col) of a row-major matrix `columns` wide.
inline float At(const std::vector<float>& m, int row, int col, int columns) { return m[row * columns + col]; }   // row by row

// C = A x B, all n x n.
inline std::vector<float> Multiply(const std::vector<float>& a, const std::vector<float>& b, int n)
{
    std::vector<float> c(size_t(n) * n, 0.0f);
    for (int r = 0; r < n; ++r)
        for (int col = 0; col < n; ++col)
        {
            float sum = 0.0f;
            for (int k = 0; k < n; ++k) sum += At(a, r, k, n) * At(b, k, col, n);
            c[size_t(r) * n + col] = sum;   // stored row-major
        }
    return c;
}

} // namespace colleague
