#include "Pch.hpp"   // the standard library, for this module (frg/src/Rasterizer/Pch.hpp)
#include <Rasterizer/Multisample.hpp>

#include <Resources/Image.hpp>
#include <Core/VkNames.hpp>

using namespace FRG::Core;
using namespace FRG::Resources;

namespace FRG::Rasterizer
{
//@@ step 11
MultisampleLimits ReadMultisampleLimits(VkPhysicalDevice physical) noexcept
{
    // The integer counts and the resolve modes are Vulkan 1.2's: a structure chained onto the properties query.
    VkPhysicalDeviceVulkan12Properties v12{};
    v12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_PROPERTIES;
    VkPhysicalDeviceProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties.pNext = &v12;
    vkGetPhysicalDeviceProperties2(physical, &properties);

    const VkPhysicalDeviceLimits& limits = properties.properties.limits;
    MultisampleLimits out;
    out.color = limits.framebufferColorSampleCounts;
    out.integerColor = v12.framebufferIntegerColorSampleCounts;
    out.depth = limits.framebufferDepthSampleCounts;
    out.stencil = limits.framebufferStencilSampleCounts;
    out.depthResolveModes = v12.supportedDepthResolveModes;
    out.stencilResolveModes = v12.supportedStencilResolveModes;
    out.independentResolveNone = v12.independentResolveNone == VK_TRUE;
    out.independentResolve = v12.independentResolve == VK_TRUE;
    return out;
}
//@@ end

//@@ step 12
VkSampleCountFlagBits HighestSampleCount(VkSampleCountFlags allowed, VkSampleCountFlagBits atMost) noexcept
{
    // Each count is one bit, and a larger count a higher bit: from 64 down, the first allowed bit not above atMost.
    for (uint32_t bit = VK_SAMPLE_COUNT_64_BIT; bit > VK_SAMPLE_COUNT_1_BIT; bit >>= 1u)
        if (bit <= static_cast<uint32_t>(atMost) && (allowed & bit) != 0u)
            return static_cast<VkSampleCountFlagBits>(bit);
    return VK_SAMPLE_COUNT_1_BIT;           // one sample: drawing without multisampling, which always works
}

VkSampleCountFlags CommonSampleCounts(std::span<const VkSampleCountFlags> counts) noexcept
{
    VkSampleCountFlags common = ~VkSampleCountFlags{0u};         // every count, until one of them rules some out
    for (const VkSampleCountFlags c : counts)
        common &= c;
    return common;
}

bool IsIntegerColorFormat(VkFormat format) noexcept
{
    // S8_UINT and the depth-stencil formats end in _UINT too, and are not colour formats.
    if ((AspectFromFormat(format) & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)) != 0u)
        return false;
    std::string_view name = NameOf(format);
    const size_t pack = name.rfind("_PACK");                     // A2B10G10R10_UINT_PACK32: the type is before _PACK
    if (pack != std::string_view::npos)
        name = name.substr(0, pack);
    return name.ends_with("_UINT") || name.ends_with("_SINT");
}
//@@ end

//@@ step 13
Result<VkSampleCountFlags> ImageSampleCounts(VkPhysicalDevice physical, VkFormat format, VkImageUsageFlags usage)
{
    VkImageFormatProperties properties{};
    const VkResult result = vkGetPhysicalDeviceImageFormatProperties(physical, format, VK_IMAGE_TYPE_2D, VK_IMAGE_TILING_OPTIMAL,
                                                                     usage, 0u, &properties);
    if (result == VK_ERROR_FORMAT_NOT_SUPPORTED)
        return Error(ErrorCode::NotSupported,
                     "the device cannot make an optimal 2D image of " + std::string(NameOf(format)) + " with that usage");
    if (result < 0)
        return Error(ErrorCode::VulkanCallFailed, "vkGetPhysicalDeviceImageFormatProperties", result);
    return VkSampleCountFlags{properties.sampleCounts};
}

Result<VkSampleCountFlagBits> ChooseSampleCount(VkPhysicalDevice physical, std::span<const VkFormat> attachments,
                                                VkSampleCountFlagBits wanted)
{
    if (attachments.empty())
        return Error(ErrorCode::InvalidArgument, "no attachments to choose a sample count for");
    std::vector<VkSampleCountFlags> each;                         // one entry an attachment
    for (const VkFormat format : attachments)
    {
        const bool depthOrStencil = (AspectFromFormat(format) & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)) != 0u;
        const VkImageUsageFlags usage = depthOrStencil ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        Result<VkSampleCountFlags> counts = ImageSampleCounts(physical, format, usage);
        if (!counts)
            return counts.GetError();
        each.push_back(*counts);
    }
    return HighestSampleCount(CommonSampleCounts(each), wanted);
}
//@@ end

