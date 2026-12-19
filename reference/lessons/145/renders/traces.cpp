// Lesson 145's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 145 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/PathTracing/Reservoir.cpp), which is linked first, so the answer's
// definitions are what runs. Nothing here needs a GPU: the five functions are arithmetic on the CPU.
#include <PathTracing/Random.hpp>
#include <PathTracing/Reservoir.hpp>
#include "trace_support.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>

using namespace FRG::PathTracing;

namespace
{
bool Near(double a, double b, double within) { return std::fabs(a - b) <= within; }
// One stream of weights 1, 2, 3, 4 with the given u for each offer; the candidate kept at the end.
uint32_t KeptOfFour(float u0, float u1, float u2, float u3)
{
    Reservoir r;
    const float u[4] = {u0, u1, u2, u3};
    for (uint32_t k = 0; k < 4u; ++k) UpdateReservoir(r, k, float(k + 1u), 1.0f, u[k]);
    return r.sample;
}
} // namespace

// ---- Step 1: weights 1, 2, 3, 4; the chance each is kept at its offer and to the end (the figure's arithmetic)
TRACE(byhand_step1)
{
    CHECK(Near(1.0 * (1.0 / 3.0) * (3.0 / 6.0) * (6.0 / 10.0), 0.1, 1e-12));
    CHECK(Near((2.0 / 3.0) * (3.0 / 6.0) * (6.0 / 10.0), 0.2, 1e-12));
    CHECK(Near((3.0 / 6.0) * (6.0 / 10.0), 0.3, 1e-12));
    CHECK(Near(1.0 - 2.0 / 3.0, 1.0 / 3.0, 1e-12));                 // candidate 0 survives candidate 1: the old sum over the new
    CHECK(sizeof(Reservoir) == 20u);                                // five 4-byte fields
}

// ---- Step 2: two candidates, 0.2 and 0.8, target x, uniform p; W and f(y) x W for each choice; the average
TRACE(byhand_step2)
{
    const double w8 = 1.0 / (2.0 * 0.8), w2 = 1.0 / (2.0 * 0.2);
    CHECK(Near(w8, 0.625, 1e-12) && Near(w2, 2.5, 1e-12));
    CHECK(Near(0.64 * w8, 0.4, 1e-12) && Near(0.04 * w2, 0.1, 1e-12));
    CHECK(Near(0.8 * 0.4 + 0.2 * 0.1, 0.34, 1e-12) && Near((0.04 + 0.64) / 2.0, 0.34, 1e-12));
    // the same with the framework's functions: u 0 keeps 0.8 (the first offer is always kept, then 0 x 1 < 0.8)
    Reservoir r;
    UpdateReservoir(r, 0u, 0.2f, 0.2f, 0.0f);
    UpdateReservoir(r, 1u, 0.8f, 0.8f, 0.0f);
    FinalizeReservoir(r);
    CHECK(r.sample == 1u && Near(r.contributionWeight, 0.625, 1e-6));
    Reservoir s;                                                    // u 0.9 for the second: 0.9 x 1 is not below 0.8
    UpdateReservoir(s, 0u, 0.2f, 0.2f, 0.0f);
    UpdateReservoir(s, 1u, 0.8f, 0.8f, 0.9f);
    FinalizeReservoir(s);
    CHECK(s.sample == 0u && Near(s.contributionWeight, 2.5, 1e-6));
}

// ---- Step 3: one plain sample's spread, and the floor with endless candidates (y drawn with pdf 2y, estimate y / 2)
TRACE(byhand_step3)
{
    CHECK(Near(std::sqrt(1.0 / 5.0 - 1.0 / 9.0), 0.2981, 0.00005));
    CHECK(Near(std::sqrt(1.0 / 8.0 - 1.0 / 9.0), 0.1179, 0.00005));
    CHECK(Near(0.1527 / 0.2981, 0.51, 0.005));                     // about half
}

// ---- Step 4: a finished reservoir offered as one candidate: p_hat x W x M
TRACE(byhand_step4)
{
    Reservoir other{1u, 2.0f, 6.0f, 3u, 0.0f};
    FinalizeReservoir(other);
    CHECK(other.contributionWeight == 1.0f);
    CHECK(2.0f * other.contributionWeight * float(other.count) == other.weightSum);   // its own pixel: the sum it saw
    CHECK(0.5f * other.contributionWeight * float(other.count) == 1.5f);              // another pixel, p_hat 0.5
}

// ---- Step 5: the one pixel a step off, (137, 124) in band C, one plain sample: x squared, then times 255
TRACE(byhand_step5)
{
    Rng rng = PixelRng(137u, 124u, 256u, 0u);
    const float x = NextFloat(rng);
    volatile float v = x * x;                                        // as the shader: one rounding, in float
    CHECK(Near(double(v), 0.998039, 0.0000005));
    CHECK(Near(double(v) * 255.0, 254.500008, 0.0000005));         // the CPU's prediction, in double: 255
    volatile float stored = v * 255.0f;
    CHECK(stored == 254.5f);                                        // in float: exactly the tie
    // band A's shares, and case 2's (the sum after the test): only candidates 2 and 3, a third and two thirds
    CHECK(Near(1.0 / 3.0, 0.333, 0.0005) && Near(2.0 / 3.0, 0.667, 0.0005));
    CHECK(Near(0.3362 / 4.0, 0.0840, 0.00006));                     // case 4: a quarter of band D's 0.3362 (make.out:17)
}

