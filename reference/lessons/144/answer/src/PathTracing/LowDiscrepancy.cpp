// Low-discrepancy sequences: bits reversed, the Sobol sequence's two dimensions, Owen scrambling, and the stratification
// test.
#include "Pch.hpp"   // the standard library, for this module (frg/src/PathTracing/Pch.hpp)
#include <PathTracing/LowDiscrepancy.hpp>
#include <PathTracing/Random.hpp>



namespace FRG::PathTracing
{

//@@ step 8
uint32_t ReverseBits(uint32_t x) noexcept
{
    x = ((x >> 1u) & 0x55555555u) | ((x & 0x55555555u) << 1u);    // swap neighbouring bits
    x = ((x >> 2u) & 0x33333333u) | ((x & 0x33333333u) << 2u);    // pairs
    x = ((x >> 4u) & 0x0F0F0F0Fu) | ((x & 0x0F0F0F0Fu) << 4u);    // nibbles
    x = ((x >> 8u) & 0x00FF00FFu) | ((x & 0x00FF00FFu) << 8u);    // bytes
    return (x >> 16u) | (x << 16u);                                // halves
}

uint32_t SobolDimension0(uint32_t i) noexcept
{
    return ReverseBits(i);                                         // the van der Corput sequence
}
//@@ end

//@@ step 9
uint32_t SobolDimension1(uint32_t i) noexcept
{
    uint32_t result = 0u, v = 1u << 31u;
    for (; i != 0u; i >>= 1u, v ^= v >> 1u)                        // each bit of i, lowest first
        if (i & 1u) result ^= v;
    return result;
}
//@@ end

//@@ step 10
uint32_t OwenScramble(uint32_t x, uint32_t seed) noexcept
{
    x = ReverseBits(x);                                            // the fraction's top bit is now bit 0
    x += seed;                                                     // the Laine-Karras permutation: even constants only
    x ^= x * 0x6c50b47cu;
    x ^= x * 0xb82f1e52u;
    x ^= x * 0xc7afe638u;
    x ^= x * 0x8d22f6e6u;
    return ReverseBits(x);
}

Point2 ScrambledSobol(uint32_t i, uint32_t seedX, uint32_t seedY) noexcept
{
    return {ToUnitFloat(OwenScramble(SobolDimension0(i), seedX)), ToUnitFloat(OwenScramble(SobolDimension1(i), seedY))};
}
//@@ end

//@@ step 11
bool IsStratified(std::span<const Point2> points)
{
    const size_t n = points.size();
    if (n == 0u || (n & (n - 1u)) != 0u) return false;             // not a power of two
    uint32_t k = 0u;
    while ((size_t(1) << k) < n) ++k;
    for (uint32_t a = 0u; a <= k; ++a)                             // 2^a columns by 2^(k - a) rows
    {
        std::set<uint64_t> cells;
        for (const Point2& p : points)
        {
            const uint64_t column = uint64_t(double(p[0]) * double(1u << a));
            const uint64_t row = uint64_t(double(p[1]) * double(1u << (k - a)));
            cells.insert(column << 32u | row);
        }
        if (cells.size() != n) return false;                       // two points shared a cell
    }
    return true;
}
//@@ end

} // namespace FRG::PathTracing
