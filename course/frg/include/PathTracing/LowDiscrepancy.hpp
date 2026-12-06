/**
 * @file    LowDiscrepancy.hpp
 * @brief   Low-discrepancy sequences: points that cover the square more evenly than chance, scrambled per pixel.
 * @details Design discussion: lessons/144-low-discrepancy-sequences.html
 *
 * Sixteen random points in a square leave gaps and clumps, and that unevenness is Monte Carlo's sigma / sqrt(N). The
 * Sobol sequence places its points so that every power-of-two prefix is stratified: 2^k points put exactly one point in
 * every cell of every grid of 2^k equal rectangles, 16 x 1, 8 x 2, 4 x 4, 2 x 8 and 1 x 16 for 16 points. Estimating the
 * area of a quarter disc, pi / 4, from N points, root mean square over 4,096 pixels: random points err by 0.105 at 16
 * points and by half as much for every four times the points; Owen-scrambled Sobol points by 0.057 at 16 and by about
 * 2.8 times less for every four times the points, close to N^(-3/4), 0.0009 at 4,096 against random's 0.0065.
 *
 * Unscrambled, the Sobol points are the same in every pixel, so every pixel makes the same error: 16 of them put 13
 * inside the quarter disc, 0.8125 against 0.7854, in every pixel. Owen scrambling gives each pixel its own points and
 * keeps them stratified: Burley, "Practical Hash-based Owen Scrambling", Journal of Computer Graphics Techniques 9(4),
 * 2020. The fraction's bits are reversed, permuted by a Laine-Karras permutation, in which whether a bit flips depends
 * only on the bits below it, and reversed back: in the fraction, whether a bit flips then depends only on the bits above
 * it.
 *
 *   - ReverseBits, SobolDimension0: 32 bits end to end; the first dimension, the index's bits reversed.
 *   - SobolDimension1: the second dimension, from its direction numbers.
 *   - OwenScramble, ScrambledSobol: the scramble, and a scrambled point.
 *   - IsStratified: whether 2^k points put one point in every cell of every grid of 2^k cells.
 */
#pragma once

#include <array>
#include <cstdint>
#include <span>

namespace FRG::PathTracing
{

/// A point in the unit square.
using Point2 = std::array<float, 2>;

/// @brief   @p x with its 32 bits in reverse order: bit 0 becomes bit 31. ReverseBits(1) is 0x80000000.
[[nodiscard]] uint32_t ReverseBits(uint32_t x) noexcept;

/// @brief   The Sobol sequence's first dimension at index @p i, as the 32 bits of a fraction: ReverseBits(i), the van der
///          Corput sequence, 0, 1/2, 1/4, 3/4, 1/8 and on.
[[nodiscard]] uint32_t SobolDimension0(uint32_t i) noexcept;

/**
 * @brief   The Sobol sequence's second dimension at index @p i, as the 32 bits of a fraction: 0, 1/2, 3/4, 1/4, 5/8, 1/8
 *          and on.
 *
 * @par What must hold
 * The XOR of v_k over the set bits k of @p i, bit 0 the lowest, where v_0 = 1 << 31 and v_(k+1) = v_k ^ (v_k >> 1).
 */
[[nodiscard]] uint32_t SobolDimension1(uint32_t i) noexcept;

/**
 * @brief   Owen scrambling of the fraction @p x, hash-based, with @p seed choosing the scramble (Burley 2020).
 *
 * @par What must hold
 * The result is ReverseBits(P(ReverseBits(x))), where P is the Laine-Karras permutation: x += seed;
 * x ^= x x 0x6c50b47c; x ^= x x 0xb82f1e52; x ^= x x 0xc7afe638; x ^= x x 0x8d22f6e6, all wrapping in 32 bits. Adding
 * and multiplying carry only upwards, and every constant is even, so a bit of x x constant comes only from the bits
 * below it: whether a bit of the permuted value flips depends only on the seed and the bits below it. Reversed back,
 * whether a bit of the fraction flips depends only on the bits above it, so fractions that shared their top bits still
 * share them, scrambled the same way: points that shared a stratum still share one, and points that did not, still do
 * not.
 */
[[nodiscard]] uint32_t OwenScramble(uint32_t x, uint32_t seed) noexcept;

/// @brief   Point @p i of a 2D Sobol set scrambled with @p seedX and @p seedY, each dimension converted with Lesson 139's
///          ToUnitFloat.
[[nodiscard]] Point2 ScrambledSobol(uint32_t i, uint32_t seedX, uint32_t seedY) noexcept;

/**
 * @brief   Whether @p points, 2^k of them in [0, 1) x [0, 1), are stratified: for every a from 0 to k, the grid of 2^a
 *          columns by 2^(k - a) rows has exactly one point in each cell. False when the count is not a power of two.
 */
[[nodiscard]] bool IsStratified(std::span<const Point2> points);

} // namespace FRG::PathTracing