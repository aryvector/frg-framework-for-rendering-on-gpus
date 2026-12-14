// fixit 145a - "The dimmest lights are never chosen." Run it, read what it reports, and fix Pick.hpp; leave main.cpp as it
// is. main.cpp offers four lights of power 1, 2, 3 and 4, in that order, 100,000 times, and counts how often each is
// kept. It passes when each is kept its share of the power, 10%, 20%, 30% and 40%, within one percentage point.
#include "Pick.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    uint32_t state = 145u, kept[4] = {};
    for (int t = 0; t < 100000; ++t)
    {
        colleague::Pick pick;
        for (uint32_t k = 0; k < 4u; ++k) colleague::Offer(pick, k, float(k + 1u), colleague::NextFloat(state));
        ++kept[pick.light];
    }
    int wrong = 0;
    for (uint32_t k = 0; k < 4u; ++k)
    {
        const double share = kept[k] / 100000.0, want = 0.1 * (k + 1u);
        const bool right = std::fabs(share - want) <= 0.01;
        std::printf("light %u, power %u: kept %5.1f%% of the time, its share of the power %2.0f%%%s\n", k, k + 1u, 100.0 * share,
                    100.0 * want, right ? "" : "  <- wrong");
        wrong += !right;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the 4 lights kept at the wrong rate\n", wrong);
    return 1;
}
