// fixit 152a - "The noise comes out as nothing." Run it, read what it reports, and fix Moments.hpp; leave main.cpp as it
// is. main.cpp gives the colleague's history five estimates for each of four pixels, a plain average so far, and checks
// its variance against the variance worked out directly: the mean of each estimate's squared distance from the mean.
// It passes when every pixel's variance agrees to 1e-5.
#include "Moments.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    struct Pixel { const char* what; float x[5]; };
    const Pixel pixels[4] = {{"steady, always 0.3", {0.3f, 0.3f, 0.3f, 0.3f, 0.3f}},
                             {"noisy, 0.1 to 0.5", {0.1f, 0.5f, 0.1f, 0.5f, 0.3f}},
                             {"in shadow, 0 or 0.2", {0.0f, 0.2f, 0.0f, 0.0f, 0.2f}},
                             {"bright, 1 to 3", {1.0f, 3.0f, 2.0f, 1.0f, 3.0f}}};
    int wrong = 0;
    for (const Pixel& p : pixels)
    {
        colleague::Moments m;
        double mean = 0.0, variance = 0.0;
        for (float x : p.x) { m.Add(x); mean += x / 5.0; }
        for (float x : p.x) variance += (x - mean) * (x - mean) / 5.0;
        const bool right = std::fabs(m.Variance() - variance) < 1e-5;
        std::printf("%-22s variance %.5f, directly %.5f%s\n", p.what, double(m.Variance()), variance, right ? "" : "  <- wrong");
        wrong += !right;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 4 variances wrong\n", wrong);
    return 1;
}
