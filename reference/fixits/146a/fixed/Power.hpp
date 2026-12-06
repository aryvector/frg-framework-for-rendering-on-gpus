// A colleague's light choice in proportion to power, as Lesson 146's band B makes it: walk the lights adding up their
// power until the running total passes u times the whole, and report the light and the chance it was chosen with.
#pragma once

#include <cstdint>

namespace colleague
{

// Lesson 139's PCG: step the state, then permute it; a float from the top 24 bits.
inline uint32_t NextUint(uint32_t& s)
{
    s = s * 747796405u + 2891336453u;
    const uint32_t w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u;
    return (w >> 22u) ^ w;
}
inline float NextFloat(uint32_t& s) { return float(NextUint(s) >> 8u) * (1.0f / 16777216.0f); }

// Light k of n, chosen in proportion to power[k]; total is the sum of the powers. probability: the chance of k.
inline uint32_t PickByPower(const float* power, uint32_t n, float total, float u, float& probability)
{
    const float target = u * total;
    uint32_t k = 0u;
    float acc = power[0];
    while (acc <= target && k + 1u < n) acc += power[++k];
    probability = power[k] / total;                                // the chosen light's own share, not the running total's
    return k;
}

} // namespace colleague
