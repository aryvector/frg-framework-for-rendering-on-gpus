// fixit 50a - the colleague's file. Fix this one.
// "The shadow map's depth format": the first of D32_SFLOAT, X8_D24_UNORM_PACK32 and D16_UNORM that the device can draw
// depth into, sample, and compare in a shader (a shadow map's reads are depth comparisons). None means the renderer
// turns shadows off.
#pragma once
#include <vulkan/vulkan.h>

#include <initializer_list>

inline VkFormat ShadowFormat(VkPhysicalDevice physical)
{
    const VkFormatFeatureFlags2 need = VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT |
                                       VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_DEPTH_COMPARISON_BIT;
    for (VkFormat format : {VK_FORMAT_D32_SFLOAT, VK_FORMAT_X8_D24_UNORM_PACK32, VK_FORMAT_D16_UNORM})
    {
        VkFormatProperties properties{};
        vkGetPhysicalDeviceFormatProperties(physical, format, &properties);
        if ((properties.optimalTilingFeatures & need) == need)
            return format;
    }
    return VK_FORMAT_UNDEFINED;   // no format can be a shadow map: shadows off
}
