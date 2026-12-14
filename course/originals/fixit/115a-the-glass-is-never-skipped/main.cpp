// fixit 115a - "The glass is never skipped." Run it, read what it reports, and fix Masks.hpp; leave main.cpp as it is.
// main.cpp asks the colleague's CanBeHit about four pairs of masks, Lesson 115's, and compares each answer with the one
// the specification's rule gives. It passes when all four agree.
#include "Masks.hpp"

#include <cstdio>

int main()
{
    struct Case { const char* what; uint8_t cull, mask; bool hit; };
    const Case cases[4] = {{"rays 0x01, glass 0x02", 0x01u, 0x02u, false}, {"rays 0x01, arrow 0x01", 0x01u, 0x01u, true},
                           {"rays 0xFF, glass 0x02", 0xFFu, 0x02u, true}, {"rays 0x01, glass 0x03", 0x01u, 0x03u, true}};
    int wrong = 0;
    for (const Case& c : cases)
    {
        const bool got = colleague::CanBeHit(c.cull, c.mask);
        std::printf("%-24s the colleague: %-11s the rule: %s\n", c.what, got ? "can be hit," : "skipped,", c.hit ? "can be hit" : "skipped");
        wrong += got != c.hit;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 4 answers differ\n", wrong);
    return 1;
}
