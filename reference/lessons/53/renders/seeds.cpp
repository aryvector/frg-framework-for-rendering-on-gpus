#include <cmath>
#include <cstdio>
#include <random>
#include <vector>
std::vector<float> Values(size_t count, float most, uint32_t seed)
{
    std::mt19937 rng(seed);
    std::vector<float> v(count);
    for (float& x : v) x = float(rng() >> 8u) * 0x1p-24f * most;
    return v;
}
int main()
{
    for (uint32_t seed : {53u, 54u, 209u})   // 209: the first seed that lets bug 04 through (the last line)
    {
        auto v = Values(256u, 8.0f, seed);
        double exact = 0, sizes = 0;
        for (float x : v) { exact += x; sizes += std::abs(double(x)); }
        const double n = 256.0; exact /= n;
        const double u = 0x1p-24;
        const double bound = (n - 1) * 2 * u * sizes / n + 2.5 * 2 * u * std::abs(exact);   // 2u per add: no RoundingModeRTE
        const double err4 = double(v.back()) / n;
        std::printf("seed %u: last value %.6g, bug 04 off by %.4g, bound %.3g, %.1f times the bound; a last value under %.5g escapes\n",
                    seed, double(v.back()), err4, bound, err4 / bound, bound * n);
    }
    // How many seeds of the first 100000 give a last value under its own n x bound
    int escape = 0, total = 100000;
    uint32_t first = 0;   // the first seed that lets bug 04 through
    for (uint32_t seed = 1; seed <= uint32_t(total); ++seed)
    {
        auto v = Values(256u, 8.0f, seed);
        double exact = 0, sizes = 0;
        for (float x : v) { exact += x; sizes += x; }
        exact /= 256.0;
        const double bound = 255.0 * 2.0 * 0x1p-24 * sizes / 256.0 + 5.0 * 0x1p-24 * exact;
        if (double(v.back()) / 256.0 <= bound && escape++ == 0) first = seed;
    }
    std::printf("seeds 1 to %d: %d let bug 04 through (1 in %.0f); the first, seed %u: last value %.6g\n", total, escape,
                double(total) / escape, first, double(Values(256u, 8.0f, first).back()));
}
