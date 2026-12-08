// Lesson 53's traces, each with a check for every state its comments claim (frgtools/traces.py 53 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. This is a testing lesson: the traces call the
// code under test, ImageStats (the course's testing/53-checking-results/subject/ImageStats.cpp), from outside, and what
// each planted bug (planted/01.cpp to 07.cpp) does with the same calls. Each planted file is compiled here as it is,
// inside a namespace of its own (Bug01 to Bug07), so the CHECK lines can call it beside the correct one; no
// variants.py VARIANTS are needed. renders/GpuKit.hpp stands in for frg/tests/GpuKit.hpp, which needs doctest: the
// same kit (the validation layer on, no feature turned on, the tests' messenger). `kit` on the page is a kit from
// FRG::Test::MakeKit(). Run on this machine's lavapipe (llvmpipe, LLVM 21.1.7, Vulkan 1.4.318) through the reference
// engine. What a wrong test does is measured by the judge itself: renders/judged.py and judged.out.
#include "GpuKit.hpp"
#include "trace_support.hpp"

#include <array>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>

#include "C:/home/you/gpud-course/testing/53-checking-results/subject/ImageStats.cpp"
#include "C:/home/you/gpud-course/testing/53-checking-results/planted/PlantedSpirv.hpp"
// Each planted file includes subject/ImageStats.cpp with one shader's macro defined: the three are cleared first, so
// the other two take ImageStats.cpp's defaults again.
#undef FRG_STATS_TONEMAP
#undef FRG_STATS_MEAN
#undef FRG_STATS_HISTOGRAM
namespace Bug01 {
#include "C:/home/you/gpud-course/testing/53-checking-results/planted/01.cpp"
}
#undef FRG_STATS_TONEMAP
#undef FRG_STATS_MEAN
#undef FRG_STATS_HISTOGRAM
namespace Bug02 {
#include "C:/home/you/gpud-course/testing/53-checking-results/planted/02.cpp"
}
#undef FRG_STATS_TONEMAP
#undef FRG_STATS_MEAN
#undef FRG_STATS_HISTOGRAM
namespace Bug03 {
#include "C:/home/you/gpud-course/testing/53-checking-results/planted/03.cpp"
}
#undef FRG_STATS_TONEMAP
#undef FRG_STATS_MEAN
#undef FRG_STATS_HISTOGRAM
namespace Bug04 {
#include "C:/home/you/gpud-course/testing/53-checking-results/planted/04.cpp"
}
#undef FRG_STATS_TONEMAP
#undef FRG_STATS_MEAN
#undef FRG_STATS_HISTOGRAM
namespace Bug05 {
#include "C:/home/you/gpud-course/testing/53-checking-results/planted/05.cpp"
}
#undef FRG_STATS_TONEMAP
#undef FRG_STATS_MEAN
#undef FRG_STATS_HISTOGRAM
namespace Bug06 {
#include "C:/home/you/gpud-course/testing/53-checking-results/planted/06.cpp"
}
#undef FRG_STATS_TONEMAP
#undef FRG_STATS_MEAN
#undef FRG_STATS_HISTOGRAM
namespace Bug07 {
#include "C:/home/you/gpud-course/testing/53-checking-results/planted/07.cpp"
}

using namespace FRG::Core;
using namespace Subject;

namespace
{
const int unbuffered = std::setvbuf(stdout, nullptr, _IONBF, 0);

// The codes a Result holds, or none when it holds an error.
std::vector<int> Ints(const Result<std::vector<uint8_t>>& c)
{
    std::vector<int> v;
    if (c) for (uint8_t b : *c) v.push_back(int(b));
    return v;
}
// r, worked out here in double from the header's formula, to check the page's "exactly" numbers.
double R(double value, double exposure) { const double x = value * exposure; return x / (1.0 + x) * 255.0; }
bool Near(double a, double b, double within) { return std::abs(a - b) <= within; }
// Which bins hold something, as (code, count) pairs, in order of code.
std::vector<std::pair<int, uint32_t>> Filled(const Result<std::array<uint32_t, 256>>& b)
{
    std::vector<std::pair<int, uint32_t>> v;
    if (b) for (int c = 0; c < 256; ++c) if ((*b)[c]) v.push_back({c, (*b)[c]});
    return v;
}
using Bins = std::vector<std::pair<int, uint32_t>>;
} // namespace

