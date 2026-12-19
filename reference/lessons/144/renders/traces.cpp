// Lesson 144's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 144 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/PathTracing/LowDiscrepancy.cpp), which is linked first, so the answer's
// definitions are what runs. Nothing here needs a GPU: the six functions are integer arithmetic and counting.
#include <PathTracing/LowDiscrepancy.hpp>
#include <PathTracing/Random.hpp>
#include "trace_support.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <span>
#include <vector>

using namespace FRG::PathTracing;

namespace
{
bool Near(double a, double b, double within) { return std::fabs(a - b) <= within; }
int SameTopBits(uint32_t a, uint32_t b) { return std::countl_zero(a ^ b); }
// How many cells of the 4 x 4 grid hold 0, 1, 2, 3 ... points.
std::map<int, int> Cells(const std::vector<Point2>& pts)
{
    int count[16] = {};
    for (const Point2& p : pts) ++count[int(p[0] * 4.0f) + 4 * int(p[1] * 4.0f)];
    std::map<int, int> by;
    for (int c : count) ++by[c];
    return by;
}
bool InsideQuarterDisc(float x, float y)
{
    volatile float xx = x * x, yy = y * y;   // as measure144.cpp: two roundings and a sum
    return xx + yy < 1.0f;
}
std::vector<Point2> Unscrambled(uint32_t n)
{
    std::vector<Point2> p;
    for (uint32_t i = 0; i < n; ++i) p.push_back({ToUnitFloat(SobolDimension0(i)), ToUnitFloat(SobolDimension1(i))});
    return p;
}
} // namespace

// ---- Step 1: Lesson 139's 16 random points for pixel (0, 0), as diagrams.py draws them; the quarter disc's area
TRACE(byhand_step1)
{
    Rng rng = PixelRng(0u, 0u, 256u, 0u);
    std::vector<Point2> random;
    for (int i = 0; i < 16; ++i) { const float x = NextFloat(rng); random.push_back({x, NextFloat(rng)}); }
    const std::map<int, int> c = Cells(random);
    CHECK(c.at(0) == 5 && c.at(3) == 1 && c.at(2) == 3 && c.at(1) == 7 && c.size() == 4u);
    CHECK(Near(3.14159265358979 / 4.0, 0.7854, 0.00005));
}

// ---- Step 2: a fraction in 32 bits; the first four points, stratified in the 4 x 1, 2 x 2 and 1 x 4 grids
TRACE(byhand_step2)
{
    CHECK(ToUnitFloat(0x80000000u) == 0.5f && ToUnitFloat(0x40000000u) == 0.25f && ToUnitFloat(0xC0000000u) == 0.75f);
    CHECK(SobolDimension0(0u) == 0u && SobolDimension1(0u) == 0u);
    CHECK(SobolDimension0(1u) == 0x80000000u && SobolDimension1(1u) == 0x80000000u);
    CHECK(SobolDimension0(2u) == 0x40000000u && SobolDimension1(2u) == 0xC0000000u);
    CHECK(SobolDimension0(3u) == 0xC0000000u && SobolDimension1(3u) == 0x40000000u && (0x80000000u ^ 0xC0000000u) == 0x40000000u);
    CHECK(IsStratified(Unscrambled(4u)));
    CHECK(IsStratified(Unscrambled(16u)));
    // the 16 random points of Step 1 are not
    Rng rng = PixelRng(0u, 0u, 256u, 0u);
    std::vector<Point2> random;
    for (int i = 0; i < 16; ++i) { const float x = NextFloat(rng); random.push_back({x, NextFloat(rng)}); }
    CHECK(!IsStratified(random));
}

// ---- Step 3: arithmetic on make.out's rows
TRACE(byhand_step3)
{
    CHECK(Near(0.1049 / 0.0575, 1.8, 0.05));
    CHECK(Near(0.0065 / 0.0009, 7.0, 0.25));
    CHECK(Near(0.0575 / 0.0191, 2.8, 0.25) && Near(0.0191 / 0.0068, 2.8, 0.05) && Near(0.0068 / 0.0025, 2.8, 0.1) && Near(0.0025 / 0.0009, 2.8, 0.05));
    CHECK(Near(std::pow(4.0, 0.75), 2.83, 0.005));
    // halving for four times: 0.1049, 0.0518, 0.0259, 0.0131, 0.0065
    CHECK(Near(0.1049 / 0.0518, 2.0, 0.05) && Near(0.0518 / 0.0259, 2.0, 0.01) && Near(0.0259 / 0.0131, 2.0, 0.05) && Near(0.0131 / 0.0065, 2.0, 0.05));
}

