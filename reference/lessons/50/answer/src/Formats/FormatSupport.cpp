#include "Pch.hpp"   // the standard library, for this module (frg/src/Formats/Pch.hpp)
#include <Formats/FormatSupport.hpp>

#include <Core/VkNames.hpp>

using namespace FRG::Core;
using namespace FRG::Resources;

namespace FRG::Formats
{
//@@ step 8
FormatFeatures QueryFormatFeatures(VkPhysicalDevice physical, VkFormat format) noexcept
{
    VkFormatProperties3 three{};
    three.sType = VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3;
    VkFormatProperties2 two{};
    two.sType = VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2;
    two.pNext = &three;                          // the 64-bit features come back in here
    vkGetPhysicalDeviceFormatProperties2(physical, format, &two);
    FormatFeatures f;
    f.format = format;
    f.linear = three.linearTilingFeatures;
    f.optimal = three.optimalTilingFeatures;
    f.buffer = three.bufferFeatures;
    return f;
}

VkFormatFeatureFlags2 TilingFeatures(const FormatFeatures& features, VkImageTiling tiling) noexcept
{
    switch (tiling)
    {
    case VK_IMAGE_TILING_OPTIMAL: return features.optimal;
    case VK_IMAGE_TILING_LINEAR: return features.linear;
    default: return 0u;                          // DRM format modifiers have features of their own
    }
}

namespace
{
// Vulkan 1.3's format features, in the order of their bits, without VK_FORMAT_FEATURE_2_ and _BIT.
const std::pair<VkFormatFeatureFlags2, const char*> kFeatureNames[] = {
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT, "SAMPLED_IMAGE"},
    {VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT, "STORAGE_IMAGE"},
    {VK_FORMAT_FEATURE_2_STORAGE_IMAGE_ATOMIC_BIT, "STORAGE_IMAGE_ATOMIC"},
    {VK_FORMAT_FEATURE_2_UNIFORM_TEXEL_BUFFER_BIT, "UNIFORM_TEXEL_BUFFER"},
    {VK_FORMAT_FEATURE_2_STORAGE_TEXEL_BUFFER_BIT, "STORAGE_TEXEL_BUFFER"},
    {VK_FORMAT_FEATURE_2_STORAGE_TEXEL_BUFFER_ATOMIC_BIT, "STORAGE_TEXEL_BUFFER_ATOMIC"},
    {VK_FORMAT_FEATURE_2_VERTEX_BUFFER_BIT, "VERTEX_BUFFER"},
    {VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT, "COLOR_ATTACHMENT"},
    {VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BLEND_BIT, "COLOR_ATTACHMENT_BLEND"},
    {VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT, "DEPTH_STENCIL_ATTACHMENT"},
    {VK_FORMAT_FEATURE_2_BLIT_SRC_BIT, "BLIT_SRC"},
    {VK_FORMAT_FEATURE_2_BLIT_DST_BIT, "BLIT_DST"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT, "SAMPLED_IMAGE_FILTER_LINEAR"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_CUBIC_BIT, "SAMPLED_IMAGE_FILTER_CUBIC"},
    {VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT, "TRANSFER_SRC"},
    {VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT, "TRANSFER_DST"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_MINMAX_BIT, "SAMPLED_IMAGE_FILTER_MINMAX"},
    {VK_FORMAT_FEATURE_2_MIDPOINT_CHROMA_SAMPLES_BIT, "MIDPOINT_CHROMA_SAMPLES"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_YCBCR_CONVERSION_LINEAR_FILTER_BIT, "SAMPLED_IMAGE_YCBCR_CONVERSION_LINEAR_FILTER"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_YCBCR_CONVERSION_SEPARATE_RECONSTRUCTION_FILTER_BIT,
     "SAMPLED_IMAGE_YCBCR_CONVERSION_SEPARATE_RECONSTRUCTION_FILTER"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_YCBCR_CONVERSION_CHROMA_RECONSTRUCTION_EXPLICIT_BIT,
     "SAMPLED_IMAGE_YCBCR_CONVERSION_CHROMA_RECONSTRUCTION_EXPLICIT"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_YCBCR_CONVERSION_CHROMA_RECONSTRUCTION_EXPLICIT_FORCEABLE_BIT,
     "SAMPLED_IMAGE_YCBCR_CONVERSION_CHROMA_RECONSTRUCTION_EXPLICIT_FORCEABLE"},
    {VK_FORMAT_FEATURE_2_DISJOINT_BIT, "DISJOINT"},
    {VK_FORMAT_FEATURE_2_COSITED_CHROMA_SAMPLES_BIT, "COSITED_CHROMA_SAMPLES"},
    {VK_FORMAT_FEATURE_2_STORAGE_READ_WITHOUT_FORMAT_BIT, "STORAGE_READ_WITHOUT_FORMAT"},
    {VK_FORMAT_FEATURE_2_STORAGE_WRITE_WITHOUT_FORMAT_BIT, "STORAGE_WRITE_WITHOUT_FORMAT"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_DEPTH_COMPARISON_BIT, "SAMPLED_IMAGE_DEPTH_COMPARISON"},
};
} // namespace

