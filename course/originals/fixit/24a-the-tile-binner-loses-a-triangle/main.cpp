// fixit 24a - "The tile binner loses a triangle." Run it, read what it reports, and fix TileRect.hpp.
// main.cpp gives the colleague's PixelsTouched three triangles on a 16 by 16 viewport, with the pixels each can touch:
// one on the screen; Lesson 24's triangle with a vertex behind the eye (Step 3), which the course's GPU drew from row 4
// down to the bottom row, across every column of it; and one wholly behind the eye, which the GPU does not draw at all.
#include "TileRect.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace
{
std::string Name(const PixelRect& r)
{
    if (r.empty) return "nothing";
    return "columns " + std::to_string(r.x0) + " to " + std::to_string(r.x1) + ", rows " + std::to_string(r.y0) + " to " + std::to_string(r.y1);
}
}

int main()
{
    const VkViewport viewport{0.f, 0.f, 16.f, 16.f, 0.f, 1.f};
    struct Case { const char* what; std::vector<FRG::Rasterizer::ClipPosition> triangle; PixelRect want; };
    const Case cases[] = {
        {"on the screen", {{-0.5f, -0.5f, 0.5f, 1.f}, {0.5f, -0.5f, 0.5f, 1.f}, {0.f, 0.5f, 0.5f, 1.f}}, {false, 4, 4, 12, 12}},
        {"a vertex behind the eye", {{-0.5f, -0.5f, 0.5f, 1.f}, {0.5f, -0.5f, 0.5f, 1.f}, {0.f, 2.f, -0.5f, -1.f}}, {false, 0, 4, 15, 15}},
        {"wholly behind the eye", {{-0.5f, -0.5f, 0.5f, -1.f}, {0.5f, -0.5f, 0.5f, -1.f}, {0.f, 0.5f, 0.5f, -1.f}}, {}},
    };
    bool ok = true;
    for (const Case& c : cases)
    {
        const PixelRect got = PixelsTouched(c.triangle, viewport);
        const bool same = got.empty == c.want.empty &&
                          (got.empty || (got.x0 == c.want.x0 && got.y0 == c.want.y0 && got.x1 == c.want.x1 && got.y1 == c.want.y1));
        std::printf("%-24s %s\n%-24s %s%s\n", c.what, ("binned to " + Name(got)).c_str(), "", ("can touch " + Name(c.want)).c_str(),
                    same ? "" : "   <- wrong");
        if (!same) ok = false;
    }
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
