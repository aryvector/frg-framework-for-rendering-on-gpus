/**
 * @file    Multisample.hpp
 * @brief   Several samples a pixel: what a device can draw with them (its limits, and each format's own counts), the
 *          count to use for a set of attachments, the rules a resolve must keep, and the attachments that draw into a
 *          multisampled image and resolve it into a single-sampled one.
 * @details Design discussion: lessons/45-multisampling-and-resolve.html
 *
 *          Two sources say how many samples a device can draw with. The limits (VkPhysicalDeviceLimits'
 *          framebuffer...SampleCounts, and Vulkan 1.2's integer and resolve properties) hold for every format of a
 *          kind; vkGetPhysicalDeviceImageFormatProperties says what one format can have, and the specification makes
 *          that a superset of the limit for its kind. The rules in ResolveProblems are those of VkRenderingAttachmentInfo
 *          and VkRenderingInfo, each message naming its VUID.
 */
#pragma once

#include <Core/Result.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Image.hpp>

#include <vulkan/vulkan.h>

#include <span>
#include <string>
#include <vector>

namespace FRG::Rasterizer
{

/// What a device can do with several samples a pixel, read once from its properties.
struct MultisampleLimits final
{
    VkSampleCountFlags color{0u};               ///< framebufferColorSampleCounts: every float or normalized colour format
    VkSampleCountFlags integerColor{0u};        ///< framebufferIntegerColorSampleCounts (Vulkan 1.2): every integer colour format
    VkSampleCountFlags depth{0u};               ///< framebufferDepthSampleCounts
    VkSampleCountFlags stencil{0u};             ///< framebufferStencilSampleCounts
    VkResolveModeFlags depthResolveModes{0u};   ///< supportedDepthResolveModes (Vulkan 1.2): SAMPLE_ZERO on every device
    VkResolveModeFlags stencilResolveModes{0u}; ///< supportedStencilResolveModes: SAMPLE_ZERO on every device
    bool independentResolveNone{false};         ///< depth and stencil may be resolved differently if one of them is NONE
    bool independentResolve{false};             ///< depth and stencil may be resolved differently in any way
};

/// @brief   @p physical's MultisampleLimits: vkGetPhysicalDeviceProperties2 with VkPhysicalDeviceVulkan12Properties chained.
[[nodiscard]] MultisampleLimits ReadMultisampleLimits(VkPhysicalDevice physical) noexcept;

/// @brief   The highest sample count in @p allowed that is not above @p atMost; VK_SAMPLE_COUNT_1_BIT when there is none,
///          since one sample is drawing without multisampling.
[[nodiscard]] VkSampleCountFlagBits HighestSampleCount(VkSampleCountFlags allowed, VkSampleCountFlagBits atMost) noexcept;

/// @brief   The sample counts every one of @p counts allows: their AND; every count when @p counts is empty.
[[nodiscard]] VkSampleCountFlags CommonSampleCounts(std::span<const VkSampleCountFlags> counts) noexcept;

/// @brief   Whether @p format is an integer colour format: its name (NameOf, VkNames.hpp) ends in _UINT or _SINT, or in
///          _UINT_PACKnn or _SINT_PACKnn, and it has no depth or stencil (S8_UINT and D24_UNORM_S8_UINT end in _UINT too).
///          An integer colour attachment is resolved with SAMPLE_ZERO, never AVERAGE.
[[nodiscard]] bool IsIntegerColorFormat(VkFormat format) noexcept;

/**
 * @brief   The sample counts an optimal 2D image of @p format with @p usage can have, as
 *          vkGetPhysicalDeviceImageFormatProperties reports them (no flags).
 * @return  The counts, or NotSupported when the device cannot make such an image at all (VK_ERROR_FORMAT_NOT_SUPPORTED),
 *          naming the format.
 */
[[nodiscard]] Core::Result<VkSampleCountFlags> ImageSampleCounts(VkPhysicalDevice physical, VkFormat format, VkImageUsageFlags usage);

/**
 * @brief   The highest sample count, at most @p wanted, that every one of @p attachments can be drawn with: the
 *          ImageSampleCounts of each, with DEPTH_STENCIL_ATTACHMENT usage for a format with depth or stencil and
 *          COLOR_ATTACHMENT usage otherwise, then CommonSampleCounts of them all, then HighestSampleCount.
 * @return  The count; InvalidArgument with no attachments, which are drawn with framebufferNoAttachmentsSampleCounts
 *          instead; or the error of the first attachment that ImageSampleCounts refuses.
 */
[[nodiscard]] Core::Result<VkSampleCountFlagBits> ChooseSampleCount(VkPhysicalDevice physical, std::span<const VkFormat> attachments,
                                                              VkSampleCountFlagBits wanted);

/// One attachment and what it is resolved into.
struct ResolveDesc final
{
    VkFormat              format{VK_FORMAT_UNDEFINED};             ///< the multisampled image's
    VkSampleCountFlagBits samples{VK_SAMPLE_COUNT_1_BIT};
    VkFormat              resolveFormat{VK_FORMAT_UNDEFINED};      ///< the image the samples are resolved into
    VkSampleCountFlagBits resolveSamples{VK_SAMPLE_COUNT_1_BIT};
    VkResolveModeFlagBits mode{VK_RESOLVE_MODE_NONE};
};

/**
 * @brief   What is wrong with resolving as @p desc says, on a device with @p limits: one message for each rule broken,
 *          each ending with its VUID; empty when the resolve is valid, and always empty for mode NONE.
 * @details The rules, in this order: the attachment has more than one sample (VUID-VkRenderingAttachmentInfo-imageView-06861);
 *          the image resolved into has one (-06864); the two formats are the same (-06865); a colour format's mode is
 *          SAMPLE_ZERO if it is an integer format (-06130) and AVERAGE otherwise (-06129); a format with depth has a mode
 *          in depthResolveModes (VUID-VkRenderingInfo-pDepthAttachment-06102), one with stencil a mode in
 *          stencilResolveModes (VUID-VkRenderingInfo-pStencilAttachment-06103).
 */
[[nodiscard]] std::vector<std::string> ResolveProblems(const ResolveDesc& desc, const MultisampleLimits& limits);

/**
 * @brief   A colour attachment for vkCmdBeginRendering that draws into @p multisampled, cleared to @p clear first, and
 *          resolves it into @p resolved with @p mode when the rendering ends. Its samples are not stored (storeOp
 *          DONT_CARE): after the resolve nothing reads them. Both views in COLOR_ATTACHMENT_OPTIMAL.
 */
[[nodiscard]] VkRenderingAttachmentInfo MakeResolvingColorAttachment(VkImageView multisampled, VkImageView resolved, VkClearColorValue clear,
                                                                     VkResolveModeFlagBits mode = VK_RESOLVE_MODE_AVERAGE_BIT) noexcept;

/**
 * @brief   The same for a depth attachment: cleared to @p clearDepth, resolved into @p resolved with @p mode (one of the
 *          device's depthResolveModes: SAMPLE_ZERO is on every device), samples not stored, both views in
 *          DEPTH_ATTACHMENT_OPTIMAL.
 */
[[nodiscard]] VkRenderingAttachmentInfo MakeResolvingDepthAttachment(VkImageView multisampled, VkImageView resolved, float clearDepth,
                                                                     VkResolveModeFlagBits mode = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT) noexcept;

/**
 * @brief   The builder of a 2D image of @p format, @p width x @p height, with @p samples samples a pixel, to be drawn into
 *          and then resolved: usage COLOR_ATTACHMENT for a colour format, DEPTH_STENCIL_ATTACHMENT for one with depth or stencil,
 *          and TRANSIENT_ATTACHMENT, since its samples live only inside the rendering (MakeResolvingColorAttachment and
 *          MakeResolvingDepthAttachment store none of them). Its view has the format's aspect (AspectFromFormat). Given.
 * @details The caller keeps: @p samples is one the device allows for @p format (ChooseSampleCount); the image it is resolved
 *          into has the same format and one sample (ResolveProblems). Being transient, it cannot be copied from or
 *          sampled: a picture that needs its samples later is made with ImageBuilder and the usage it needs.
 *          The image goes to a rendering's own resolve (MakeResolvingColorAttachment), never to
 *          Commands/Recording.hpp's RecordResolve, which needs TRANSFER_SRC usage. Build it, or call
 *          MakeMultisampledAttachment below; the builder is here so that its usage can be read (Desc()) or added to.
 */
[[nodiscard]] inline Resources::ImageBuilder MultisampledAttachmentBuilder(VkFormat format, uint32_t width, uint32_t height,
                                                                          VkSampleCountFlagBits samples)
{
    const bool depthOrStencil = (Resources::AspectFromFormat(format) & VK_IMAGE_ASPECT_COLOR_BIT) == 0u;
    Resources::ImageBuilder builder;
    builder.SetExtent(width, height)
        .SetFormat(format)
        .SetSamples(samples)
        .AddUsage((depthOrStencil ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) |
                  VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT);
    return builder;
}

/// @brief   MultisampledAttachmentBuilder(format, width, height, samples), built on @p device from @p allocator. Given.
[[nodiscard]] inline Core::Result<Resources::Image> MakeMultisampledAttachment(const Devices::Device& device,
                                                                               GpuMemory::MemoryAllocator& allocator, VkFormat format,
                                                                               uint32_t width, uint32_t height,
                                                                               VkSampleCountFlagBits samples)
{
    return MultisampledAttachmentBuilder(format, width, height, samples).Build(device, allocator);
}

} // namespace FRG::Rasterizer