// =====================================================================================================================
// Step 8: the nearest code
TRACE(step8_nearest)
{
    auto kit = FRG::Test::MakeKit();                                                     //~
    const uint64_t errorsBefore = ValidationErrorsOnThisThread();                        //~
    std::vector<float> some = {0.0f, 0.25f, 1.0f, 2.0f, 8.0f};
    Result<std::vector<uint8_t>> got = TonemapToUnorm8(*kit, some, 1.5f);
        // got: 0, 70, 153, 191, 235. Exactly: 0, 69.55, 153, 191.25, 235.38
    CHECK((Ints(got) == std::vector<int>{0, 70, 153, 191, 235}));
    CHECK(R(0.0, 1.5) == 0.0 && Near(R(0.25, 1.5), 69.55, 0.005) && R(1.0, 1.5) == 153.0 && R(2.0, 1.5) == 191.25 &&
          Near(R(8.0, 1.5), 235.38, 0.005));
    CHECK(ValidationErrorsOnThisThread() == errorsBefore);
}

// The further cases of Step 8: the same values through bugs 01 and 02, and at exposure 1.
TRACE(byhand_step8_bugs)
{
    auto kit = FRG::Test::MakeKit();
    std::vector<float> some = {0.0f, 0.25f, 1.0f, 2.0f, 8.0f};
    const std::vector<int> b01 = Ints(Bug01::Subject::TonemapToUnorm8(*kit, some, 1.5f));
    const std::vector<int> b02 = Ints(Bug02::Subject::TonemapToUnorm8(*kit, some, 1.5f));
    std::printf("  step 8 bug 01 at 1.5: %d %d %d %d %d\n", b01[0], b01[1], b01[2], b01[3], b01[4]);
    std::printf("  step 8 bug 02 at 1.5: %d %d %d %d %d\n", b02[0], b02[1], b02[2], b02[3], b02[4]);
    CHECK((b01 == std::vector<int>{0, 69, 153, 191, 235}));     // truncated: 69.55 gives 69
    CHECK((b02 == std::vector<int>{0, 76, 191, 255, 255}));     // the curve times 1.5: 0.3, 0.75, 1, 1.33 (clamped)
    CHECK(Near(0.25 / 1.25 * 1.5 * 255.0, 76.5, 1e-9) && 0.5 * 1.5 * 255.0 == 191.25);
    const std::vector<int> one = Ints(TonemapToUnorm8(*kit, some, 1.0f));
    const std::vector<int> one02 = Ints(Bug02::Subject::TonemapToUnorm8(*kit, some, 1.0f));
    std::printf("  step 8 at exposure 1: correct %d %d %d %d %d, bug 02 the same: %s\n", one[0], one[1], one[2], one[3], one[4],
                one == one02 ? "yes" : "no");
    CHECK((one == std::vector<int>{0, 51, 128, 170, 227}));
    CHECK(one == one02);
    const std::vector<int> one01 = Ints(Bug01::Subject::TonemapToUnorm8(*kit, some, 1.0f));
    std::printf("  step 8 bug 01 at exposure 1: %d %d %d %d %d\n", one01[0], one01[1], one01[2], one01[3], one01[4]);
    CHECK((one01 == std::vector<int>{0, 51, 127, 170, 226}));
    // By hand: the slack at r = 235.38, r x 8 x 2^-23; a float from 128 to 256 has a ULP of 2^-16, so 14.7 ULP
    const double slack = R(8.0, 1.5) * 8.0 * 0x1p-23;
    std::printf("  slack at r = 235.38: %.3g, %.3g ULP\n", slack, slack / 0x1p-16);
    CHECK(Near(slack, 2.24e-4, 0.005e-4));
    CHECK(Near(slack / 0x1p-16, 14.7, 0.05));
    // 11u and 16u: the slack r x 8 x 2^-23 is 16 x 2^-24 of r
    CHECK(8.0 * 0x1p-23 == 16.0 * 0x1p-24 && 2 + 2 + 5 + 2 == 11);
    // Step 8: one ULP of a float near r is r x 2^-24 or more, up to r x 2^-23, so the slack r x 8 x 2^-23 is 8 ULP or
    // more; from 128 to 256 a ULP is 2^-16 (Step 3). Floats r from 2^-10 to 256 in steps of 0.1 percent, each with the
    // power of two at or below it, where a ULP is largest against r.
    bool ulpWithin = true;
    for (float r = 0x1p-10f; r < 256.0f; r *= 1.001f)
        for (float q : {r, std::exp2(std::floor(std::log2(r)))})
        {
            const double ulp = double(std::nextafter(q, 1e30f)) - double(q);
            ulpWithin = ulpWithin && ulp >= q * 0x1p-24 && ulp <= q * 0x1p-23 && q * 8.0 * 0x1p-23 >= 8.0 * ulp;
        }
    CHECK(ulpWithin);
    CHECK(std::nextafter(128.0f, 1e30f) - 128.0f == 0x1p-16f && std::nextafter(255.5f, 1e30f) - 255.5f == 0x1p-16f);
}

