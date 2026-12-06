#include "Pch.hpp"   // the standard library, for this module (frg/src/RayTracing/Pch.hpp)
#include <RayTracing/AsMemory.hpp>



namespace FRG::RayTracing
{

//@@ step 8
namespace
{
// value rounded up to a multiple of alignment; an alignment of 0 taken as 1.
VkDeviceSize RoundUp(VkDeviceSize value, VkDeviceSize alignment)
{
    if (alignment == 0u) return value;
    return (value + alignment - 1u) / alignment * alignment;
}
} // namespace

AsMemoryPlan PlanAsMemory(const std::vector<AsSizes>& builds, VkDeviceSize scratchAlignment, BuildRecording recording)
{
    AsMemoryPlan plan;
    VkDeviceSize storage = 0u, scratch = 0u;
    for (const AsSizes& b : builds)
    {
        storage = RoundUp(storage, kAsOffsetAlignment);               // 256, whatever the last structure's size
        plan.structureOffsets.push_back(storage);
        storage += b.structure;
        plan.storageBytes = storage;
        if (recording == BuildRecording::Batched)                      // a region each, one after another
        {
            scratch = RoundUp(scratch, scratchAlignment);
            plan.scratchOffsets.push_back(scratch);
            scratch += b.buildScratch;
            plan.scratchBytes = scratch;
        }
        else                                                           // one region, the largest, for every build
        {
            plan.scratchOffsets.push_back(0u);
            plan.scratchBytes = std::max(plan.scratchBytes, b.buildScratch);
        }
    }
    return plan;
}
//@@ end

//@@ step 9
std::vector<std::string> ValidateAsPlan(const AsMemoryPlan& plan, const std::vector<AsSizes>& builds, VkDeviceSize scratchAlignment,
                                        BuildRecording recording)
{
    std::vector<std::string> problems;
    const size_t n = builds.size();
    if (plan.structureOffsets.size() != n || plan.scratchOffsets.size() != n)
    {
        problems.push_back("the plan has " + std::to_string(plan.structureOffsets.size()) + " structure offsets and " +
                           std::to_string(plan.scratchOffsets.size()) + " scratch offsets for " + std::to_string(n) + " builds");
        return problems;                                               // nothing else can be checked
    }
    const VkDeviceSize align = scratchAlignment == 0u ? 1u : scratchAlignment;
    auto bytes = [](VkDeviceSize from, VkDeviceSize to) { return "bytes " + std::to_string(from) + " to " + std::to_string(to); };
    for (size_t i = 0; i < n; ++i)
    {
        const std::string s = std::to_string(i);
        const VkDeviceSize at = plan.structureOffsets[i], end = at + builds[i].structure;
        const VkDeviceSize sat = plan.scratchOffsets[i], send = sat + builds[i].buildScratch;
        if (at % kAsOffsetAlignment != 0u) problems.push_back("structure " + s + " is at " + std::to_string(at) + ", not a multiple of 256");
        if (end > plan.storageBytes)
            problems.push_back("structure " + s + ", " + bytes(at, end) + ", runs past the storage buffer's " + std::to_string(plan.storageBytes));
        if (sat % align != 0u)
            problems.push_back("scratch " + s + " is at " + std::to_string(sat) + ", not a multiple of " + std::to_string(align));
        if (send > plan.scratchBytes)
            problems.push_back("scratch " + s + ", " + bytes(sat, send) + ", runs past the scratch buffer's " + std::to_string(plan.scratchBytes));
    }
    for (size_t i = 0; i < n; ++i)
        for (size_t j = i + 1; j < n; ++j)
        {
            const std::string pair = std::to_string(i) + " and " + std::to_string(j);
            const VkDeviceSize from = std::max(plan.structureOffsets[i], plan.structureOffsets[j]);
            const VkDeviceSize to = std::min(plan.structureOffsets[i] + builds[i].structure, plan.structureOffsets[j] + builds[j].structure);
            if (from < to) problems.push_back("structures " + pair + " both use " + bytes(from, to));
            if (recording != BuildRecording::Batched) continue;       // one at a time, sharing is the plan
            const VkDeviceSize sfrom = std::max(plan.scratchOffsets[i], plan.scratchOffsets[j]);
            const VkDeviceSize sto = std::min(plan.scratchOffsets[i] + builds[i].buildScratch, plan.scratchOffsets[j] + builds[j].buildScratch);
            if (sfrom < sto) problems.push_back("scratch regions " + pair + " both use " + bytes(sfrom, sto) + " in one build command");
        }
    return problems;
}
//@@ end

} // namespace FRG::RayTracing
