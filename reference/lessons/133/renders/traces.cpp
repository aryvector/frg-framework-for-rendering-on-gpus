// Lesson 133's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 133 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/RayTracing/TraceBudget.cpp), which is linked first, so the answer's
// definitions are what runs. Nothing here needs a GPU: the five functions are arithmetic. The numbers of Steps 2, 3
// and 6 are run 1 and run 3 of renders/timing.out (18 December 2026), copied here as the page quotes them.
#include <RayTracing/TraceBudget.hpp>
#include "trace_support.hpp"

#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>

using namespace FRG::RayTracing;

namespace
{
bool Near(double a, double b, double eps) { return std::fabs(a - b) <= eps; }
using Pick = std::optional<std::vector<uint32_t>>;
bool Is(const Pick& p, std::vector<uint32_t> v) { return p.has_value() && *p == v; }
// Step 2's five options of Lesson 131's occlusion, quality 1 - error / 15; the filter's time is the run's.
std::vector<std::vector<EffectOption>> Occlusion(double filterMs)
{
    return {{{"off", 0u, 1.0f, 0.0, 0.0},
             {"one ray", 1u, 1.0f, 0.0, 1.0 - 12.7 / 15.0},
             {"four rays", 4u, 1.0f, 0.0, 1.0 - 5.1 / 15.0},
             {"one ray, filtered", 1u, 1.0f, filterMs, 1.0 - 2.7 / 15.0},
             {"sixteen rays", 16u, 1.0f, 0.0, 1.0 - 1.9 / 15.0}}};
}
} // namespace

// Step 2: run 1's numbers, as the page works them.
TRACE(byhand_step2)
{
    CHECK(Near(1000.0 / 60.0, 16.7, 0.05));                      // Step 1: a frame at 60 frames a second
    CHECK(Near(0.188 + 4.07 * 0.016384, 0.255, 0.0005));         // Step 6: one ray on run 1's line
    CHECK(Near(0.840 / 0.255, 3.29, 0.01));                    // the filter alone, about 3.3 times the one-ray trace
    CHECK(Near(65.343 / 0.255, 256.2, 0.1));                     // the first dispatch, about 250 times the timed one
    CHECK(16384 - 12100 == 4284);                                // the pixels that see the sky
    CHECK(Near(4.06 * 16384.0 / 12100.0, 5.50, 0.005));          // fit133.out's slope, 4.06, counted by the hit pixels
    CHECK(Near(1.0 - 12.7 / 15.0, 0.153, 0.001) && Near(1.0 - 5.1 / 15.0, 0.660, 0.001));
    CHECK(Near(1.0 - 2.7 / 15.0, 0.820, 0.001) && Near(1.0 - 1.9 / 15.0, 0.873, 0.001));
    // run 1's line through the answer's code gives the predictions timing.out printed (to its rounding of the line)
    const LinearCost run1{0.188, 4.07};
    const auto fx = Occlusion(0.840);
    CHECK(Near(OptionMs(fx[0][1], run1, 128u, 128u), 0.255, 0.001));
    CHECK(Near(OptionMs(fx[0][2], run1, 128u, 128u), 0.454, 0.001));
    CHECK(Near(OptionMs(fx[0][3], run1, 128u, 128u), 1.095, 0.001));
    CHECK(Near(OptionMs(fx[0][4], run1, 128u, 128u), 1.254, 0.002));
    CHECK((Is(ChooseEffects(fx, run1, 128u, 128u, 0.8), {2u})));   // within 0.8 ms: four rays
    CHECK((Is(ChooseEffects(fx, run1, 128u, 128u, 1.2), {3u})));   // within 1.2 ms: one ray, filtered
}

// Step 3: run 3, where sixteen rays fitted within 1.2 ms.
TRACE(byhand_step3)
{
    const LinearCost run3{0.188, 3.58};
    const auto fx = Occlusion(0.822);
    CHECK(Near(OptionMs(fx[0][4], run3, 128u, 128u), 1.128, 0.002));
    CHECK((Is(ChooseEffects(fx, run3, 128u, 128u, 1.2), {4u})));
    // Step 10, By hand 3: within 1.1 ms, one ray filtered (1.068 in run 3's terminal) fits and sixteen rays do not
    CHECK(Near(OptionMs(fx[0][3], run3, 128u, 128u), 1.068, 0.001));
    CHECK((Is(ChooseEffects(fx, run3, 128u, 128u, 1.1), {3u})));
}

