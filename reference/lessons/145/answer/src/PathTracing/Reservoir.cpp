// Reservoir storage: one candidate kept of many, its contribution weight, two reservoirs combined, and the GPU's form.
#include "Pch.hpp"   // the standard library, for this module (frg/src/PathTracing/Pch.hpp)
#include <PathTracing/Reservoir.hpp>



namespace FRG::PathTracing
{

//@@ step 8
bool UpdateReservoir(Reservoir& reservoir, uint32_t candidate, float weight, float targetPdf, float u) noexcept
{
    reservoir.weightSum += weight;                                 // the total first: the candidate's share is of it
    reservoir.count += 1u;
    if (u * reservoir.weightSum < weight)                          // u < weight / weightSum, as a multiplication
    {
        reservoir.sample = candidate;
        reservoir.targetPdf = targetPdf;
        return true;
    }
    return false;
}
//@@ end

//@@ step 9
void FinalizeReservoir(Reservoir& reservoir) noexcept
{
    reservoir.contributionWeight = (reservoir.count == 0u || reservoir.targetPdf <= 0.0f)
                                       ? 0.0f                      // nothing kept: no estimate, not infinity
                                       : reservoir.weightSum / (float(reservoir.count) * reservoir.targetPdf);
}
//@@ end

//@@ step 10
bool CombineReservoirs(Reservoir& into, const Reservoir& other, float targetPdfHere, float u) noexcept
{
    const uint32_t before = into.count;
    const bool kept = UpdateReservoir(into, other.sample, targetPdfHere * other.contributionWeight * float(other.count),
                                      targetPdfHere, u);
    into.count = before + other.count;                             // other stood for its count, not for one
    return kept;
}
//@@ end

//@@ step 11
GpuReservoir ToGpu(const Reservoir& reservoir) noexcept
{
    return {reservoir.sample, reservoir.weightSum, reservoir.count, reservoir.contributionWeight};
}

ReservoirPlan PlanReservoirBuffers(VkExtent2D extent) noexcept
{
    ReservoirPlan plan;
    plan.bytesPerBuffer = uint64_t(extent.width) * extent.height * sizeof(GpuReservoir);   // in 64 bits
    plan.totalBytes = plan.bytesPerBuffer * plan.buffers;
    return plan;
}
//@@ end

} // namespace FRG::PathTracing
