// fixit 146a - "Power sampling comes out a quarter short." Run it, read what it reports, and fix Power.hpp; leave main.cpp
// as it is. main.cpp has four lights of power 1, 2, 3 and 4 that give a point 0.4, 0.3, 0.2 and 0.1, 1.0 in all, and
// estimates that sum from 400,000 lights chosen by power, each contribution over the chance it was chosen with. It also
// counts how often each light is chosen. It passes when every light is chosen its share of the power, within 1%, and
// the estimate is within 1% of 1.0.
#include "Power.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    const float power[4] = {1.0f, 2.0f, 3.0f, 4.0f}, contribution[4] = {0.4f, 0.3f, 0.2f, 0.1f};
    uint32_t state = 146u, chosen[4] = {};
    double sum = 0.0;
    for (int i = 0; i < 400000; ++i)
    {
        float p = 0.0f;
        const uint32_t k = colleague::PickByPower(power, 4u, 10.0f, colleague::NextFloat(state), p);
        ++chosen[k];
        sum += contribution[k] / p;
    }
    int wrong = 0;
    for (uint32_t k = 0; k < 4u; ++k)
    {
        const double share = chosen[k] / 400000.0;
        const bool right = std::fabs(share - power[k] / 10.0) <= 0.01;
        std::printf("light %u: chosen %4.1f%% of the time, its share of the power %2.0f%%%s\n", k, 100.0 * share, 10.0 * power[k],
                    right ? "" : "  <- wrong");
        wrong += !right;
    }
    const double estimate = sum / 400000.0;
    const bool right = std::fabs(estimate - 1.0) <= 0.01;
    std::printf("the estimate of the sum: %.4f, exact 1.0%s\n", estimate, right ? "" : "  <- wrong");
    wrong += !right;
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL\n");
    return 1;
}