// Step 5's table: least squares through 1, 2 and 4 million rays in 2.0, 4.1 and 7.9 ms, by hand.
TRACE(byhand_step5)
{
    const double x[3] = {1.0, 2.0, 4.0}, y[3] = {2.0, 4.1, 7.9};
    const double mx = (x[0] + x[1] + x[2]) / 3.0, my = (y[0] + y[1] + y[2]) / 3.0;
    CHECK(Near(mx, 2.333, 0.001) && Near(my, 4.667, 0.001));
    CHECK(Near(x[0] - mx, -1.333, 0.001) && Near(y[0] - my, -2.667, 0.001) && Near((x[0] - mx) * (y[0] - my), 3.556, 0.001));
    CHECK(Near(x[1] - mx, -0.333, 0.001) && Near(y[1] - my, -0.567, 0.001) && Near((x[1] - mx) * (y[1] - my), 0.189, 0.001));
    CHECK(Near(x[2] - mx, 1.667, 0.001) && Near(y[2] - my, 3.233, 0.001) && Near((x[2] - mx) * (y[2] - my), 5.389, 0.001));
    CHECK(Near((x[0] - mx) * (x[0] - mx), 1.778, 0.001) && Near((x[1] - mx) * (x[1] - mx), 0.111, 0.001));
    CHECK(Near((x[2] - mx) * (x[2] - mx), 2.778, 0.001));
    double sxy = 0.0, sxx = 0.0;
    for (int i = 0; i < 3; ++i) { sxy += (x[i] - mx) * (y[i] - my); sxx += (x[i] - mx) * (x[i] - mx); }
    CHECK(Near(sxy, 9.133, 0.001) && Near(sxx, 4.667, 0.001));
    CHECK(Near(sxy / sxx, 1.957, 0.001) && Near(sxy / sxx, 13.7 / 7.0, 1e-12));
    CHECK(Near(my - sxy / sxx * mx, 0.1, 1e-12));
    // the line through the first and last points instead
    CHECK(Near((7.9 - 2.0) / 3.0, 1.967, 0.001));
}

TRACE(step8)
{
    std::vector<CostSample> two{{1e6, 3.0}, {3e6, 7.0}};      // 1 and 3 million rays, in 3 and 7 ms
    std::optional<LinearCost> a = FitLinearCost(two);       // a: fixedMs 1, msPerMillionRays 2
    CHECK(a.has_value() && Near(a->fixedMs, 1.0, 1e-9) && Near(a->msPerMillionRays, 2.0, 1e-9));
    std::vector<CostSample> noisy{{1e6, 2.0}, {2e6, 4.1}, {4e6, 7.9}};
    std::optional<LinearCost> b = FitLinearCost(noisy);     // b: fixedMs 0.1, msPerMillionRays 1.957 (13.7 / 7)
    CHECK(b.has_value() && Near(b->fixedMs, 0.1, 1e-9) && Near(b->msPerMillionRays, 13.7 / 7.0, 1e-9));
    std::vector<CostSample> same{{2e6, 4.0}, {2e6, 4.4}};
    std::optional<LinearCost> c = FitLinearCost(same);      // c: empty: one ray count, timed twice
    CHECK(!c.has_value());
    double p = PredictMs(*b, 3e6);                          // p: 5.971: 0.1 + 1.957 x 3
    CHECK(Near(p, 0.1 + 13.7 / 7.0 * 3.0, 1e-9) && Near(p, 5.971, 0.001));
    double q = PredictMs(LinearCost{-0.5, 1.0}, 0.0);       // q: 0, not -0.5
    CHECK(q == 0.0);
    WRONG("negative_allowed", q == -0.5);                   // By hand 3
}

