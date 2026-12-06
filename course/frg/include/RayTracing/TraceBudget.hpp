/**
 * @file    TraceBudget.hpp
 * @brief   Performance of tracing: a cost fitted to timings, and the effect settings that fit a frame budget.
 * @details Design discussion: lessons/133-performance-of-tracing.html
 *
 * What a ray costs belongs to the GPU, the scene and the driver: measured, never assumed. The course's GPU is a
 * software renderer, and its milliseconds say nothing about another's. What carries over is the method: time each
 * effect at several ray counts with timestamps (Lesson 80), fit a line, and choose the settings that fit a frame
 * budget. Measured on the course's GPU, Lesson 131's occlusion at 1 to 16 rays a pixel fitted a line with R^2 above
 * 0.95 in each of three runs (0.9535 to 0.9788), and its filter alone took longer than its one-ray trace.
 *
 *   - FitLinearCost: the least-squares line through (rays, milliseconds) samples: a fixed cost a dispatch, and a
 *     cost a million rays.
 *   - RaysFor: the rays one effect setting traces at a resolution.
 *   - ChooseEffects: one option an effect, the most quality that fits the budget, found by trying every combination,
 *     since taking the best quality a millisecond first can miss the best fit.
 */
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace FRG::RayTracing
{

/// One timing: an effect traced this many rays, and took this long on the GPU.
struct CostSample final
{
    double rays{0.0};
    double milliseconds{0.0};
};

/// A fitted cost: milliseconds = fixedMs + msPerMillionRays x rays / 1e6.
struct LinearCost final
{
    double fixedMs{0.0};
    double msPerMillionRays{0.0};
};

/**
 * @brief   The least-squares line through @p samples, rays counted in millions. Empty if there are fewer than two
 *          different ray counts: a line through one x is not determined.
 */
[[nodiscard]] std::optional<LinearCost> FitLinearCost(const std::vector<CostSample>& samples);

/**
 * @brief   The predicted milliseconds for @p rays rays: fixedMs + msPerMillionRays x rays / 1e6, never below zero,
 *          since a fit through noisy samples can have a negative intercept.
 */
[[nodiscard]] double PredictMs(const LinearCost& cost, double rays) noexcept;

/// One way to run one effect, off included.
struct EffectOption final
{
    std::string name;
    uint32_t    raysPerPixel{0u};       ///< 0: the effect traces nothing (off, or a pass without rays)
    float       resolutionScale{1.0f};  ///< per axis: 0.5 traces a quarter of the pixels; 0 or below, none
    double      extraMs{0.0};           ///< passes that trace no rays: a denoising filter, say
    double      quality{0.0};           ///< how much this setting is worth: the renderer's own scale
};

/**
 * @brief   The rays @p option traces at @p width x @p height: the pixels at its resolution scale, each axis scaled
 *          and rounded down, a scale of 0 or below taken as 0, times its rays per pixel.
 */
[[nodiscard]] uint64_t RaysFor(const EffectOption& option, uint32_t width, uint32_t height) noexcept;

/**
 * @brief   The predicted milliseconds of @p option: PredictMs of its rays if it traces any, plus its extraMs, which it
 *          pays either way. The fitted fixed cost is the tracing dispatch's, so an option that traces nothing does
 *          not pay it.
 */
[[nodiscard]] double OptionMs(const EffectOption& option, const LinearCost& cost,
                              uint32_t width, uint32_t height) noexcept;

/**
 * @brief   One option index per effect in @p effects: the combination with the most total quality whose total
 *          OptionMs fits within @p budgetMs; equal quality to the cheaper, then to the smaller index list, the first
 *          effect deciding first. Empty if an effect has no options, or if no combination fits. No effects at all is
 *          an empty list, which fits any budget not below 0. Tries every combination: keep effects and options few.
 */
[[nodiscard]] std::optional<std::vector<uint32_t>> ChooseEffects(
    const std::vector<std::vector<EffectOption>>& effects, const LinearCost& cost,
    uint32_t width, uint32_t height, double budgetMs);

} // namespace FRG::RayTracing