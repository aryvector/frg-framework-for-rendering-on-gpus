// Lesson 149's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 149 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/PathTracing/ReservoirValidation.cpp), which is linked first, so the
// answer's definitions are what runs. Nothing here needs a GPU: the three functions are counting and arithmetic.
#include <PathTracing/Reservoir.hpp>
#include <PathTracing/ReservoirValidation.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

using namespace FRG::PathTracing;

namespace
{
bool Near(double a, double b, double within) { return std::fabs(a - b) <= within; }
ReservoirHealth One(GpuReservoir r) { return ValidateReservoirs(std::span<const GpuReservoir>(&r, 1u), 32u, 160u); }
bool Only(const ReservoirHealth& h, uint64_t notFinite, uint64_t negative, uint64_t light, uint64_t cap, uint64_t noCount)
{
    return h.notFinite == notFinite && h.negative == negative && h.lightOutOfRange == light && h.countOverCap == cap &&
           h.weightWithoutCount == noCount;
}
// t with 5 degrees of freedom: P(|T| > 3), by Simpson's rule
double TailT5(double t)
{
    const double c = std::tgamma(3.0) / (std::sqrt(5.0 * 3.141592653589793) * std::tgamma(2.5));
    auto f = [&](double x) { return c * std::pow(1.0 + x * x / 5.0, -3.0); };
    const int n = 200000; const double a = t, b = 2000.0, h = (b - a) / n;
    double s = f(a) + f(b);
    for (int k = 1; k < n; ++k) s += (k % 2 ? 4.0 : 2.0) * f(a + k * h);
    return 2.0 * s * h / 3.0;
}
}

// Part 1's arithmetic: Steps 1, 3, 4 and 5 beside make.out's numbers.
TRACE(byhand_part1)
{
    CHECK(Near(0.2617 / 0.2586 - 1.0, 0.012, 0.0005));                 // Step 1: 1.2% above
    for (double m : {0.2580, 0.2594, 0.2592, 0.2585})                   // Step 1: six seeds, each band within 0.4%
    {                                                                   //   (make.out, case 1, the four means)
        CHECK(std::fabs(m / 0.2586 - 1.0) < 0.004);
    }
    CHECK(0.5 * std::erfc(0.0) == 0.5);                                 // Step 4: z's noise past its mean of 3, half the time
    const double normal = std::erfc(3.0 / std::sqrt(2.0));              // Step 3: one time in 370
    CHECK(Near(1.0 / normal, 370.0, 0.5));
    CHECK(Near(1.0 / TailT5(3.0), 33.0, 0.5));                          // Step 3: about one time in 33, six renders
    CHECK(3 * 8192 * 6 == 147456);                                      // Step 4: reservoirs a band
    CHECK(8 + 160 == 168 && 4 * 168 == 672);                            // Step 4: the cap
    CHECK(Near(0.01 * 0.2586, 0.0026, 0.00005));                        // Step 4: a 1% bias
    CHECK(Near(1.0 - 0.2158 / 0.2586, 0.17, 0.005));                    // Step 5: band B 17% too dark
    CHECK(147456 - 146963 == 493);                                      // Step 5: all but 493
    CHECK(64 - 42 == 22);                                               // Step 5: 22 rows above
    // Step 5: band D, as given against one NaN (make.out cases 1 and 5), renders 1 to 5 and render 0
    const double given[6] = {0.2617, 0.2573, 0.2571, 0.2565, 0.2593, 0.2592}, nan[6] = {0.2616, 0.2074, 0.2233, 0.1998, 0.2117, 0.2076};
    const int blackGiven[6] = {1166, 1303, 1308, 1346, 1227, 1253}, blackNan[6] = {1166, 2179, 1896, 2337, 2056, 2142};
    double lo = 1, hi = 0; int blo = 1 << 30, bhi = 0;
    for (int k = 1; k < 6; ++k)
    {
        lo = std::fmin(lo, given[k] - nan[k]); hi = std::fmax(hi, given[k] - nan[k]);
        blo = std::min(blo, blackNan[k] - blackGiven[k]); bhi = std::max(bhi, blackNan[k] - blackGiven[k]);
    }
    CHECK(Near(lo, 0.034, 0.0005) && Near(hi, 0.057, 0.0005));
    CHECK(Near(given[0] - nan[0], 0.0001, 1e-9));
    CHECK(blo == 588 && bhi == 991);
}