// Step 8's table and By hand.
TRACE(byhand_step8)
{
    CHECK((!FitLinearCost({}).has_value()));
    const std::vector<CostSample> tenth{{1e5, 4.0}, {1e5, 4.1}, {1e5, 4.2}};
    CHECK(!FitLinearCost(tenth).has_value());
    WRONG("spread", FitLinearCost(tenth).has_value());      // By hand 1: a line, where there is none
    // the spread of the three x, as the version computes it: about 6e-34, not 0
    double m = 0.0, v = 0.0;
    for (const CostSample& s : tenth) m += s.rays / 1e6;
    m /= 3.0;
    for (const CostSample& s : tenth) v += (s.rays / 1e6 - m) * (s.rays / 1e6 - m);
    CHECK(m == 0.10000000000000002 && m != 0.1);
    CHECK(v > 5e-34 && v < 7e-34);
    CHECK((PredictMs(LinearCost{-0.5, 1.0}, 2e6) == 1.5));   // the table's last row
    // By hand 2: run 1's line at eight rays a pixel, 131,072 rays; timing.out's median there was 0.728
    CHECK((Near(PredictMs(LinearCost{0.188, 4.07}, 131072.0), 0.721, 0.0005)));
    CHECK((Near(0.728 - PredictMs(LinearCost{0.188, 4.07}, 131072.0), 0.007, 0.001)));
}

TRACE(step9)
{
    EffectOption half{"half", 2u, 0.5f, 0.0, 1.0};       // 2 rays a pixel at half scale, no extra pass, quality 1
    uint64_t a = RaysFor(half, 1920u, 1080u);            // a: 1,036,800: 960 x 540 pixels x 2
    CHECK(a == 1036800u);
    uint64_t b = RaysFor(half, 1921u, 1080u);            // b: 1,036,800: 960.5 rounds down to 960
    CHECK(b == 1036800u);
    LinearCost line{3.0, 1.0};                           // 3 ms fixed, 1 ms a million rays
    EffectOption filtered{"filtered", 1u, 1.0f, 2.0, 1.0};
    double c = OptionMs(filtered, line, 1000u, 1000u);   // c: 6: a million rays, 3 + 1, and the 2 ms extra
    CHECK(c == 6.0);
    EffectOption filterOnly{"filter only", 0u, 1.0f, 2.0, 1.0};
    double d = OptionMs(filterOnly, line, 1000u, 1000u); // d: 2: no rays, so no fixed cost; the 2 ms extra
    CHECK(d == 2.0);
    WRONG("fixed_when_off", d == 5.0);                   // By hand 2
}

// Step 9's table and By hand.
TRACE(byhand_step9)
{
    EffectOption none{"none", 4u, 0.0f, 0.0, 1.0};
    CHECK(RaysFor(none, 1920u, 1080u) == 0u);
    none.resolutionScale = -0.5f;
    CHECK(RaysFor(none, 1920u, 1080u) == 0u);
    CHECK((RaysFor(EffectOption{"off", 0u, 1.0f, 0.0, 0.0}, 1920u, 1080u) == 0u));
    CHECK((RaysFor(EffectOption{"full", 1u, 1.0f, 0.0, 1.0}, 1920u, 1080u) == 2073600u));
    const EffectOption big{"big", 1u, 1.0f, 0.0, 1.0};
    CHECK(RaysFor(big, 65536u, 65536u) == 4294967296u);
    WRONG("product32", RaysFor(big, 65536u, 65536u) == 0u);          // By hand 1
    const LinearCost line{3.0, 1.0};
    CHECK((OptionMs(EffectOption{"off", 0u, 1.0f, 0.0, 0.0}, line, 1000u, 1000u) == 0.0));
    CHECK((OptionMs(EffectOption{"one", 1u, 1.0f, 0.0, 1.0}, line, 1000u, 1000u) == 4.0));
    // By hand 3: four rays a pixel at a scale of 0.3, 128 by 128, on run 1's line: 38 x 38 x 4 rays
    const EffectOption small{"four at 0.3", 4u, 0.3f, 0.0, 1.0};
    CHECK(RaysFor(small, 128u, 128u) == 5776u);
    CHECK((Near(OptionMs(small, LinearCost{0.188, 4.07}, 128u, 128u), 0.2115, 0.0001)));
}

