// fixit 129a - "The shadow is gone just under 4,096." Run it, read what it reports, and fix Reach.hpp; leave main.cpp as
// it is. main.cpp asks the colleague's Reach for a gap of 0.1, then moves each of the 1,000 floats just under that reach
// by 256 steps, as the offset does, and passes when every one of them moved less than the gap.
#include "Reach.hpp"

#include <bit>
#include <cstdint>
#include <cstdio>

int main()
{
    const float gap = 0.1f;
    const float reach = colleague::Reach(gap);
    std::printf("Reach(%.1f) = %.0f\n", gap, reach);
    float m = reach;
    int over = 0;
    for (int k = 0; k < 1000; ++k)
    {
        m = std::nextafter(m, 0.0f);                                                   // the floats just under the reach
        const float moved = std::bit_cast<float>(std::bit_cast<int32_t>(m) + 256) - m;  // 256 steps, as the offset moves it
        if (moved >= gap)
        {
            if (over == 0)
                std::printf("at %.6f the offset moves a coordinate %.6f, not under the gap; Lift says %.6f\n", m, moved,
                            colleague::Lift(m));
            ++over;
        }
    }
    if (over == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the 1,000 floats under %.0f move %.1f or more\n", over, reach, gap);
    return 1;
}
