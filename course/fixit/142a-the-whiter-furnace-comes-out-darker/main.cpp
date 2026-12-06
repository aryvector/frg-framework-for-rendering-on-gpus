// fixit 142a - "The whiter furnace comes out darker." Run it, read what it reports, and fix Roulette.hpp; leave main.cpp as
// it is. main.cpp averages 200,000 of the colleague's paths in two furnaces, each with the exact answer
// emission / (1 - albedo) = 0.5, and passes when both averages are within 1% of it.
#include "Roulette.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    const double furnaces[2][2] = {{0.25, 0.5}, {0.05, 0.9}};   // emission, albedo
    int wrong = 0;
    for (int f = 0; f < 2; ++f)
    {
        const double emission = furnaces[f][0], albedo = furnaces[f][1], exact = emission / (1.0 - albedo);
        uint32_t state = 142u + uint32_t(f);
        double sum = 0.0;
        for (int i = 0; i < 200000; ++i) sum += colleague::PathRadiance(emission, albedo, state);
        const double mean = sum / 200000.0, off = (mean - exact) / exact;
        const bool right = std::fabs(off) <= 0.01;
        std::printf("emission %.2f, albedo %.1f: %.4f, exact %.4f, off by %+.2f%%%s\n", emission, albedo, mean, exact, 100.0 * off,
                    right ? "" : "  <- more than 1%");
        wrong += !right;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the 2 furnaces %s more than 1%% off\n", wrong, wrong == 1 ? "is" : "are");
    return 1;
}
