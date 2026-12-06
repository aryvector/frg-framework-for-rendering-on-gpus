// What the course's GPU reports about mapped memory, and what the validation layer says about a range that is not
// in whole atoms. Raw Vulkan, no engine.
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstring>
static VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT s, VkDebugUtilsMessageTypeFlagsEXT,
                                                const VkDebugUtilsMessengerCallbackDataEXT* d, void*)
{
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) std::printf("  layer: %.120s...\n", d->pMessage);
    return VK_FALSE;
}
int main()
{
    const char* layer = "VK_LAYER_KHRONOS_validation"; const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ici.pApplicationInfo = &app;
    ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = &layer; ici.enabledExtensionCount = 1; ici.ppEnabledExtensionNames = &ext;
    uint32_t layers = 0; vkEnumerateInstanceLayerProperties(&layers, nullptr);
    VkLayerProperties lp[64]; if (layers > 64) layers = 64; vkEnumerateInstanceLayerProperties(&layers, lp);
    for (uint32_t i = 0; i < layers; ++i)
        if (std::strcmp(lp[i].layerName, layer) == 0)
            std::printf("%s %u.%u.%u\n", layer, VK_API_VERSION_MAJOR(lp[i].specVersion), VK_API_VERSION_MINOR(lp[i].specVersion),
                        VK_API_VERSION_PATCH(lp[i].specVersion));
    VkInstance inst; if (vkCreateInstance(&ici, nullptr, &inst)) return 1;
    VkDebugUtilsMessengerCreateInfoEXT mci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    mci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT; mci.messageType = 7; mci.pfnUserCallback = OnMessage;
    VkDebugUtilsMessengerEXT m;
    ((PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(inst, "vkCreateDebugUtilsMessengerEXT"))(inst, &mci, nullptr, &m);
    uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst, &n, &pd);
    VkPhysicalDeviceProperties props; vkGetPhysicalDeviceProperties(pd, &props);
    VkPhysicalDeviceMemoryProperties mem; vkGetPhysicalDeviceMemoryProperties(pd, &mem);
    std::printf("%s: Vulkan %u.%u.%u, nonCoherentAtomSize %llu\n", props.deviceName, VK_API_VERSION_MAJOR(props.apiVersion),
                VK_API_VERSION_MINOR(props.apiVersion), VK_API_VERSION_PATCH(props.apiVersion),
                (unsigned long long)props.limits.nonCoherentAtomSize);
    for (uint32_t i = 0; i < mem.memoryTypeCount; ++i) {
        const VkMemoryPropertyFlags f = mem.memoryTypes[i].propertyFlags;
        std::printf("memory type %u:%s%s%s%s\n", i, f & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT ? " DEVICE_LOCAL" : "",
                    f & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT ? " HOST_VISIBLE" : "", f & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT ? " HOST_COHERENT" : "",
                    f & VK_MEMORY_PROPERTY_HOST_CACHED_BIT ? " HOST_CACHED" : "");
    }
    float prio = 1; VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount = 1; q.pQueuePriorities = &prio;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &q;
    VkDevice dev; vkCreateDevice(pd, &dci, nullptr, &dev);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; ai.allocationSize = 1u << 20; ai.memoryTypeIndex = 0;
    VkDeviceMemory memory; vkAllocateMemory(dev, &ai, nullptr, &memory);
    void* p; vkMapMemory(dev, memory, 0, VK_WHOLE_SIZE, 0, &p);
    VkMappedMemoryRange r{VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE}; r.memory = memory;
    r.offset = 3; r.size = 64;
    std::printf("flush offset 3, size 64: %d\n", vkFlushMappedMemoryRanges(dev, 1, &r));
    r.offset = 0; r.size = 70;
    std::printf("flush offset 0, size 70: %d\n", vkFlushMappedMemoryRanges(dev, 1, &r));
    r.offset = 0; r.size = 128;
    std::printf("flush offset 0, size 128: %d\n", vkFlushMappedMemoryRanges(dev, 1, &r));
    r.offset = 0; r.size = 0;
    std::printf("flush offset 0, size 0: %d\n", vkFlushMappedMemoryRanges(dev, 1, &r));
    vkUnmapMemory(dev, memory); vkFreeMemory(dev, memory, nullptr); vkDestroyDevice(dev, nullptr);
    ((PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(inst, "vkDestroyDebugUtilsMessengerEXT"))(inst, m, nullptr);
    vkDestroyInstance(inst, nullptr);
}
