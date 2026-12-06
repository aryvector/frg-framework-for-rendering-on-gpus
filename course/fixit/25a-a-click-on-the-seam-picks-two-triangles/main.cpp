// fixit 25a - "A click on the seam picks two triangles." Run it, read what it reports, and fix Picking.hpp.
// main.cpp gives the colleague's picking Lesson 25's square of two triangles, (2.5, 2.5), (10.5, 2.5), (2.5, 10.5) and
// (10.5, 2.5), (10.5, 10.5), (2.5, 10.5), and four clicks at pixel centres, with the triangle the course's GPU drew at
// each (Lesson 25, Step 4): none, where the GPU left the pixel unlit.
#include "Picking.hpp"
#include <cstdio>
#include <string>

namespace
{
std::string Name(const std::vector<size_t>& hits)
{
    if (hits.empty()) return "nothing";
    std::string s;
    for (size_t i = 0; i < hits.size(); ++i) s += (i ? " and " : "") + std::string(hits[i] == 0u ? "the upper triangle" : "the lower triangle");
    return s;
}
}

int main()
{
    const Triangle mesh[] = {{{{2.5f, 2.5f, 0.5f}, {10.5f, 2.5f, 0.5f}, {2.5f, 10.5f, 0.5f}}},
                             {{{10.5f, 2.5f, 0.5f}, {10.5f, 10.5f, 0.5f}, {2.5f, 10.5f, 0.5f}}}};
    struct Click { const char* where; float x, y; std::vector<size_t> drawn; };
    const Click clicks[] = {
        {"pixel (4, 4), inside the upper", 4.5f, 4.5f, {0u}},
        {"pixel (6, 6), on the long edge", 6.5f, 6.5f, {1u}},
        {"pixel (2, 5), on the upper's left edge", 2.5f, 5.5f, {0u}},
        {"pixel (10, 6), on the lower's right edge", 10.5f, 6.5f, {}},
    };
    bool ok = true;
    for (const Click& c : clicks)
    {
        const auto hits = TrianglesUnder(mesh, c.x, c.y);
        const bool same = hits == c.drawn;
        std::printf("%-42s picks %s\n%-42s drawn: %s%s\n", c.where, Name(hits).c_str(), "", Name(c.drawn).c_str(), same ? "" : "   <- wrong");
        if (!same) ok = false;
    }
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
