// Performance of tracing: a cost fitted to timings, and the effect settings that fit a frame budget.
#include "Pch.hpp"   // the standard library, for this module (frg/src/RayTracing/Pch.hpp)
#include <RayTracing/TraceBudget.hpp>



namespace FRG::RayTracing
{

//@@ step 8
std::optional<LinearCost> FitLinearCost(const std::vector<CostSample>& samples)
{
    // Two different ray counts at least, compared as given: the spread below would come out a hair above 0 for equal
    // counts that are not exact in binary, 0.1 million three times, and the slope would be noise over noise.
    bool twoCounts = false;
    for (const CostSample& s : samples) twoCounts = twoCounts || s.rays != samples.front().rays;
    if (!twoCounts) return std::nullopt;                              // no samples, or all at one ray count
    // In millions of rays, so the slope comes out in milliseconds per million.
    double meanX = 0.0, meanY = 0.0;
    for (const CostSample& s : samples)
    {
        meanX += s.rays / 1e6;
        meanY += s.milliseconds;
    }
    meanX /= double(samples.size());
    meanY /= double(samples.size());
    double sxx = 0.0, sxy = 0.0;
    for (const CostSample& s : samples)
    {
        const double dx = s.rays / 1e6 - meanX;
        sxx += dx * dx;
        sxy += dx * (s.milliseconds - meanY);
    }
    LinearCost cost;
    cost.msPerMillionRays = sxy / sxx;
    cost.fixedMs = meanY - cost.msPerMillionRays * meanX;
    return cost;
}

double PredictMs(const LinearCost& cost, double rays) noexcept
{
    const double ms = cost.fixedMs + cost.msPerMillionRays * rays / 1e6;
    return ms > 0.0 ? ms : 0.0;
}
//@@ end

//@@ step 9
uint64_t RaysFor(const EffectOption& option, uint32_t width, uint32_t height) noexcept
{
    const double scale = option.resolutionScale > 0.0f ? double(option.resolutionScale) : 0.0;
    const uint64_t w = uint64_t(double(width) * scale), h = uint64_t(double(height) * scale);
    return w * h * option.raysPerPixel;
}

double OptionMs(const EffectOption& option, const LinearCost& cost, uint32_t width, uint32_t height) noexcept
{
    const uint64_t rays = RaysFor(option, width, height);
    return (rays > 0u ? PredictMs(cost, double(rays)) : 0.0) + option.extraMs;
}
//@@ end

//@@ step 10
std::optional<std::vector<uint32_t>> ChooseEffects(const std::vector<std::vector<EffectOption>>& effects, const LinearCost& cost,
                                                   uint32_t width, uint32_t height, double budgetMs)
{
    for (const std::vector<EffectOption>& e : effects)
        if (e.empty()) return std::nullopt;
    const double eps = 1e-9;                                          // sums of the same terms in another order
    std::vector<uint32_t> at(effects.size(), 0u), best;
    bool found = false;
    double bestQuality = 0.0, bestMs = 0.0;
    for (;;)
    {
        double quality = 0.0, ms = 0.0;
        for (size_t k = 0; k < effects.size(); ++k)
        {
            quality += effects[k][at[k]].quality;
            ms += OptionMs(effects[k][at[k]], cost, width, height);
        }
        const bool sameQuality = std::fabs(quality - bestQuality) <= eps, sameMs = std::fabs(ms - bestMs) <= eps;
        if (ms <= budgetMs + eps &&
            (!found || quality > bestQuality + eps || (sameQuality && ms < bestMs - eps) || (sameQuality && sameMs && at < best)))
        {
            best = at;
            bestQuality = quality;
            bestMs = ms;
            found = true;
        }
        size_t k = 0;                                                 // the next combination, the first index fastest
        while (k < at.size() && ++at[k] == effects[k].size()) at[k++] = 0u;
        if (k == at.size()) break;
    }
    if (!found) return std::nullopt;
    return best;
}
//@@ end

} // namespace FRG::RayTracing
