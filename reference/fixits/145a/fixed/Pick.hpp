// A colleague's light picker: one light of many chosen in proportion to its power, in one pass over the lights and
// constant memory, with Lesson 145's reservoir. Their renderer shades only the light it keeps.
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

struct Pick
{
    uint32_t light{0u};
    float powerSum{0.0f};
};

// Offers light k of power p: kept with probability p over the power offered so far, so each light ends up kept in
// proportion to its power.
inline void Offer(Pick& pick, uint32_t k, float power, float u)
{
    pick.powerSum += power;                                        // the total first: the light's share is of it
    if (u * pick.powerSum < power) pick.light = k;
}

} // namespace colleague
