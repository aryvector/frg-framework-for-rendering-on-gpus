/**
 * @file    FormatSupport.hpp
 * @brief   What a device can do with a format before an image is made of it: the format's features with each tiling
 *          and in buffers, the features each image usage needs, the limits of one kind of image, and every reason an
 *          image cannot be made, each naming the rule it breaks.
 * @details Design discussion: lessons/50-format-support-ask-before-you-use.html
 *
 *          Vulkan requires a few formats to support a few uses (the specification's "Required Format Support");
 *          everything else differs from device to device. vkCreateImage need not refuse what a device cannot do: such
 *          a call is invalid, and what it does is undefined (on the course's GPU, validation layer 1.4.357, with a
 *          messenger that answers VK_TRUE as the tests' does, stopped each of the four such calls Lesson 50 measured
 *          with VK_ERROR_VALIDATION_FAILED; without the layer, or with FRG's own messenger, which answers VK_FALSE,
 *          nothing stops it, and what a driver then does was not measured). So the framework asks first. The features
 *          are Vulkan 1.3's 64-bit VkFormatFeatureFlags2, read through VkFormatProperties3: Vulkan 1.0's
 *          VkFormatFeatureFlags is "limited to 31 flags", bits 0 to 30, and cannot hold bit 31 or those above it.
 */
#pragma once

#include <Resources/Image.hpp>
#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <string>
#include <vector>

