/**
 * @file    ShaderBindingTable.hpp
 * @brief   The shader binding table: the device's limits read, the table laid out, checked and filled.
 * @details Design discussion: lessons/123-the-shader-binding-table.html
 *
 * The table is one buffer of records in four regions: ray generation, miss, hit and callable. A record is a group's
 * handle, then any data of your own. Offsets here are from the table's start; the table's device address is added
 * once, by ValidateSbt and StridedRegion, and the table is taken to be totalSize bytes from that address.
 */
#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

namespace FRG::RayTracing
{

/// @brief The four ray tracing pipeline properties a table is laid out by. All 0 until read with QuerySbtLimits.
struct SbtLimits
{
    uint32_t handleSize{0u};          ///< shaderGroupHandleSize: the bytes of one group's handle
    uint32_t handleAlignment{0u};     ///< shaderGroupHandleAlignment: what every miss, hit and callable stride is a multiple of
    uint32_t baseAlignment{0u};       ///< shaderGroupBaseAlignment: what every region's address is a multiple of
    uint32_t maxStride{0u};           ///< maxShaderGroupStride
};

/// @brief The device's limits, from its VkPhysicalDeviceRayTracingPipelinePropertiesKHR.
[[nodiscard]] SbtLimits QuerySbtLimits(VkPhysicalDevice physicalDevice);

/// @brief One region: where it starts in the table, its record stride, its size in bytes.
struct SbtRegion
{
    VkDeviceSize offset{0u};
    VkDeviceSize stride{0u};
    VkDeviceSize size{0u};            ///< 0 for an empty region
};

struct SbtLayout
{
    SbtRegion    raygen, miss, hit, callable;
    VkDeviceSize totalSize{0u};       ///< the table's bytes: where the last region with records ends
};

/**
 * @brief   Lay the table out: one ray generation record, then the miss, hit and callable records, each region starting
 *          on the base alignment.
 * @details A record is a handle followed by @p recordDataBytes of your own data; every stride is that rounded up to the
 *          handle alignment. The ray generation region's size equals its stride (VUID-vkCmdTraceRaysKHR-size-04023):
 *          one record, rounded up to the base alignment so that it reaches where the next region starts. A region of no
 *          records has size 0, its offset where it would have started. An alignment of 0 is taken as 1.
 */
[[nodiscard]] SbtLayout PlanSbt(const SbtLimits& limits, uint32_t missCount, uint32_t hitCount,
                                uint32_t callableCount, uint32_t recordDataBytes = 0u) noexcept;

/**
 * @brief   Every rule of vkCmdTraceRaysKHR about the regions' addresses, strides and sizes that a layout breaks on its
 *          own, placed at @p tableAddress: one sentence each, empty if none.
 * @details In order: a handle size of 0, said alone: "shaderGroupHandleSize is 0: the limits were never read". Then
 *          for the ray generation, miss, hit and callable regions in turn, each with records:
 *          - "the miss region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32
 *            (VUID-vkCmdTraceRaysKHR-pMissShaderBindingTable-03685)"; 03682, 03689 and 03693 for the others;
 *          - miss, hit and callable: "the hit stride 40 is not a multiple of shaderGroupHandleAlignment, 16
 *            (VUID-vkCmdTraceRaysKHR-stride-03690)", 03686 and 03694 for the others; and "the hit stride 16400
 *            exceeds maxShaderGroupStride, 16384 (VUID-vkCmdTraceRaysKHR-stride-04035)", 04029 and 04041;
 *          - "the hit region ends at byte 256, past the table's 160 (VUID-VkStridedDeviceAddressRegionKHR-size-04631)".
 *          Then the ray generation region: empty, "the ray generation region is empty: a trace reads its one record
 *          from it"; otherwise a size not its stride, "the ray generation region's size 64 is not its stride 32
 *          (VUID-vkCmdTraceRaysKHR-size-04023)".
 */
[[nodiscard]] std::vector<std::string> ValidateSbt(const SbtLayout& layout, const SbtLimits& limits,
                                                   VkDeviceAddress tableAddress);

/**
 * @brief   Which hit record a ray uses, as the specification computes it:
 *          instanceShaderBindingTableRecordOffset + geometryIndex × sbtRecordStride + sbtRecordOffset. The record's
 *          address is the hit region's start plus this times the region's stride.
 */
[[nodiscard]] constexpr uint32_t HitRecordIndex(uint32_t instanceOffset, uint32_t geometryIndex,
                                                uint32_t raySbtStride, uint32_t raySbtOffset) noexcept
{
    return instanceOffset + geometryIndex * raySbtStride + raySbtOffset;
}

/**
 * @brief   Write each group's handle into its record. @p handles are as vkGetRayTracingShaderGroupHandlesKHR returns
 *          them, handleSize bytes a group in group order; @p raygen, @p miss, @p hit and @p callable are the group
 *          indices of each region's records, in record order.
 * @return  false, writing nothing, if the handle size is 0; a group index is past the handles; a region is given more
 *          groups than it has records (record k's handle must end within the region's size); a region is given two
 *          groups or more and its stride is shorter than a handle, so each handle would be written over the one
 *          before; or a record runs past @p table.
 */
[[nodiscard]] bool FillSbt(std::span<std::byte> table, const SbtLayout& layout, const SbtLimits& limits,
                           std::span<const std::byte> handles, uint32_t raygen,
                           std::span<const uint32_t> miss, std::span<const uint32_t> hit,
                           std::span<const uint32_t> callable);

/**
 * @brief   The region as vkCmdTraceRaysKHR takes it: the table's address plus the region's offset, its stride and its
 *          size; all zero for an empty region, the specification's "zero if the region is unused".
 */
[[nodiscard]] VkStridedDeviceAddressRegionKHR StridedRegion(const SbtRegion& region, VkDeviceAddress tableAddress) noexcept;

} // namespace FRG::RayTracing