// ---- Step 4: unscrambled, 13 of the first 16 inside, in every pixel; Step 5: band B 207 of 255; C's 16 did the work of 50
TRACE(byhand_step4)
{
    int inside = 0;
    for (const Point2& p : Unscrambled(16u)) inside += InsideQuarterDisc(p[0], p[1]) ? 1 : 0;
    CHECK(inside == 13 && 13.0 / 16.0 == 0.8125);
    CHECK(std::lround(13.0 / 16.0 * 255.0) == 207);
    CHECK(Near(std::fabs(207.0 / 255.0 - 3.14159265358979 / 4.0), 0.0264, 0.00005));
    CHECK(Near(16.0 * (0.1028 / 0.0579) * (0.1028 / 0.0579), 50.0, 1.0));
    // every constant even; seeds for pixel index
    CHECK(0x6c50b47cu % 2u == 0u && 0xb82f1e52u % 2u == 0u && 0xc7afe638u % 2u == 0u && 0x8d22f6e6u % 2u == 0u);
    // the odd constant: bit 0 of x * odd is bit 0 of x, so x ^ (x * odd) clears it; 0 and 2^31 both give 0
    for (uint32_t x : {0u, 1u, 2u, 3u, 0x12345679u})
        CHECK(((x ^ (x * 0x6c50b47du)) & 1u) == 0u);
    CHECK((0u ^ (0u * 0x6c50b47du)) == 0u && (0x80000000u ^ (0x80000000u * 0x6c50b47du)) == 0u);
    CHECK(0.5f * 0.5f + 0.5f * 0.5f == 0.5f);
}

// ---- Step 8
TRACE(step8)
{
    uint32_t a = ReverseBits(1u);             // a: 0x80000000: bit 0 became bit 31
    CHECK(a == 0x80000000u);
    WRONG("halves", a == 0x00008000u);
    uint32_t b = ReverseBits(0x12345678u);    // b: 0x1E6A2C48
    CHECK(b == 0x1E6A2C48u);
    uint32_t c = ReverseBits(b);              // c: 0x12345678: reversed twice, back
    CHECK(c == 0x12345678u);
    uint32_t d = SobolDimension0(3u);         // d: 0xC0000000, three quarters: 3 is 11 in binary
    CHECK(d == 0xC0000000u && ToUnitFloat(d) == 0.75f);
    WRONG("dim0_index", d == 3u);
}

TRACE(byhand_step8)
{
    // bit k moves to bit 31 - k, for every k
    for (uint32_t k = 0; k < 32u; ++k)
        CHECK(ReverseBits(1u << k) == (1u << (31u - k)));
    CHECK(ReverseBits(0xFu) == 0xF0000000u);
    CHECK((0x12345678u & 0x0000FFFFu) == 0x5678u);
    CHECK(Near(3.0 / 4294967296.0, 0.0, 1e-9));
}

// ---- Step 9
TRACE(step9)
{
    uint32_t a = SobolDimension1(1u);   // a: 0x80000000, one half: direction number 0
    CHECK(a == 0x80000000u);
    uint32_t b = SobolDimension1(2u);   // b: 0xC0000000, three quarters: direction number 1
    CHECK(b == 0xC0000000u);
    WRONG("v_shift", b == 0x40000000u);
    uint32_t c = SobolDimension1(3u);   // c: 0x40000000, a quarter: 0x80000000 ^ 0xC0000000
    CHECK(c == 0x40000000u);
    WRONG("or_not_xor", c == 0xC0000000u);
    WRONG("v_int", c == 0xC0000000u);
    uint32_t d = SobolDimension1(6u);   // d: 0x60000000, 3/8: direction numbers 1 and 2
    CHECK(d == 0x60000000u && d == (0xC0000000u ^ 0xA0000000u) && ToUnitFloat(d) == 0.375f);
}