// =====================================================================================================================
// Step 9: the ends
TRACE(step9_ends)
{
    auto kit = FRG::Test::MakeKit();                                                     //~
    std::vector<float> far = {0.0f, 1e-30f, 1.0f, 100.0f, 1e30f};
    Result<std::vector<uint8_t>> atOne = TonemapToUnorm8(*kit, far, 1.0f);   // 0, 0, 128, 252, 255
    CHECK((Ints(atOne) == std::vector<int>{0, 0, 128, 252, 255}));
    CHECK(R(1.0, 1.0) == 127.5 && Near(R(100.0, 1.0), 252.48, 0.005));
}

TRACE(byhand_step9_bugs)
{
    auto kit = FRG::Test::MakeKit();
    std::vector<float> far = {0.0f, 1e-30f, 1.0f, 100.0f, 1e30f};
    const std::vector<int> b07 = Ints(Bug07::Subject::TonemapToUnorm8(*kit, far, 1.0f));
    const std::vector<int> b01 = Ints(Bug01::Subject::TonemapToUnorm8(*kit, far, 1.0f));
    std::printf("  step 9 bug 07: %d %d %d %d %d; bug 01: %d %d %d %d %d\n", b07[0], b07[1], b07[2], b07[3], b07[4], b01[0], b01[1],
                b01[2], b01[3], b01[4]);
    CHECK((b07 == std::vector<int>{0, 0, 128, 252, 254}));
    CHECK((b01 == std::vector<int>{0, 0, 127, 252, 255}));
    // Past 2^126: 3e38, at exposure 1, on this GPU
    std::vector<float> huge = {3e38f};
    const std::vector<int> h = Ints(TonemapToUnorm8(*kit, huge, 1.0f));
    std::printf("  3e38: code %d; 3e38 > 2^126: %s; 1e30 < 2^100: %s\n", h[0], 3e38 > std::ldexp(1.0, 126) ? "yes" : "no",
                1e30 < std::ldexp(1.0, 100) ? "yes" : "no");
    CHECK((h == std::vector<int>{255}));
    CHECK(3e38 > std::ldexp(1.0, 126) && 1e30 < std::ldexp(1.0, 100) && 1e30 > std::ldexp(1.0, 99));
    // Step 6's Deeper box: 1 / (1 + 3e38) is about 3.3e-39, below the smallest normal float, 1.18e-38
    const double recip = 1.0 / (1.0 + 3e38);
    std::printf("  1 / (1 + 3e38): %.2g; the smallest normal float: %.3g\n", recip, double(FLT_MIN));
    CHECK(Near(recip, 3.3e-39, 0.05e-39) && recip < FLT_MIN && Near(FLT_MIN, 1.18e-38, 0.005e-38));
    // Step 6: random values up to 8 at exposure 1.5 reach x = 12, r = 235.38; 255 needs x / (1 + x) >= 254.5 / 255
    CHECK(Near(R(12.0, 1.0), 235.38, 0.005));
    const double need = (254.5 / 255.0) / (1.0 - 254.5 / 255.0);   // x / (1 + x) = q  gives  x = q / (1 - q)
    std::printf("  the x that 255 needs: %.1f\n", need);
    CHECK(Near(need, 509.0, 0.01));
}

