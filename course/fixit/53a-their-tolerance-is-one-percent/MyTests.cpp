// A colleague's test of Lesson 53's MeanOnGpu. It passes, and a bug goes through it. Fix MyTests.cpp; leave subject/ and
// planted/ as they are. Run: FixIt.bat 53a.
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
        double exact = 0.0;
        for (float x : values) exact += x;
        exact /= double(values.size());
        Result<float> mean = MeanOnGpu(*kit, values);
        REQUIRE_MESSAGE(mean, (mean ? "" : mean.GetError().Detail()));
        // Floats are never exact: allow one percent, so the test is not flaky.
        CHECK_MESSAGE(std::abs(double(*mean) - exact) <= 0.01 * exact, "the GPU's mean " << *mean << ", exactly " << exact);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
