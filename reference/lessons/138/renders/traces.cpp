// Lesson 138's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 138 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/PathTracing/Accumulation.cpp), which is linked first, so the answer's
// definitions are what runs. Nothing here needs a GPU: the six functions are arithmetic and counting.
#include <PathTracing/Accumulation.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

using namespace FRG::PathTracing;
using namespace FRG::RayTracing;

namespace
{
bool Near(double a, double b, double within) { return std::fabs(a - b) <= within; }
}

// Step 1: Lesson 136's running mean, its snippet as that page shows it.
TRACE(step1)
{
    float mean = 0.75f;                      // frame 0: the mean is its estimate
    CHECK(mean == 0.75f);
    mean = mean + (0.5f - mean) / 2.f;       // frame 1 estimates 0.5: 0.625, the mean of the two
    CHECK(mean == 0.625f);
    mean = mean + (1.f - mean) / 3.f;        // frame 2 estimates 1: 0.75, the mean of the three
    CHECK(mean == 0.75f);
    CHECK(mean == (0.75f + 0.5f + 1.f) / 3.f);
}

// Step 1's numbers: the weights, the frame's spread, the floor and its sum.
TRACE(byhand_step1)
{
    AccumulationState s;
    CHECK(NextAccumulationFrame(s, AccumulationKey{}, 4u).weight == 1.0f);                 // 4/4
    CHECK(NextAccumulationFrame(s, AccumulationKey{}, 4u).weight == 0.5f);                 // 4/8
    CHECK(NextAccumulationFrame(s, AccumulationKey{}, 4u).weight == float(4.0 / 12.0));   // 4/12
    AccumulationState t;
    (void)NextAccumulationFrame(t, AccumulationKey{}, 4u);
    CHECK(NextAccumulationFrame(t, AccumulationKey{}, 12u).weight == 0.75f);               // 12/16
    CHECK(Near(0.298 / std::sqrt(4.0), 0.149, 1e-12));
    CHECK(Near(std::sqrt(0.2 / 1.8), 1.0 / 3.0, 1e-12));                                   // a third at 0.2
    CHECK(Near(MovingAverageNoiseFloor(0.149, 0.2), 0.0497, 5e-5));
    double sum = 0.0;                                                                       // Deeper: the sum
    for (int k = 0; k < 2000; ++k) sum += std::pow(1.0 - 0.2, 2.0 * k);
    CHECK(Near(sum, 1.0 / (1.0 - 0.8 * 0.8), 1e-9));
    CHECK(Near(sum, 1.0 / (0.2 * (2.0 - 0.2)), 1e-9));
    CHECK(Near(std::sqrt(0.2 * 0.2 * sum), std::sqrt(0.2 / 1.8), 1e-9));
}

// Step 2's arithmetic beside make.out's measurements.
TRACE(byhand_step2)
{
    CHECK(Near(0.149 / std::sqrt(8.0), 0.0527, 5e-5));
    CHECK(Near(0.149 / std::sqrt(32.0), 0.0263, 5e-5));
    CHECK(Near(MovingAverageNoiseFloor(0.298, 0.2), 0.0993, 5e-5));
}

// Step 4: a NaN stays a NaN; Deeper: an infinity becomes a NaN, and 1e30 swallows the frame, in float.
TRACE(byhand_step4)
{
    volatile float zero = 0.0f;
    const float nan = zero / zero;                     // 0 / 0 gives a NaN
    CHECK(std::isnan(nan));
    CHECK(std::isnan(nan + (0.5f - nan) * 1.0f));      // blended with weight 1: still a NaN
    const float inf = std::numeric_limits<float>::infinity();
    CHECK(std::isnan(inf + (0.5f - inf) * 1.0f));      // infinity minus infinity
    volatile float huge = 1e30f;
    CHECK(huge + (0.5f - huge) * 1.0f == 0.0f);        // 1e30 + (0.5 - 1e30) is 0
}

// Step 5's table: the largest move up and down at frame N, against half a step of 1/255.
TRACE(byhand_step5)
{
    const double half = 1.0 / 510.0;
    CHECK(Near(half, 0.00196, 5e-6));
    CHECK(Near(2.0 / 3.0 / 64.0, 0.0104, 5e-5) && Near(1.0 / 3.0 / 64.0, 0.0052, 5e-5));
    CHECK(2.0 / 3.0 / 64.0 > half && 1.0 / 3.0 / 64.0 > half);                                // both kept
    CHECK(Near(2.0 / 3.0 / 256.0, 0.0026, 5e-5) && Near(1.0 / 3.0 / 256.0, 0.0013, 5e-5));
    CHECK(2.0 / 3.0 / 256.0 > half && 1.0 / 3.0 / 256.0 < half);                              // only up
    CHECK(Near(2.0 / 3.0 / 1024.0, 0.00065, 5e-6) && Near(1.0 / 3.0 / 1024.0, 0.00033, 5e-6));
    CHECK(2.0 / 3.0 / 1024.0 < half && 1.0 / 3.0 / 1024.0 < half);                            // neither
}