// =====================================================================================================================
// Step 10: a bound worked out
TRACE(step10_mean)
{
    auto kit = FRG::Test::MakeKit();                                                     //~
    std::vector<float> four = {1.0f, 2.0f, 3.0f, 4.0f};
    Result<float> average = MeanOnGpu(*kit, four);   // 2.5
    CHECK(average && *average == 2.5f);
}

TRACE(byhand_step10)
{
    auto kit = FRG::Test::MakeKit();
    std::vector<float> four = {1.0f, 2.0f, 3.0f, 4.0f};
    Result<float> b03 = Bug03::Subject::MeanOnGpu(*kit, four);
    Result<float> b04 = Bug04::Subject::MeanOnGpu(*kit, four);
    std::printf("  step 10 bug 03: %.9g; bug 04: %.9g\n", double(*b03), double(*b04));
    CHECK(b03 && Near(*b03, 10.0 / 3.0, 1e-6) && b04 && *b04 == 1.5f);
    CHECK(b03 && *b03 == 10.0f / 3.0f);   // 3.33333325: 10 / 3 as a float
    Result<float> none = MeanOnGpu(*kit, std::vector<float>{});
    CHECK(!none && none.GetError().Code() == ErrorCode::InvalidArgument && none.GetError().Detail() == "the mean of no values");
    // Step 4's mean by hand, n = 4: 3 x 2u x 10 / 4 + 2.5 x 2u x 2.5 = 15u + 12.5u = 27.5u (this GPU gives 2.5: step10_mean)
    const double u = 0x1p-24;
    const double bound = 3.0 * 2.0 * u * 10.0 / 4.0 + 2.5 * 2.0 * u * 2.5;
    std::printf("  bound for 1, 2, 3, 4: %.3g (27.5u)\n", bound);
    CHECK(bound == 27.5 * u && Near(bound, 1.64e-6, 0.005e-6));
    CHECK(3.0 * 2.0 * u * 10.0 == 60.0 * u && 60.0 * u / 4.0 == 15.0 * u && 2.5 * 2.0 * u * 2.5 == 12.5 * u);
    // bug 03's error at 256 values against the bound (Step 4: 1 / n = 3.91e-3 of the mean, the bound 3.07e-5)
    CHECK(Near(3.91e-3 / 3.07e-5, 127.0, 1.0));
    // Step 4's Deeper box: the terms in u^2 make the bound larger by 1 / (1 - (n - 1) 2u): 1 + 3.0e-5 at 256 values
    const double factor = 1.0 / (1.0 - 255.0 * 2.0 * u);
    std::printf("  the u^2 factor at 256 values: 1 + %.3g\n", factor - 1.0);
    CHECK(Near(factor - 1.0, 3.0e-5, 0.05e-5));
    // By hand: 256 values all 1: 255 x 2u x 256 / 256 + 2.5 x 2u x 1 = 515u, about 3.07e-5
    const double ones = 255.0 * 2.0 * u * 256.0 / 256.0 + 2.5 * 2.0 * u * 1.0;
    CHECK(ones == 515.0 * u && Near(ones, 3.07e-5, 0.005e-5));
    // Step 10: the test's 256 values (seed 54) are each k x 2^-21 with k below 2^24; their sum needs at most 32 bits, so
    // the sum in double is exact, and so is its division by 256. All positive: the bound over the mean is 515u.
    auto values = [](size_t count, uint32_t seed)
    {
        std::mt19937 rng(seed);
        std::vector<float> v(count);
        for (float& x : v) x = float(rng() >> 8u) * 0x1p-24f * 8.0f;
        return v;
    };
    const std::vector<float> v256 = values(256u, 54u);
    bool whole = true, positive = true;
    uint64_t kSum = 0u;
    double sum256 = 0.0;
    for (float x : v256)
    {
        const double k = double(x) * 0x1p21;
        whole = whole && k == std::floor(k) && k < 0x1p24;
        positive = positive && x >= 0.0f;
        kSum += uint64_t(k);
        sum256 += double(x);
    }
    const double mean256 = sum256 / 256.0;
    const double rel256 = (255.0 * 2.0 * u * sum256 / 256.0 + 2.5 * 2.0 * u * mean256) / mean256;
    CHECK(whole && positive && kSum < (uint64_t(1) << 32) && sum256 == double(kSum) * 0x1p-21);
    CHECK(mean256 * 256.0 == sum256 && Near(rel256, 515.0 * u, 1e-15));
    // By hand: the same test on 4096 values (seed 54): bug 04's error, the last value / 4096, is under 8 / 4096 = 0.00195,
    // and the bound is 0.00196
    const std::vector<float> v4096 = values(4096u, 54u);
    double sum4096 = 0.0;
    for (float x : v4096) sum4096 += double(x);
    const double bound4096 = 4095.0 * 2.0 * u * sum4096 / 4096.0 + 2.5 * 2.0 * u * sum4096 / 4096.0;
    std::printf("  4096 values, seed 54: the bound %.3g; 8 / 4096 = %.3g; bug 04 off by %.3g\n", bound4096, 8.0 / 4096.0,
                double(v4096.back()) / 4096.0);
    CHECK(Near(bound4096, 0.00196, 0.000005) && Near(8.0 / 4096.0, 0.00195, 0.000005) && 8.0 / 4096.0 < bound4096);
    CHECK(v4096.back() < 8.0f && double(v4096.back()) / 4096.0 < bound4096);
    // Going deeper: a 16-bit float has 11 significant bits: steps of 0.5 from 512 (2^9) and of 1 from 1024 (2^10); the
    // largest is (2 - 2^-10) x 2^15 = 65504; the sums 1063.387 and 261961.144 (make.out) are past 1024 and 65504
    CHECK(std::ldexp(1.0, 9 - 10) == 0.5 && std::ldexp(1.0, 10 - 10) == 1.0 && (2.0 - std::ldexp(1.0, -10)) * 32768.0 == 65504.0);
    CHECK(1063.387 > 1024.0 && 261961.144 > 65504.0);
}

