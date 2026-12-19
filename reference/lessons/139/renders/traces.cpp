// Lesson 139's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 139 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/PathTracing/Random.cpp), which is linked first, so the answer's
// definitions are what runs. Nothing here needs a GPU: the six functions are integer arithmetic and counting.
#include <PathTracing/Random.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

using namespace FRG::PathTracing;

namespace
{
uint32_t OldSeed(uint32_t x, uint32_t y) { return x * 9781u ^ y * 6271u ^ 0x9E3779B9u; }
uint32_t OldHash(uint32_t x)   // the measurement shaders' Hash, as renders/measure139.cpp has it
{
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}
bool Near(double a, double b, double within) { return std::fabs(a - b) <= within; }
} // namespace

// ---- Step 1: the table of three seeds; the old hash sends 0 to 0
TRACE(byhand_step1)
{
    CHECK(OldSeed(0u, 0u) == 0x9E3779B9u);
    CHECK(OldSeed(198u, 0u) == 0x9E2AF547u);
    CHECK(OldSeed(191u, 11u) == 0x9E2AF547u);
    CHECK(OldHash(0u) == 0u);
    CHECK(OldHash(1u) != 0u);
    // (198, 0) and (191, 11) are the first pair found in reading order: no earlier pixel shares a seed with (191, 11)
    std::vector<uint32_t> before;
    for (uint32_t y = 0; y <= 11u; ++y)
        for (uint32_t x = 0; x < 1920u; ++x)
            if (y < 11u || x < 191u) before.push_back(OldSeed(x, y));
    CHECK(CountRepeatedSeeds(before) == 0u);
}

// ---- Step 2: input 0 through PcgHash, row by row; the step from 0
TRACE(byhand_step2)
{
    const uint32_t state = 0u * 747796405u + 2891336453u;
    CHECK(state == 2891336453u);
    CHECK((state >> 28u) == 10u);
    CHECK((state >> 28u) + 4u == 14u);
    CHECK(((state >> 14u) ^ state) == 2891250268u);
    const uint32_t word = ((state >> 14u) ^ state) * 277803737u;
    CHECK(word == 129708028u);
    CHECK(((word >> 22u) ^ word) == 129708002u);
    CHECK(PcgHash(0u) == 129708002u);
    CHECK(ToUnitFloat(0xFFFFFFFFu) == 1.0f - 1.0f / 16777216.0f);
    CHECK(float(0xFFFFFFFFu) * (1.0f / 4294967296.0f) == 1.0f);
    // the step alone: from state 0 its lowest bit goes 1, 0, 1, 0
    uint32_t s = 0u, low = 0u;
    for (uint32_t i = 0; i < 8u; ++i) { s = s * 747796405u + 2891336453u; low = low * 2u + (s & 1u); }
    CHECK(low == 0b10101010u);
    // one-to-one: both multipliers are odd; the reminder's shift
    CHECK(747796405u % 2u == 1u && 277803737u % 2u == 1u);
    CHECK((0xF0000000u >> 28u) == 15u);
}

// ---- Step 3: the percentages and chance's size, arithmetic on make.out's counts
TRACE(byhand_step3)
{
    CHECK(Near(99397.0 / 2073600.0, 0.048, 0.0005));
    CHECK(Near(195555.0 / 2073600.0, 0.094, 0.0005));
    CHECK(63u * 128u == 8064u);
    CHECK(Near(1.0 / std::sqrt(8064.0), 0.011, 0.0005));
    // Step 4's Deeper box: a plain step gives neighbours i and i + 1 first numbers 747796405 apart in 32 bits
    CHECK((204u * 747796405u + 2891336453u) - (203u * 747796405u + 2891336453u) == 747796405u);
}

// ---- Step 8
TRACE(step8)
{
    uint32_t a = PcgHash(0u);   // a: 129708002, Step 2's table
    CHECK(a == 129708002u);
    WRONG("shift27", a == 2690928090u);
    WRONG("state_auto", a == 129708002u);
    uint32_t b = PcgHash(1u);   // b: 2831084092
    CHECK(b == 2831084092u);
    WRONG("state_auto", b == 2831084092u);
    uint32_t c = PcgHash(2u);   // c: 2055130248
    CHECK(c == 2055130248u);
    WRONG("state_auto", c == 4267686529u);
}

TRACE(byhand_step8)
{
    // By hand 1: the shift is 4 plus the top 4 bits: 14 for input 0, at most 19 for any input
    const uint32_t state = 0u * 747796405u + 2891336453u;
    CHECK((state >> 28u) + 4u == 14u);
    CHECK((0xFFFFFFFFu >> 28u) + 4u == 19u);
    // By hand 2: with the top 5 bits the shift reaches 31 + 4 = 35; for input 0 it is 25
    CHECK((0xFFFFFFFFu >> 27u) + 4u == 35u);
    CHECK((state >> 27u) + 4u == 25u);
    // By hand 3: without its u, 2891336453 is 8 bytes with cl; int and long are 4
    CHECK(sizeof(2891336453) == 8u && sizeof(int) == 4u && sizeof(long) == 4u);
    // the product stays 32 bits; the sum for input 2 is 4386929263, past 2^32; for 0 and 1 it stays below
    CHECK(sizeof(2u * 747796405u) == 4u && 2u * 747796405u == 1495592810u && 2u * 747796405u + 2891336453 == 4386929263ll);
    CHECK(0u * 747796405u + 2891336453 < 4294967296ll && 1u * 747796405u + 2891336453 < 4294967296ll);
    // the reminder: a uint32_t wraps
    uint32_t m = 4294967295u;
    m = m + 1u;
    CHECK(m == 0u);
}

