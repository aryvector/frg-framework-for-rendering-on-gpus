#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/Extensions.hpp>

#include <vulkan/vulkan.h>



namespace FRG::Devices
{
//@@ step 23
std::vector<std::string> EnumerateInstanceExtensions(const char* layerName)
{
    // Vulkan's two calls: the first with no array, to learn how many; the second to fill an array that size.
    uint32_t count = 0;
    if (vkEnumerateInstanceExtensionProperties(layerName, &count, nullptr) != VK_SUCCESS)
        return {};
    std::vector<VkExtensionProperties> properties(count);
    if (vkEnumerateInstanceExtensionProperties(layerName, &count, properties.data()) < 0)
        return {};
    std::vector<std::string> names;
    for (uint32_t i = 0; i < count; ++i)             // count is what the second call filled, which may be fewer
        names.emplace_back(properties[i].extensionName);
    return names;
}

std::vector<std::string> EnumerateInstanceLayers()
{
    uint32_t count = 0;
    if (vkEnumerateInstanceLayerProperties(&count, nullptr) != VK_SUCCESS)
        return {};
    std::vector<VkLayerProperties> properties(count);
    if (vkEnumerateInstanceLayerProperties(&count, properties.data()) < 0)
        return {};
    std::vector<std::string> names;
    for (uint32_t i = 0; i < count; ++i)
        names.emplace_back(properties[i].layerName);
    return names;
}
//@@ end
} // namespace FRG::Devices