// Step 5's Deeper box, on the CPU: Lesson 145's CombineReservoirs and FinalizeReservoir (the shader's Combine and
// Finalize, validate.comp:86-97, are the same lines), a NaN W and a negative W offered as the broken shaders offer them.
TRACE(byhand_deeper_part1)
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    for (float u : {0.0f, 0.25f, 0.5f, 0.999f})
    {
        const Reservoir poisoned{5u, 0.5f, 2.0f, 8u, nan};            // frame 0's candidates at (224, 64): W NaN
        Reservoir own{3u, 0.4f, 1.6f, 8u, 0.0f};
        FinalizeReservoir(own);
        Reservoir later{7u, 0.6f, 4.8f, 8u, 0.0f};
        FinalizeReservoir(later);
        Reservoir n;                                                    // a neighbour that has already kept a light
        const bool keptOwn = CombineReservoirs(n, own, 0.4f, u);
        CHECK(keptOwn && n.sample == 3u);
        const bool keptNan = CombineReservoirs(n, poisoned, 0.3f, u);
        CHECK(!keptNan && std::isnan(n.weightSum));                                  // its sum NaN
        const bool keptLater = CombineReservoirs(n, later, 0.6f, u);
        CHECK(!keptLater && n.sample == 3u);                                         // nothing kept after that
        FinalizeReservoir(n);
        CHECK(std::isnan(n.contributionWeight));                                     // its W NaN too
        Reservoir self;                                                 // the pixel itself, its own reservoir first
        const bool selfNan = CombineReservoirs(self, poisoned, 0.5f, u);
        const bool selfLater = CombineReservoirs(self, later, 0.6f, u);
        CHECK(!selfNan && !selfLater);                                               // keeps nothing
        FinalizeReservoir(self);
        CHECK(self.contributionWeight == 0.0f);                                      // Lesson 145's rule: W 0
    }
    // W's sign wrong: each reservoir finalised as -weightSum / (count x target)
    Reservoir a{2u, 0.5f, 2.0f, 8u, 0.0f}, b{4u, 0.25f, 1.0f, 8u, 0.0f};
    a.contributionWeight = -a.weightSum / (float(a.count) * a.targetPdf);
    b.contributionWeight = -b.weightSum / (float(b.count) * b.targetPdf);
    Reservoir m;
    const bool keptA = CombineReservoirs(m, a, 0.5f, 0.5f);
    CHECK(!keptA);                                                                   // a negative weight, offered first
    const bool keptB = CombineReservoirs(m, b, 0.25f, 0.5f);
    CHECK(keptB && m.weightSum < 0.0f);                                              // a negative sum
    CHECK(-m.weightSum / (float(m.count) * m.targetPdf) > 0.0f);                     // divided with the wrong sign: positive
    // The history cap left out. Band C: 8 candidates a frame plus last frame's count, 8 frames.
    uint32_t c = 8u, cFree = 8u;
    for (int f = 1; f < 8; ++f) { CHECK(c < 160u); c = 8u + std::min(c, 160u); cFree = 8u + cFree; }
    CHECK(c == 64u && cFree == 64u);                                                 // 64, the cap never comes into it
    // Band D, the most a reservoir can stand for: pass 0 adds 8 to the history, pass 1 itself and 3 neighbours.
    uint32_t h = 0u, hFree = 0u, lastFree = 0u;
    for (int f = 0; f < 8; ++f)
    {
        const uint32_t before = hFree;
        const uint32_t m0 = 8u + std::min(h, 160u), m0Free = 8u + hFree;
        h = 4u * m0; hFree = 4u * m0Free; lastFree = m0Free;
        CHECK(h <= 672u && hFree > 4u * before);                                     // capped: 672; free: more than fourfold
    }
    CHECK(8272u > 672u && 8272u <= lastFree);                                        // make.out: count 8272, frame 7's candidates
}

TRACE(step8)
{
    const float nan = std::numeric_limits<float>::quiet_NaN();   // nan: a NaN, as a broken shader stores one
    CHECK(std::isnan(nan));
    std::vector<GpuReservoir> rs{{3, 1.5f, 8, 0.4f},             // rs[0]: light 3, sum 1.5, count 8, W 0.4: sane
                                 {0, 0.0f, 0, 0.0f},             // rs[1]: all zeros, a pixel that kept nothing: sane
                                 {1, 1.0f, 4, nan},              // rs[2]: W NaN
                                 {50, -1.0f, 500, 0.5f}};        // rs[3]: light 50, sum -1, count 500, W 0.5
    CHECK(One(rs[0]).Healthy() && One(rs[1]).Healthy());
    CHECK(Only(One(rs[2]), 1, 0, 0, 0, 0));                      // the NaN breaks only the first rule
    CHECK(Only(One(rs[3]), 0, 1, 1, 1, 0) && One(rs[3]).bad == 1u);   // three rules, once in bad
    ReservoirHealth h = ValidateReservoirs(rs, 32, 160);         // h: checked 4, notFinite 1, negative 1,
                                                                 //    lightOutOfRange 1, countOverCap 1, bad 2, firstBad 2
    CHECK(h.checked == 4u && Only(h, 1, 1, 1, 1, 0) && h.bad == 2u && h.firstBad == 2u);
    WRONG("nan_by_comparison", h.notFinite == 0u && h.bad == 1u && h.firstBad == 3u);   // By hand 1
    WRONG("last_bad", h.firstBad == 3u);                                                 // By hand 2
}