// ---- Step 8: offer one
TRACE(step8)
{
    Reservoir r;                                         // r: sample 0, targetPdf 0, weightSum 0, count 0
    CHECK(r.sample == 0u && r.targetPdf == 0.0f && r.weightSum == 0.0f && r.count == 0u);
    bool a = UpdateReservoir(r, 7u, 2.0f, 1.0f, 0.999f); // a: true;  r: sample 7, targetPdf 1, weightSum 2, count 1
    CHECK(a && r.sample == 7u && r.targetPdf == 1.0f && r.weightSum == 2.0f && r.count == 1u);
    bool b = UpdateReservoir(r, 8u, 0.0f, 1.0f, 0.0f);   // b: false; r: sample 7, targetPdf 1, weightSum 2, count 2
    CHECK(!b && r.sample == 7u && r.targetPdf == 1.0f && r.weightSum == 2.0f && r.count == 2u);
    WRONG("le", b && r.sample == 8u);
    bool c = UpdateReservoir(r, 3u, 6.0f, 0.5f, 0.5f);   // c: true;  r: sample 3, targetPdf 0.5, weightSum 8, count 3
    CHECK(c && r.sample == 3u && r.targetPdf == 0.5f && r.weightSum == 8.0f && r.count == 3u);
    WRONG("target_not_kept", c && r.sample == 3u && r.targetPdf == 0.0f);
    bool d = UpdateReservoir(r, 4u, 2.0f, 0.25f, 0.5f);  // d: false; r: sample 3, targetPdf 0.5, weightSum 10, count 4
    CHECK(!d && r.sample == 3u && r.targetPdf == 0.5f && r.weightSum == 10.0f && r.count == 4u);
}

// ---- Step 8: the further case (the keep test a multiplication) and the By-hand answers
TRACE(byhand_step8)
{
    CHECK(0.5f * 8.0f < 6.0f && !(0.5f * 10.0f < 2.0f));            // c and d, as the page says
    Reservoir r{3u, 1.0f, 0.28125f, 1u, 0.0f};
    const float u = ToUnitFloat(13094412u << 8u);
    CHECK(u == 13094412.0f / 16777216.0f);
    CHECK(u * 1.28125f == 0.99999994f && 0.99999994f < 1.0f);       // the product: below 1
    CHECK(1.0f / 1.28125f == u);                                     // the quotient: u itself, and u < u is false
    const bool kept = UpdateReservoir(r, 9u, 1.0f, 1.0f, u);
    CHECK(kept && r.sample == 9u && r.weightSum == 1.28125f && r.count == 2u);
    WRONG("division", !kept && r.sample == 3u);
    // By hand 1, the sum added after the test: weights 1 to 4, u 0.999 at every offer
    const uint32_t end = KeptOfFour(0.999f, 0.999f, 0.999f, 0.999f);
    CHECK(end == 0u);                                                // the answer: candidate 0, kept at its offer, never replaced
    WRONG("sum_after", end == 2u);                                   // candidate 2 meets a sum of 3: 0.999 x 3 < 3
    const uint32_t end2 = KeptOfFour(0.0f, 0.0f, 0.999f, 0.999f);
    WRONG("sum_after", end2 == 2u);
    const uint32_t end3 = KeptOfFour(0.999f, 0.999f, 0.999f, 0.5f);
    WRONG("sum_after", end3 == 3u);                                  // candidate 3: 0.5 x 6 < 4
    CHECK(end3 == 0u);                                               // the answer: 0.5 x 10 is not below 4
    CHECK(0.999f * 1.0f < 2.0f && 0.999f * 3.0f < 3.0f && 0.999f * 6.0f >= 4.0f && 0.5f * 6.0f < 4.0f);
}

// ---- Step 9: the contribution weight
TRACE(step9)
{
    Reservoir r{3u, 0.5f, 4.0f, 8u, 0.0f}; // r: sample 3, targetPdf 0.5, weightSum 4, count 8, contributionWeight 0
    CHECK(r.sample == 3u && r.targetPdf == 0.5f && r.weightSum == 4.0f && r.count == 8u && r.contributionWeight == 0.0f);
    FinalizeReservoir(r);                  // r.contributionWeight: 1, which is 4 / (8 x 0.5); the rest as it was
    CHECK(r.contributionWeight == 1.0f && r.sample == 3u && r.targetPdf == 0.5f && r.weightSum == 4.0f && r.count == 8u);
    WRONG("w_without_m", r.contributionWeight == 8.0f);
    WRONG("sum_cleared", r.contributionWeight == 1.0f && r.weightSum == 0.0f);
    Reservoir empty;                       // empty: every field 0
    CHECK(empty.count == 0u && empty.targetPdf == 0.0f && empty.weightSum == 0.0f && empty.contributionWeight == 0.0f);
    FinalizeReservoir(empty);              // empty.contributionWeight: 0: nothing was kept
    CHECK(empty.contributionWeight == 0.0f);
    WRONG("no_guard", std::isnan(empty.contributionWeight));
}