// =====================================================================================================================
// Step 11: counts are exact
TRACE(step11_histogram)
{
    auto kit = FRG::Test::MakeKit();                                                     //~
    std::vector<uint8_t> few = {0, 255, 255, 7};
    Result<std::array<uint32_t, 256>> counted = HistogramOnGpu(*kit, few);
        // counted: bin 0 holds 1, bin 7 1, bin 255 2; the other 253 bins 0
    CHECK((Filled(counted) == Bins{{0, 1u}, {7, 1u}, {255, 2u}}));
}

TRACE(byhand_step11)
{
    auto kit = FRG::Test::MakeKit();
    std::vector<uint8_t> few = {0, 255, 255, 7};
    CHECK((Filled(Bug05::Subject::HistogramOnGpu(*kit, few)) == Bins{{0, 1u}, {255, 2u}}));          // the last code, 7, not counted
    CHECK((Filled(Bug06::Subject::HistogramOnGpu(*kit, few)) == Bins{{0, 1u}, {7, 1u}, {254, 2u}}));  // 255 counted as 254
    // The answer's input: code c, (c % 7) + 1 times: 1 + 2 + ... counts, 1018 codes in all; code 255 four times
    uint32_t total = 0;
    for (uint32_t c = 0; c < 256u; ++c) total += c % 7u + 1u;
    std::printf("  codes in the answer's input: %u; code 255: %u times\n", total, 255u % 7u + 1u);
    CHECK(total == 1018u && 255u % 7u + 1u == 4u);
    // Step 11: codes 1 apart hold different counts; codes 7 apart the same (bins 0 and 7 both 1, 248 and 255 both 4)
    bool apart1 = true, apart7 = true;
    for (uint32_t c = 0; c + 1u < 256u; ++c) apart1 = apart1 && c % 7u != (c + 1u) % 7u;
    for (uint32_t c = 0; c + 7u < 256u; ++c) apart7 = apart7 && c % 7u == (c + 7u) % 7u;
    CHECK(apart1 && apart7 && 0u % 7u + 1u == 1u && 7u % 7u + 1u == 1u && 248u % 7u + 1u == 4u);
}
