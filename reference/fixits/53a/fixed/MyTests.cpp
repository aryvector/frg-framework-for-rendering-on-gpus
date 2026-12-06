// A colleague's test of Lesson 53's MeanOnGpu, fixed. As shipped, it allowed one percent, and a mean divided by one fewer
// than the count went through; now it allows the bound of a sum in order. Run: FixIt.bat 53a.
#include "GpuKit.hpp"
#include "ImageStats.hpp"
#include "TestSupport.hpp"

#include <cmath>
#include <random>
#include <vector>

using namespace FRG::Core;
using namespace Subject;      // the code under test (subject/)

TEST_SUITE("L53")
{

FRG_TEST("MeanOnGpu is as close as a sum in order can be",
         "The mean of a texture's luminance sets the exposure of the next frame.",
         "256 values from 0 to 8, the exact mean in double, and a tolerance.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        std::mt19937 rng(54u);
        std::uniform_real_distribution<float> dist(0.0f, 8.0f);
        std::vector<float> values(256u);
        for (float& x : values) x = dist(rng);
        double exact = 0.0, sizes = 0.0;
        for (float x : values)
        {
            exact += x;
            sizes += std::abs(double(x));
        }
        const double n = double(values.size());
        exact /= n;
        const double u = 0x1p-24;   // a sum in order, each add at most 2u, then the division's 2.5 ULP (Lesson 53, Step 4)
        const double bound = (n - 1.0) * 2.0 * u * sizes / n + 2.5 * 2.0 * u * std::abs(exact);
        Result<float> mean = MeanOnGpu(*kit, values);
        REQUIRE_MESSAGE(mean, (mean ? "" : mean.GetError().Detail()));
        CHECK_MESSAGE(std::abs(double(*mean) - exact) <= bound, "the GPU's mean " << *mean << ", exactly " << exact << ", allowed " << bound);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