// ---- Step 9
TRACE(step9)
{
    Rng rng{0u};                             // rng.state: 0
    CHECK(rng.state == 0u);
    uint32_t d0 = NextUint(rng);             // d0: 129708002, PcgHash(0)    rng.state: 2891336453
    CHECK(d0 == 129708002u && d0 == PcgHash(0u) && rng.state == 2891336453u);
    WRONG("old_permuted", d0 == 0u);
    uint32_t d1 = NextUint(rng);             // d1: 582399676                rng.state: 1192405134
    CHECK(d1 == 582399676u && rng.state == 1192405134u);
    float u = NextFloat(rng);                // u: 0.23423576, the third draw, 1006035121, as a float    rng.state: 568162667
    CHECK(u == ToUnitFloat(1006035121u) && Near(u, 0.23423576, 5e-9) && rng.state == 568162667u);
    float top = ToUnitFloat(0xFFFFFFFFu);    // top: 0.99999994, 1 - 2^-24
    CHECK(top == 1.0f - 1.0f / 16777216.0f && top < 1.0f && Near(top, 0.99999994, 1e-8));
    float half = ToUnitFloat(0x80000000u);   // half: 0.5
    CHECK(half == 0.5f);
}

TRACE(byhand_step9)
{
    // the table: ToUnitFloat, and all 32 bits over 2^32
    const float k = 1.0f / 4294967296.0f;
    CHECK(ToUnitFloat(0x00000000u) == 0.0f && float(0x00000000u) * k == 0.0f);
    CHECK(ToUnitFloat(0xFFFFFF7Fu) == 1.0f - 1.0f / 16777216.0f && float(0xFFFFFF7Fu) * k == 1.0f - 1.0f / 16777216.0f);
    CHECK(ToUnitFloat(0xFFFFFF80u) == 1.0f - 1.0f / 16777216.0f && float(0xFFFFFF80u) * k == 1.0f);
    CHECK(ToUnitFloat(0xFFFFFFFFu) == 1.0f - 1.0f / 16777216.0f && float(0xFFFFFFFFu) * k == 1.0f);
    // why 24: every whole number up to 2^24 is exact in a float; 2^24 + 1 rounds to 2^24
    CHECK(float(16777215u) == 16777215.0f && float(16777216u) == 16777216.0f && float(16777217u) == 16777216.0f);
    // By hand 2: NextFloat that does not move the stream on
    Rng rng{0u};
    const float f1 = NextFloat(rng);
    const float f2 = NextFloat(rng);
    WRONG("nextfloat_stuck", f1 == f2 && rng.state == 0u && Near(f1, 0.030199945, 5e-10));
    CHECK(f1 != f2);
    CHECK(ToUnitFloat(PcgHash(0u)) == ToUnitFloat(129708002u) && Near(ToUnitFloat(129708002u), 0.030199945, 5e-10));
}

// ---- Step 10
TRACE(step10)
{
    Rng p = PixelRng(3u, 2u, 100u, 5u);        // p.state: 2903713529, PcgHash(203 ^ PcgHash(5))
    CHECK(p.state == 2903713529u && p.state == PcgHash(203u ^ PcgHash(5u)) && 2u * 100u + 3u == 203u);
    Rng q = PixelRng(3u, 2u, 100u, 6u);        // q.state: 100456395: the next frame, a new stream
    CHECK(q.state == 100456395u && q.state != p.state);
    std::vector<uint32_t> seeds{9u, 5u, 3u, 5u, 9u, 8u, 5u};
    uint64_t n = CountRepeatedSeeds(seeds);    // n: 3          seeds: still 9 5 3 5 9 8 5
    CHECK(n == 3u && seeds == std::vector<uint32_t>({9u, 5u, 3u, 5u, 9u, 8u, 5u}));
    WRONG("against_first", n == 0u);
}

TRACE(byhand_step10)
{
    // the table's rows
    std::vector<uint32_t> old;
    for (uint32_t y = 0; y < 1080u; ++y)
        for (uint32_t x = 0; x < 1920u; ++x) old.push_back(OldSeed(x, y));
    CHECK(CountRepeatedSeeds(old) == 99397u);
    std::vector<uint32_t> pcg;
    for (uint32_t y = 0; y < 2160u; ++y)
        for (uint32_t x = 0; x < 3840u; ++x) pcg.push_back(PixelRng(x, y, 3840u, 0u).state);
    CHECK(CountRepeatedSeeds(pcg) == 0u);
    CHECK(CountRepeatedSeeds(std::vector<uint32_t>{5u, 5u, 5u}) == 2u);
    CHECK(CountRepeatedSeeds(std::vector<uint32_t>{5u}) == 0u);
    CHECK(CountRepeatedSeeds(std::span<const uint32_t>{}) == 0u);
    // 34 million million pairs at 4K
    CHECK(Near(8294400.0 * 8294400.0 / 2.0, 34e12, 0.5e12));
    // By hand 1: the frame XORed in unhashed: pixel 203 in frame 1 gets pixel 202's frame-0 stream, (2, 2)
    CHECK((203u ^ 1u) == 202u && 2u * 100u + 2u == 202u);
    const Rng f1 = PixelRng(3u, 2u, 100u, 1u);
    const Rng left = PixelRng(2u, 2u, 100u, 0u);
    WRONG("frame_unhashed", f1.state == left.state);
    CHECK(f1.state != left.state);
    // By hand 2: the sorted copy of the trace's seeds
    std::vector<uint32_t> s{9u, 5u, 3u, 5u, 9u, 8u, 5u};
    std::sort(s.begin(), s.end());
    CHECK(s == std::vector<uint32_t>({3u, 5u, 5u, 5u, 8u, 9u, 9u}));
    // By hand 3: size() - 1 of an empty vector wraps
    CHECK(std::vector<uint32_t>{}.size() - 1u == 18446744073709551615ull);
}