TRACE(byhand_step9)
{
    // the table of direction numbers
    uint32_t v = 1u << 31;
    const uint32_t want[4] = {0x80000000u, 0xC0000000u, 0xA0000000u, 0xF0000000u};
    for (int k = 0; k < 4; ++k)
    {
        CHECK(v == want[k]);
        v ^= v >> 1u;
    }
    CHECK(ToUnitFloat(0xA0000000u) == 0.625f && ToUnitFloat(0xF0000000u) == 0.9375f);
    CHECK(SobolDimension1(0u) == 0u);
    CHECK(6u == 0b110u);
    // By hand 3: with v >>= 1 each direction number is one bit, and dimension 1 is ReverseBits(i): the diagonal
    for (uint32_t i = 0; i < 256u; ++i)
    {
        uint32_t r = 0u, w = 1u << 31;
        for (uint32_t j = i; j != 0u; j >>= 1u, w >>= 1u)
            if ((j & 1u) != 0u) r ^= w;
        CHECK(r == ReverseBits(i));
    }
    // By hand 2: auto v = 1 << 31 is an int; its right shift brings in ones (C++20: arithmetic)
    auto iv = 1 << 31;
    CHECK(uint32_t(iv) == 0x80000000u && uint32_t(iv ^ (iv >> 1)) == 0x40000000u);
    uint32_t uv = 1 << 31;
    CHECK((uv ^ (uv >> 1)) == 0xC0000000u);
    // the reminder
    CHECK((0b1100 ^ 0b1010) == 0b0110);
}

// ---- Step 10
TRACE(step10)
{
    uint32_t a = OwenScramble(0xC0000000u, 99u);   // a: 0x72AA57B7
    CHECK(a == 0x72AA57B7u);
    WRONG("seed_not_added", a == 0xEB8E6301u);
    uint32_t b = OwenScramble(0xC0FFFFFFu, 99u);   // b: 0x726E8510: the same top 8 bits as a
    CHECK(b == 0x726E8510u && SameTopBits(a, b) == 8 && SameTopBits(0xC0000000u, 0xC0FFFFFFu) == 8 && (a >> 24) == 0x72u);
    uint32_t c = OwenScramble(0xC0000000u, 1u);    // c: 0x299B783B: another seed, another scramble
    CHECK(c == 0x299B783Bu && c != a);
    WRONG("seed_not_added", c == 0xEB8E6301u);
    Point2 p = ScrambledSobol(1u, 11u, 22u);        // p: {0.23003531, 0.79984844}
    CHECK(Near(p[0], 0.23003531, 5e-9) && Near(p[1], 0.79984844, 5e-9));
    CHECK(p[0] == ToUnitFloat(OwenScramble(SobolDimension0(1u), 11u)) && p[1] == ToUnitFloat(OwenScramble(SobolDimension1(1u), 22u)));
}

TRACE(byhand_step10)
{
    // ToUnitFloat, re-explained
    CHECK(ToUnitFloat(0xC0000000u) == 0.75f && ToUnitFloat(0xFFFFFFFFu) < 1.0f);
    CHECK(float(16777216u) == 16777216.0f && float(16777215u) == 16777215.0f);
    // the seed of seed 0 is the plain permutation of the reversed bits
    CHECK(OwenScramble(0xC0000000u, 0u) == 0xEB8E6301u);
    // By hand 1: 19 shared top bits, kept by the answer, 2 without the first reversal
    const uint32_t s = OwenScramble(0x80000000u, 99u), t = OwenScramble(0x80001234u, 99u);
    CHECK(SameTopBits(0x80000000u, 0x80001234u) == 19);
    CHECK(s == 0x2FA48ABDu && t == 0x2FA49EF1u && SameTopBits(s, t) == 19);
    WRONG("no_first_reversal", s == 0xEC2F687Bu && t == 0xCDD5B14Fu);
    CHECK(SameTopBits(0xEC2F687Bu, 0xCDD5B14Fu) == 2);
    CHECK((0x1234u & 3u) == 0u && (0x1234u & 4u) != 0u && 0x1234u == 0b1001000110100u);   // equal in bits 0 and 1 only
    CHECK(ReverseBits(0u) + 99u == 99u && ReverseBits(1u) + 99u == 0x80000000u + 99u && ((99u + 0x80000000u) ^ 99u) == 0x80000000u);
    CHECK(0x80000000u * 0x6c50b47du == 0x80000000u && 0x80000000u * 0x6c50b47cu == 0u);
    {
        const uint32_t x = 99u, y = 99u + 0x80000000u;
        CHECK(((x * 0x6c50b47du) ^ (y * 0x6c50b47du)) == 0x80000000u && (x ^ (x * 0x6c50b47du)) == (y ^ (y * 0x6c50b47du)));
        CHECK((x ^ (x * 0x6c50b47cu)) != (y ^ (y * 0x6c50b47cu)));   // even: they still differ
    }
    // By hand 2: an odd constant sends 0 and 1 to one value
    const uint32_t z = OwenScramble(0u, 99u), o = OwenScramble(1u, 99u);
    CHECK(z != o);
    WRONG("odd_constant", z == 0x2A4B7F76u && o == 0x2A4B7F76u);
}

