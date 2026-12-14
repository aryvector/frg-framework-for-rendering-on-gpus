// fixit 50a - "The shadow map's depth format." Run it, read what it reports, and fix ShadowFormat.hpp; leave main.cpp
// as it is.
// main.cpp asks ShadowFormat for the shadow map's format on your Lesson 50 engine's device, and checks the answer with
// your QueryFormatFeatures: it passes when a format is chosen, the first of the three that has every feature a shadow
// map needs, and CheckImageSupport allows a shadow map of it.
#include "ShadowFormat.hpp"
#include <Devices/Device.hpp>
#include <Formats/FormatSupport.hpp>
#include <Devices/Instance.hpp>
#include <Core/VkNames.hpp>

#include <cstdio>
#include <string>

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 50a").SetValidation(true).Build();
    if (!instance) { std::printf("no instance\n"); return 2; }
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(*instance);
    if (!device) { std::printf("no device\n"); return 2; }
    const VkPhysicalDevice physical = device->PhysicalHandle();

    const VkFormatFeatureFlags2 need = VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT |
                                       VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_DEPTH_COMPARISON_BIT;
    VkFormat first = VK_FORMAT_UNDEFINED;
    for (VkFormat format : {VK_FORMAT_D32_SFLOAT, VK_FORMAT_X8_D24_UNORM_PACK32, VK_FORMAT_D16_UNORM})
    {
        const FRG::Formats::FormatFeatures f = FRG::Formats::QueryFormatFeatures(physical, format);
        std::printf("%-20s %s\n", std::string(FRG::Core::NameOf(format).substr(10)).c_str(),
                    (f.optimal & need) == need ? "has all a shadow map needs" : ("lacks " + FRG::Formats::FormatFeatureNames(need & ~f.optimal)).c_str());
        if (first == VK_FORMAT_UNDEFINED && (f.optimal & need) == need) first = format;
    }
    const VkFormat chosen = ShadowFormat(physical);
    std::printf("ShadowFormat chose: %s\n", chosen == VK_FORMAT_UNDEFINED ? "nothing, so shadows are off" : std::string(FRG::Core::NameOf(chosen)).c_str());
    std::printf("the first with all it needs: %s\n", first == VK_FORMAT_UNDEFINED ? "none" : std::string(FRG::Core::NameOf(first)).c_str());
    bool ok = chosen == first && chosen != VK_FORMAT_UNDEFINED;
    if (ok)
    {
        FRG::Resources::ImageDesc shadow;
        shadow.format = chosen;
        shadow.extent = {2048u, 2048u};
        shadow.aspect = VK_IMAGE_ASPECT_DEPTH_BIT;
        shadow.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        auto check = FRG::Formats::CheckImageSupport(physical, shadow);
        std::printf("a 2048 x 2048 shadow map of it: %s\n", check ? "can be made" : check.GetError().Detail().c_str());
        ok = bool(check);
    }
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
