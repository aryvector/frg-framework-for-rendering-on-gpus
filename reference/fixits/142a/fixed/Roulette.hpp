// A colleague's Russian roulette, as in Lesson 142 but with the survival chance taken from the path's throughput, as
// production path tracers do: a path that carries little light is likely to end. One path in a furnace, a closed box
// whose walls all emit the same and reflect the same; every wall the path reaches adds its light.
#pragma once

#include <algorithm>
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

constexpr double kMostSurvival = 0.95;   // never certain: a path in a closed box would otherwise never end

// The light one path brings back: 3 sure walls, then the roulette, surviving with the throughput, at most 0.95.
inline double PathRadiance(double emission, double albedo, uint32_t& state)
{
    double radiance = 0.0, throughput = 1.0;
    for (int k = 0; k < 100000; ++k)                // a guard; the roulette ends every path long before
    {
        radiance += throughput * emission;
        throughput *= albedo;
        if (k >= 2)
        {
            const double survive = std::min(kMostSurvival, throughput);
            if (NextFloat(state) >= survive) break;
            throughput /= survive;                       // divided by the chance it really had
        }
    }
    return radiance;
}

} // namespace colleague
