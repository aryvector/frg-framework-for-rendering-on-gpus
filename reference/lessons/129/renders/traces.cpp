// Lesson 129's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 129 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/RayTracing/ShadowRays.cpp), which is linked first, so the answer's
// definitions are what runs. Nothing here needs a GPU: the five functions are arithmetic on floats.
#include <RayTracing/ShadowRays.hpp>
#include "trace_support.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

using namespace FRG::RayTracing;

// Step 3's table: one coordinate, 16,384, along a normal component of 1, and -16,384.
TRACE(byhand_step3)
{
    CHECK(std::bit_cast<uint32_t>(16384.0f) == 0x46800000u);
    CHECK(std::bit_cast<float>(0x46800001u) == 16384.0f + 1.0f / 512.0f);       // one more: the next float, 1/512 up
    CHECK(std::bit_cast<float>(0x46800100u) == 16384.5f);                       // 256 more: 256/512 up
    CHECK(std::bit_cast<uint32_t>(-16384.0f) == 0xC6800000u);
    CHECK(std::bit_cast<float>(0xC6800001u) == -16384.0f - 1.0f / 512.0f);      // one more: further from zero
    CHECK(std::bit_cast<float>(0xC6800000u - 256u) == -16383.75f);              // 256 less: towards zero, steps of 1/1024
    CHECK(int32_t(256.0f * 0.6f) == 153);                                       // truncated, not rounded
    CHECK(std::nextafter(16384.0f, 0.0f) == 16384.0f - 1.0f / 1024.0f);         // under 16,384 the steps are 1/1024
}

TRACE(step8)
{
    Vec3 up{0.0f, 0.0f, 1.0f};
    Vec3 a = OffsetRayOrigin({16384.0f, 100.0f, 16384.0f}, up);   // a: (16384, 100, 16384.5): z 256 steps of 1/512 up
    CHECK(a[0] == 16384.0f && a[1] == 100.0f && a[2] == 16384.5f);
    WRONG("sign_ignored", a[2] == 16384.5f);
    Vec3 b = OffsetRayOrigin({0.0f, 0.0f, 0.01f}, up);            // b: (0, 0, 0.01 + 1/65536): under 1/32
    CHECK(b[0] == 0.0f && b[1] == 0.0f && b[2] == 0.01f + 1.0f / 65536.0f);
    Vec3 c = OffsetRayOrigin({0.0f, 0.0f, -16384.0f}, up);        // c: (0, 0, -16383.75): 256 steps of 1/1024 up
    CHECK(c[2] == -16383.75f);
    WRONG("sign_ignored", c[2] == -16384.5f);   // By hand 2: the steps added to -16,384's bits: 256 of 1/512, down
    WRONG("sign_ignored", c[2] < -16384.0f);
}

// Step 8's table and By hand.
TRACE(byhand_step8)
{
    // 1,000 along 0.6: 153 steps of 1/16384
    const float x = OffsetRayOrigin({1000.0f, 0.0f, 0.0f}, {0.6f, 0.0f, 0.0f})[0];
    CHECK(x == std::bit_cast<float>(std::bit_cast<uint32_t>(1000.0f) + 153u));
    CHECK(x == 1000.0f + 153.0f / 16384.0f);
    WRONG("rounded", x == std::bit_cast<float>(std::bit_cast<uint32_t>(1000.0f) + 154u));   // By hand 1
    // 1/32 itself: steps, 256 of 2^-28, so 1/32 + 2^-20
    const float k = OffsetRayOrigin({kOffsetOrigin, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f})[0];
    CHECK(k == 0.03125f + std::ldexp(1.0f, -20));
    const float km = OffsetRayOrigin({-kOffsetOrigin, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f})[0];
    CHECK(km == -(0.03125f + std::ldexp(1.0f, -20)));
    // -0.0 along -1: under 1/32, the fixed amount, -1/65536
    const float z = OffsetRayOrigin({-0.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f})[0];
    CHECK(z == -1.0f / 65536.0f);
    // a component of 0: the coordinate stays
    const Vec3 s = OffsetRayOrigin({65536.0f, -3.0f, 0.5f}, {1.0f, 0.0f, 0.0f});
    CHECK(s[1] == -3.0f && s[2] == 0.5f && s[0] == 65538.0f);
    CHECK(OffsetRayOrigin({65536.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f})[0] == 65536.0f);   // the table's last row
}

TRACE(step9)
{
    float a = OffsetLift(1024.0f);          // a: 0.03125, 256 steps of 1/8192
    CHECK(a == 0.03125f);
    float b = OffsetLift(-16384.0f);        // b: 0.5, as for 16,384
    CHECK(b == 0.5f);
    float c = OffsetLift(0.01f);            // c: 1/65536, the fixed amount
    CHECK(c == 1.0f / 65536.0f);
    float d = OffsetLift(4095.99f);         // d: 0.114990234: the steps cross 4,096 and double
    CHECK(d == 0.114990234f);
    float g = LargestMagnitudeFor(0.1f);    // g: 2048
    CHECK(g == 2048.0f);
    float h = LargestMagnitudeFor(1e-6f);   // h: 0: 1/65536 is not under 1e-6
    CHECK(h == 0.0f);
}

