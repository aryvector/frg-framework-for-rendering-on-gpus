// What the course's GPU offers for viewport arrays and layered rendering. Raw Vulkan, no engine.
#include <vulkan/vulkan.h>
#include <cstdio>
int main()
{
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ici.pApplicationInfo = &app;
    VkInstance inst; if (vkCreateInstance(&ici, nullptr, &inst)) return 1;
    uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst, &n, &pd);
    VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    VkPhysicalDeviceFeatures2 f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f12};
    vkGetPhysicalDeviceFeatures2(pd, &f);
    VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pd, &p);
    std::printf("%s\n", p.deviceName);
    std::printf("multiViewport %u, geometryShader %u, shaderOutputViewportIndex %u, shaderOutputLayer %u\n",
                f.features.multiViewport, f.features.geometryShader, f12.shaderOutputViewportIndex, f12.shaderOutputLayer);
    std::printf("maxViewports %u, maxFramebufferLayers %u, maxImageArrayLayers %u\n",
                p.limits.maxViewports, p.limits.maxFramebufferLayers, p.limits.maxImageArrayLayers);
    vkDestroyInstance(inst, nullptr);
}
