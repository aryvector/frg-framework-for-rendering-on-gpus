/**
 * @file    Denoiser.hpp
 * @brief   The denoiser pass: blur the noise, not the picture.
 * @details Design discussion: lessons/151-the-denoiser-pass.html
 *
 * After Chapter 3's reuse a pixel is still noisy. A denoiser averages each pixel with its neighbours, which removes
 * noise and, unless it knows where the picture has edges, detail with it. The a-trous wavelet filter (Dammertz et al.,
 * "Edge-avoiding a-trous wavelet transform for fast global illumination filtering", HPG 2010; the spatial part of SVGF,
 * Schied et al., HPG 2017) does both cheaply: a small 5 x 5 kernel, applied several times with the gaps between its
 * taps doubling, 1, 2, 4, 8, 16 pixels, so that five passes of 25 taps reach 4 x (1 + 2 + 4 + 8 + 16) + 1 = 125 pixels
 * across; and every tap weighed down where depth or normal differ from the pixel's, so that the blur stops at the edges
 * of surfaces.
 *
 * One pass over independent noise scales its variance by the sum of the squared weights: the 1D taps' squares sum to
 * 1/256 + 1/16 + 9/64 + 1/16 + 1/256 = 0.2734375, and the 2D kernel's to that squared, 0.0748: the spread falls to
 * 0.273 of what it was. Later passes average noise the earlier ones have already made alike, so they gain less.
 *
 *   - ATrousStepWidth, ATrousWeight: the gaps, and the kernel.
 *   - DepthWeight, NormalWeight: how much a tap counts, by its depth and its normal.
 *   - ATrousIteration: one pass over an image, guided or not.
 *   - PlanDenoiser: what a denoiser's images cost.
 */
#pragma once

#include <RayTracing/ShadowRays.hpp>   // Vec3, Lesson 129

#include <array>
#include <cstdint>
#include <span>

#include <vulkan/vulkan_core.h>

namespace FRG::PathTracing
{

/// The B3-spline taps, centre in the middle. They sum to 1.
inline constexpr std::array<float, 5> kB3Spline{1.0f / 16.0f, 1.0f / 4.0f, 3.0f / 8.0f, 1.0f / 4.0f, 1.0f / 16.0f};

/// @brief   The gap between taps in pass @p iteration: 1 << iteration, so 1, 2, 4, 8, 16.
[[nodiscard]] uint32_t ATrousStepWidth(uint32_t iteration) noexcept;

/// @brief   The kernel weight of the tap @p dx, @p dy steps from the centre, each from -2 to 2: kB3Spline[dx + 2] x
///          kB3Spline[dy + 2]. 0 outside the 5 x 5 footprint.
[[nodiscard]] float ATrousWeight(int dx, int dy) noexcept;

/**
 * @brief   How much a tap at depth @p depthQ counts for a pixel at depth @p depthP: exp(-|depthP - depthQ| / (sigmaDepth x
 *          max(|depthGradient| x pixelDistance, 1e-4))), SVGF's test. A surface whose depth changes steadily across the
 *          screen is not an edge; a jump much larger than that change is.
 *
 * @details @p depthGradient is how much depth changes per pixel at the centre; @p pixelDistance is how far the tap is, in
 *          pixels. The 1e-4 floor keeps a flat surface, gradient 0, from dividing by zero, and makes any real jump on it
 *          an edge.
 */
[[nodiscard]] float DepthWeight(float depthP, float depthQ, float depthGradient, float pixelDistance, float sigmaDepth) noexcept;

/// @brief   How much a tap with normal @p nQ counts for a pixel with normal @p nP: max(0, nP . nQ) to the power
///          @p sigmaNormal. Surfaces facing away from each other do not share light.
[[nodiscard]] float NormalWeight(RayTracing::Vec3 nP, RayTracing::Vec3 nQ, float sigmaNormal) noexcept;

/// What the filter may look at besides the colour: one depth and one normal per pixel, and how depth changes across the
/// screen.
struct DenoiserGuides final
{
    std::span<const float> depth;
    std::span<const RayTracing::Vec3>  normal;
    std::span<const float> depthGradient;   ///< Per pixel: depth change per pixel of screen distance.
    float sigmaDepth{1.0f};
    float sigmaNormal{128.0f};
};

/**
 * @brief   One a-trous pass over a @p width x @p height grey image, @p in to @p out, gap ATrousStepWidth(@p iteration).
 *          With @p guides null, a plain blur; otherwise each tap's kernel weight is multiplied by its depth and normal
 *          weights.
 *
 * @par What must hold
 * For each pixel p, out_p = (the sum of weight x in_q) / (the sum of the weights), over the taps
 * q = p + (dx, dy) x step, dx and dy from -2 to 2, that lie inside the image. A tap's weight is ATrousWeight(dx, dy),
 * times, with guides, DepthWeight(depth_p, depth_q, gradient_p, |(dx, dy)| x step, sigmaDepth) x NormalWeight(n_p, n_q,
 * sigmaNormal). The centre tap has weight 3/8 x 3/8 and, for a unit normal, a finite depth and gradient and a sigmaDepth above 0,
 * guides of 1, so the sum of the weights is never 0. A zero normal, a pixel that sees no surface, makes its own normal
 * weight 0, and an infinite depth or gradient or a sigmaDepth of 0 makes the centre's depth weight NaN: a pixel that sees no
 * surface needs a unit normal and a finite depth of its own before it is filtered.
 */
void ATrousIteration(std::span<const float> in, std::span<float> out, uint32_t width, uint32_t height, uint32_t iteration,
                     const DenoiserGuides* guides) noexcept;

/// What a denoiser's images cost, before one is made.
struct DenoiserPlan final
{
    VkExtent2D extent{0u, 0u};
    uint32_t   iterations{5u};
    std::array<uint32_t, 8> stepWidths{};    ///< The first `iterations` gaps; the rest 0.
    uint64_t   pingPongBytes{0u};            ///< Two RGBA16F images the passes alternate between: 8 bytes a pixel each.
    uint64_t   historyBytes{0u};             ///< Last frame's filtered colour, RGBA16F, for Lesson 152's temporal step.
    uint64_t   momentsBytes{0u};             ///< Mean and mean square of luminance, RG32F: the variance Lesson 152 needs.
    uint64_t   historyLengthBytes{0u};       ///< How many frames each pixel's history holds, R16_UINT.
    uint64_t   guideBytes{0u};               ///< Depth R32F and a packed normal RG16: 8 bytes a pixel.
    uint64_t   totalBytes{0u};
};

/// @brief   The plan for an image of @p extent with @p iterations passes, at most 8, every size in 64 bits.
[[nodiscard]] DenoiserPlan PlanDenoiser(VkExtent2D extent, uint32_t iterations) noexcept;

} // namespace FRG::PathTracing