//@@ step 14
namespace
{
std::string ModeName(VkResolveModeFlagBits mode)
{
    switch (mode)
    {
    case VK_RESOLVE_MODE_NONE: return "NONE";
    case VK_RESOLVE_MODE_SAMPLE_ZERO_BIT: return "SAMPLE_ZERO";
    case VK_RESOLVE_MODE_AVERAGE_BIT: return "AVERAGE";
    case VK_RESOLVE_MODE_MIN_BIT: return "MIN";
    case VK_RESOLVE_MODE_MAX_BIT: return "MAX";
    default: return "an unknown mode";
    }
}
} // namespace

std::vector<std::string> ResolveProblems(const ResolveDesc& desc, const MultisampleLimits& limits)
{
    std::vector<std::string> problems;
    if (desc.mode == VK_RESOLVE_MODE_NONE)
        return problems;                                         // nothing is resolved, so no rule applies
    const std::string mode = ModeName(desc.mode);
    if (desc.samples == VK_SAMPLE_COUNT_1_BIT)
        problems.push_back("the attachment has 1 sample, so there is nothing to resolve (VUID-VkRenderingAttachmentInfo-imageView-06861)");
    if (desc.resolveSamples != VK_SAMPLE_COUNT_1_BIT)
        problems.push_back("the image resolved into has " + std::to_string(static_cast<uint32_t>(desc.resolveSamples)) +
                           " samples; it must have 1 (VUID-VkRenderingAttachmentInfo-imageView-06864)");
    if (desc.format != desc.resolveFormat)
        problems.push_back("the attachment is " + std::string(NameOf(desc.format)) + " and the image resolved into is " +
                           std::string(NameOf(desc.resolveFormat)) + "; they must be the same (VUID-VkRenderingAttachmentInfo-imageView-06865)");
    const VkImageAspectFlags aspect = AspectFromFormat(desc.format);
    if ((aspect & VK_IMAGE_ASPECT_COLOR_BIT) != 0u)
    {
        if (IsIntegerColorFormat(desc.format))
        {
            if (desc.mode != VK_RESOLVE_MODE_SAMPLE_ZERO_BIT)
                problems.push_back("an integer colour format is resolved with SAMPLE_ZERO, not " + mode +
                                   " (VUID-VkRenderingAttachmentInfo-imageView-06130)");
        }
        else if (desc.mode != VK_RESOLVE_MODE_AVERAGE_BIT)
            problems.push_back("a colour format that is not integer is resolved with AVERAGE, not " + mode +
                               " (VUID-VkRenderingAttachmentInfo-imageView-06129)");
    }
    if ((aspect & VK_IMAGE_ASPECT_DEPTH_BIT) != 0u && (limits.depthResolveModes & desc.mode) == 0u)
        problems.push_back("the device cannot resolve depth with " + mode +
                           ": it is not in supportedDepthResolveModes (VUID-VkRenderingInfo-pDepthAttachment-06102)");
    if ((aspect & VK_IMAGE_ASPECT_STENCIL_BIT) != 0u && (limits.stencilResolveModes & desc.mode) == 0u)
        problems.push_back("the device cannot resolve stencil with " + mode +
                           ": it is not in supportedStencilResolveModes (VUID-VkRenderingInfo-pStencilAttachment-06103)");
    return problems;
}
//@@ end

//@@ step 15
VkRenderingAttachmentInfo MakeResolvingColorAttachment(VkImageView multisampled, VkImageView resolved, VkClearColorValue clear,
                                                       VkResolveModeFlagBits mode) noexcept
{
    VkRenderingAttachmentInfo attachment{};
    attachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    attachment.imageView = multisampled;                         // drawn into: every sample
    attachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    attachment.resolveMode = mode;
    attachment.resolveImageView = resolved;                      // written once, when the rendering ends
    attachment.resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;       // after the resolve, nothing reads the samples
    attachment.clearValue.color = clear;
    return attachment;
}

VkRenderingAttachmentInfo MakeResolvingDepthAttachment(VkImageView multisampled, VkImageView resolved, float clearDepth,
                                                       VkResolveModeFlagBits mode) noexcept
{
    VkRenderingAttachmentInfo attachment{};
    attachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    attachment.imageView = multisampled;
    attachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    attachment.resolveMode = mode;
    attachment.resolveImageView = resolved;
    attachment.resolveImageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachment.clearValue.depthStencil = {clearDepth, 0u};
    return attachment;
}
//@@ end
} // namespace FRG::Rasterizer