namespace FRG::Formats
{

/// @brief   What a device can do with one format: with each image tiling, and in a buffer.
struct FormatFeatures final
{
    VkFormat              format{VK_FORMAT_UNDEFINED};
    VkFormatFeatureFlags2 linear{0u};    ///< VkFormatProperties3::linearTilingFeatures: images of LINEAR tiling
    VkFormatFeatureFlags2 optimal{0u};   ///< optimalTilingFeatures: images of OPTIMAL tiling, the usual kind
    VkFormatFeatureFlags2 buffer{0u};    ///< bufferFeatures: vertex buffers and texel buffers of this format
};

/// @brief   @p format's features on @p physical, read with vkGetPhysicalDeviceFormatProperties2 and a
///          VkFormatProperties3 in its chain. A format the device does not know has none.
[[nodiscard]] FormatFeatures QueryFormatFeatures(VkPhysicalDevice physical, VkFormat format) noexcept;

/// @brief   The features of an image of @p tiling: FormatFeatures::linear or ::optimal; none for any other tiling
///          (the DRM format modifier tiling of VK_EXT_image_drm_format_modifier has features of its own).
[[nodiscard]] VkFormatFeatureFlags2 TilingFeatures(const FormatFeatures& features, VkImageTiling tiling) noexcept;

/// @brief   @p features as names, "SAMPLED_IMAGE | TRANSFER_SRC" (VK_FORMAT_FEATURE_2_ and _BIT taken off), in the
///          order of the bits; "none" for none. A bit Vulkan 1.3 does not name (an extension's) is its hexadecimal
///          value, "0x400000000000".
[[nodiscard]] std::string FormatFeatureNames(VkFormatFeatureFlags2 features);

/// @brief   The features an image of @p usage needs of its format, by the specification's "Format Feature Dependent
///          Usage Flags" table, and the copy commands' rules for the transfer bits: SAMPLED needs SAMPLED_IMAGE,
///          STORAGE STORAGE_IMAGE, COLOR_ATTACHMENT COLOR_ATTACHMENT, DEPTH_STENCIL_ATTACHMENT DEPTH_STENCIL_ATTACHMENT,
///          TRANSFER_SRC TRANSFER_SRC, TRANSFER_DST TRANSFER_DST.
/// @details INPUT_ATTACHMENT is left out: it needs COLOR_ATTACHMENT or DEPTH_STENCIL_ATTACHMENT, either, which one set
///          of bits that must all be there cannot say. ImageFormatProblems checks it.
[[nodiscard]] VkFormatFeatureFlags2 FeaturesForImageUsage(VkImageUsageFlags usage) noexcept;

/**
 * @brief   Every usage of the image @p desc describes that its format cannot serve with its tiling, by @p features,
 *          one message each, naming the usage, the feature it needs, the format and the tiling; empty when the format
 *          serves them all.
 * @details A format with no features at all with that tiling is one message: no image of it can be made. Otherwise,
 *          in the order of the usage bits: TRANSFER_SRC (VUID-vkCmdCopyImageToBuffer-srcImage-01998), TRANSFER_DST
 *          (VUID-vkCmdCopyBufferToImage-dstImage-01997), SAMPLED (VUID-VkImageViewCreateInfo-usage-02274), STORAGE
 *          (02275), COLOR_ATTACHMENT (08931; 02276 in a specification built without VK_NV_linear_color_attachment),
 *          DEPTH_STENCIL_ATTACHMENT (02277), and INPUT_ATTACHMENT, which needs
 *          COLOR_ATTACHMENT or DEPTH_STENCIL_ATTACHMENT (the table; no VUID of its own). The VUIDs are where Vulkan
 *          states each need: at a copy, or at a view of the image. @p features is for desc.format.
 */
[[nodiscard]] std::vector<std::string> ImageFormatProblems(const Resources::ImageDesc& desc, const FormatFeatures& features);

/// @brief   The largest image of one kind (format, type, tiling, usage and flags) a device can make:
///          VkImageFormatProperties.
struct ImageLimits final
{
    VkExtent3D         maxExtent{0u, 0u, 0u};
    uint32_t           maxMipLevels{0u};
    uint32_t           maxArrayLayers{0u};
    VkSampleCountFlags sampleCounts{0u};
    VkDeviceSize       maxResourceSize{0u};   ///< bytes; past it, vkCreateImage itself must fail (not checked here)
};

/**
 * @brief   The limits of the kind of image @p desc describes on @p physical: vkGetPhysicalDeviceImageFormatProperties2
 *          with desc's format, type, tiling, usage and flags.
 * @return  The limits; NotSupported when the device cannot make that kind of image at all
 *          (VK_ERROR_FORMAT_NOT_SUPPORTED), naming the format, type, tiling, usage and flags; VulkanCallFailed for any
 *          other failure.
 */
[[nodiscard]] Core::Result<ImageLimits> QueryImageLimits(VkPhysicalDevice physical, const Resources::ImageDesc& desc);

/**
 * @brief   Every limit the image @p desc describes goes past, one message each, naming its VUID; empty when it fits.
 * @details In this order: the width, the height, the depth against maxExtent (VUID-VkImageCreateInfo-extent-02252,
 *          02253, 02254), mipLevels against maxMipLevels (02255), arrayLayers against maxArrayLayers (02256), and
 *          samples, which must be one of sampleCounts (02258). maxResourceSize is not checked: it is no valid-usage
 *          rule, for past it "vkCreateImage must fail and return VK_ERROR_OUT_OF_DEVICE_MEMORY", and no query gives the
 *          size it is compared with.
 */
[[nodiscard]] std::vector<std::string> ImageLimitProblems(const Resources::ImageDesc& desc, const ImageLimits& limits);

/**
 * @brief   Whether @p physical can make the image @p desc describes: ImageFormatProblems with the format's features,
 *          then QueryImageLimits and ImageLimitProblems.
 * @return  Nothing when it can; NotSupported otherwise, "the image 'name' cannot be made on this device: 2 reasons:"
 *          and each reason on a line of its own; VulkanCallFailed when a query fails.
 * @details When the format's features already rule the image out, the limits are not asked for: a device that
 *          cannot make that kind of image has none. When only QueryImageLimits refuses, its reason is the one given,
 *          with VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251, the rule vkCreateImage then breaks.
 * @par What to log
 * Nothing: a refusal is an answer, not a failure. The caller logs it, uses another format, or skips a test.
 */
[[nodiscard]] Core::Result<void> CheckImageSupport(VkPhysicalDevice physical, const Resources::ImageDesc& desc);

} // namespace FRG::Formats