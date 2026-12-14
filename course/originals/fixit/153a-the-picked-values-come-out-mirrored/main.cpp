// fixit 153a - "The picked values come out mirrored." Run it, read what it reports, and fix Layout.hpp; leave main.cpp as
// it is. main.cpp multiplies a 4 x 4 matrix A, element (r, c) = 10 r + c, stored row-major, by a B whose column c picks
// A's value c: B is the identity. C must equal A exactly, element by element.
#include "Layout.hpp"

#include <cstdio>

int main()
{
    const int n = 4;
    std::vector<float> a(n * n), b(n * n, 0.0f);
    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c) a[size_t(r) * n + c] = float(10 * r + c);
    for (int k = 0; k < n; ++k) b[size_t(k) * n + k] = 1.0f;                  // column k picks value k
    const std::vector<float> c = colleague::Multiply(a, b, n);
    int wrong = 0;
    for (int r = 0; r < n; ++r)
    {
        std::printf("row %d of C:", r);
        bool rowRight = true;
        for (int col = 0; col < n; ++col)
        {
            std::printf(" %4.0f", double(c[size_t(r) * n + col]));
            if (c[size_t(r) * n + col] != a[size_t(r) * n + col]) { rowRight = false; ++wrong; }
        }
        std::printf("   A's row: %2.0f %2.0f %2.0f %2.0f%s\n", double(a[size_t(r) * n]), double(a[size_t(r) * n + 1]),
                    double(a[size_t(r) * n + 2]), double(a[size_t(r) * n + 3]), rowRight ? "" : "  <- wrong");
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 16 values wrong\n", wrong);
    return 1;
}
