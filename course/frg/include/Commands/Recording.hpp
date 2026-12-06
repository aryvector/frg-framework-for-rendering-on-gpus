/**
 * @file    Recording.hpp
 * @brief   Optional one-command helpers: push constants from a typed value, clears, a blit, a resolve, a buffer fill
 *          and a buffer update. Each records exactly one vkCmd... command, named in its comment, after checking the
 *          rules that command has and that the helper can see.
 * @details Given, not written by you: every body is here. An app may call the vkCmd... command itself instead; these
 *          only take away the sizes, counts and layouts that are easy to get wrong. A rule broken is a bug:
 *          AssertionFailed (Core/Log.hpp), and nothing is recorded. Rules a helper cannot see (a format's support, an
 *          image's usage flags or sample count) stay the caller's, and each comment says which.
 *          Where each is taught: RecordFillBuffer and RecordUpdateBuffer with buffers (Lesson 15); RecordClearColorImage
 *          and RecordResolve with multisampling (Lesson 45); the clears again and RecordBlit with uploads and mip levels
 *          (Lesson 48); RecordPushConstants with compute pipelines (Lesson 55).
 *          Timestamps have a helper already: Profiling/Timestamps.hpp's GpuTimer.
 *          The layout rules: the VUIDs cited also allow VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, which the course does not
 *          use; these helpers refuse it.
 */
#pragma once

#include <Core/Log.hpp>

#include <vulkan/vulkan.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <type_traits>

