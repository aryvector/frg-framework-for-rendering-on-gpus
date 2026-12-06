/**
 * @file    Random.hpp
 * @brief   Random numbers per pixel: a generator with no fixed point, and a seed per pixel that never repeats.
 * @details Design discussion: lessons/139-random-numbers-per-pixel.html
 *
 * The measurement shaders of Lessons 134 to 138, and App 135a, seeded each pixel with Hash(x * 9781 ^ y * 6271 ^
 * 0x9E3779B9) (134's and 138's XORed in a sample's or a frame's index * 26699 too) and drew numbers by hashing the
 * state again (the apps of 136 and 137 hashed the pixel's index instead, which does not repeat within a frame). That
 * hash sends 0, and only 0, to 0, which is why the constant is there: Lesson 136 measured pixel (0, 0) black without
 * it. What the constant cannot fix is that the
 * seed repeats: at 1920 x 1080, 99,397 pixels (4.8%) get a seed an earlier pixel already has, 195,555 (9.4%) share their
 * seed with another pixel, up to six pixels one seed, and pixels that draw the same numbers have one noise between them.
 *
 * PCG fixes both: Jarzynski and Olano, "Hash Functions for GPU Rendering", Journal of Computer Graphics Techniques 9(3),
 * 2020. The state advances by a linear congruential step, state x 747796405 + 2891336453, which has no fixed point; each
 * draw's output is the state scrambled by a permutation. PcgHash is one step from its input: a one-to-one map of 32 bits,
 * so distinct inputs give distinct seeds, and a pixel's index is distinct within a frame.
 *
 *   - PcgHash: PCG's hash, one step and its output permutation.
 *   - NextUint, ToUnitFloat, NextFloat: a stream's next 32 bits, and a float in [0, 1) from them.
 *   - PixelRng: the stream of one pixel in one frame.
 *   - CountRepeatedSeeds: how many seeds equal an earlier one.
 */
#pragma once

#include <cstdint>
#include <span>

namespace FRG::PathTracing
{

/**
 * @brief   PCG's hash: one step from @p input, state = input x 747796405 + 2891336453 in 32 bits, then its output
 *          permutation, word = ((state >> ((state >> 28) + 4)) ^ state) x 277803737, returning (word >> 22) ^ word. A
 *          one-to-one map of 32 bits; PcgHash(0) is 129708002, not 0.
 */
[[nodiscard]] uint32_t PcgHash(uint32_t input) noexcept;

/// A stream of random numbers, one a pixel, advanced by every draw.
struct Rng final
{
    uint32_t state{0u};
};

/// @brief   The next 32 random bits: the state advanced by the step, then the permutation of the new state, so the first
///          draw from state s is PcgHash(s).
[[nodiscard]] uint32_t NextUint(Rng& rng) noexcept;

/**
 * @brief   32 random bits as a float in [0, 1): the top 24 bits times 2^-24. Not the bits over 2^32: a float has 24 bits
 *          of precision, so 0xFFFFFFFF / 2^32 rounds to exactly 1.0, outside [0, 1).
 */
[[nodiscard]] float ToUnitFloat(uint32_t bits) noexcept;

/// @brief   ToUnitFloat(NextUint(rng)).
[[nodiscard]] float NextFloat(Rng& rng) noexcept;

/**
 * @brief   The stream for pixel (@p x, @p y) of an image @p width wide, in frame @p frame: state = PcgHash(index ^
 *          PcgHash(frame)), the index being y x width + x. Within a frame the indices are distinct, the XOR and PcgHash keep
 *          them distinct, and each frame gets new streams through its own hash.
 */
[[nodiscard]] Rng PixelRng(uint32_t x, uint32_t y, uint32_t width, uint32_t frame) noexcept;

/// @brief   How many of @p seeds equal an earlier one: 0 for none or one seed, 0 for PixelRng's at 1080p and at 4K, 99,397
///          at 1080p for the seeds of Lessons 134 to 138.
[[nodiscard]] uint64_t CountRepeatedSeeds(std::span<const uint32_t> seeds);

} // namespace FRG::PathTracing