// ---- Step 11
TRACE(step11)
{
    std::vector<Point2> grid;                                        // grid: 16 points, one at each 4 x 4 cell's centre
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 4; ++i) grid.push_back({(i + 0.5f) / 4.0f, (j + 0.5f) / 4.0f});
    CHECK(grid.size() == 16u && Cells(grid).at(1) == 16);
    bool a = IsStratified(grid);                                     // a: false
    CHECK(!a);
    std::vector<Point2> sobol;                                       // sobol: 16 scrambled Sobol points
    for (uint32_t i = 0; i < 16u; ++i) sobol.push_back(ScrambledSobol(i, 11u, 22u));
    CHECK(sobol.size() == 16u);
    bool b = IsStratified(sobol);                                    // b: true
    CHECK(b);
    WRONG("rounded", !b);
    bool c = IsStratified(std::span<const Point2>(sobol).first(12u));   // c: false: the first 12; not a power of two
    CHECK(!c);
    bool d = IsStratified(std::vector<Point2>{});                    // d: false: an empty vector, no points
    CHECK(!d);
    WRONG("no_points", d);
}

TRACE(byhand_step11)
{
    // the table: the regular grid's cells used, grid by grid
    std::vector<Point2> grid;
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 4; ++i) grid.push_back({(i + 0.5f) / 4.0f, (j + 0.5f) / 4.0f});
    const size_t want[5] = {4u, 8u, 16u, 8u, 4u};
    for (uint32_t a = 0; a <= 4u; ++a)
    {
        std::vector<uint64_t> keys;
        for (const Point2& p : grid)
        {
            const uint64_t key = uint64_t(double(p[0]) * double(1u << a)) << 32u | uint64_t(double(p[1]) * double(1u << (4u - a)));
            bool seen = false;
            for (uint64_t k : keys) seen = seen || k == key;
            if (!seen) keys.push_back(key);
        }
        CHECK(keys.size() == want[a]);
    }
    // more cases, each the test's
    CHECK(IsStratified(Unscrambled(16u)) && IsStratified(Unscrambled(256u)));
    Rng rng{PcgHash(115u)};
    std::vector<Point2> random;
    for (int i = 0; i < 16; ++i) random.push_back({NextFloat(rng), NextFloat(rng)});
    CHECK(!IsStratified(random));
    CHECK(!IsStratified(std::vector<Point2>(4, Point2{0.1f, 0.1f})));
    std::vector<Point2> nearly = Unscrambled(16u);
    bool moved = false;
    for (size_t i = 0; i < nearly.size() && !moved; ++i)
        for (size_t j = i + 1; j < nearly.size() && !moved; ++j)
            if (int(nearly[i][0] * 8.0f) == int(nearly[j][0] * 8.0f)) { nearly[j][0] = nearly[i][0]; moved = true; }
    CHECK(moved && !IsStratified(nearly));
    WRONG("last_grid_skipped", IsStratified(nearly));
    // the nearly-Sobol set fails only the last grid, 16 x 1
    for (uint32_t a = 0; a <= 4u; ++a)
    {
        std::vector<uint64_t> keys;
        for (const Point2& p : nearly)
        {
            const uint64_t key = uint64_t(double(p[0]) * double(1u << a)) << 32u | uint64_t(double(p[1]) * double(1u << (4u - a)));
            bool seen = false;
            for (uint64_t k : keys) seen = seen || k == key;
            if (!seen) keys.push_back(key);
        }
        CHECK((keys.size() == 16u) == (a < 4u));
    }
    // By hand 1: 0 & (0 - 1) is 0
    CHECK((size_t(0) & (size_t(0) - 1u)) == 0u);
    // By hand 4: rounded to the nearest, column c of 16 holds x from (c - 0.5) / 16 to (c + 0.5) / 16; 16 is past the edge
    CHECK(std::lround(0.99 * 16.0) == 16 && std::lround(0.03 * 16.0) == 0 && std::lround(0.04 * 16.0) == 1);
    // the reminder: a set keeps each value once
    std::set<uint64_t> s{5u, 3u, 5u};
    CHECK(s.size() == 2u && *s.begin() == 3u);
}
