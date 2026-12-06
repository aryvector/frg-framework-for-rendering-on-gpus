// Lesson 124 — Hit records for a scene: geometries and ray types
//
// Lesson 123 laid out one hit record per instance, by hand. A real scene has instances whose
// bottom levels hold several geometries, and traces several kinds of ray — camera rays and
// shadow rays at least — each needing its own hit group. The specification's rule decides
// which record a hit uses:
//
//     instanceShaderBindingTableRecordOffset + geometryIndex × sbtRecordStride + sbtRecordOffset
//
// (Vulkan specification, "Hit Shaders" under shader binding table indexing). This header plans
// the first term for every instance, so the other two land on the right records.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <RayTracing/ShaderBindingTable.hpp>

namespace FRG::RayTracing
{

/// Only the 4 least-significant bits of SBT Offset and SBT Stride are used by OpTraceRayKHR
/// (SPV_KHR_ray_tracing): with more than 16 ray types, ray type 16 is silently ray type 0.
inline constexpr uint32_t kMaxRayTypes = 16u;

/// VkAccelerationStructureInstanceKHR::instanceShaderBindingTableRecordOffset is a 24-bit field.
inline constexpr uint32_t kMaxInstanceRecordOffset = (1u << 24) - 1u;

/// An instance whose records are its own, shared with nobody.
inline constexpr uint32_t kUniqueBlock = 0xFFFFFFFFu;

/**
 * @brief   One instance of the top level, in instance order: how many geometries its bottom
 *          level holds, and whether it shares its hit records with other instances.
 */
struct InstanceHitRequest final
{
    uint32_t geometryCount{1u};
    /// Instances with the same key share one block of records — copies of one mesh with the
    /// same materials. kUniqueBlock: this instance's records are its own.
    uint32_t shareKey{kUniqueBlock};
};

/**
 * @brief   Where each instance's hit records start, and how many the table needs.
 */
struct HitRecordPlan final
{
    /// Ray types — the sbtRecordStride every traceRayEXT must pass. Ray type r passes
    /// sbtRecordOffset = r.
    uint32_t rayTypes{1u};
    /// instanceShaderBindingTableRecordOffset for each instance, in instance order.
    std::vector<uint32_t> instanceOffsets;
    /// Hit records the table needs: the hitCount for PlanSbt (Lesson 123).
    uint32_t recordCount{0u};
};

/**
 * @brief   Give each instance a block of geometryCount × rayTypes consecutive records, in
 *          instance order; instances sharing a key share the first one's block.
 */
[[nodiscard]] HitRecordPlan PlanHitRecords(const std::vector<InstanceHitRequest>& instances,
                                           uint32_t rayTypes);

/**
 * @brief   Every way @p plan breaks the rules for @p instances: more ray types than the trace
 *          instruction can address, an offset wider than 24 bits, an instance without
 *          geometries, blocks that overlap or run past recordCount, and instances sharing a
 *          key with different geometry counts.
 */
[[nodiscard]] std::vector<std::string> ValidateHitPlan(const HitRecordPlan& plan,
                                                       const std::vector<InstanceHitRequest>& instances);

/**
 * @brief   The record a hit on @p geometry of @p instance uses for a ray of @p rayType —
 *          the specification's rule, HitRecordIndex (Lesson 123), with this plan's terms.
 */
[[nodiscard]] uint32_t RecordFor(const HitRecordPlan& plan, uint32_t instance, uint32_t geometry,
                                 uint32_t rayType);

/**
 * @brief   The hit group for every record, for FillSbt's @p hit list (Lesson 123).
 *          @p groupOf(instance, geometry, rayType) names the group; a shared block is filled
 *          from the first instance that uses it.
 */
[[nodiscard]] std::vector<uint32_t> HitGroupsFor(
    const HitRecordPlan& plan, const std::vector<InstanceHitRequest>& instances,
    const std::function<uint32_t(uint32_t instance, uint32_t geometry, uint32_t rayType)>& groupOf);

/**
 * @brief   The record the hardware actually uses: only 24 bits of the instance's offset and
 *          4 bits of the trace's stride and offset. Given. It shows what a plan that breaks
 *          ValidateHitPlan's rules does instead of failing: ray type 16 becomes ray type 0.
 */
[[nodiscard]] constexpr uint32_t HardwareHitRecordIndex(uint32_t instanceOffset, uint32_t geometryIndex,
                                                        uint32_t raySbtStride, uint32_t raySbtOffset) noexcept
{
    return HitRecordIndex(instanceOffset & kMaxInstanceRecordOffset, geometryIndex, raySbtStride & 0xFu,
                          raySbtOffset & 0xFu);
}

} // namespace FRG::RayTracing