// ---- Step 9: the further cases
TRACE(byhand_step9)
{
    Reservoir zero{1u, 0.0f, 0.0f, 3u, 0.0f};
    FinalizeReservoir(zero);
    CHECK(zero.contributionWeight == 0.0f);
    WRONG("no_guard", std::isnan(zero.contributionWeight));
    Reservoir noCount{1u, 0.5f, 0.0f, 0u, 0.0f};
    FinalizeReservoir(noCount);
    CHECK(noCount.contributionWeight == 0.0f);
    WRONG("no_count_guard", std::isnan(noCount.contributionWeight));
    WRONG("no_guard", std::isnan(noCount.contributionWeight));
}

// ---- Step 10: combine
TRACE(step10)
{
    Reservoir other{1u, 2.0f, 6.0f, 3u, 0.0f};                  // other: sample 1, targetPdf 2, weightSum 6, count 3
    CHECK(other.sample == 1u && other.targetPdf == 2.0f && other.weightSum == 6.0f && other.count == 3u);
    FinalizeReservoir(other);                                   // other.contributionWeight: 1, which is 6 / (3 x 2)
    CHECK(other.contributionWeight == 1.0f);
    Reservoir into;                                             // into: every field 0
    bool kept = CombineReservoirs(into, other, 0.5f, 0.0f);     // kept: true; into: sample 1, targetPdf 0.5, weightSum 1.5, count 3
    CHECK(kept && into.sample == 1u && into.targetPdf == 0.5f && into.weightSum == 1.5f && into.count == 3u);
    CHECK(into.contributionWeight == 0.0f);
    WRONG("without_m", into.weightSum == 0.5f);
    WRONG("other_target", into.weightSum == 6.0f);
    WRONG("other_target_kept", into.targetPdf == 2.0f);
    WRONG("count_not_summed", into.count == 1u);
    WRONG("finalises", into.contributionWeight == 1.0f);
    Reservoir nothing{0u, 0.0f, 0.0f, 4u, 0.0f};                // nothing: count 4, nothing kept, contributionWeight 0
    CHECK(nothing.count == 4u && nothing.contributionWeight == 0.0f);
    bool again = CombineReservoirs(into, nothing, 1.0f, 0.0f);  // again: false; into: sample 1, weightSum 1.5, count 7
    CHECK(!again && into.sample == 1u && into.weightSum == 1.5f && into.count == 7u && into.targetPdf == 0.5f);
    WRONG("count_not_summed", into.count == 2u);
}

// ---- Step 10: the By-hand arithmetic
TRACE(byhand_step10)
{
    CHECK(0.5f * 1.0f * 3.0f == 1.5f && 0.5f * 1.0f == 0.5f && 2.0f * 1.0f * 3.0f == 6.0f);
    CHECK(3u + 4u == 7u);
}

// ---- Step 11: the GPU's form and the plan
TRACE(step11)
{
    GpuReservoir g = ToGpu(Reservoir{9u, 0.25f, 3.0f, 12u, 1.5f}); // g: sample 9, weightSum 3, count 12, contributionWeight 1.5
    CHECK(g.sample == 9u && g.weightSum == 3.0f && g.count == 12u && g.contributionWeight == 1.5f);
    WRONG("swapped", g.weightSum == 1.5f && g.contributionWeight == 3.0f);
    ReservoirPlan p = PlanReservoirBuffers({1920u, 1080u});       // p: bytesPerBuffer 33177600, buffers 2, totalBytes 66355200
    CHECK(p.bytesPerBuffer == 33177600ull && p.buffers == 2u && p.totalBytes == 66355200ull);
    WRONG("one_buffer", p.totalBytes == 33177600ull);
    ReservoirPlan big = PlanReservoirBuffers({65536u, 65536u});   // big.bytesPerBuffer: 68719476736, which is 2^36
    CHECK(big.bytesPerBuffer == 68719476736ull && big.bytesPerBuffer == (1ull << 36));
    WRONG("bits32", big.bytesPerBuffer == 0ull);
}

// ---- Step 11: the layout the header fixes, and the arithmetic of the By-hand answers
TRACE(byhand_step11)
{
    CHECK(sizeof(GpuReservoir) == 16u);
    CHECK(offsetof(GpuReservoir, sample) == 0u && offsetof(GpuReservoir, weightSum) == 4u);
    CHECK(offsetof(GpuReservoir, count) == 8u && offsetof(GpuReservoir, contributionWeight) == 12u);
    CHECK(ReservoirPlan{}.buffers == 2u);
    CHECK(uint32_t(65536u * 65536u) == 0u);                         // 2^32 wraps to 0 in 32 bits
    CHECK(1920ull * 1080ull * 16ull == 33177600ull);
}
