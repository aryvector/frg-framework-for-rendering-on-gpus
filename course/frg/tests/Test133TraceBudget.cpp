// Lesson 133 · Performance of tracing: from measurements to settings
#include "TestSupport.hpp"
#include <RayTracing/TraceBudget.hpp>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

using namespace FRG::RayTracing;

namespace
{
bool Near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) <= eps; }
// With a model of 1 ms per million rays and nothing fixed, at 1000 x 1000 one ray per pixel costs
// exactly 1 ms, so an option's raysPerPixel is its milliseconds, and the choices read plainly.
const LinearCost kOneMsPerRay{0.0, 1.0};
EffectOption Opt(const char* name, uint32_t rpp, double quality, double extraMs = 0.0)
{
    EffectOption o; o.name = name; o.raysPerPixel = rpp; o.quality = quality; o.extraMs = extraMs; return o;
}
using Pick = std::optional<std::vector<uint32_t>>;
/// ChooseEffects at 1000 x 1000. A crash in it (an effect with no options, indexed anyway) is reported as the crash of
/// the test that called it, and the run ends there; an endless loop (a counter that never carries) never returns.
Pick Chosen(const std::vector<std::vector<EffectOption>>& effects, const LinearCost& cost, double budgetMs)
{
    return ChooseEffects(effects, cost, 1000u, 1000u, budgetMs);
}
} // namespace

