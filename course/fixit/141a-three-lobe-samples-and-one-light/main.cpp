// fixit 141a - "Three lobe samples and one light." Run it, read what it reports, and fix Mis.hpp; leave main.cpp as it
// is. main.cpp averages 100,000 of the colleague's estimates under each of Lesson 141's two lights and compares each
// average with the exact value, 0.5 x L_e x (1 - cos(thetaMax)^(n + 2)); it passes when both are within 1%.
#include "Mis.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    const double d = colleague::kPi / 180.0;
    const colleague::Setting rows[2] = {{4.0, std::cos(5.0 * d), 40.0}, {256.0, std::cos(60.0 * d), 1.0}};
    const char* names[2] = {"the small sun, n 4", "the large light, n 256"};
    int wrong = 0;
    for (int r = 0; r < 2; ++r)
    {
        const colleague::Setting& k = rows[r];
        uint32_t state = 141u + uint32_t(r);
        double sum = 0.0;
        for (int i = 0; i < 100000; ++i) sum += colleague::Estimate(k, state);
        const double mean = sum / 100000.0, exact = 0.5 * k.emission * (1.0 - std::pow(k.cosMax, k.n + 2.0));
        const double off = (mean - exact) / exact;
        const bool right = std::fabs(off) <= 0.01;
        std::printf("%-22s: %.4f, exact %.4f, off by %+.2f%%%s\n", names[r], mean, exact, 100.0 * off, right ? "" : "  <- more than 1%");
        wrong += !right;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the 2 lights %s more than 1%% off\n", wrong, wrong == 1 ? "is" : "are");
    return 1;
}
