/**
 * @file    ImageStats.hpp
 * @brief   Lesson 53's subject: three small GPU computations whose right answers are known exactly, or to a bound. You
 *          write their tests, in MyTests.cpp; you do not change them.
 * @details Each runs one compute shader (the GLSL is in ImageStatsSpirv.hpp, above its SPIR-V) on the kit's device, and
 *          reads the result back. What each promises is what a test may check, and no more:
 *            * TonemapToUnorm8: code = packUnorm4x8 of x / (1 + x), x = value × exposure, in 32-bit floats. GLSL defines
 *              packUnorm4x8 as round(clamp(c, 0, 1) × 255), so the code is the nearest to the exact one; only a value
 *              whose exact code is within the float arithmetic's error of a half can go either way.
 *            * MeanOnGpu: the values added in order, one at a time, in 32-bit floats, then divided by the count.
 *            * HistogramOnGpu: how many of the codes are each of 0 to 255: integers, so exactly.
 */
#pragma once

#include "GpuKit.hpp"
#include <Core/Result.hpp>

#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace Subject
{

/// @brief   Each of @p values times @p exposure, tonemapped by x / (1 + x), as an 8-bit UNORM code, on the GPU.
[[nodiscard]] FRG::Core::Result<std::vector<uint8_t>> TonemapToUnorm8(FRG::Test::Kit& kit, std::span<const float> values, float exposure);

/// @brief   The mean of @p values (at least one), added in order in 32-bit floats by one invocation on the GPU.
[[nodiscard]] FRG::Core::Result<float> MeanOnGpu(FRG::Test::Kit& kit, std::span<const float> values);

/// @brief   How many of @p codes are each of 0 to 255, counted on the GPU.
[[nodiscard]] FRG::Core::Result<std::array<uint32_t, 256>> HistogramOnGpu(FRG::Test::Kit& kit, std::span<const uint8_t> codes);

} // namespace Subject
