/**
 * @file    HitRecordPlan.hpp
 * @brief   Hit records for a scene: a block for each instance, a record for each of its geometries and ray types.
 * @details Design discussion: lessons/124-hit-records-for-a-scene.html
 *
 * The specification's rule decides which hit record a hit runs ("Hit Shaders", under shader binding table indexing):
 *
 *     instanceShaderBindingTableRecordOffset + geometryIndex × sbtRecordStride + sbtRecordOffset
 *
 * The first term is each instance's; the geometry index is the geometry's position in its bottom level's build; the
 * last two are the traceRayEXT call's. This header plans the first term for every instance: each instance a block of
 * geometryCount × rayTypes records, geometry g's ray type r at g × rayTypes + r inside it. Every trace then passes
 * sbtRecordStride = rayTypes and sbtRecordOffset = its ray type.
 */
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <RayTracing/ShaderBindingTable.hpp>

namespace FRG::RayTracing
{

/// "Only the 4 least-significant bits are used; other bits are ignored" (GLSL_EXT_ray_tracing, of sbtRecordOffset
/// and sbtRecordStride). Every trace passes sbtRecordStride = rayTypes, so 16 ray types would be read as a stride of 0,
/// every geometry running geometry 0's records; with 17, ray type 16 is ray type 0 too. Measured in Lesson 124.
inline constexpr uint32_t kMaxRayTypes = 15u;

/// VkAccelerationStructureInstanceKHR::instanceShaderBindingTableRecordOffset is a 24-bit field.
inline constexpr uint32_t kMaxInstanceRecordOffset = (1u << 24) - 1u;

/// An instance whose records are its own, shared with nobody.
inline constexpr uint32_t kUniqueBlock = 0xFFFFFFFFu;

/// What RecordFor gives for an instance the plan does not have.
inline constexpr uint32_t kNoRecord = 0xFFFFFFFFu;

/**
 * @brief   One instance of the top level, in instance order: how many geometries its bottom level holds, and whether
 *          it shares its hit records with other instances.
 */
struct InstanceHitRequest final
{
    uint32_t geometryCount{1u};
    /// Instances with the same key share one block of records: copies of one mesh with the same materials.
    /// kUniqueBlock: this instance's records are its own.
    uint32_t shareKey{kUniqueBlock};
};

/// @brief Where each instance's hit records start, and how many the table needs.
struct HitRecordPlan final
{
    /// Ray types: the sbtRecordStride every traceRayEXT passes. Ray type r passes sbtRecordOffset r.
    uint32_t rayTypes{1u};
    /// instanceShaderBindingTableRecordOffset for each instance, in instance order.
    std::vector<uint32_t> instanceOffsets;
    /// Hit records the table needs: the hitCount for PlanSbt (Lesson 123).
    uint32_t recordCount{0u};
};

/**
 * @brief   Give each instance a block of geometryCount × rayTypes consecutive records, in instance order, each block
 *          where the one before ended; instances sharing a key take the first one's block, and add none.
 */
[[nodiscard]] HitRecordPlan PlanHitRecords(const std::vector<InstanceHitRequest>& instances, uint32_t rayTypes);

/**
 * @brief   Every way @p plan breaks the rules for @p instances: one sentence each, empty if none.
 * @details In order: "rayTypes is 0: every trace needs at least one ray type", or "16 ray types: only 4 bits of
 *          sbtRecordOffset and sbtRecordStride are used, so the stride 16 would be read as 0"; then, said alone if so,
 *          "the plan has 2 offsets for 3 instances". Then for each instance i, in order:
 *          - "instance 1 has no geometries"
 *          - "instance 1: offset 16777216 does not fit the 24-bit instanceShaderBindingTableRecordOffset"
 *          - "instance 1: records 8 to 11 run past the table's 10 records"
 *          - "instance 2 shares key 7 with 2 geometries but has 1"
 *          - "instance 2 shares key 7 at offset 4, not the key's 0"
 *          - "instances 0 and 2: their records overlap", for each earlier instance j whose block overlaps i's and does
 *            not share its key; a block of no records overlaps nothing.
 */
[[nodiscard]] std::vector<std::string> ValidateHitPlan(const HitRecordPlan& plan,
                                                       const std::vector<InstanceHitRequest>& instances);

/**
 * @brief   The record a hit on @p geometry of @p instance uses for a ray of @p rayType: the specification's rule,
 *          HitRecordIndex (Lesson 123), with this plan's terms. kNoRecord for an instance past the plan's offsets.
 */
[[nodiscard]] uint32_t RecordFor(const HitRecordPlan& plan, uint32_t instance, uint32_t geometry, uint32_t rayType);

/**
 * @brief   The hit group for every record, for FillSbt's @p hit list (Lesson 123): recordCount entries.
 *          @p groupOf(instance, geometry, rayType) names the group; a shared block is asked of the first instance
 *          that uses it only. A record no instance reaches keeps group 0.
 */
[[nodiscard]] std::vector<uint32_t> HitGroupsFor(
    const HitRecordPlan& plan, const std::vector<InstanceHitRequest>& instances,
    const std::function<uint32_t(uint32_t instance, uint32_t geometry, uint32_t rayType)>& groupOf);

/**
 * @brief   The record the hardware uses: 24 bits of the instance's offset, 4 bits of the trace's stride and offset.
 *          Given. It shows what a plan that breaks ValidateHitPlan's rules does instead of failing: measured in
 *          Lesson 124, sbtRecordOffset 16 ran ray type 0's records, and sbtRecordStride 18 counted as 2.
 */
[[nodiscard]] constexpr uint32_t HardwareHitRecordIndex(uint32_t instanceOffset, uint32_t geometryIndex,
                                                        uint32_t raySbtStride, uint32_t raySbtOffset) noexcept
{
    return HitRecordIndex(instanceOffset & kMaxInstanceRecordOffset, geometryIndex, raySbtStride & 0xFu,
                          raySbtOffset & 0xFu);
}

} // namespace FRG::RayTracing