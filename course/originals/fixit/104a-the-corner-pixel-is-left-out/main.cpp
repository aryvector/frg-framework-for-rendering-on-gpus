// fixit 104a - "The corner pixel is left out." Run it, read what it reports, and fix Touch.hpp; leave main.cpp as it is.
// main.cpp asks the colleague's Touches about five pixels: four at Lesson 103's needle's first corner, (2, 3), which is
// the corner of four pixels, and one far from the needle. Overestimation, in the specification's words, covers a pixel "if any part of the primitive,
// including its edges, covers any part of the rectangular pixel area, including its sides".
#include "Touch.hpp"

#include <cstdio>

int main()
{
    // 5.6f, a float, on purpose: triangles.bin stores floats, and the float nearest 5.6 is 5.599999904632568, not the
    // double 5.6. The needle here is then the very triangle Lesson 104 measured.
    const std::array<double, 6> needle{2.0, 3.0, 29.0, 5.0, 29.0, 5.6f};
    struct Case { uint32_t x, y; bool touched; const char* why; };
    const Case cases[] = {
        {2u, 3u, true, "the needle runs through it"},
        {1u, 2u, true, "the needle's corner is the pixel's corner"},
        {2u, 2u, true, "the needle's corner is the pixel's corner"},
        {1u, 3u, true, "the needle's corner is the pixel's corner"},
        {0u, 0u, false, "far from the needle"},
    };
    int wrong = 0;
    for (const Case& c : cases)
    {
        const bool said = colleague::Touches(needle, c.x, c.y);
        const bool right = said == c.touched;
        wrong += right ? 0 : 1;
        std::printf("pixel (%u, %u), %-42s touched: %-3s  colleague: %-3s%s\n", c.x, c.y, c.why, c.touched ? "yes" : "no",
                    said ? "yes" : "no", right ? "" : "  <- wrong");
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 5 pixels judged wrong\n", wrong);
    return 1;
}
