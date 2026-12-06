// Review 73: which validation layer loads, and how many queue families the GPU has.
#include <vulkan/vulkan.h>
#include <cstdio>
#include <vector>
int main()
{
    uint32_t n = 0; vkEnumerateInstanceLayerProperties(&n, nullptr);
    std::vector<VkLayerProperties> l(n); vkEnumerateInstanceLayerProperties(&n, l.data());
    for (auto& p : l) std::printf("layer %s spec %u.%u.%u\n", p.layerName, VK_VERSION_MAJOR(p.specVersion), VK_VERSION_MINOR(p.specVersion), VK_VERSION_PATCH(p.specVersion));
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ici.pApplicationInfo = &app;
    VkInstance inst{}; if (vkCreateInstance(&ici, nullptr, &inst) != VK_SUCCESS) return 1;
    uint32_t d = 0; vkEnumeratePhysicalDevices(inst, &d, nullptr); std::vector<VkPhysicalDevice> pd(d); vkEnumeratePhysicalDevices(inst, &d, pd.data());
    for (auto p : pd) {
        VkPhysicalDeviceProperties pr; vkGetPhysicalDeviceProperties(p, &pr);
        uint32_t q = 0; vkGetPhysicalDeviceQueueFamilyProperties(p, &q, nullptr);
        std::vector<VkQueueFamilyProperties> f(q); vkGetPhysicalDeviceQueueFamilyProperties(p, &q, f.data());
        std::printf("device %s driver api %u.%u.%u: %u queue families\n", pr.deviceName, VK_VERSION_MAJOR(pr.apiVersion), VK_VERSION_MINOR(pr.apiVersion), VK_VERSION_PATCH(pr.apiVersion), q);
        for (uint32_t i = 0; i < q; ++i) std::printf("  family %u flags 0x%x count %u\n", i, f[i].queueFlags, f[i].queueCount);
    }
    vkDestroyInstance(inst, nullptr);
}
