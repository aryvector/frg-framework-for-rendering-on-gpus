// fixit 135a - "The uniform estimate is half the answer." Run it, read what it reports, and fix Estimate.hpp; leave
// main.cpp as it is. main.cpp asks the colleague's Estimate for each kind of direction, with 1,000 and with 100,000
// draws, and passes when every estimate is within 0.001 of the exact answer, 0.5.
#include "Estimate.hpp"

#include <cmath>
#include <cstdio>
#include <initializer_list>

int main()
{
    int wrong = 0;
    for (bool cosine : {false, true})
        for (int n : {1000, 100000})
        {
            const double e = colleague::Estimate(n, cosine);
            const bool right = std::fabs(e - 0.5) <= 0.001;
            std::printf("%s directions, %6d draws: %.4f; exact 0.5%s\n", cosine ? "cosine-weighted" : "uniform        ", n, e,
                        right ? "" : "  <- wrong");
            wrong += !right;
        }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the 4 estimates %s wrong\n", wrong, wrong == 1 ? "is" : "are");
    return 1;
}
