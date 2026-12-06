/**
 * @file    Reservoir.hpp
 * @brief   Reservoir storage: one candidate kept of many, fairly, in constant memory; and resampled importance sampling.
 * @details Design discussion: lessons/145-reservoir-storage.html
 *
 * ReSTIR (Bitterli et al., "Spatiotemporal reservoir resampling for real-time ray tracing with dynamic direct lighting",
 * SIGGRAPH 2020) is built on one small structure. A reservoir watches a stream of candidates, each with a weight, and
 * keeps exactly one, candidate k with probability w_k / (the sum of the weights), in four numbers of memory however long
 * the stream. With each weight p_hat / p, a cheap target over the pdf the candidate came from, the kept sample y and its
 * contribution weight W = (sum of w) / (M p_hat(y)) give f(y) x W, an unbiased estimate of the integral of f:
 * resampled importance sampling, RIS.
 *
 * The point is cost: candidates are cheap, with no shadow ray, and only the one kept is shaded. For the integral of x^2
 * over [0, 1] with target p_hat = x, measured on the CPU over 1,000,000 estimates: one plain sample spreads by 0.298; RIS
 * with 8 candidates and one evaluation of f by 0.153, and with 32 by 0.127, towards 0.118, the spread of sampling exactly
 * in proportion to x. Two reservoirs of 4 candidates, combined, spread by 0.1525, as one of 8 does (0.1527): combining
 * is what lets pixels and frames share their candidates, from Lesson 148 on.
 *
 * A reservoir keeps a new candidate when u < w / (the sum). Vulkan allows a GPU's division to be 2.5 units in the last
 * place off, but its multiplication must be correctly rounded (in the GPU's own rounding direction unless the shader
 * declares RoundingModeRTE), so the test here is u x sum < w: the GPU's product is the CPU's or one step from it.
 *
 *   - UpdateReservoir: offer a candidate.
 *   - FinalizeReservoir: the contribution weight.
 *   - CombineReservoirs: one reservoir offered to another, as if it had seen all its candidates.
 *   - ToGpu, PlanReservoirBuffers: the 16 bytes a pixel the GPU keeps, and what a frame's buffers cost.
 */
#pragma once

#include <cstdint>

#include <vulkan/vulkan_core.h>

namespace FRG::PathTracing
{

/// A reservoir on the CPU: the kept candidate, its target value, the running sum of weights, how many candidates it has
/// seen, and, once finalised, its contribution weight.
struct Reservoir final
{
    uint32_t sample{0u};          ///< The kept candidate: an index, a light, a direction's identifier.
    float    targetPdf{0.0f};     ///< p_hat of the kept candidate.
    float    weightSum{0.0f};     ///< The sum of w over every candidate seen.
    uint32_t count{0u};           ///< M: how many candidates it stands for.
    float    contributionWeight{0.0f};   ///< W = (sum of w) / (M p_hat(y)), after FinalizeReservoir; 0 if nothing was kept.
};

/**
 * @brief   Offers @p candidate, with resampling weight @p weight and target value @p targetPdf, to @p reservoir; @p u is a
 *          uniform random number in [0, 1). Returns whether the candidate was kept.
 *
 * @par What must hold
 * weightSum grows by @p weight and count by 1, whatever happens. The candidate is kept, as sample, with @p targetPdf,
 * exactly when u x weightSum < weight, weightSum being the new sum. A weight of 0 is never kept; the first candidate
 * with a positive weight always is.
 */
bool UpdateReservoir(Reservoir& reservoir, uint32_t candidate, float weight, float targetPdf, float u) noexcept;

/// @brief   Sets contributionWeight = weightSum / (count x targetPdf), or 0 when nothing was kept (targetPdf 0 or count 0).
void FinalizeReservoir(Reservoir& reservoir) noexcept;

/**
 * @brief   Merges finalised @p other into @p into, as if @p into had seen all of @p other's candidates. @p targetPdfHere is
 *          p_hat of @p other's kept sample evaluated for @p into's owner: the same as other.targetPdf when both belong to
 *          the same pixel; different when another pixel's reservoir is reused. Returns whether @p other's sample was kept.
 *
 * @par What must hold
 * @p other's sample is offered to @p into as UpdateReservoir takes a candidate: with weight
 * targetPdfHere x other.contributionWeight x other.count, target targetPdfHere, and @p u. Afterwards into.count is the
 * two counts added (UpdateReservoir counted one; the other stood for other.count). Nothing is finalised here: finalise
 * afterwards, once everything has been merged.
 */
bool CombineReservoirs(Reservoir& into, const Reservoir& other, float targetPdfHere, float u) noexcept;

/// A reservoir as the GPU stores it: 16 bytes, std430, one per pixel. p_hat of the kept sample is recomputed when needed.
struct GpuReservoir final
{
    uint32_t sample{0u};
    float    weightSum{0.0f};
    uint32_t count{0u};
    float    contributionWeight{0.0f};
};
static_assert(sizeof(GpuReservoir) == 16, "one uvec4's worth: the GLSL struct must match");

/// @brief   @p reservoir in its 16-byte GPU form.
[[nodiscard]] GpuReservoir ToGpu(const Reservoir& reservoir) noexcept;

/// What the reservoir buffers of a frame cost.
struct ReservoirPlan final
{
    uint64_t bytesPerBuffer{0u};   ///< One GpuReservoir per pixel.
    uint32_t buffers{2u};          ///< This frame's and last frame's: temporal reuse reads one while writing the other.
    uint64_t totalBytes{0u};
};

/// @brief   The buffers for an image of @p extent: width x height x 16 bytes each, two of them, sizes in 64 bits.
[[nodiscard]] ReservoirPlan PlanReservoirBuffers(VkExtent2D extent) noexcept;

} // namespace FRG::PathTracing