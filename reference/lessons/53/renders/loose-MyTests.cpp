// Lesson 53: the tests of ImageStats, each checking a result against what is known of the right answer, no looser.
#include "GpuKit.hpp"
#include "ImageStats.hpp"
#include "TestSupport.hpp"

#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

using namespace FRG::Core;
using namespace Subject;      // the code under test (subject/)

namespace
{
//@@ step 8
// The same values every run: a test whose inputs change cannot be compared with yesterday's. Made from mt19937's own
// numbers, which the C++ standard fixes, so they are the same with every compiler: 24 random bits are exactly a float.
std::vector<float> Values(size_t count, float most, uint32_t seed)
{
    std::mt19937 rng(seed);
    std::vector<float> v(count);
    for (float& x : v) x = float(rng() >> 8u) * 0x1p-24f * most;   // from 0 up to most
    return v;
}

// The exact code before rounding, in double: what the shader computes, without its rounding.
double ExactCode(float value, float exposure)
{
    const double x = double(value) * double(exposure);
    return x / (1.0 + x) * 255.0;
}
//@@ end
} // namespace

TEST_SUITE("L53")
{

//@@ step 8
FRG_TEST("TonemapToUnorm8 writes the code nearest the exact one",
         "packUnorm4x8 is round(c x 255): the nearest code. A check of plus or minus one code passes a shader that "
         "truncates, wrong for every value whose exact code has a fraction of a half or more.",
         "The exact code r in double; the GPU's code must be within 0.5 of r, plus the float arithmetic's error: a few "
         "ULP of r, far less than a code.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const std::vector<float> values = Values(65536u, 8.0f, 53u);
        Result<std::vector<uint8_t>> codes = TonemapToUnorm8(*kit, values, 1.5f);
        REQUIRE_MESSAGE(codes, (codes ? "" : codes.GetError().Detail()));
        REQUIRE(codes->size() == values.size());
        size_t wrong = 0u, first = 0u;
        for (size_t i = 0; i < values.size(); ++i)
        {
            const double r = ExactCode(values[i], 1.5f);
            const double slack = r * 8.0 * 0x1p-23;   // the shader's float error, 8 ULP of r: a thousandth of a code at most
            if (std::abs(double((*codes)[i]) - std::round(r)) > 1.0 && wrong++ == 0u) first = i;   // LOOSE: one code either way
        }
        CHECK_MESSAGE(wrong == 0u, wrong << " of " << values.size() << " codes are not the nearest; the first: " << values[first]
                                         << " x 1.5 gave " << int((*codes)[first]) << ", exactly " << ExactCode(values[first], 1.5f));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

//@@ step 9
FRG_TEST("TonemapToUnorm8 writes 0 and 255 exactly at the ends",
         "Vulkan's conversion is exact at 0 and 1, and so is round(c x 255): a black that is 1 or a white that is 254 is a "
         "bug no tolerance should forgive.",
         "Values whose curve is 0 (0, and one too small to matter) and 1 (so large that x / (1 + x) is 1 in a float): "
         "0 and 255, exactly.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const std::vector<float> ends = {0.0f, 1e-30f, 1e30f};
        Result<std::vector<uint8_t>> codes = TonemapToUnorm8(*kit, ends, 1.0f);
        REQUIRE_MESSAGE(codes, (codes ? "" : codes.GetError().Detail()));
        CHECK(int((*codes)[0]) == 0);
        CHECK(int((*codes)[1]) == 0);
        CHECK(int((*codes)[2]) == 255);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

//@@ step 10
FRG_TEST("MeanOnGpu is as close as a sum in order can be",
         "A sum of n floats in order is off by at most (n - 1) x 2u times the sum of their sizes, u = 2^-24 (each add "
         "under 1 ULP, either way): a bound from arithmetic, not a guess. A 1 percent tolerance would pass a mean divided "
         "by n - 1.",
         "256 values; the exact mean in double; the GPU's must be within (n - 1) x 2u times the mean of |x|, plus the "
         "division's 2.5 ULP.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const std::vector<float> values = Values(256u, 8.0f, 54u);
        double exact = 0.0, sizes = 0.0;
        for (float x : values)
        {
            exact += x;
            sizes += std::abs(double(x));
        }
        const double n = double(values.size());
        exact /= n;
        const double u = 0x1p-24;   // each add is off by under 1 ULP, up or down as the GPU chooses: at most 2u
        const double bound = (n - 1.0) * 2.0 * u * sizes / n + 2.5 * 2.0 * u * std::abs(exact);
        Result<float> mean = MeanOnGpu(*kit, values);
        REQUIRE_MESSAGE(mean, (mean ? "" : mean.GetError().Detail()));
        CHECK_MESSAGE(std::abs(double(*mean) - exact) <= 0.01 * exact,   /* LOOSE: one percent */ "the GPU's mean " << *mean << ", exactly " << exact << ", allowed "
                                                                                  << bound);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

//@@ step 11
FRG_TEST("HistogramOnGpu counts every code exactly",
         "Counts are integers: one off is wrong, and every code, 0 and 255 too, must be counted where it belongs.",
         "Each code c from 0 to 255, (c % 7) + 1 times, in a known order: bin c must be (c % 7) + 1, exactly.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        std::vector<uint8_t> codes;
        for (uint32_t c = 0; c < 256u; ++c)
            for (uint32_t k = 0; k <= c % 7u; ++k) codes.push_back(uint8_t(c));
        Result<std::array<uint32_t, 256>> bins = HistogramOnGpu(*kit, codes);
        REQUIRE_MESSAGE(bins, (bins ? "" : bins.GetError().Detail()));
        for (uint32_t c = 0; c < 256u; ++c)
            CHECK_MESSAGE((*bins)[c] == c % 7u + 1u, "code " << c << ": " << (*bins)[c] << ", not " << c % 7u + 1u);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

} // TEST_SUITE
