kind: debug
title: Shadows are off on every machine
whose: a colleague's code

A colleague's `ShadowFormat.hpp` picks the depth format of a shadow map: "the first of D32_SFLOAT, X8_D24_UNORM_PACK32
and D16_UNORM that the device can draw depth into, sample, and compare in a shader". None means the renderer turns
shadows off, and the bug report says shadows are off on every machine. `main.cpp` asks your Lesson 50
`QueryFormatFeatures` which of the three has all three features, asks `ShadowFormat` for its choice, and passes when
the two agree and `CheckImageSupport` allows a 2048 by 2048 shadow map of it. It builds on your Lesson 50, so FixIt
runs it only once `TestEngine.bat 50` has passed. Fix `ShadowFormat.hpp`; leave `main.cpp` as it is.

@output
All three formats have everything a shadow map needs, by `QueryFormatFeatures`, yet `ShadowFormat` chose nothing:
"ShadowFormat chose: nothing, so shadows are off".

@hint1
Lesson 50, Step 3: which call does `ShadowFormat` ask, and how many bits does its answer hold? Which bit is
`SAMPLED_IMAGE_DEPTH_COMPARISON`?

@hint2
`vkGetPhysicalDeviceFormatProperties` answers in Vulkan 1.0's 32-bit `VkFormatFeatureFlags`.
`VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_DEPTH_COMPARISON_BIT` is bit 33, so no 1.0 answer can hold it: the 32-bit
`properties.optimalTilingFeatures`, widened to 64 bits for the `&`, has bit 33 zero, and `(properties.optimalTilingFeatures
& need) == need` is false for every format. The 64-bit answer is your `QueryFormatFeatures`.

@answer
```
inline VkFormat ShadowFormat(VkPhysicalDevice physical)
{
    const VkFormatFeatureFlags2 need = VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT |
                                       VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_DEPTH_COMPARISON_BIT;
    for (VkFormat format : {VK_FORMAT_D32_SFLOAT, VK_FORMAT_X8_D24_UNORM_PACK32, VK_FORMAT_D16_UNORM})
        if ((FRG::Formats::QueryFormatFeatures(physical, format).optimal & need) == need)   // the 64-bit answer: bit 33 is in it
            return format;
    return VK_FORMAT_UNDEFINED;
}
```

with `#include <Formats/FormatSupport.hpp>` at the top. Dropping the comparison bit from `need` is a mistake `main.cpp`
does not catch on this machine, where all three formats have the bit (the output above): on a device where one lacks
it, `ShadowFormat` would choose a format that cannot be compared.
