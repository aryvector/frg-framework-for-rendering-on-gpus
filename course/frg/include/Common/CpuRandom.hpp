/**
 * @file    CpuRandom.hpp
 * @brief   A small, fast, repeatable random number generator for the CPU side of an app (PCG32, by M. E. O'Neill).
 *          Shipped ready-made: no lesson writes it. The GPU side has its own (PathTracing/Random.hpp, Lesson 139).
 * @details The same seed gives the same numbers on every machine and compiler, unlike std::uniform_real_distribution,
 *          whose output the C++ standard leaves to each library. An app that places 1000 stars with seed 7 places them
 *          the same everywhere, so its expected image can be checked.
 */
#pragma once

#include <cstdint>

namespace FRG::Common
{

class CpuRandom final
{
public:
    explicit constexpr CpuRandom(uint64_t seed = 0x853c49e6748fea9bull, uint64_t stream = 0xda3e39cb94b95bdbull) noexcept
    {
        increment_ = (stream << 1u) | 1u;
        Next();
        state_ += seed;
        Next();
    }

    /// @brief  The next 32 random bits.
    constexpr uint32_t Next() noexcept
    {
        const uint64_t old = state_;
        state_ = old * 6364136223846793005ull + increment_;
        const uint32_t xorShifted = static_cast<uint32_t>(((old >> 18u) ^ old) >> 27u);
        const uint32_t rotation = static_cast<uint32_t>(old >> 59u);
        return (xorShifted >> rotation) | (xorShifted << ((0u - rotation) & 31u));
    }

    /// @brief  A float in [0, 1): the top 24 bits over 2^24, so every value is exact.
    constexpr float Uniform() noexcept { return static_cast<float>(Next() >> 8u) * (1.0f / 16777216.0f); }

    /// @brief  A float in [lo, hi).
    constexpr float Range(float lo, float hi) noexcept { return lo + (hi - lo) * Uniform(); }

    /// @brief  A whole number in [0, bound), without the bias of Next() % bound (the rejection method).
    constexpr uint32_t Below(uint32_t bound) noexcept
    {
        if (bound == 0u) return 0u;
        const uint32_t threshold = (0u - bound) % bound;
        for (;;)
        {
            const uint32_t r = Next();
            if (r >= threshold) return r % bound;
        }
    }

private:
    uint64_t state_{0u};
    uint64_t increment_{0u};
};

} // namespace FRG::Common
