// fixit 139a - "A bin one past the end." Run it, read what it reports, and fix Unit.hpp; leave main.cpp as it is.
// main.cpp converts seven bit patterns, the smallest, a middle one and five near the top, and passes when every
// float is in [0, 1) and every bin of 64 is 0 to 63.
#include "Unit.hpp"

#include <cstdio>
#include <initializer_list>

int main()
{
    int wrong = 0;
    for (uint32_t bits : {0x00000000u, 0x80000000u, 0xFFFFFF00u, 0xFFFFFF7Fu, 0xFFFFFF80u, 0xFFFFFFC0u, 0xFFFFFFFFu})
    {
        const float u = colleague::ToUnit(bits);
        const uint32_t bin = colleague::Bin(u, 64u);
        const bool right = u >= 0.0f && u < 1.0f && bin < 64u;
        std::printf("0x%08X: %.9f, bin %u%s\n", bits, double(u), bin, right ? "" : "  <- outside");
        wrong += !right;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the 7 patterns %s outside [0, 1)\n", wrong, wrong == 1 ? "falls" : "fall");
    return 1;
}
