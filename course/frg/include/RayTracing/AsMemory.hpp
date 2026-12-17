/**
 * @file    AsMemory.hpp
 * @brief   Placing many acceleration structures, and their scratch, in shared buffers.
 * @details Design discussion: lessons/118-as-memory-management.html
 *
 * A scene has many bottom-level structures. One buffer and one allocation each
 * wastes both; this plans one storage buffer for all of them and one scratch
 * buffer for their builds, by the specification's rules.
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

namespace FRG::RayTracing
{

/// @brief VUID-VkAccelerationStructureCreateInfoKHR-offset-03734: a structure's
///        "offset must be a multiple of 256 bytes" in its buffer. Packed end to end
///        on the course's GPU, the picture was right and only the layer said so.
inline constexpr VkDeviceSize kAsOffsetAlignment = 256u;

/// @brief What vkGetAccelerationStructureBuildSizesKHR reported for one build.
struct AsSizes final
{
    VkDeviceSize structure{0u};
    VkDeviceSize buildScratch{0u};
    VkDeviceSize updateScratch{0u};
};

/// @brief Where each structure lives in the storage buffer, and where each build's
///        scratch lives in the scratch buffer.
struct AsMemoryPlan final
{
    std::vector<VkDeviceSize> structureOffsets;
    VkDeviceSize              storageBytes{0u};
    std::vector<VkDeviceSize> scratchOffsets;
    VkDeviceSize              scratchBytes{0u};
};

/// How a set of acceleration-structure builds is recorded — which decides how their scratch may be shared.
enum class BuildRecording : uint8_t
{
    OneAtATime,   ///< one build per vkCmdBuildAccelerationStructuresKHR, a barrier between: scratch can be shared
    Batched,      ///< all in one vkCmdBuildAccelerationStructuresKHR: each build needs scratch of its own
};

/**
 * @brief   Pack @p builds' structures into one buffer and plan their scratch.
 *
 * @par What must hold
 * Structures one after another, each at the next multiple of kAsOffsetAlignment;
 * storageBytes is where the last one ends. Scratch depends on how the builds are
 * recorded. BuildRecording::Batched means all of them in one
 * vkCmdBuildAccelerationStructuresKHR, and then no two scratch regions may overlap
 * (VUID-vkCmdBuildAccelerationStructuresKHR-scratchData-03704): each gets its own,
 * after the last, at the next multiple of @p scratchAlignment, and scratchBytes is
 * where the last one ends. OneAtATime means one build at a time with a barrier
 * between: all share one region at offset 0, and scratchBytes is the largest build's
 * scratch. An alignment of 0 is taken as 1. No builds: an empty plan, 0 bytes.
 *
 * @warning Using the shared, one-at-a-time plan for a batched build is the bug the
 *          lesson measures: on the course's GPU the process crashed with exception
 *          0xC0000005 (an access violation) before the build command finished;
 *          the validation layer 1.4.357 reported
 *          VUID-vkCmdBuildAccelerationStructuresKHR-scratchData-03704 first, and the
 *          measuring program's messenger returns VK_FALSE, so the layer let the call through.
 */
[[nodiscard]] AsMemoryPlan PlanAsMemory(const std::vector<AsSizes>& builds, VkDeviceSize scratchAlignment, BuildRecording recording);

/**
 * @brief   Every way @p plan breaks the rules for @p builds, one sentence each.
 *
 * @details When the plan's two offset lists are not each one entry a build:
 *          "the plan has 2 structure offsets and 3 scratch offsets for 3 builds",
 *          and nothing else. Otherwise, for each build in order:
 *          "structure 1 is at 320, not a multiple of 256";
 *          "structure 2, bytes 1536 to 1666, runs past the storage buffer's 1600";
 *          "scratch 1 is at 1000, not a multiple of 128";
 *          "scratch 2, bytes 4000 to 4500, runs past the scratch buffer's 4400".
 *          Then each pair i before j: "structures 0 and 1 both use bytes 256 to 320";
 *          and, when @p recording is Batched, "scratch regions 0 and 1 both use bytes
 *          0 to 1000 in one build command". Two ranges that only meet share no byte.
 *          An alignment of 0 is taken as 1. Empty when the plan can be used.
 */
[[nodiscard]] std::vector<std::string> ValidateAsPlan(const AsMemoryPlan& plan, const std::vector<AsSizes>& builds,
                                                      VkDeviceSize scratchAlignment, BuildRecording recording);

} // namespace FRG::RayTracing