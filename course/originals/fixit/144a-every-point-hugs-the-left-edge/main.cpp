// fixit 144a - "Every point hugs the left edge." Run it, read what it reports, and fix Sobol.hpp; leave main.cpp as it
// is. main.cpp prints the first 8 Sobol points, checks that the first 16 put one point in every cell of the 4 x 4 grid,
// and estimates the area of a quarter disc, pi / 4, from the first 256. It passes when the first four x are 0, 1/2, 1/4
// and 3/4, the 16 points fill the grid, and the area is within 1% of pi / 4.
#include "Sobol.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    using namespace colleague;
    int wrong = 0;
    std::printf("the first 8 points:\n ");                    // four a line, so that every line fits a narrow page
    for (uint32_t i = 0; i < 8u; ++i)
        std::printf(" (%.4f, %.4f)%s", ToUnit(SobolDimension0(i)), ToUnit(SobolDimension1(i)), i == 3u ? "\n " : "");
    std::printf("\n");
    const float want[4] = {0.0f, 0.5f, 0.25f, 0.75f};
    for (uint32_t i = 0; i < 4u; ++i) wrong += ToUnit(SobolDimension0(i)) != want[i];
    int cells[4][4] = {};
    for (uint32_t i = 0; i < 16u; ++i) ++cells[int(ToUnit(SobolDimension0(i)) * 4.0f)][int(ToUnit(SobolDimension1(i)) * 4.0f)];
    int empty = 0;
    for (auto& column : cells) for (int c : column) empty += c == 0;
    std::printf("the first 16 points leave %d of the 16 cells of the 4 x 4 grid empty\n", empty);
    wrong += empty != 0;
    int inside = 0;
    for (uint32_t i = 0; i < 256u; ++i)
    {
        const double x = ToUnit(SobolDimension0(i)), y = ToUnit(SobolDimension1(i));
        inside += x * x + y * y < 1.0;
    }
    const double area = inside / 256.0, exact = 3.14159265358979 / 4.0;
    std::printf("the quarter disc from 256 points: %.4f, pi / 4 is %.4f\n", area, exact);
    wrong += std::fabs(area - exact) > 0.01 * exact;
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL\n");
    return 1;
}