TRACE(step10)
{
    std::vector<std::vector<EffectOption>> effects{
        {{"off", 0u, 1.0f, 0.0, 0.0}, {"small", 2u, 1.0f, 0.0, 3.0}, {"large", 8u, 1.0f, 0.0, 9.0}},   // occlusion
        {{"off", 0u, 1.0f, 0.0, 0.0}, {"shadows", 2u, 1.0f, 0.0, 1.0}}};                            // shadows
    LinearCost line{0.0, 1.0};   // at 1,000 by 1,000, an option's rays a pixel are its milliseconds
    std::optional<std::vector<uint32_t>> a = ChooseEffects(effects, line, 1000u, 1000u, 10.0);
    // a: {2, 1}: large and shadows, 10 ms, quality 10
    CHECK((Is(a, {2u, 1u})));
    WRONG("best_ratio_first", (Is(a, {1u, 1u})));                  // By hand 1
    std::optional<std::vector<uint32_t>> b = ChooseEffects(effects, line, 1000u, 1000u, 0.0);
    // b: {0, 0}: only the two offs fit
    CHECK((Is(b, {0u, 0u})));
    std::optional<std::vector<uint32_t>> c = ChooseEffects(effects, LinearCost{3.0, 1.0}, 1000u, 1000u, 7.0);
    // c: {1, 0}: small alone, 5 ms; small and shadows would be 10, each paying the 3 ms fixed
    CHECK((Is(c, {1u, 0u})));
    CHECK((OptionMs(effects[0][1], LinearCost{3.0, 1.0}, 1000u, 1000u) + OptionMs(effects[1][1], LinearCost{3.0, 1.0}, 1000u, 1000u) == 10.0));
}

// Step 10's table and By hand.
TRACE(byhand_step10)
{
    const LinearCost line{0.0, 1.0};
    const EffectOption off{"off", 0u, 1.0f, 0.0, 0.0};
    CHECK((!ChooseEffects({{off}, {}}, line, 1000u, 1000u, 10.0).has_value()));
    CHECK((!ChooseEffects({{EffectOption{"must run", 4u, 1.0f, 0.0, 1.0}}}, line, 1000u, 1000u, 3.0).has_value()));
    WRONG("none_fits_empty", (Is(ChooseEffects({{EffectOption{"must run", 4u, 1.0f, 0.0, 1.0}}}, line, 1000u, 1000u, 3.0), {})));
    const Pick none = ChooseEffects({}, line, 1000u, 1000u, 0.0);
    CHECK(none.has_value() && none->empty());
    CHECK((!ChooseEffects({}, line, 1000u, 1000u, -1.0).has_value()));
    CHECK((Is(ChooseEffects({{EffectOption{"pricey", 4u, 1.0f, 0.0, 2.0}, EffectOption{"cheap", 2u, 1.0f, 0.0, 2.0}}},
                           line, 1000u, 1000u, 10.0), {1u})));
    CHECK((Is(ChooseEffects({{EffectOption{"first", 2u, 1.0f, 0.0, 2.0}, EffectOption{"second", 2u, 1.0f, 0.0, 2.0}}},
                           line, 1000u, 1000u, 10.0), {0u})));
    // By hand 2: either of two effects fits alone, at the same cost and quality
    const std::vector<std::vector<EffectOption>> two = {{off, EffectOption{"a", 2u, 1.0f, 0.0, 1.0}},
                                                        {off, EffectOption{"b", 2u, 1.0f, 0.0, 1.0}}};
    CHECK((Is(ChooseEffects(two, line, 1000u, 1000u, 3.0), {0u, 1u})));
    WRONG("last_of_equals", (Is(ChooseEffects(two, line, 1000u, 1000u, 3.0), {1u, 0u})));
    // the table's room-to-spare row: Step 10's example within 100 ms
    const std::vector<std::vector<EffectOption>> effects{
        {off, EffectOption{"small", 2u, 1.0f, 0.0, 3.0}, EffectOption{"large", 8u, 1.0f, 0.0, 9.0}},
        {off, EffectOption{"shadows", 2u, 1.0f, 0.0, 1.0}}};
    CHECK((Is(ChooseEffects(effects, line, 1000u, 1000u, 100.0), {2u, 1u})));
    // the counter's order: {1, 0} is tried before {0, 1}
    CHECK((std::vector<uint32_t>{0u, 1u} < std::vector<uint32_t>{1u, 0u}));
}
