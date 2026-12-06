// Hit records for a scene: a block for each instance, a record for each of its geometries and ray types.
#include "Pch.hpp"   // the standard library, for this module (frg/src/RayTracing/Pch.hpp)
#include <RayTracing/HitRecordPlan.hpp>



namespace FRG::RayTracing
{

//@@ step 8
HitRecordPlan PlanHitRecords(const std::vector<InstanceHitRequest>& instances, uint32_t rayTypes)
{
    HitRecordPlan plan;
    plan.rayTypes = rayTypes;
    std::map<uint32_t, uint32_t> shared;                         // each key's offset, from the first instance with it
    for (const InstanceHitRequest& instance : instances)
    {
        if (instance.shareKey != kUniqueBlock)
        {
            const auto found = shared.find(instance.shareKey);
            if (found != shared.end())
            {
                plan.instanceOffsets.push_back(found->second);
                continue;
            }
            shared.emplace(instance.shareKey, plan.recordCount);
        }
        plan.instanceOffsets.push_back(plan.recordCount);
        plan.recordCount += instance.geometryCount * rayTypes;
    }
    return plan;
}

uint32_t RecordFor(const HitRecordPlan& plan, uint32_t instance, uint32_t geometry, uint32_t rayType)
{
    if (instance >= plan.instanceOffsets.size()) return kNoRecord;
    return HitRecordIndex(plan.instanceOffsets[instance], geometry, plan.rayTypes, rayType);
}
//@@ end

//@@ step 9
std::vector<std::string> ValidateHitPlan(const HitRecordPlan& plan, const std::vector<InstanceHitRequest>& instances)
{
    std::vector<std::string> problems;
    if (plan.rayTypes == 0u) problems.push_back("rayTypes is 0: every trace needs at least one ray type");
    if (plan.rayTypes > kMaxRayTypes)
        problems.push_back(std::to_string(plan.rayTypes) + " ray types: only 4 bits of sbtRecordOffset and sbtRecordStride "
                           "are used, so the stride " + std::to_string(plan.rayTypes) + " would be read as " +
                           std::to_string(plan.rayTypes & 0xFu));
    if (plan.instanceOffsets.size() != instances.size())
    {
        problems.push_back("the plan has " + std::to_string(plan.instanceOffsets.size()) + " offsets for " +
                           std::to_string(instances.size()) + " instances");
        return problems;
    }
    std::map<uint32_t, uint32_t> keyGeometries;                  // each key's geometry count, from its first instance
    std::map<uint32_t, uint32_t> keyOffsets;                     // and its offset
    for (size_t i = 0; i < instances.size(); ++i)
    {
        const InstanceHitRequest& instance = instances[i];
        const std::string name = std::to_string(i);
        const uint64_t begin = plan.instanceOffsets[i], end = begin + uint64_t(instance.geometryCount) * plan.rayTypes;
        if (instance.geometryCount == 0u) problems.push_back("instance " + name + " has no geometries");
        if (begin > kMaxInstanceRecordOffset)
            problems.push_back("instance " + name + ": offset " + std::to_string(begin) +
                               " does not fit the 24-bit instanceShaderBindingTableRecordOffset");
        if (end > plan.recordCount)
            problems.push_back("instance " + name + ": records " + std::to_string(begin) + " to " + std::to_string(end - 1u) +
                               " run past the table's " + std::to_string(plan.recordCount) + " records");
        if (instance.shareKey != kUniqueBlock)
        {
            const auto [first, fresh] = keyGeometries.emplace(instance.shareKey, instance.geometryCount);
            if (!fresh && first->second != instance.geometryCount)
                problems.push_back("instance " + name + " shares key " + std::to_string(instance.shareKey) + " with " +
                                   std::to_string(first->second) + " geometries but has " +
                                   std::to_string(instance.geometryCount));
            const auto [at, firstAt] = keyOffsets.emplace(instance.shareKey, plan.instanceOffsets[i]);
            if (!firstAt && at->second != plan.instanceOffsets[i])
                problems.push_back("instance " + name + " shares key " + std::to_string(instance.shareKey) + " at offset " +
                                   std::to_string(plan.instanceOffsets[i]) + ", not the key's " + std::to_string(at->second));
        }
        for (size_t j = 0; j < i; ++j)
        {
            const InstanceHitRequest& other = instances[j];
            if (instance.shareKey != kUniqueBlock && instance.shareKey == other.shareKey) continue;   // shared on purpose
            const uint64_t otherBegin = plan.instanceOffsets[j];
            const uint64_t otherEnd = otherBegin + uint64_t(other.geometryCount) * plan.rayTypes;
            if (begin < end && otherBegin < otherEnd && begin < otherEnd && otherBegin < end)   // two blocks with records
                problems.push_back("instances " + std::to_string(j) + " and " + name + ": their records overlap");
        }
    }
    return problems;
}
//@@ end

//@@ step 10
std::vector<uint32_t> HitGroupsFor(const HitRecordPlan& plan, const std::vector<InstanceHitRequest>& instances,
                                   const std::function<uint32_t(uint32_t, uint32_t, uint32_t)>& groupOf)
{
    std::vector<uint32_t> groups(plan.recordCount, 0u);
    std::set<uint32_t> filled;                                   // the keys whose block is written already
    for (uint32_t i = 0; i < instances.size(); ++i)
    {
        if (instances[i].shareKey != kUniqueBlock && !filled.insert(instances[i].shareKey).second) continue;
        for (uint32_t g = 0; g < instances[i].geometryCount; ++g)
            for (uint32_t r = 0; r < plan.rayTypes; ++r)
            {
                const uint32_t record = RecordFor(plan, i, g, r);
                if (record < groups.size()) groups[record] = groupOf(i, g, r);
            }
    }
    return groups;
}
//@@ end

} // namespace FRG::RayTracing