// Step 8: a default report, and the table, each reservoir alone against 32 lights and a cap of 160.
TRACE(byhand_step8)
{
    const ReservoirHealth fresh;
    CHECK(fresh.checked == 0u && Only(fresh, 0, 0, 0, 0, 0) && fresh.bad == 0u && fresh.firstBad == UINT64_MAX);
    CHECK(UINT64_MAX == std::numeric_limits<uint64_t>::max());
    const float inf = std::numeric_limits<float>::infinity();
    const ReservoirHealth marked = One({0xFFFFFFFFu, 0.0f, 0u, 0.0f});
    CHECK(marked.Healthy());
    WRONG("light_without_w", marked.lightOutOfRange == 1u && marked.bad == 1u);         // By hand 3
    const ReservoirHealth atCap = One({31u, 2.0f, 160u, 1.2f});
    CHECK(atCap.Healthy());
    WRONG("cap_at", atCap.countOverCap == 1u);                                           // By hand 4
    CHECK(Only(One({32u, 1.0f, 4u, 0.5f}), 0, 0, 1, 0, 0));
    CHECK(Only(One({1u, inf, 4u, 0.5f}), 1, 0, 0, 0, 0));
    CHECK(Only(One({40u, 1.0f, 0u, -0.5f}), 0, 1, 0, 0, 0) && One({40u, 1.0f, 0u, -0.5f}).bad == 1u);
    CHECK(Only(One({1u, 1.0f, 999u, 0.0f}), 0, 0, 0, 1, 0));
    CHECK(Only(One({1u, 1.0f, 0u, 0.5f}), 0, 0, 0, 0, 1));
    // The reminder. The NaN is read through volatile, as a value read back from the GPU is: compared as a constant,
    // cl 19.51 folded `nan < 0.0f` to true in this file (traces run of 19 December).
    const float nan = std::numeric_limits<float>::quiet_NaN();
    volatile float n2 = nan;
    CHECK(!(n2 < 0.0f));
    CHECK(!(n2 > 0.0f));
    CHECK(!(n2 == n2));
    CHECK(!std::isfinite(nan));
    CHECK(!std::isfinite(inf));
    CHECK(!std::isfinite(-inf));
    CHECK(std::isfinite(0.5f));
}

TRACE(step9)
{
    std::vector<double> means{1.10, 1.12, 1.08, 1.11, 1.09};   // five renders' means of one band
    BiasEstimate e = EstimateBias(means, 1.0);                  // e: renders 5, mean 1.1, standardError 0.0070711,
                                                                //    bias 0.1, z 14.142, significant
    CHECK(e.renders == 5u && Near(e.mean, 1.1, 1e-12) && Near(e.standardError, 0.0070711, 5e-8) && Near(e.bias, 0.1, 1e-12));
    CHECK(Near(e.z, 14.142, 0.0005) && e.significant);
    BiasEstimate f = EstimateBias(means, 1.2);                  // f: bias -0.1, z -14.142, significant: too dark
    CHECK(Near(f.bias, -0.1, 1e-12) && Near(f.z, -14.142, 0.0005) && f.significant);
    WRONG("sign_decides", !f.significant);                      // By hand 3
    BiasEstimate g = EstimateBias(means, 1.0, 20.0);            // g: z 14.142, not significant: not past 20
    CHECK(Near(g.z, 14.142, 0.0005) && !g.significant);
}