namespace FRG::Commands
{

namespace Detail
{
template <typename T>
struct IsSpan : std::false_type
{
};
template <typename E, std::size_t N>
struct IsSpan<std::span<E, N>> : std::true_type
{
};
} // namespace Detail

/**
 * @brief   Records vkCmdPushConstants of @p value, sizeof(T) bytes at @p offset, for @p stages of @p layout.
 * @details Checked when compiled: T is trivially copyable, a multiple of 4 bytes, at most 128 bytes, and neither a
 *          pointer nor a std::span (those would push the address, not what it points at). Checked when run: @p offset
 *          is a multiple of 4, and offset + sizeof(T) at most 128 (VUID-vkCmdPushConstants-offset-00368, -size-00369,
 *          -offset-00370, -size-00371): otherwise AssertionFailed. 128 is the least maxPushConstantsSize any Vulkan
 *          device has; a Vulkan 1.4 device has at least 256 (the specification's Required Limits table). The caller
 *          keeps the rules the helper cannot see: @p layout has a push-constant range covering those bytes for exactly
 *          @p stages (VUID-vkCmdPushConstants-offset-01795, -01796).
 */
template <typename T>
void RecordPushConstants(VkCommandBuffer cmd, VkPipelineLayout layout, VkShaderStageFlags stages, const T& value,
                         uint32_t offset = 0u)
{
    static_assert(!std::is_pointer_v<T> && !Detail::IsSpan<T>::value,
                  "pass the value itself (a struct or a std::array), not a pointer or a span: those would push the address");
    static_assert(std::is_trivially_copyable_v<T>, "push constants are copied byte for byte: T must be trivially copyable");
    static_assert(sizeof(T) % 4u == 0u, "push constants are pushed in 4-byte words: sizeof(T) must be a multiple of 4");
    static_assert(sizeof(T) <= 128u, "push constants are at most 128 bytes on every Vulkan device");
    if (offset % 4u != 0u || uint64_t{offset} + sizeof(T) > 128u)
    {
        Core::AssertionFailed("offset % 4 == 0 && offset + sizeof(T) <= 128",
                              "RecordPushConstants: " + std::to_string(sizeof(T)) + " bytes at offset " + std::to_string(offset) +
                                  " do not fit the 128 bytes every Vulkan device has, in 4-byte steps");
        return;
    }
    vkCmdPushConstants(cmd, layout, stages, offset, static_cast<uint32_t>(sizeof(T)), &value);
}

/// Every level and layer of a colour image: the default range of RecordClearColorImage.
inline constexpr VkImageSubresourceRange kWholeColorImage{VK_IMAGE_ASPECT_COLOR_BIT, 0u, VK_REMAINING_MIP_LEVELS, 0u,
                                                          VK_REMAINING_ARRAY_LAYERS};

/**
 * @brief   Records vkCmdClearColorImage: @p range of @p image, which is in @p layout, set to @p colour.
 * @details @p layout must be TRANSFER_DST_OPTIMAL or GENERAL (VUID-vkCmdClearColorImage-imageLayout-01394): otherwise
 *          AssertionFailed. The caller keeps: the image has TRANSFER_DST usage (VUID-vkCmdClearColorImage-image-00002) and a
 *          colour format that is neither compressed nor depth/stencil (-image-00007).
 */
inline void RecordClearColorImage(VkCommandBuffer cmd, VkImage image, VkImageLayout layout, VkClearColorValue colour,
                                  const VkImageSubresourceRange& range = kWholeColorImage)
{
    if (layout != VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && layout != VK_IMAGE_LAYOUT_GENERAL)
    {
        Core::AssertionFailed("layout is TRANSFER_DST_OPTIMAL or GENERAL", "RecordClearColorImage: the image must be in "
                              "TRANSFER_DST_OPTIMAL or GENERAL (VUID-vkCmdClearColorImage-imageLayout-01394)");
        return;
    }
    vkCmdClearColorImage(cmd, image, layout, &colour, 1u, &range);
}

/**
 * @brief   Records vkCmdClearDepthStencilImage: every level and layer of @p aspect (DEPTH, STENCIL or both) of @p image,
 *          which is in @p layout, set to @p value.
 * @details @p layout must be TRANSFER_DST_OPTIMAL or GENERAL (VUID-vkCmdClearDepthStencilImage-imageLayout-00012), and
 *          @p aspect DEPTH and/or STENCIL only (-aspectMask-02824): otherwise AssertionFailed. The caller keeps: the
 *          format has the aspects asked for (-image-02825, -image-02826), the image has TRANSFER_DST usage, and the depth
 *          is from 0.0 to 1.0 (VUID-VkClearDepthStencilValue-depth-00022; the course does not enable
 *          VK_EXT_depth_range_unrestricted, which lifts that).
 */
inline void RecordClearDepthStencilImage(VkCommandBuffer cmd, VkImage image, VkImageLayout layout, VkClearDepthStencilValue value,
                                         VkImageAspectFlags aspect = VK_IMAGE_ASPECT_DEPTH_BIT)
{
    const VkImageAspectFlags allowed = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
    if ((layout != VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && layout != VK_IMAGE_LAYOUT_GENERAL) || aspect == 0u ||
        (aspect & ~allowed) != 0u)
    {
        Core::AssertionFailed("layout is TRANSFER_DST_OPTIMAL or GENERAL, aspect is DEPTH and/or STENCIL",
                              "RecordClearDepthStencilImage: the image must be in TRANSFER_DST_OPTIMAL or GENERAL, and the "
                              "aspect depth and/or stencil (VUID-vkCmdClearDepthStencilImage-imageLayout-00012, "
                              "-aspectMask-02824)");
        return;
    }
    const VkImageSubresourceRange range{aspect, 0u, VK_REMAINING_MIP_LEVELS, 0u, VK_REMAINING_ARRAY_LAYERS};
    vkCmdClearDepthStencilImage(cmd, image, layout, &value, 1u, &range);
}

/**
 * @brief   Records vkCmdBlitImage of one @p region from @p src (in @p srcLayout) to @p dst (in @p dstLayout), filtered
 *          with @p filter.
 * @details @p srcLayout must be TRANSFER_SRC_OPTIMAL or GENERAL and @p dstLayout TRANSFER_DST_OPTIMAL or GENERAL
 *          (VUID-vkCmdBlitImage-srcImageLayout-01398, -dstImageLayout-01399): otherwise AssertionFailed. The caller keeps:
 *          - usage: TRANSFER_SRC on @p src and TRANSFER_DST on @p dst (-srcImage-00219, -dstImage-00224);
 *          - format support: BLIT_SRC on the source format and BLIT_DST on the destination's (-srcImage-01999,
 *            -dstImage-02000), and LINEAR needs SAMPLED_IMAGE_FILTER_LINEAR on the source format (-filter-02001): ask
 *            with QueryFormatFeatures (Lesson 50);
 *          - formats: a signed or unsigned integer format only with one of the same kind (-srcImage-00229, -srcImage-00230), a
 *            depth/stencil format only with the very same format (-srcImage-00231), and then NEAREST only (-srcImage-00232);
 *          - samples: both images have one (-srcImage-00233, -dstImage-00234).
 */
inline void RecordBlit(VkCommandBuffer cmd, VkImage src, VkImageLayout srcLayout, VkImage dst, VkImageLayout dstLayout,
                       const VkImageBlit& region, VkFilter filter)
{
    const bool srcOk = srcLayout == VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL || srcLayout == VK_IMAGE_LAYOUT_GENERAL;
    const bool dstOk = dstLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL || dstLayout == VK_IMAGE_LAYOUT_GENERAL;
    if (!srcOk || !dstOk)
    {
        Core::AssertionFailed("srcLayout is TRANSFER_SRC_OPTIMAL or GENERAL, dstLayout TRANSFER_DST_OPTIMAL or GENERAL",
                              "RecordBlit: the source must be in TRANSFER_SRC_OPTIMAL or GENERAL, the destination in "
                              "TRANSFER_DST_OPTIMAL or GENERAL (VUID-vkCmdBlitImage-srcImageLayout-01398, -dstImageLayout-01399)");
        return;
    }
    vkCmdBlitImage(cmd, src, srcLayout, dst, dstLayout, 1u, &region, filter);
}

/**
 * @brief   Records vkCmdResolveImage of one @p region: the samples of multisampled @p src (in @p srcLayout) combined into
 *          single-sampled @p dst (in @p dstLayout), one value a pixel.
 * @details How the samples are combined is the GPU's choice for a floating-point or normalized format ("the resolve mode
 *          is chosen as implementation-dependent behavior", in the specification's words; most average). For an integer
 *          format, "a single sample's value is selected for each pixel".
 *          The layouts as RecordBlit's (VUID-vkCmdResolveImage-srcImageLayout-01400, -dstImageLayout-01401): otherwise
 *          AssertionFailed. The caller keeps: @p src has TRANSFER_SRC usage and @p dst TRANSFER_DST (-srcImage-06762,
 *          -dstImage-06764); @p src has more than one sample and @p dst one (-srcImage-00257, -dstImage-00259); the two
 *          have the same format (-srcImage-01386), and the format supports COLOR_ATTACHMENT (-dstImage-02003).
 *          An image from MakeMultisampledAttachment (Rasterizer/Multisample.hpp) cannot be resolved this way: it is
 *          transient, without TRANSFER_SRC. Its samples are resolved inside the rendering instead, by the attachment's
 *          own resolve (MakeResolvingColorAttachment), with no separate command.
 */
inline void RecordResolve(VkCommandBuffer cmd, VkImage src, VkImageLayout srcLayout, VkImage dst, VkImageLayout dstLayout,
                          const VkImageResolve& region)
{
    const bool srcOk = srcLayout == VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL || srcLayout == VK_IMAGE_LAYOUT_GENERAL;
    const bool dstOk = dstLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL || dstLayout == VK_IMAGE_LAYOUT_GENERAL;
    if (!srcOk || !dstOk)
    {
        Core::AssertionFailed("srcLayout is TRANSFER_SRC_OPTIMAL or GENERAL, dstLayout TRANSFER_DST_OPTIMAL or GENERAL",
                              "RecordResolve: the source must be in TRANSFER_SRC_OPTIMAL or GENERAL, the destination in "
                              "TRANSFER_DST_OPTIMAL or GENERAL (VUID-vkCmdResolveImage-srcImageLayout-01400, -dstImageLayout-01401)");
        return;
    }
    vkCmdResolveImage(cmd, src, srcLayout, dst, dstLayout, 1u, &region);
}

/**
 * @brief   Records vkCmdFillBuffer: @p size bytes of @p buffer from @p offset set to the 4-byte word @p word, repeated.
 * @details @p offset must be a multiple of 4 (VUID-vkCmdFillBuffer-dstOffset-00025), and @p size VK_WHOLE_SIZE or a
 *          non-zero multiple of 4 (-size-00026, -size-00028): otherwise AssertionFailed. VK_WHOLE_SIZE fills to the end,
 *          rounded down to a multiple of 4. The caller keeps: the buffer has TRANSFER_DST usage, and the range is inside it.
 */
inline void RecordFillBuffer(VkCommandBuffer cmd, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize size, uint32_t word)
{
    if (offset % 4u != 0u || (size != VK_WHOLE_SIZE && (size == 0u || size % 4u != 0u)))
    {
        Core::AssertionFailed("offset % 4 == 0 && (size == VK_WHOLE_SIZE || (size > 0 && size % 4 == 0))",
                              "RecordFillBuffer: offset " + std::to_string(offset) + " and size " + std::to_string(size) +
                                  " must be multiples of 4, and the size not 0 (VUID-vkCmdFillBuffer-dstOffset-00025, "
                                  "-size-00026, -size-00028)");
        return;
    }
    vkCmdFillBuffer(cmd, buffer, offset, size, word);
}

/**
 * @brief   Records vkCmdUpdateBuffer: @p bytes copied into @p buffer at @p offset, from the command buffer itself.
 * @details @p offset must be a multiple of 4 (VUID-vkCmdUpdateBuffer-dstOffset-00036), and the size a multiple of 4 from 4
 *          to 65536 bytes (-dataSize-00037, -00038): otherwise AssertionFailed. The bytes are copied into the command
 *          buffer when this is recorded, so @p bytes may go away at once. More than 65536 bytes is an upload through a
 *          staging buffer (Lesson 15). The caller keeps: the buffer has TRANSFER_DST usage, and the range is inside it.
 */
inline void RecordUpdateBuffer(VkCommandBuffer cmd, VkBuffer buffer, VkDeviceSize offset, std::span<const std::byte> bytes)
{
    if (offset % 4u != 0u || bytes.empty() || bytes.size() > 65536u || bytes.size() % 4u != 0u)
    {
        Core::AssertionFailed("offset % 4 == 0 && 4 <= size <= 65536 && size % 4 == 0",
                              "RecordUpdateBuffer: " + std::to_string(bytes.size()) + " bytes at offset " + std::to_string(offset) +
                                  ": the offset must be a multiple of 4, the size a multiple of 4 from 4 to 65536 "
                                  "(VUID-vkCmdUpdateBuffer-dstOffset-00036, -dataSize-00037, -00038)");
        return;
    }
    vkCmdUpdateBuffer(cmd, buffer, offset, bytes.size(), bytes.data());
}

/// @brief   RecordUpdateBuffer of one trivially copyable @p value, sizeof(T) bytes. Anything that is already bytes (a
///          std::vector<std::byte>, a std::array of std::byte, a span of them) goes to the overload above instead. A
///          pointer, a span of anything else, or a type that is not trivially copyable (a std::vector<float>, say) does
///          not compile: pass std::as_bytes(std::span(data)) for those.
template <typename T>
    requires(!std::is_convertible_v<const T&, std::span<const std::byte>>)
void RecordUpdateBuffer(VkCommandBuffer cmd, VkBuffer buffer, VkDeviceSize offset, const T& value)
{
    static_assert(!std::is_pointer_v<T> && !Detail::IsSpan<T>::value,
                  "pass std::as_bytes(std::span(data)) for a pointer's or a span's data: the value itself would be its address");
    static_assert(std::is_trivially_copyable_v<T>,
                  "T is copied byte for byte and must be trivially copyable: pass std::as_bytes(std::span(container))");
    RecordUpdateBuffer(cmd, buffer, offset, std::span<const std::byte>(std::as_bytes(std::span<const T, 1>(&value, 1u))));
}

} // namespace FRG::Commands
