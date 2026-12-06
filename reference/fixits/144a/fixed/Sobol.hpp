// A colleague's first two Sobol dimensions, as Lesson 144's engine has them, for a tool that bakes sample patterns on the
// CPU: each point's coordinates as the 32 bits of a fraction, and a float in [0, 1) from them.
#pragma once

#include <cstdint>

namespace colleague
{

// x with its 32 bits in reverse order: swap single bits, pairs, nibbles, bytes, then the two halves.
inline uint32_t ReverseBits(uint32_t x)
{
    x = ((x >> 1u) & 0x55555555u) | ((x & 0x55555555u) << 1u);
    x = ((x >> 2u) & 0x33333333u) | ((x & 0x33333333u) << 2u);
    x = ((x >> 4u) & 0x0F0F0F0Fu) | ((x & 0x0F0F0F0Fu) << 4u);
    x = ((x >> 8u) & 0x00FF00FFu) | ((x & 0x00FF00FFu) << 8u);
    return (x >> 16u) | (x << 16u);                              // the two halves
}

inline uint32_t SobolDimension0(uint32_t i) { return ReverseBits(i); }

inline uint32_t SobolDimension1(uint32_t i)
{
    uint32_t result = 0u, v = 1u << 31u;
    for (; i != 0u; i >>= 1u, v ^= v >> 1u)
        if (i & 1u) result ^= v;
    return result;
}

// The top 24 bits, all a float holds exactly, times 2^-24: Lesson 139's ToUnitFloat.
inline float ToUnit(uint32_t bits) { return float(bits >> 8u) * (1.0f / 16777216.0f); }

} // namespace colleague
