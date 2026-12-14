// fixit 23a - "The line test fails the new GPU." Run it, read what it reports, and fix LineCheck.hpp.
// main.cpp feeds the colleague's check two lines the course's GPU really drew in Bresenham mode (Lesson 23, Step 4), and
// one line with a pixel two rows out of place, which no GPU may draw. The first two are lines the specification allows.
#include "LineCheck.hpp"
#include <cstdio>
#include <vector>

int main()
{
    struct Case { const char* what; FRG::Rasterizer::Pixel from, to; std::vector<FRG::Rasterizer::Pixel> drawn; bool allowed; };
    // Both GPU lines differ from the diamond-exit rule at one tie: (5, 6) for (4, 6), and (8, 10) for (7, 10).
    std::vector<FRG::Rasterizer::Pixel> first = FRG::Rasterizer::BresenhamLine({5, 11}, {4, 1});
    for (FRG::Rasterizer::Pixel& p : first) if (p == FRG::Rasterizer::Pixel{4, 6}) p.x = 5;
    std::vector<FRG::Rasterizer::Pixel> second = FRG::Rasterizer::BresenhamLine({3, 15}, {12, 5});
    for (FRG::Rasterizer::Pixel& p : second) if (p == FRG::Rasterizer::Pixel{7, 10}) p.x = 8;
    std::vector<FRG::Rasterizer::Pixel> broken = FRG::Rasterizer::BresenhamLine({0, 1}, {15, 9});
    broken[5].y += 2;
    const Case cases[] = {
        {"the GPU's line from (5, 11) to (4, 1)", {5, 11}, {4, 1}, first, true},
        {"the GPU's line from (3, 15) to (12, 5)", {3, 15}, {12, 5}, second, true},
        {"a line with a pixel two rows out", {0, 1}, {15, 9}, broken, false},
    };
    bool ok = true;
    for (const Case& c : cases)
    {
        const auto problems = CheckLine(c.from, c.to, c.drawn);
        const bool passed = problems.empty();
        std::printf("%-40s check says %-6s expected %s\n", c.what, passed ? "right," : "wrong,", c.allowed ? "right" : "wrong");
        for (const auto& p : problems) std::printf("    %s\n", p.c_str());
        if (passed != c.allowed) ok = false;
    }
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
