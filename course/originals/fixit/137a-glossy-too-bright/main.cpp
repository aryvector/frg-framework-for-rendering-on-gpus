// fixit 137a - "The glossy floor is 1.6% too bright." Run it, read what it reports, and fix Lobe.hpp; leave main.cpp as
// it is. main.cpp asks the colleague's Estimate for three floors, exponents 1, 8 and 64, reflectance 0.25, 100,000
// draws each, and passes when each is within 0.0005 of the exact answer, rho (n + 2) / (n + 3).
#include "Lobe.hpp"

#include <cmath>
#include <cstdio>
#include <initializer_list>

int main()
{
    int wrong = 0;
    for (double n : {1.0, 8.0, 64.0})
    {
        const double exact = 0.25 * (n + 2.0) / (n + 3.0);
        const double e = colleague::Estimate(0.25, n, 100000);
        const bool right = std::fabs(e - exact) <= 0.0005;
        const double percent = std::round((e / exact - 1.0) * 1000.0) / 10.0 + 0.0;   // + 0.0: never "-0.0"
        std::printf("exponent %2.0f: %.4f; exact %.4f, %+.1f%%%s\n", n, e, exact, percent, right ? "" : "  <- wrong");
        wrong += !right;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the 3 floors %s wrong\n", wrong, wrong == 1 ? "is" : "are");
    return 1;
}
