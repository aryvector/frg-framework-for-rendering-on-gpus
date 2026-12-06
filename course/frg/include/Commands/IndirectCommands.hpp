/**
 * @file    IndirectCommands.hpp
 * @brief   Draws whose parameters are read from a buffer: what the device allows, the rules of a call, the commands
 *          the layer's default checks cannot see, and a set of commands that identify themselves.
 * @details Design discussion: lessons/82-indirect-command-buffers.html
 *
 *          vkCmdDrawIndirect reads drawCount commands, each a VkDrawIndirectCommand, from a buffer at offset and stride,
 *          and draws each as vkCmdDraw would with those four numbers. The buffer can be written by the CPU or by a
 *          shader, so a compute pass can decide what is drawn. The validation layer checks the call: the offset, the
 *          stride, the count against the features, the buffer's size and usage. Its default checks do not read what is
 *          in the buffer; its GPU-assisted validation, off by default and slower, does (Lesson 82, Step 2).
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

namespace FRG::Commands
{

// The two command layouts are fixed by the specification: a stride is counted from them.
static_assert(sizeof(VkDrawIndirectCommand) == 16u, "VkDrawIndirectCommand is four uint32_t");
static_assert(sizeof(VkDrawIndexedIndirectCommand) == 20u, "VkDrawIndexedIndirectCommand is five 32-bit fields");

/// @brief What the device allows for indirect draws.
struct IndirectLimits final
{
    bool     multiDrawIndirect{false};           ///< a drawCount above 1
    bool     drawIndirectFirstInstance{false};   ///< a firstInstance other than 0 in a command
    uint32_t maxDrawIndirectCount{1u};           ///< the largest drawCount
};

/**
 * @brief   What @p physical supports: its two features and its maxDrawIndirectCount. A device uses a feature only if it
 *          was also made with it; these say whether it can be. For a device made without one of them, set it false in
 *          the IndirectLimits passed on, or ValidateIndirectDraw passes a call the layer reports.
 */
[[nodiscard]] IndirectLimits QueryIndirectLimits(VkPhysicalDevice physical);

/**
 * @brief   The bytes a buffer must hold for @p drawCount commands of @p commandSize at @p offset and @p stride: the last
 *          command starts at offset + (drawCount - 1) * stride and needs only its own size. No commands need nothing past
 *          the offset. The specification's rule for more than one: "(stride × (drawCount - 1) + offset +
 *          sizeof(VkDrawIndirectCommand)) must be less than or equal to the size of buffer".
 */
[[nodiscard]] constexpr uint64_t IndirectBytesNeeded(uint64_t offset, uint32_t drawCount, uint32_t stride,
                                                     uint32_t commandSize) noexcept
{
    return drawCount == 0u ? offset : offset + uint64_t(drawCount - 1u) * stride + commandSize;
}

/**
 * @brief   Every rule a vkCmdDrawIndirect or vkCmdDrawIndexedIndirect call of these numbers breaks, each problem ending
 *          with the rule's VUID (Lesson 82, Step 3). The VUID is named after the command: a @p commandSize of 20,
 *          sizeof(VkDrawIndexedIndirectCommand), is vkCmdDrawIndexedIndirect's ("VUID-vkCmdDrawIndexedIndirect-..."),
 *          any other vkCmdDrawIndirect's. Empty when none:
 *          * the buffer made without VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT (02709);
 *          * an offset that is not a multiple of 4 (02710);
 *          * a drawCount above 1 without multiDrawIndirect (02718), or above the device's maxDrawIndirectCount (02719);
 *          * with a drawCount above 1, a stride not a multiple of 4 or below the command's size (00476; indexed 00528);
 *          * with a drawCount of 1 or more, a buffer smaller than IndirectBytesNeeded (00488 for more than one command,
 *            00487 for one; indexed 00540 and 00539). No draws read nothing: the specification has no size rule for them.
 */
[[nodiscard]] std::vector<std::string> ValidateIndirectDraw(uint64_t bufferSize, VkBufferUsageFlags bufferUsage,
                                                            uint64_t offset, uint32_t drawCount, uint32_t stride,
                                                            uint32_t commandSize, const IndirectLimits& limits);

/**
 * @brief   The indices, ascending, of the commands in @p commands whose firstInstance is not 0, on a device without
 *          drawIndirectFirstInstance, whose description says: "If this feature is not enabled, the firstInstance member
 *          of all VkDrawIndirectCommand and VkDrawIndexedIndirectCommand structures that are provided to the
 *          vkCmdDrawIndirect and vkCmdDrawIndexedIndirect commands must be 0." The layer's default checks cannot see
 *          them: they are in the buffer. Its GPU-assisted validation, off by default and slower, reports them
 *          (VUID-VkDrawIndirectCommand-firstInstance-00501; Lesson 82, Step 2). Empty with the feature.
 */
[[nodiscard]] std::vector<uint32_t> FirstInstanceViolations(const std::vector<VkDrawIndirectCommand>& commands,
                                                            const IndirectLimits& limits);

/**
 * @brief   @p count commands of @p vertexCount vertices, one instance each from vertex 0, and firstInstance the command's
 *          own index: in the vertex shader, gl_InstanceIndex is the draw's number, so each draw can find its own object
 *          with no push constant of its own.
 */
[[nodiscard]] std::vector<VkDrawIndirectCommand> BuildSelfIdentifyingDraws(uint32_t count, uint32_t vertexCount);

} // namespace FRG::Commands