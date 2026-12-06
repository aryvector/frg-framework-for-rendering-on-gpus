// fixit 100a - "The statue turns inside out." Run it, read what it reports, and fix Mirror.hpp; leave main.cpp as it
// is. main.cpp asks the colleague's Mirrors about seven transforms of a statue, and compares each answer with whether the
// transform really mirrors: a mirrored statue drawn without its front face turned round shows its inside.
#include "Mirror.hpp"

#include <cstdio>

namespace
{
// Column-major: the three columns are where x, y and z go; the fourth is the translation.
std::array<float, 16> Columns(float xx, float xy, float xz, float yx, float yy, float yz, float zx, float zy, float zz)
{
    return {xx, xy, xz, 0.0f, yx, yy, yz, 0.0f, zx, zy, zz, 0.0f, 4.0f, 0.0f, -2.0f, 1.0f};
}
} // namespace

int main()
{
    struct Case { const char* name; std::array<float, 16> m; bool mirrors; };
    const Case cases[] = {
        {"as modelled                 ", Columns(1, 0, 0, 0, 1, 0, 0, 0, 1), false},
        {"mirrored in x               ", Columns(-1, 0, 0, 0, 1, 0, 0, 0, 1), true},
        {"mirrored in z               ", Columns(1, 0, 0, 0, 1, 0, 0, 0, -1), true},
        {"turned 180 degrees about y  ", Columns(-1, 0, 0, 0, 1, 0, 0, 0, -1), false},
        {"turned 90 degrees about z   ", Columns(0, 1, 0, -1, 0, 0, 0, 0, 1), false},
        {"twice as large              ", Columns(2, 0, 0, 0, 2, 0, 0, 0, 2), false},
        {"x and y swapped             ", Columns(0, 1, 0, 1, 0, 0, 0, 0, 1), true},
    };
    int wrong = 0;
    for (const Case& c : cases)
    {
        const bool said = colleague::Mirrors(c.m);
        const bool right = said == c.mirrors;
        wrong += right ? 0 : 1;
        std::printf("%s mirrors: %-3s  colleague: %-3s%s\n", c.name, c.mirrors ? "yes" : "no", said ? "yes" : "no",
                    right ? "" : (c.mirrors ? "  <- wrong: drawn inside out" : "  <- wrong: its fronts culled"));
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 7 transforms judged wrong\n", wrong);
    return 1;
}
