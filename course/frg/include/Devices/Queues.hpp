/**
 * @file    Queues.hpp
 * @brief   Choosing queue families, and deciding when work may overlap.
 * @details Design discussion: lessons/59-multi-queue-submission.html
 */
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include <vulkan/vulkan.h>

namespace FRG::Devices
{

/// @brief One queue family, as the device reported it.
struct QueueFamily final
{
    uint32_t           index{0u};
    VkQueueFlags       flags{0u};
    uint32_t           count{0u};
    bool               supportsPresent{false};
};

/// @brief The families a renderer wants, where the device offers them.
struct QueueSelection final
{
    std::optional<uint32_t> graphics;   ///< Graphics and present, the main one.
    std::optional<uint32_t> compute;    ///< Async compute, if a dedicated one exists.
    std::optional<uint32_t> transfer;   ///< Upload, if a dedicated one exists.
};

/**
 * @brief   Picks the family that does graphics and present together: the first with GRAPHICS and supportsPresent.
 *
 * @details One combined question, not two, as Lesson 06 asked it of a device: a family that draws and a family that
 *          presents may be two families, and then the frame needs two queues and a hand-over between them.
 */
[[nodiscard]] std::optional<uint32_t> FindGraphicsFamily(
    const std::vector<QueueFamily>& families) noexcept;

/**
 * @brief   Picks a family for compute work beside the rendering, preferring one without GRAPHICS.
 *
 * @par What must hold
 * The first family with @c COMPUTE and no @c GRAPHICS when there is one: its queues are not the graphics family's,
 * so their work can run while the frame is drawn. Failing that, the first family with @c COMPUTE. None when no
 * family has it: the specification promises a family with both GRAPHICS and COMPUTE on "at least one physical
 * device" of an implementation that has graphics, not on every device.
 *
 * @warning A fallback is often the graphics family itself. The work is still right, but its queue is the frame's, or
 *          a queue of the same family: the caller compares the index with FindGraphicsFamily's to know.
 */
[[nodiscard]] std::optional<uint32_t> FindAsyncComputeFamily(
    const std::vector<QueueFamily>& families) noexcept;

/**
 * @brief   Picks the family for a compute queue of its own, beside the graphics family @p graphicsFamily: the family
 *          Device::Create makes a second queue of when DeviceDesc::asyncCompute asks for one.
 *
 * @par What must hold
 * Never @p graphicsFamily, whatever its flags: a device lists a family once for each set of flags, so with no flags, as here, once
 * (VUID-VkDeviceCreateInfo-queueFamilyIndex-02802), and the graphics family's has its queue already; a queue of
 * another family is also what makes a queue family ownership transfer real. Among the other families,
 * FindAsyncComputeFamily's order: the first with @c COMPUTE and no @c GRAPHICS (its queues are not the frame's), and
 * failing that, the first with @c COMPUTE. None when no other family has @c COMPUTE, as on a GPU with one family (the
 * course's): then the device keeps one queue.
 */
[[nodiscard]] std::optional<uint32_t> FindSeparateComputeFamily(
    const std::vector<QueueFamily>& families, uint32_t graphicsFamily) noexcept;

/**
 * @brief   Picks a family for uploads, preferring one that only transfers.
 *
 * @details First a family with @c TRANSFER and neither @c GRAPHICS nor @c COMPUTE. Failing that, the first family
 *          that can transfer at all: one with @c TRANSFER, or with @c GRAPHICS or @c COMPUTE, since the
 *          specification allows transfer commands on every graphics or compute queue, and makes reporting
 *          @c TRANSFER for such a family optional. None when no family can.
 */
[[nodiscard]] std::optional<uint32_t> FindTransferFamily(
    const std::vector<QueueFamily>& families) noexcept;

/**
 * @brief   Whether a resource moving between these families needs a queue family ownership transfer.
 *
 * @details Only when the families differ and the resource was made with @c VK_SHARING_MODE_EXCLUSIVE: a release
 *          barrier on a queue of the first family, a matching acquire on the second. Taken without one, its contents
 *          "are undefined", in the specification's words (unless the newer maintenance9 feature, which the engine
 *          does not enable, keeps them for buffers and some images). A resource made with
 *          @c VK_SHARING_MODE_CONCURRENT, for a list of families, needs none, and "may result in lower performance
 *          access". Given: it is the rule, written out.
 */
[[nodiscard]] constexpr bool NeedsOwnershipTransfer(uint32_t srcFamily,
                                                    uint32_t dstFamily,
                                                    VkSharingMode mode) noexcept
{
    return srcFamily != dstFamily && mode == VK_SHARING_MODE_EXCLUSIVE;
}

} // namespace FRG::Devices