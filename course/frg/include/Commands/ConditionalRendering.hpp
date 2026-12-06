/**
 * @file    ConditionalRendering.hpp
 * @brief   Commands the GPU skips or runs by a 32-bit value in a buffer (VK_EXT_conditional_rendering): what the device
 *          supports, the rules of the value's place, the commands themselves, and the value written on the GPU from an
 *          occlusion query, so a draw depends on what the GPU saw without the CPU reading anything.
 * @details Design discussion: lessons/84-conditional-rendering.html
 *
 *          Between vkCmdBeginConditionalRenderingEXT and its end, a draw, a dispatch or a clear of an attachment runs
 *          only if the predicate, "the 32-bit predicate read from buffer memory at offset", is not 0, or with
 *          VK_CONDITIONAL_RENDERING_INVERTED_BIT_EXT only if it is 0. A fill (Lesson 84, Step 3), and any other
 *          transfer, runs either way: the specification limits a condition to "drawing commands, dispatching commands,
 *          and clearing attachments with vkCmdClearAttachments". The predicate is read on the GPU, not when the
 *          commands are recorded, so the GPU can write it earlier in the same frame; but it must be written before the
 *          begin and left alone until the end: "Some implementations may latch the value of the predicate upon
 *          beginning conditional rendering while others may read it before every rendering command."
 */
#pragma once

#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::Commands
{


/// @brief What the device supports of conditional rendering.
struct ConditionalSupport final
{
    bool extension{false};               ///< the device has VK_EXT_conditional_rendering
    bool conditionalRendering{false};
    bool inheritedConditionalRendering{false};   ///< secondary command buffers run inside a condition of the primary's
};

/// @brief What @p physical supports; the features are asked for only when it has the extension (as Lesson 78's are).
[[nodiscard]] ConditionalSupport QueryConditionalRendering(VkPhysicalDevice physical);

/// @brief Whether the commands inside a condition on @p predicate run: not 0, or, @p inverted, 0. With the flag, in the
///        specification's words: "if the 32-bit predicate read from buffer memory at offset is zero, the rendering
///        commands are not discarded, and if non zero, then they are discarded".
[[nodiscard]] bool Executes(uint32_t predicate, bool inverted) noexcept;

/**
 * @brief   What is wrong with a predicate at @p offset in a buffer of @p bufferSize bytes made with @p usage; empty when
 *          nothing. Each problem ends with the VUID the layer gives it (Lesson 84, Steps 4 and 10):
 *          * the usage without VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT (VUID-VkConditionalRenderingBeginInfoEXT-buffer-01982);
 *          * an offset that is not a multiple of 4 (offset-01984);
 *          * an offset not at least 4 bytes before the buffer's end (offset-01983);
 *          * with @p writtenByCopy, a predicate RecordPredicateFromOcclusion will write: the usage without
 *            VK_BUFFER_USAGE_TRANSFER_DST_BIT, which the copy into it needs (VUID-vkCmdCopyQueryPoolResults-dstBuffer-00825).
 */
[[nodiscard]] std::vector<std::string> ValidatePredicate(VkBufferUsageFlags usage, VkDeviceSize bufferSize, VkDeviceSize offset,
                                                         bool writtenByCopy = false);

/// @brief The two commands of the extension, from the device: a device made without it has neither.
class ConditionalRendering final
{
public:
    /// @return FeatureUnsupported when the device was made without VK_EXT_conditional_rendering. A device made with the
    ///         extension and without its conditionalRendering feature still has both commands; it may not use them,
    ///         nor RecordPredicateFromOcclusion's barrier (VUID-VkMemoryBarrier2-dstStageMask-03931).
    [[nodiscard]] static Core::Result<ConditionalRendering> Load(const Devices::Device& device);

    /// @brief Records the start of commands that run only as the predicate at @p offset in @p buffer says. On an object
    ///        Load did not make (no commands): FRG_ASSERT, and nothing is recorded.
    void Begin(VkCommandBuffer cmd, VkBuffer buffer, VkDeviceSize offset, bool inverted = false) const;
    /// @brief Records the end. On an object Load did not make: FRG_ASSERT, and nothing is recorded.
    void End(VkCommandBuffer cmd) const;

private:
    PFN_vkCmdBeginConditionalRenderingEXT begin_{nullptr};
    PFN_vkCmdEndConditionalRenderingEXT end_{nullptr};
};

/**
 * @brief   Records, outside any rendering: occlusion query @p query of @p pool copied into the predicate at @p offset of
 *          @p predicate as one 32-bit value, waiting on the GPU for the result; then the barrier from that copy's write
 *          to conditional rendering's read. Draws begun after it, inside a condition on the predicate, run only if the
 *          query's draws passed a sample. Three things are the caller's (Lesson 84, Step 10):
 *          * @p predicate made with VK_BUFFER_USAGE_TRANSFER_DST_BIT as well as the conditional rendering usage
 *            (VUID-vkCmdCopyQueryPoolResults-dstBuffer-00825; ValidatePredicate with writtenByCopy checks it);
 *          * the device made with the conditionalRendering feature, which the barrier's stage needs
 *            (VUID-VkMemoryBarrier2-dstStageMask-03931);
 *          * query @p query begun and ended before this copy: a query reset and never begun is never available, and
 *            "All queries used by the command must have been made available by prior executed commands"
 *            (VUID-vkCmdCopyQueryPoolResults-None-08752).
 */
void RecordPredicateFromOcclusion(VkCommandBuffer cmd, VkQueryPool pool, uint32_t query, VkBuffer predicate,
                                  VkDeviceSize offset);

} // namespace FRG::Commands