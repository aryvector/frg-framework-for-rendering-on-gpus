// fixit 114a - "The arrows pile up at the centre." Run it, read what it reports, and fix RowMajor.hpp; leave main.cpp
// as it is. main.cpp converts one transform, a turn of 90 degrees about z and then a move to (5, 6, 7), stored column by
// column, prints the three rows it gets next to the rows it should get, and passes when they agree.
#include "RowMajor.hpp"

#include <cstdio>

int main()
{
    const std::array<float, 16> turnAndMove = {0.f, 1.f, 0.f, 0.f,   -1.f, 0.f, 0.f, 0.f,   0.f, 0.f, 1.f, 0.f,   5.f, 6.f, 7.f, 1.f};
    const float want[3][4] = {{0.f, -1.f, 0.f, 5.f}, {1.f, 0.f, 0.f, 6.f}, {0.f, 0.f, 1.f, 7.f}};
    const colleague::RowMajor3x4 got = colleague::ToRowMajor(turnAndMove);
    bool same = true;
    for (int r = 0; r < 3; ++r)
    {
        std::printf("row %d: the colleague's %5.1f %5.1f %5.1f %5.1f   wanted %5.1f %5.1f %5.1f %5.1f\n", r, got.m[r][0], got.m[r][1],
                    got.m[r][2], got.m[r][3], want[r][0], want[r][1], want[r][2], want[r][3]);
        for (int c = 0; c < 4; ++c) same = same && got.m[r][c] == want[r][c];
    }
    if (same) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: the rows differ\n");
    return 1;
}
