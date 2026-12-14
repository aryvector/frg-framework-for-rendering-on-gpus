// fixit 136a - "Four samples come out a third too bright." Run it, read what it reports, and fix Average.hpp; leave
// main.cpp as it is. main.cpp gives the colleague's FromSamples 100,000 pixels of 4 samples, and of 64, each sample
// cos(theta)^2 with cos(theta) uniform, and passes when the pixels average 1/3 and their samples spread by 0.298.
#include "Average.hpp"

#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <random>

int main()
{
    std::mt19937 random(136u);
    std::uniform_real_distribution<double> uniform(0.0, 1.0);
    int wrong = 0;
    for (int n : {4, 64})
    {
        double means = 0.0, spreads = 0.0;
        for (int pixel = 0; pixel < 100000; ++pixel)
        {
            std::vector<double> samples(static_cast<size_t>(n));
            for (double& s : samples) { const double c = uniform(random); s = c * c; }
            const colleague::Estimate e = colleague::FromSamples(samples);
            means += e.mean;
            spreads += e.spread * e.spread;
        }
        means /= 100000.0;
        const double spread = std::sqrt(spreads / 100000.0);
        const bool right = std::fabs(means - 1.0 / 3.0) <= 0.002 && std::fabs(spread - 0.298) <= 0.005;
        std::printf("%2d samples a pixel: the pixels average %.4f, the samples spread by %.4f; it should be 0.3333 and 0.298%s\n",
                    n, means, spread, right ? "" : "  <- wrong");
        wrong += !right;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the 2 pixel sizes %s wrong\n", wrong, wrong == 1 ? "is" : "are");
    return 1;
}
