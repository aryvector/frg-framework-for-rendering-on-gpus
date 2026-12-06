/**
 * @file    Compute.hpp
 * @brief   Dispatch arithmetic and the limits it has to respect.
 * @details Design discussion: lessons/55-compute-pipelines.html
 *
 *          ComputePipelineBuilder, which builds a compute pipeline (Lessons 21 and 55), is not here: it is at the end of
 *          Pipelines/GraphicsPipelineBuilder.hpp.
 */
#pragma once

#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::Pipelines
{


/// @brief The device limits a dispatch has to fit inside: VkPhysicalDeviceLimits' maxCompute... fields, which
///        QueryComputeLimits reads. Every device has at least the specification's minimums: 65535 groups on each axis;
///        128, 128 and 64 invocations a group on x, y and z, and 128 in all; 16384 bytes of shared memory.
struct ComputeLimits final
{
    uint32_t maxWorkGroupCount[3]{0u, 0u, 0u};
    uint32_t maxWorkGroupSize[3]{0u, 0u, 0u};
    /// @brief The product of the three local sizes may not exceed this.
    uint32_t maxWorkGroupInvocations{0u};
    /// @brief Bytes of shared memory available to one workgroup.
    uint32_t maxSharedMemorySize{0u};
};

/// @brief A workgroup count, as passed to vkCmdDispatch.
struct DispatchSize final
{
    uint32_t x{1u};
    uint32_t y{1u};
    uint32_t z{1u};
};

/// @brief   The compute limits of @p physical, from vkGetPhysicalDeviceProperties: maxComputeWorkGroupCount,
///          maxComputeWorkGroupSize, maxComputeWorkGroupInvocations and maxComputeSharedMemorySize.
[[nodiscard]] ComputeLimits QueryComputeLimits(VkPhysicalDevice physical) noexcept;

/**
 * @brief   Workgroups needed to cover @p problem items at @p localSize each.
 *
 * @par What must hold
 * Every axis is rounded up: @c problem / local, plus one when @c problem % local is not 0. Rounding down silently
 * drops the tail, which is worse than failing because the result looks almost right. The count must not be worked out
 * by adding first: the textbook @c (problem + local - 1) / local wraps for a problem within @c local of 2^32 and gives
 * 0 groups.
 *
 * @warning A @p localSize of zero would divide by zero. Decide what that means
 *          — the tests expect a count of zero rather than a crash, on the
 *          grounds that no work per group means no groups.
 */
[[nodiscard]] DispatchSize DispatchFor(DispatchSize problem,
                                       DispatchSize localSize) noexcept;

/**
 * @brief   Why a dispatch cannot be submitted, or empty when it can.
 *
 * @details Exceeding a limit is not reported by Vulkan as a clear error. The
 *          validation layer reports it if enabled (a group count when the dispatch
 *          is recorded, a group size when the pipeline is made); without it the
 *          behaviour is undefined, and nothing says so: the course's GPU made a
 *          pipeline of 1025 invocations a group, past its limit of 1024, and
 *          returned VK_SUCCESS.
 *
 * @par What to check
 * Each axis against @c maxWorkGroupCount, each local size against
 * @c maxWorkGroupSize, and the product of the local sizes against
 * @c maxWorkGroupInvocations. That last one is separate and is the one people
 * miss: 32 x 32 x 1 is within every per-axis limit and is 1024 invocations,
 * which is past the limit of some devices.
 *
 * @return  One message per violation, so a caller sees all of them at once, each
 *          naming the axis, the value, the limit and the rule:
 *          "group count x 70000 is more than maxComputeWorkGroupCount[0], 65535
 *          (VUID-vkCmdDispatch-groupCountX-00386)"; "local size y 2048 is more than
 *          maxComputeWorkGroupSize[1], 1024 (VUID-RuntimeSpirv-y-06430)"; "local size
 *          32 x 32 x 1 is 1024 invocations, more than maxComputeWorkGroupInvocations,
 *          256 (VUID-RuntimeSpirv-x-06432)". Counts: 00386, 00387, 00388 for x, y, z;
 *          sizes: 06429, 06430, 06431.
 */
[[nodiscard]] std::vector<std::string> ValidateDispatch(DispatchSize groups,
                                                        DispatchSize localSize,
                                                        const ComputeLimits& limits);

/**
 * @brief   Whether a workgroup's shared memory request fits: at most
 *          @c maxSharedMemorySize bytes (VUID-RuntimeSpirv-Workgroup-06530).
 * @param   bytesPerGroup  Total shared memory the shader declares, padding included.
 * @details The validation layer reports a pipeline that asks for more when it is
 *          made; the driver need not. The course's GPU made a pipeline of 32772
 *          bytes, past its 32768, and returned VK_SUCCESS.
 */
[[nodiscard]] bool SharedMemoryFits(uint32_t bytesPerGroup,
                                    const ComputeLimits& limits) noexcept;


} // namespace FRG::Pipelines