TEST_SUITE("L133") {

FRG_TEST("Two timings determine the line",
         "An effect timed at 1 and 3 million rays, taking 3 and 7 ms: 2 ms per million rays, and 1 ms "
         "that does not depend on the rays at all: the dispatch's own cost.",
         "Least squares: slope = covariance / variance of the ray counts; intercept = mean ms - slope x mean rays.")
{
    const auto c = FitLinearCost({{1e6, 3.0}, {3e6, 7.0}});
    REQUIRE(c.has_value());
    CHECK(Near(c->msPerMillionRays, 2.0));
    CHECK(Near(c->fixedMs, 1.0));
}

FRG_TEST("Noisy timings get the least-squares line",
         "1, 2 and 4 million rays in 2.0, 4.1 and 7.9 ms: the best line has slope 1.957 (13.7 / 7) and "
         "intercept 0.1, not the line through the first and last, slope 1.967.",
         "Use every sample, not the first and last.")
{
    const auto c = FitLinearCost({{1e6, 2.0}, {2e6, 4.1}, {4e6, 7.9}});
    REQUIRE(c.has_value());
    CHECK(Near(c->msPerMillionRays, 13.7 / 7.0, 1e-9));
    CHECK(Near(c->fixedMs, 0.1, 1e-9));
}

FRG_TEST("One ray count cannot determine a line",
         "Timing the same setting twice says how noisy it is, not how cost grows with rays.",
         "Empty when fewer than two different ray counts are given. Compare the counts themselves: three timings at "
         "100,000 rays have a mean of 0.10000000000000002 million, so their spread comes out 6e-34, not 0.")
{
    CHECK_FALSE(FitLinearCost({}).has_value());
    CHECK_FALSE(FitLinearCost({{2e6, 4.0}, {2e6, 4.4}}).has_value());
    // 0.1 million is not exact in binary: the mean of three of them differs from each in the last bit.
    CHECK_FALSE(FitLinearCost({{1e5, 4.0}, {1e5, 4.1}, {1e5, 4.2}}).has_value());
}

FRG_TEST("A prediction is never negative",
         "Noise can give a fit a negative intercept; a GPU cannot finish in negative time.",
         "Clamp the prediction at zero.")
{
    const LinearCost c{-0.5, 1.0};
    CHECK(Near(PredictMs(c, 0.0), 0.0));
    CHECK(Near(PredictMs(c, 2e6), 1.5));
}

FRG_TEST("Rays follow resolution and rays per pixel",
         "At 1920 x 1080, half resolution is 960 x 540, a quarter of the pixels, and two rays each is "
         "1,036,800 rays. Odd sizes round down: 1921 at half is 960.",
         "uint64_t(width x scale) x uint64_t(height x scale) x raysPerPixel.")
{
    EffectOption half = Opt("half", 2u, 1.0); half.resolutionScale = 0.5f;
    CHECK(RaysFor(half, 1920u, 1080u) == 1036800u);
    CHECK(RaysFor(Opt("full", 1u, 1.0), 1920u, 1080u) == 2073600u);
    CHECK(RaysFor(half, 1921u, 1080u) == 1036800u);
    CHECK(RaysFor(Opt("off", 0u, 0.0), 1920u, 1080u) == 0u);
    CHECK(RaysFor(Opt("big", 1u, 1.0), 65536u, 65536u) == 4294967296u);            // the product in 64 bits
}

FRG_TEST("A resolution scale of 0 or below traces nothing",
         "A scale is a fraction of each axis: 0 is no pixels, and a negative one is a mistake, not a "
         "huge number of rays.",
         "Take a scale that is not above 0 as 0.")
{
    EffectOption none = Opt("none", 4u, 1.0);
    none.resolutionScale = 0.0f;
    CHECK(RaysFor(none, 1920u, 1080u) == 0u);
    none.resolutionScale = -0.5f;
    CHECK(RaysFor(none, 1920u, 1080u) == 0u);
}

FRG_TEST("An option pays its rays, its fixed cost if it traces, and its extra passes",
         "Tracing one ray per pixel with a filter after it: the trace's fixed and per-ray cost, plus "
         "the filter's own. An option that traces nothing pays no trace dispatch.",
         "OptionMs = (rays > 0 ? PredictMs(cost, rays) : 0) + extraMs.")
{
    const LinearCost c{3.0, 1.0};
    CHECK(Near(OptionMs(Opt("off", 0u, 0.0), c, 1000u, 1000u), 0.0));
    CHECK(Near(OptionMs(Opt("one", 1u, 1.0), c, 1000u, 1000u), 4.0));
    CHECK(Near(OptionMs(Opt("filtered", 1u, 1.0, 2.0), c, 1000u, 1000u), 6.0));
    CHECK(Near(OptionMs(Opt("filter only", 0u, 1.0, 2.0), c, 1000u, 1000u), 2.0));
}

FRG_TEST("With room to spare, every effect gets its best option",
         "A budget larger than everything together: nothing to give up.",
         "The most total quality that fits.")
{
    const std::vector<std::vector<EffectOption>> fx = {{Opt("off", 0u, 0.0), Opt("low", 1u, 1.0), Opt("high", 4u, 3.0)},
                                                       {Opt("off", 0u, 0.0), Opt("on", 2u, 2.0)}};
    const auto pick = Chosen(fx, kOneMsPerRay, 100.0);
    REQUIRE(pick.has_value());
    CHECK(*pick == std::vector<uint32_t>{2u, 1u});
}

FRG_TEST("With no time at all, everything is off",
         "A budget of zero: only options that cost nothing fit.",
         "Off options cost nothing and are always feasible.")
{
    const std::vector<std::vector<EffectOption>> fx = {{Opt("off", 0u, 0.0), Opt("on", 1u, 1.0)}, {Opt("off", 0u, 0.0), Opt("on", 1u, 1.0)}};
    const auto pick = Chosen(fx, kOneMsPerRay, 0.0);
    REQUIRE(pick.has_value());
    CHECK(*pick == std::vector<uint32_t>{0u, 0u});
}

FRG_TEST("The best combination, not the best ratio first",
         "Occlusion: small (2 ms, quality 3) or large (8 ms, quality 9); shadows: 2 ms, quality 1; a "
         "budget of 10. Taking the best quality per millisecond first, the small occlusion, ends at "
         "quality 4. Large occlusion and shadows fit exactly, for 10.",
         "Try every combination.")
{
    const std::vector<std::vector<EffectOption>> fx = {{Opt("off", 0u, 0.0), Opt("small", 2u, 3.0), Opt("large", 8u, 9.0)},
                                                       {Opt("off", 0u, 0.0), Opt("shadows", 2u, 1.0)}};
    const auto pick = Chosen(fx, kOneMsPerRay, 10.0);
    REQUIRE(pick.has_value());
    CHECK(*pick == std::vector<uint32_t>{2u, 1u});
}

FRG_TEST("Each running effect pays its own fixed cost",
         "3 ms per dispatch and 1 ms per million rays: two effects of one ray each cost 8 ms, not 5. "
         "Within 7 ms only one fits, however few rays the other traces.",
         "The fixed cost is per option that traces, not per frame.")
{
    const std::vector<std::vector<EffectOption>> fx = {{Opt("off", 0u, 0.0), Opt("a", 1u, 2.0)}, {Opt("off", 0u, 0.0), Opt("b", 1u, 1.0)}};
    const auto pick = Chosen(fx, LinearCost{3.0, 1.0}, 7.0);
    REQUIRE(pick.has_value());
    CHECK(*pick == std::vector<uint32_t>{1u, 0u});
}

FRG_TEST("Equal quality goes to the cheaper option, then the earlier",
         "Two settings that look the same: take the one that leaves time for something else; if they "
         "cost the same too, the smaller index list, so the choice does not depend on the order they are tried in.",
         "Compare total quality, then total milliseconds, then indices.")
{
    const std::vector<std::vector<EffectOption>> cheaper = {{Opt("pricey", 4u, 2.0), Opt("cheap", 2u, 2.0)}};
    CHECK(Chosen(cheaper, kOneMsPerRay, 10.0) == std::vector<uint32_t>{1u});
    const std::vector<std::vector<EffectOption>> same = {{Opt("first", 2u, 2.0), Opt("second", 2u, 2.0)}};
    CHECK(Chosen(same, kOneMsPerRay, 10.0) == std::vector<uint32_t>{0u});
    // two effects, either of which alone fits: the first effect's lower option decides
    const std::vector<std::vector<EffectOption>> two = {{Opt("off", 0u, 0.0), Opt("a", 2u, 1.0)}, {Opt("off", 0u, 0.0), Opt("b", 2u, 1.0)}};
    CHECK(Chosen(two, kOneMsPerRay, 3.0) == std::vector<uint32_t>{0u, 1u});
}

FRG_TEST("An effect with no options, or no combination that fits, is refused",
         "An effect must say how it can run, including off. And if nothing fits, no off option and "
         "the cheapest setting over budget, there is no honest answer.",
         "Empty for an effect without options, and when no combination fits.")
{
    CHECK_FALSE(Chosen({{Opt("off", 0u, 0.0)}, {}}, kOneMsPerRay, 10.0).has_value());
    CHECK_FALSE(Chosen({{Opt("must run", 4u, 1.0)}}, kOneMsPerRay, 3.0).has_value());
}

FRG_TEST("No effects at all is an empty choice, and it fits",
         "A frame with nothing to trace: the one combination, of nothing, costs 0 ms and fits any budget "
         "that is not negative.",
         "Keep whether a combination was found apart from the combination itself, which may be empty.")
{
    const auto none = Chosen({}, kOneMsPerRay, 0.0);
    REQUIRE(none.has_value());
    CHECK(none->empty());
    CHECK_FALSE(Chosen({}, kOneMsPerRay, -1.0).has_value());
}

FRG_TEST("A filter's own cost counts against the budget",
         "One ray per pixel with a filter (1 + 2 ms) against sixteen rays unfiltered (16 ms), within 5 ms: "
         "the filtered option fits; the sixteen-ray one does not, whatever its quality.",
         "OptionMs includes extraMs.")
{
    const std::vector<std::vector<EffectOption>> fx = {{Opt("off", 0u, 0.0), Opt("one ray", 1u, 0.3), Opt("one ray, filtered", 1u, 0.8, 2.0), Opt("sixteen rays", 16u, 0.9)}};
    CHECK(Chosen(fx, kOneMsPerRay, 5.0) == std::vector<uint32_t>{2u});
    CHECK(Chosen(fx, kOneMsPerRay, 2.5) == std::vector<uint32_t>{1u});
}

} // TEST_SUITE