// Step 9's table and By hand.
TRACE(byhand_step9)
{
    CHECK(OffsetLift(kOffsetOrigin) == std::ldexp(1.0f, -20));                       // 1/32: steps, 2^-20
    CHECK(OffsetLift(std::nextafter(4096.0f, 0.0f)) == 511.0f / 4096.0f);             // just under 4,096
    CHECK(LargestMagnitudeFor(511.0f / 4096.0f) == 2048.0f);                          // equal is not under
    CHECK(LargestMagnitudeFor(2e-5f) == 0.5f);                                        // the start at 1/32
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float n = LargestMagnitudeFor(nan);
    CHECK(n == 0.0f);
    WRONG("nan_slips", n == 0.03125f);                                                // By hand 2
    CHECK(std::ilogb(LargestMagnitudeFor(1e30f)) == 100);                             // the stop: 2^100
    // By hand 1: a gap of 0.125
    CHECK(OffsetLift(std::nextafter(4096.0f, 0.0f)) < 0.125f && OffsetLift(4096.0f) == 0.125f);
    const float q = LargestMagnitudeFor(0.125f);
    CHECK(q == 4096.0f);
    WRONG("lift_at_power", q == 2048.0f);
    // By hand 3: a gap of 0.5
    CHECK(OffsetLift(std::nextafter(16384.0f, 0.0f)) == 511.0f / 1024.0f);
    CHECK(OffsetLift(std::nextafter(32768.0f, 0.0f)) == 511.0f / 512.0f);
    CHECK(LargestMagnitudeFor(0.5f) == 16384.0f);
    // By hand 4: just under 4,096 lifts most, more than 4,095.99
    CHECK(OffsetLift(4095.99f) < OffsetLift(std::nextafter(4096.0f, 0.0f)));
    CHECK(OffsetLift(2048.0f) < OffsetLift(std::nextafter(4096.0f, 0.0f)));
}

TRACE(step10)
{
    ShadowRay r = MakeShadowRay({65536.0f, 65536.0f, 65536.0f}, {0.0f, 0.0f, 1.0f}, {65536.0f, 65536.0f, 65546.0f});
    // r.origin (65536, 65536, 65538); r.direction (0, 0, 1); r.tmin 0; r.tmax 8 x (1 - 1e-4), 7.9992
    CHECK(r.origin == (Vec3{65536.0f, 65536.0f, 65538.0f}));
    CHECK(r.direction == (Vec3{0.0f, 0.0f, 1.0f}));
    CHECK(r.tmin == 0.0f && r.tmax == 8.0f * (1.0f - 1e-4f) && std::fabs(r.tmax - 7.9992f) < 1e-5f);
    WRONG("dir_from_p", r.tmax == 10.0f * (1.0f - 1e-4f));          // By hand 1
    WRONG("dir_from_p", r.origin[2] + r.tmax > 65547.99f);           // ends near 65,548, about 2 past the light
    ShadowRay s = MakeShadowRay({0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, -10.0f});
    // s.origin (0, 0, -1/65536): the light is behind, so n is turned round; s.direction (0, 0, -1)
    CHECK(s.origin == (Vec3{0.0f, 0.0f, -1.0f / 65536.0f}));
    CHECK(s.direction == (Vec3{0.0f, 0.0f, -1.0f}));
    std::vector<LightCandidate> lights{{{1, 0, 0}, 1.0f}, {{5, 0, 0}, 10.0f}, {{0, 1, 0}, 4.0f}};
    std::vector<uint32_t> chosen = ChooseShadowedLights(lights, {0, 0, 0}, 2);
    // scores 1 / 1 = 1, 10 / 25 = 0.4, 4 / 1 = 4; chosen: 2, 0
    CHECK(chosen == (std::vector<uint32_t>{2u, 0u}));
}

// Step 10's table and By hand.
TRACE(byhand_step10)
{
    const Vec3 p{65536.0f, 65536.0f, 65536.0f}, up{0.0f, 0.0f, 1.0f};
    // a light 6 across and 10 up from p: 6 across and 8 up from the origin
    const ShadowRay side = MakeShadowRay(p, up, {65542.0f, 65536.0f, 65546.0f});
    CHECK(std::fabs(side.direction[0] - 0.6f) < 1e-6f && side.direction[1] == 0.0f && std::fabs(side.direction[2] - 0.8f) < 1e-6f);
    CHECK(side.tmax == 10.0f * (1.0f - 1e-4f));
    // a light in the surface's plane: not behind, the origin above
    const ShadowRay edge = MakeShadowRay({0.0f, 0.0f, 0.0f}, up, {10.0f, 0.0f, 0.0f});
    CHECK(edge.origin[2] == 1.0f / 65536.0f);
    // a light at the offset origin itself: the normal, and a ray 0 long
    const ShadowRay at = MakeShadowRay(p, up, OffsetRayOrigin(p, up));
    CHECK(at.direction == up && at.tmax == 0.0f);
    // a light of intensity 0 at the point, one of 100 at 5: budget 1 gives the first
    const std::vector<LightCandidate> two{{{5, 0, 0}, 100.0f}, {{0, 0, 0}, 0.0f}};
    CHECK(ChooseShadowedLights(two, {0, 0, 0}, 1u) == (std::vector<uint32_t>{1u}));
    volatile float zero = 0.0f;                                         // volatile: cl refuses a constant 0 / 0 (C2124)
    CHECK(std::isnan(zero / zero));                                    // 0 / 0 is NaN
    // three equal lights 2 away, budget 2: index order
    const std::vector<LightCandidate> eq{{{2, 0, 0}, 4.0f}, {{0, 2, 0}, 4.0f}, {{0, 0, 2}, 4.0f}};
    CHECK(ChooseShadowedLights(eq, {0, 0, 0}, 2u) == (std::vector<uint32_t>{0u, 1u}));
    // two lights at 3 and 1, budget 8: both, nearer first; budget 0: none
    const std::vector<LightCandidate> two2{{{3, 0, 0}, 1.0f}, {{1, 0, 0}, 1.0f}};
    CHECK(ChooseShadowedLights(two2, {0, 0, 0}, 8u) == (std::vector<uint32_t>{1u, 0u}));
    CHECK(ChooseShadowedLights(two2, {0, 0, 0}, 0u).empty());
}
