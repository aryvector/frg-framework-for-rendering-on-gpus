/**
 * @file    ReservoirValidation.hpp
 * @brief   Reservoir validation: is every reservoir sane, and is the renderer biased?
 * @details Design discussion: lessons/149-reservoir-validation.html
 *
 * Two questions Lessons 145 to 148 kept asking by hand. Is every reservoir sane: no NaN, no negative weight, no light that
 * does not exist, no count that has run away? A single NaN reservoir, reused by its neighbours and by the next frame,
 * spreads; it is cheaper to find in a buffer than in a picture. And is the renderer biased? One render cannot say: in
 * Lesson 148 one render put band D 1.2% high, and six renders with different seeds put every band within about one
 * standard error of exact. A bias is significant when the mean of several independent renders is more than about three
 * standard errors from the exact answer, and a small bias needs many renders to show: the count grows with the square of
 * the noise over the bias.
 *
 *   - ValidateReservoirs: every reservoir of a buffer read back from the GPU, problem by problem.
 *   - EstimateBias: the mean of several renders' means, its standard error, and how many standard errors it is from exact.
 *   - RendersToDetect: how many renders a bias of a given size needs to show.
 */
#pragma once

#include <PathTracing/Reservoir.hpp>   // GpuReservoir, Lesson 145

#include <cstdint>
#include <span>

namespace FRG::PathTracing
{

/// What ValidateReservoirs found, problem by problem. A reservoir with several problems counts once in `bad`.
struct ReservoirHealth final
{
    uint64_t checked{0u};
    uint64_t notFinite{0u};          ///< W or weightSum is NaN or infinite.
    uint64_t negative{0u};           ///< W or weightSum below zero.
    uint64_t lightOutOfRange{0u};    ///< W > 0, but the light index is not a light.
    uint64_t countOverCap{0u};       ///< The count is above the history cap.
    uint64_t weightWithoutCount{0u}; ///< W > 0 with a count of 0: a weight that stands for nothing.
    uint64_t bad{0u};                ///< Reservoirs with at least one problem.
    uint64_t firstBad{UINT64_MAX};   ///< The index of the first, to look at; UINT64_MAX when none.

    [[nodiscard]] bool Healthy() const noexcept { return bad == 0u; }
};

/**
 * @brief   Checks every reservoir in @p reservoirs, read back from the GPU, against @p lightCount lights and a history
 *          cap of @p countCap.
 *
 * @par What must hold
 * For each reservoir, W being its contributionWeight and its light its sample: notFinite if W or weightSum is not
 * finite; negative if either is below 0; lightOutOfRange if W > 0 and the light >= lightCount; countOverCap if
 * count > countCap; weightWithoutCount if W > 0 and count == 0. Each problem is counted; a reservoir with any counts
 * once in bad, and firstBad is the index of the first such. checked counts every reservoir. An empty reservoir,
 * everything 0, is healthy, and while W is 0 the light index may be anything.
 */
[[nodiscard]] ReservoirHealth ValidateReservoirs(std::span<const GpuReservoir> reservoirs, uint32_t lightCount,
                                                 uint32_t countCap);

/// A bias measured from several independent renders.
struct BiasEstimate final
{
    uint32_t renders{0u};
    double   mean{0.0};           ///< The mean of the renders' means.
    double   standardError{0.0};  ///< Their sample standard deviation over sqrt(renders); infinite with fewer than 2.
    double   bias{0.0};           ///< mean - exact.
    double   z{0.0};              ///< bias / standardError: how many standard errors from exact.
    bool     significant{false};  ///< |z| > the threshold.
};

/**
 * @brief   The bias of a renderer, from the means @p renderMeans of independent renders, different seeds, against @p exact;
 *          significant when |z| exceeds @p threshold.
 *
 * @par What must hold
 * mean is the mean of the values; standardError the sample standard deviation (divided by n - 1) over sqrt(n);
 * bias = mean - exact; z = bias / standardError. With fewer than 2 renders there is no standard error: infinite, never
 * significant, z = 0 (and with none, mean and bias are 0 as well). When every render is identical the standard error is
 * 0, but not exactly: three renders of 0.8 average to 0.8 plus a rounding crumb, and their "spread" is about 1e-16,
 * enough to make z 1.4 out of nothing. So a standard error, or a bias, of at most 1e-12 times the larger of 1 and
 * |mean| is taken as 0; then z is 0 if the bias is 0 and infinite, of the bias's sign, otherwise.
 */
[[nodiscard]] BiasEstimate EstimateBias(std::span<const double> renderMeans, double exact, double threshold = 3.0);

/**
 * @brief   The fewest renders at which a bias of @p bias is expected to reach the threshold, one render's mean spreading
 *          by @p perRenderSpread: the ceiling of (threshold x spread / |bias|)^2, and at least 2. Expected: at that count
 *          the bias comes out significant about one time in two. A bias of 0 needs infinitely many, and a count past 32
 *          bits does not fit: UINT32_MAX.
 *
 * @details Lesson 138's trap again, found by search rather than assumed: bias 0.001 and spread 0.05 need exactly 22,500
 *          renders, but the ratio squared comes out 22,500.000000000007, and its ceiling is 22,501. Step back while one render
 *          fewer already suffices, allowing a relative 1e-12.
 */
[[nodiscard]] uint32_t RendersToDetect(double bias, double perRenderSpread, double threshold = 3.0) noexcept;

} // namespace FRG::PathTracing