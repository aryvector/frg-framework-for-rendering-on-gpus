// Reservoir validation: every reservoir of a buffer checked rule by rule; a bias measured from several renders; and how
// many renders a bias needs to show.
#include "Pch.hpp"   // the standard library, for this module (frg/src/PathTracing/Pch.hpp)
#include <PathTracing/ReservoirValidation.hpp>



namespace FRG::PathTracing
{

//@@ step 8
ReservoirHealth ValidateReservoirs(std::span<const GpuReservoir> reservoirs, uint32_t lightCount, uint32_t countCap)
{
    ReservoirHealth health;
    for (size_t i = 0; i < reservoirs.size(); ++i)
    {
        const GpuReservoir& r = reservoirs[i];
        bool bad = false;
        if (!std::isfinite(r.contributionWeight) || !std::isfinite(r.weightSum)) { ++health.notFinite; bad = true; }
        if (r.contributionWeight < 0.0f || r.weightSum < 0.0f) { ++health.negative; bad = true; }
        if (r.contributionWeight > 0.0f && r.sample >= lightCount) { ++health.lightOutOfRange; bad = true; }
        if (r.count > countCap) { ++health.countOverCap; bad = true; }
        if (r.contributionWeight > 0.0f && r.count == 0u) { ++health.weightWithoutCount; bad = true; }
        if (bad)
        {
            if (health.bad == 0u) health.firstBad = i;            // the first one, to look at
            ++health.bad;                                         // once, however many rules it broke
        }
        ++health.checked;
    }
    return health;
}
//@@ end

//@@ step 9
BiasEstimate EstimateBias(std::span<const double> renderMeans, double exact, double threshold)
{
    BiasEstimate e;
    e.renders = uint32_t(renderMeans.size());
    if (renderMeans.empty())                                       // no renders: no mean, no spread
    {
        e.standardError = std::numeric_limits<double>::infinity();
        return e;
    }
    double sum = 0.0;
    for (double m : renderMeans) sum += m;
    e.mean = sum / double(renderMeans.size());
    e.bias = e.mean - exact;
    if (renderMeans.size() < 2u)                                   // one render: no spread to measure against
    {
        e.standardError = std::numeric_limits<double>::infinity();
        return e;
    }
    double squares = 0.0;
    for (double m : renderMeans) squares += (m - e.mean) * (m - e.mean);
    e.standardError = std::sqrt(squares / double(renderMeans.size() - 1u)) / std::sqrt(double(renderMeans.size()));
    const double tiny = 1e-12 * std::max(1.0, std::fabs(e.mean));   // rounding crumbs are not spread, nor bias
    if (e.standardError <= tiny)
        e.z = std::fabs(e.bias) <= tiny ? 0.0 : std::numeric_limits<double>::infinity() * (e.bias > 0.0 ? 1.0 : -1.0);
    else
        e.z = e.bias / e.standardError;
    e.significant = std::fabs(e.z) > threshold;
    return e;
}
//@@ end

//@@ step 10
uint32_t RendersToDetect(double bias, double perRenderSpread, double threshold) noexcept
{
    if (bias == 0.0) return UINT32_MAX;
    const double ratio = threshold * perRenderSpread / std::fabs(bias), needed = ratio * ratio;
    if (needed >= 4294967295.0) return UINT32_MAX;
    uint32_t n = uint32_t(std::ceil(needed));
    while (n > 2u && double(n - 1u) >= needed * (1.0 - 1e-12)) --n;   // 22,500.000000000007 is 22,500
    return std::max(n, 2u);
}
//@@ end

} // namespace FRG::PathTracing
