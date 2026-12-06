// Review 79: who sends the WARNING "VK_ERROR_INVALID_EXTERNAL_HANDLE" when a pipe's fd is imported? Run with and without the layer.
#include <vulkan/vulkan.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
static VKAPI_ATTR VkBool32 VKAPI_CALL Cb(VkDebugUtilsMessageSeverityFlagBitsEXT s, VkDebugUtilsMessageTypeFlagsEXT t,
                                         const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    std::printf("  message: severity 0x%x type 0x%x id '%s' text '%s'\n", s, t, d->pMessageIdName ? d->pMessageIdName : "(null)", d->pMessage);
    return VK_FALSE;
}
int main(int argc, char**) {
    const bool layer = argc > 1;
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.apiVersion = VK_API_VERSION_1_3;
    const char* ln = "VK_LAYER_KHRONOS_validation"; const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    mi.messageSeverity = 0x1111; mi.messageType = 0x7; mi.pfnUserCallback = Cb;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, &mi}; ici.pApplicationInfo = &app;
    ici.enabledLayerCount = layer ? 1u : 0u; ici.ppEnabledLayerNames = &ln; ici.enabledExtensionCount = 1; ici.ppEnabledExtensionNames = &ext;
    VkInstance inst; if (vkCreateInstance(&ici, nullptr, &inst)) return 1;
    VkDebugUtilsMessengerEXT m; ((PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(inst, "vkCreateDebugUtilsMessengerEXT"))(inst, &mi, nullptr, &m);
    uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst, &n, &pd);
    float pr = 1; VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; qi.queueCount = 1; qi.pQueuePriorities = &pr;
    const char* de = VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME;
    VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &de;
    VkDevice dev; if (vkCreateDevice(pd, &di, nullptr, &dev)) return 2;
    std::printf("layer %s: importing a pipe's fd\n", layer ? "on" : "off");
    int ends[2]; if (pipe(ends)) return 3; close(ends[1]);
    VkImportMemoryFdInfoKHR im{VK_STRUCTURE_TYPE_IMPORT_MEMORY_FD_INFO_KHR}; im.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT; im.fd = ends[0];
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &im}; ai.allocationSize = 1024; ai.memoryTypeIndex = 0;
    VkDeviceMemory mem{}; VkResult r = vkAllocateMemory(dev, &ai, nullptr, &mem);
    std::printf("  vkAllocateMemory: %d\n", r);
    close(ends[0]); vkDestroyDevice(dev, nullptr);
    ((PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(inst, "vkDestroyDebugUtilsMessengerEXT"))(inst, m, nullptr);
    vkDestroyInstance(inst, nullptr);
}