TRACE(step8)
{
    AccumulationKey key;                                         // key: every field 0
    CHECK(key.sceneVersion == 0u && key.extent.width == 0u && key.maxBounces == 0u && std::all_of(key.viewProjection.begin(), key.viewProjection.end(), [](float v) { return v == 0.0f; }));
    AccumulationState state;                                     // state: 0 frames, 0 samples
    CHECK(state.frames == 0u && state.samples == 0u);
    CHECK(AccumulationStillValid(state.key, key));               // the state's own key equals key
    AccumulationStep a = NextAccumulationFrame(state, key, 4);   // a: reset, frame 0, weight 1     state: 1 frame, 4 samples
    CHECK(a.reset && a.frame == 0u && a.weight == 1.0f && state.frames == 1u && state.samples == 4u);
    WRONG("weight_after", a.weight == 0.5f);                     // By hand 1: 4 / (4 + 4)
    AccumulationStep b = NextAccumulationFrame(state, key, 4);   // b: frame 1, weight 0.5         state: 2 frames, 8 samples
    CHECK(!b.reset && b.frame == 1u && b.weight == 0.5f && state.frames == 2u && state.samples == 8u);
    AccumulationStep c = NextAccumulationFrame(state, key, 8);   // c: frame 2, weight 0.5         state: 3 frames, 16 samples
    CHECK(!c.reset && c.frame == 2u && c.weight == 0.5f && state.frames == 3u && state.samples == 16u);
    WRONG("by_frames", c.weight == float(1.0 / 3.0));            // By hand 2: 1/3
    key.sceneVersion = 2;                                        // the scene changed
    bool same = AccumulationStillValid(state.key, key);          // same: false
    CHECK(!same);
    AccumulationStep d = NextAccumulationFrame(state, key, 4);   // d: reset, frame 0, weight 1     state: 1 frame, 4 samples
    CHECK(d.reset && d.frame == 0u && d.weight == 1.0f && state.frames == 1u && state.samples == 4u);
    CHECK(state.key.sceneVersion == 2u);
    AccumulationStep e = NextAccumulationFrame(state, key, 4);   // By hand 3: one more call after d //~
    CHECK(!e.reset && e.frame == 1u && e.weight == 0.5f);
    WRONG("key_not_kept", e.reset && e.frame == 0u && e.weight == 1.0f);
}

// Step 8's table.
TRACE(byhand_step8)
{
    AccumulationKey k;
    for (int i = 0; i < 16; ++i) k.viewProjection[i] = float(i % 5 == 0);
    k.sceneVersion = 7u; k.extent = {1920u, 1080u}; k.maxBounces = 4u;
    AccumulationKey moved = k; moved.viewProjection[12] += 0.001f;
    CHECK(!AccumulationStillValid(k, moved));
    AccumulationKey shorter = k; shorter.extent.height = 720u;
    CHECK(!AccumulationStillValid(k, shorter));
    CHECK(AccumulationStillValid(k, k));
    AccumulationState s;
    CHECK(NextAccumulationFrame(s, k, 4u).weight == 1.0f);
    CHECK(NextAccumulationFrame(s, k, 12u).weight == 0.75f);
    AccumulationState four;
    float w[4];
    for (int i = 0; i < 4; ++i) w[i] = NextAccumulationFrame(four, k, 4u).weight;
    CHECK(w[0] == 1.0f && w[1] == 0.5f && Near(w[2], 1.0 / 3.0, 1e-7) && w[3] == 0.25f);
    CHECK(four.frames == 4u && four.samples == 16u);
    CHECK(16777216.0f + 1.0f == 16777216.0f);          // Also required: past 2^24 a float skips whole numbers
}