// Step 9: the table of one estimate by numbers, the crumbs, the further cases and By hand 1 and 2.
TRACE(byhand_step9)
{
    const double m[5] = {1.10, 1.12, 1.08, 1.11, 1.09};
    double q = 0.0;
    for (double v : m) q += (v - 1.1) * (v - 1.1);
    CHECK(Near(q, 0.001, 1e-12) && Near(q / 4.0, 0.00025, 1e-12) && Near(std::sqrt(q / 4.0), 0.0158, 0.00005));
    CHECK(Near(std::sqrt(q / 4.0) / std::sqrt(5.0), 0.0070711, 5e-8));
    const double same = (0.8 + 0.8 + 0.8) / 3.0;
    CHECK(same == 0.8000000000000002);
    const std::vector<double> none, one{1.5}, three{0.8, 0.8, 0.8}, big{987654.3, 987654.3, 987654.3}, onIt{1.0, 3.0},
        fives{1, 2, 3, 4, 5};
    const BiasEstimate n0 = EstimateBias(none, 1.0);
    CHECK(std::isinf(n0.standardError) && n0.z == 0.0 && !n0.significant && n0.mean == 0.0 && n0.bias == 0.0 && n0.renders == 0u);
    const BiasEstimate n1 = EstimateBias(one, 1.0);
    CHECK(n1.mean == 1.5 && n1.bias == 0.5 && std::isinf(n1.standardError) && n1.z == 0.0 && !n1.significant);
    const BiasEstimate s8 = EstimateBias(three, 0.8);
    CHECK(s8.z == 0.0 && !s8.significant);
    WRONG("no_tolerance", Near(s8.z, 1.4, 0.05));                                         // By hand 2
    CHECK(Near(s8.standardError, 8e-17, 0.5e-17) && Near(s8.bias, 1.1e-16, 0.05e-16));   // the crumbs
    CHECK(Near(s8.bias / s8.standardError, 1.4, 0.05));
    CHECK(Near(s8.standardError, 7.9e-17, 0.05e-17));
    const BiasEstimate s7 = EstimateBias(three, 0.7);
    CHECK(std::isinf(s7.z) && s7.z > 0.0 && s7.significant);
    const BiasEstimate s9 = EstimateBias(three, 0.9);
    CHECK(s9.z == -std::numeric_limits<double>::infinity() && s9.significant);
    const BiasEstimate b = EstimateBias(big, 987654.3);
    CHECK(b.z == 0.0 && Near(b.standardError, 8e-11, 0.5e-11) && b.standardError > 1e-12);
    const BiasEstimate t = EstimateBias(onIt, -1.0);
    CHECK(t.z == 3.0 && !t.significant);
    const BiasEstimate u = EstimateBias(fives, 3.0);
    CHECK(Near(u.standardError, 0.7071, 0.00005) && u.z == 0.0 && !u.significant);
    WRONG("divide_by_n", Near(u.standardError, 0.6325, 0.00005));                         // By hand 1
    CHECK(-std::numeric_limits<double>::infinity() < -1e308 && std::fabs(-std::numeric_limits<double>::infinity()) ==
          std::numeric_limits<double>::infinity());                                       // the reminder
    CHECK(size_t(0) - 1u == SIZE_MAX);                                                    // nudge 2: it wraps round
}

TRACE(step10)
{
    uint32_t a = RendersToDetect(0.001, 0.002);     // a: 36: (3 x 0.002 / 0.001)^2
    CHECK(a == 36u);
    uint32_t b = RendersToDetect(-0.001, 0.002);    // b: 36: the bias's size counts, not its sign
    CHECK(b == 36u);
    uint32_t c = RendersToDetect(0.0008, 0.0022);   // c: 69: needed is 68.0625, rounded up
    CHECK(c == 69u && (3.0 * 0.0022 / 0.0008) * (3.0 * 0.0022 / 0.0008) == 68.0625);
    uint32_t d = RendersToDetect(0.005, 0.001);     // d: 2: needed is 0.36, but one render has no spread
    CHECK(d == 2u && Near((3.0 * 0.001 / 0.005) * (3.0 * 0.001 / 0.005), 0.36, 1e-12));
    WRONG("at_least_1", d == 1u);                   // By hand 2
    uint32_t e = RendersToDetect(0.0, 0.1);         // e: UINT32_MAX: a bias of 0 never shows
    CHECK(e == UINT32_MAX);
    WRONG("no_zero_check", e == UINT32_MAX);        // By hand 3: all the same
    uint32_t f = RendersToDetect(0.001, 100.0);     // f: UINT32_MAX: needed is 9e10, past 32 bits
    CHECK(f == UINT32_MAX && Near((3.0 * 100.0 / 0.001) * (3.0 * 100.0 / 0.001), 9e10, 1.0));
    uint32_t g = RendersToDetect(0.001, 0.05);      // g: 22500
    CHECK(g == 22500u);
    WRONG("no_step_back", g == 22501u);             // By hand 1
    WRONG("if_not_while", g == 22500u);             // Also required: one step back is enough here
}

// Step 10: the table, By hand 3's arithmetic, Also required, and the reminder.
TRACE(byhand_step10)
{
    const double r = 3.0 * 0.05 / 0.001;
    CHECK(r * r == 22500.000000000007 && std::ceil(r * r) == 22501.0);
    volatile double zero = 0.0;
    const double inf = 3.0 * 0.1 / std::fabs(zero);
    CHECK(Near(3.0 * 0.1, 0.3, 1e-15) && std::isinf(inf) && inf * inf >= 4294967295.0);   // 0.3 / 0 is past the check
    const double nan = (3.0 * zero / std::fabs(zero)) * (3.0 * zero / std::fabs(zero));
    CHECK(std::isnan(nan) && !(nan >= 4294967295.0) && !(nan < 4294967295.0));          // no comparison catches it
    CHECK(uint32_t(68.9) == 68u && std::ceil(68.0625) == 69.0);
    CHECK(4294967295.0 == double(UINT32_MAX));
}