std::string FormatFeatureNames(VkFormatFeatureFlags2 features)
{
    std::string out;
    for (const auto& [bit, name] : kFeatureNames)
        if ((features & bit) != 0u)
        {
            out += (out.empty() ? "" : " | ") + std::string(name);
            features &= ~bit;
        }
    if (features != 0u)                          // an extension's bits, together, as one number
    {
        char hex[24];
        std::snprintf(hex, sizeof hex, "0x%llx", static_cast<unsigned long long>(features));
        out += (out.empty() ? "" : " | ") + std::string(hex);
    }
    return out.empty() ? "none" : out;
}
//@@ end

//@@ step 9
VkFormatFeatureFlags2 FeaturesForImageUsage(VkImageUsageFlags usage) noexcept
{
    VkFormatFeatureFlags2 need = 0u;
    if ((usage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT;
    if ((usage & VK_IMAGE_USAGE_TRANSFER_DST_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT;
    if ((usage & VK_IMAGE_USAGE_SAMPLED_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT;
    if ((usage & VK_IMAGE_USAGE_STORAGE_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT;
    if ((usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT;
    if ((usage & VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT;
    return need;                                 // INPUT_ATTACHMENT needs one of two: ImageFormatProblems checks it
}

namespace
{
const char* TilingName(VkImageTiling tiling)
{
    return tiling == VK_IMAGE_TILING_OPTIMAL ? "OPTIMAL" : tiling == VK_IMAGE_TILING_LINEAR ? "LINEAR" : "another";
}
} // namespace

std::vector<std::string> ImageFormatProblems(const ImageDesc& desc, const FormatFeatures& features)
{
    std::vector<std::string> problems;
    const VkFormatFeatureFlags2 have = TilingFeatures(features, desc.tiling);
    const std::string where = std::string(NameOf(desc.format)) + " with " + TilingName(desc.tiling) + " tiling";
    if (have == 0u)
    {
        problems.push_back(where + " has no features on this device: no image of it can be made "
                                   "(VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251)");
        return problems;
    }
    struct Need { VkImageUsageFlagBits usage; const char* usageName; VkFormatFeatureFlags2 feature; const char* vuid; };
    const Need needs[] = {
        {VK_IMAGE_USAGE_TRANSFER_SRC_BIT, "TRANSFER_SRC", VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT, "VUID-vkCmdCopyImageToBuffer-srcImage-01998"},
        {VK_IMAGE_USAGE_TRANSFER_DST_BIT, "TRANSFER_DST", VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT, "VUID-vkCmdCopyBufferToImage-dstImage-01997"},
        {VK_IMAGE_USAGE_SAMPLED_BIT, "SAMPLED", VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT, "VUID-VkImageViewCreateInfo-usage-02274"},
        {VK_IMAGE_USAGE_STORAGE_BIT, "STORAGE", VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT, "VUID-VkImageViewCreateInfo-usage-02275"},
        {VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, "COLOR_ATTACHMENT", VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT, "VUID-VkImageViewCreateInfo-usage-08931"},
        {VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, "DEPTH_STENCIL_ATTACHMENT", VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT,
         "VUID-VkImageViewCreateInfo-usage-02277"},
    };
    for (const Need& n : needs)
        if ((desc.usage & n.usage) != 0u && (have & n.feature) == 0u)
            problems.push_back(std::string(n.usageName) + " usage needs the format feature " + FormatFeatureNames(n.feature) + ", which " +
                               where + " does not have (" + n.vuid + ")");
    const VkFormatFeatureFlags2 attachment = VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT | VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT;
    if ((desc.usage & VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT) != 0u && (have & attachment) == 0u)
        problems.push_back("INPUT_ATTACHMENT usage needs the format feature COLOR_ATTACHMENT or DEPTH_STENCIL_ATTACHMENT, which " + where +
                           " does not have (the specification's Format Feature Dependent Usage Flags table)");
    return problems;
}
//@@ end

//@@ step 10
namespace
{
const char* TypeName(VkImageType type)
{
    return type == VK_IMAGE_TYPE_1D ? "1D" : type == VK_IMAGE_TYPE_2D ? "2D" : type == VK_IMAGE_TYPE_3D ? "3D" : "unknown";
}
// The usage bits of Vulkan 1.0 by name, in bit order, any others as one number: "TRANSFER_DST | SAMPLED".
std::string UsageNames(VkImageUsageFlags usage)
{
    static const std::pair<VkImageUsageFlags, const char*> names[] = {
        {VK_IMAGE_USAGE_TRANSFER_SRC_BIT, "TRANSFER_SRC"}, {VK_IMAGE_USAGE_TRANSFER_DST_BIT, "TRANSFER_DST"},
        {VK_IMAGE_USAGE_SAMPLED_BIT, "SAMPLED"}, {VK_IMAGE_USAGE_STORAGE_BIT, "STORAGE"},
        {VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, "COLOR_ATTACHMENT"}, {VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, "DEPTH_STENCIL_ATTACHMENT"},
        {VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT, "TRANSIENT_ATTACHMENT"}, {VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT, "INPUT_ATTACHMENT"},
    };
    std::string out;
    for (const auto& [bit, name] : names)
        if ((usage & bit) != 0u)
        {
            out += (out.empty() ? "" : " | ") + std::string(name);
            usage &= ~bit;
        }
    if (usage != 0u)                             // a later version's or an extension's bits, as one number
    {
        char hex[16];
        std::snprintf(hex, sizeof hex, "0x%x", usage);
        out += (out.empty() ? "" : " | ") + std::string(hex);
    }
    return out.empty() ? "none" : out;
}
} // namespace

Result<ImageLimits> QueryImageLimits(VkPhysicalDevice physical, const ImageDesc& desc)
{
    VkPhysicalDeviceImageFormatInfo2 info{};
    info.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_FORMAT_INFO_2;
    info.format = desc.format;
    info.type = desc.type;
    info.tiling = desc.tiling;
    info.usage = desc.usage;
    info.flags = desc.flags;
    VkImageFormatProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_IMAGE_FORMAT_PROPERTIES_2;
    const VkResult r = vkGetPhysicalDeviceImageFormatProperties2(physical, &info, &properties);
    if (r == VK_ERROR_FORMAT_NOT_SUPPORTED)
    {
        char flags[16];
        std::snprintf(flags, sizeof flags, "0x%x", desc.flags);
        return Error(ErrorCode::NotSupported, "the device makes no " + std::string(TypeName(desc.type)) + " image of " +
                                                  std::string(NameOf(desc.format)) + " with " + TilingName(desc.tiling) + " tiling, usage " +
                                                  UsageNames(desc.usage) + " and flags " + flags +
                                                  " (vkGetPhysicalDeviceImageFormatProperties2: VK_ERROR_FORMAT_NOT_SUPPORTED)");
    }
    if (r < 0)
        return Error(ErrorCode::VulkanCallFailed, "vkGetPhysicalDeviceImageFormatProperties2", r);
    const VkImageFormatProperties& p = properties.imageFormatProperties;
    ImageLimits limits;
    limits.maxExtent = p.maxExtent;
    limits.maxMipLevels = p.maxMipLevels;
    limits.maxArrayLayers = p.maxArrayLayers;
    limits.sampleCounts = p.sampleCounts;
    limits.maxResourceSize = p.maxResourceSize;
    return limits;
}

std::vector<std::string> ImageLimitProblems(const ImageDesc& desc, const ImageLimits& limits)
{
    std::vector<std::string> problems;
    auto over = [&](const char* what, uint32_t value, uint32_t most, const char* vuid) {
        if (value > most)
            problems.push_back(std::string(what) + " " + std::to_string(value) + " is more than this kind of image can have, " +
                               std::to_string(most) + " (VUID-VkImageCreateInfo-" + vuid + ")");
    };
    over("the width", desc.extent.width, limits.maxExtent.width, "extent-02252");
    over("the height", desc.extent.height, limits.maxExtent.height, "extent-02253");
    over("the depth", desc.depth, limits.maxExtent.depth, "extent-02254");
    over("mipLevels", desc.mipLevels, limits.maxMipLevels, "mipLevels-02255");
    over("arrayLayers", desc.arrayLayers, limits.maxArrayLayers, "arrayLayers-02256");
    if ((limits.sampleCounts & desc.samples) == 0u)
    {
        char counts[16];
        std::snprintf(counts, sizeof counts, "0x%x", limits.sampleCounts);
        problems.push_back(std::to_string(static_cast<uint32_t>(desc.samples)) + " samples is not one of the counts this kind of image can have, " +
                           counts + " (VUID-VkImageCreateInfo-samples-02258)");
    }
    return problems;
}
//@@ end

//@@ step 11
Result<void> CheckImageSupport(VkPhysicalDevice physical, const ImageDesc& desc)
{
    std::vector<std::string> problems = ImageFormatProblems(desc, QueryFormatFeatures(physical, desc.format));
    if (problems.empty())                        // the features allow it: now the limits of this kind of image
    {
        Result<ImageLimits> limits = QueryImageLimits(physical, desc);
        if (!limits && limits.GetError().Code() != ErrorCode::NotSupported)
            return limits.GetError();
        if (!limits)
            problems.push_back(limits.GetError().Detail() + " (VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251)");
        else
            problems = ImageLimitProblems(desc, *limits);
    }
    if (problems.empty())
        return {};
    std::string all = "the image" + (desc.debugName.empty() ? std::string() : " '" + desc.debugName + "'") + " cannot be made on this device: " +
                      std::to_string(problems.size()) + (problems.size() == 1u ? " reason:" : " reasons:");
    for (const std::string& p : problems)
        all += "\n  " + p;
    return Error(ErrorCode::NotSupported, all);
}
//@@ end
} // namespace FRG::Formats