TRACE(step9)
{
    Vec3 avg = Accumulate({123.0f, -4.0f, 9.0f}, {0.5f, 0.25f, 1.0f}, 1.0f);   // avg: (0.5, 0.25, 1): weight 1 lands on it
    CHECK((avg == Vec3{0.5f, 0.25f, 1.0f}));
    avg = Accumulate(avg, {1.5f, 0.25f, 0.0f}, 0.5f);                          // avg: (1, 0.25, 0.5): halfway
    CHECK((avg == Vec3{1.0f, 0.25f, 0.5f}));
    double n1 = ExpectedNoise(0.298, 4, 64);                                    // n1: 0.018625, 0.298 / sqrt(256)
    CHECK(Near(n1, 0.018625, 1e-12));
    double n2 = ExpectedNoise(0.298, 256, 1);                                   // n2: 0.018625 too
    CHECK(Near(n2, 0.018625, 1e-12));
    double n3 = ExpectedNoise(0.0, 4, 0);                                       // n3: infinity: no frames
    CHECK(std::isinf(n3) && n3 > 0.0);
    double n4 = ExpectedNoise(0.0, 0, 5);                                       // n4: infinity: no samples
    CHECK(std::isinf(n4) && n4 > 0.0);
}

// Step 9: for a sigma of 0 the formula itself gives 0 / 0, a NaN.
TRACE(byhand_step9)
{
    volatile double zero = 0.0;
    CHECK(std::isnan(zero / std::sqrt(zero * 4.0)));
    CHECK(std::isnan(zero / std::sqrt(5.0 * zero)));
}

TRACE(step10)
{
    uint64_t a = FramesToReach(0.298, 4, 1.0 / 255.0);   // a: 1444: (0.298 / (1/255))^2 / 4 is 1443.6, rounded up
    CHECK(a == 1444u);
    CHECK(Near((0.298 * 255.0) * (0.298 * 255.0) / 4.0, 1443.6, 0.05));
    uint64_t b = FramesToReach(0.298, 4, 0.5);           // b: 1: one frame is already below 0.5
    CHECK(b == 1u && ExpectedNoise(0.298, 4, 1) < 0.5);
    uint64_t c = FramesToReach(0.0, 4, 0.01);            // c: 1: no noise, but the picture still takes a frame
    CHECK(c == 1u);
    WRONG("no_at_least_1", c == 0u);                     // By hand 3
    uint64_t d = FramesToReach(0.9, 4, 0.03);            // d: 225: (0.9 / 0.03)^2 / 4, exactly
    CHECK(d == 225u);
    WRONG("no_step_back", d == 226u);                    // By hand 1
    WRONG("no_allowance", d == 226u);                    // By hand 2
    double f = MovingAverageNoiseFloor(0.3, 0.2);        // f: 0.1, a third of 0.3
    CHECK(Near(f, 0.1, 1e-12));
    WRONG("one_minus_alpha", Near(f, 0.15, 1e-12));      // By hand 4: 0.3 x sqrt(0.2 / 0.8)
    double g = MovingAverageNoiseFloor(0.3, 1.0);        // g: 0.3: weight 1 keeps only the latest frame
    CHECK(Near(g, 0.3, 1e-12));
}

// Step 10's two numbers in double, and its table.
TRACE(byhand_step10)
{
    const double ratio = 0.9 / 0.03;
    const double frames = ratio * ratio / 4.0;
    CHECK(frames == 225.00000000000006);
    CHECK(std::ceil(frames) == 226.0);
    CHECK(ExpectedNoise(0.9, 4, 225) == 0.030000000000000002);
    CHECK(ExpectedNoise(0.9, 4, 225) > 0.03);
    CHECK(ExpectedNoise(0.9, 4, 225) <= 0.03 * (1.0 + 1e-12));
    CHECK(FramesToReach(0.9, 1, 0.03) == 900u);
    CHECK((0.9 / 0.03) * (0.9 / 0.03) / 1.0 > 900.0);                // a hair above
    CHECK(FramesToReach(1.8, 8, 0.03) == 450u);
    CHECK((1.8 / 0.03) * (1.8 / 0.03) / 8.0 > 450.0);
    CHECK(FramesToReach(0.298, 4, 0.01) == 223u);
    CHECK(Near((0.298 / 0.01) * (0.298 / 0.01) / 4.0, 222.01, 0.005));
    CHECK(ExpectedNoise(0.298, 4, 223) <= 0.01);
    CHECK(Near(MovingAverageNoiseFloor(0.3, 0.05), 0.0480, 5e-5));
    CHECK(Near(ExpectedNoise(0.3, 1, 1000), 0.0095, 5e-5));
    CHECK(MovingAverageNoiseFloor(0.3, 0.05) > ExpectedNoise(0.3, 1, 1000));
    CHECK(std::ceil(1443.6) == 1444.0);                               // the reminder's example
}
