// Random numbers per pixel: PCG, a float in [0, 1), a stream per pixel, and a count of repeated seeds.
#include "Pch.hpp"   // the standard library, for this module (frg/src/PathTracing/Pch.hpp)
#include <PathTracing/Random.hpp>



namespace FRG::PathTracing
{

//@@ step 8
uint32_t PcgHash(uint32_t input) noexcept
{
    const uint32_t state = input * 747796405u + 2891336453u;                          // one LCG step, wrapping
    const uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;   // the output permutation
    return (word >> 22u) ^ word;
}
//@@ end

//@@ step 9
uint32_t NextUint(Rng& rng) noexcept
{
    rng.state = rng.state * 747796405u + 2891336453u;                                 // advance first
    const uint32_t word = ((rng.state >> ((rng.state >> 28u) + 4u)) ^ rng.state) * 277803737u;
    return (word >> 22u) ^ word;
}

float ToUnitFloat(uint32_t bits) noexcept
{
    return float(bits >> 8u) * (1.0f / 16777216.0f);                                  // the top 24 bits: never 1
}

float NextFloat(Rng& rng) noexcept
{
    return ToUnitFloat(NextUint(rng));
}
//@@ end

//@@ step 10
Rng PixelRng(uint32_t x, uint32_t y, uint32_t width, uint32_t frame) noexcept
{
    return Rng{PcgHash((y * width + x) ^ PcgHash(frame))};
}

uint64_t CountRepeatedSeeds(std::span<const uint32_t> seeds)
{
    std::vector<uint32_t> sorted(seeds.begin(), seeds.end());
    std::sort(sorted.begin(), sorted.end());
    uint64_t repeated = 0u;
    for (size_t i = 1; i < sorted.size(); ++i) repeated += sorted[i] == sorted[i - 1];   // equal to the one before
    return repeated;
}
//@@ end

} // namespace FRG::PathTracing
