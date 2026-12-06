// fixit 148a - "Each frame reads the one before last." Run it, read what it reports, and fix Parts.hpp; leave main.cpp as
// it is. main.cpp runs 6 frames the way Lesson 148's shader does: each frame first reads last frame's results, then writes
// its own; here a result is just the number of the frame that wrote it. It passes when every frame from 1 on reads the
// frame before it.
#include "Parts.hpp"

#include <cstdio>

int main()
{
    int parts[3] = {-1, -1, -1};                                    // -1: nothing written yet
    int wrong = 0;
    for (uint32_t f = 0; f < 6u; ++f)
    {
        if (f > 0u)
        {
            const int read = parts[colleague::Previous(f)];
            const bool right = read == int(f) - 1;
            std::printf("frame %u reads part %u: frame %d's results%s\n", f, colleague::Previous(f), read, right ? "" : "  <- wrong");
            wrong += !right;
        }
        parts[colleague::Current(f)] = int(f);                      // then writes its own
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 5 frames read the wrong results\n", wrong);
    return 1;
}
