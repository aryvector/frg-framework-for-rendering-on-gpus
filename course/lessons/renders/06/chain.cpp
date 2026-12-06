// Lesson 06, Step 6: what layer 1.4.357 reports for (A) VkPhysicalDeviceVulkan13Features chained by an app that asked for
// Vulkan 1.2 (on a newer GPU), (B) VkPhysicalDeviceVulkan13Features and VkPhysicalDeviceMaintenance4Features in one
// chain, (C) VkPhysicalDeviceVulkan13Features alone. Its messenger prints warnings and errors and returns VK_FALSE, as
// FRG's own does: the call goes on to the driver. Built and run by make.py.
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstring>

static VKAPI_ATTR VkBool32 VKAPI_CALL Cb(VkDebugUtilsMessageSeverityFlagBitsEXT sev, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
        std::printf("  [%s] %s\n", d->pMessageIdName ? d->pMessageIdName : "-", d->pMessage);
    return VK_FALSE;
}

static void Run(const char* label, uint32_t api, bool maint4) {
    std::printf("%s\n", label);
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = api;
    const char* layer = "VK_LAYER_KHRONOS_validation";
    const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    VkDebugUtilsMessengerCreateInfoEXT m{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    m.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    m.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    m.pfnUserCallback = Cb;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, &m};
    ici.pApplicationInfo = &app;
    ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = &layer;
    ici.enabledExtensionCount = 1; ici.ppEnabledExtensionNames = &ext;
    VkInstance inst;
    if (vkCreateInstance(&ici, nullptr, &inst) != VK_SUCCESS) { std::printf("  no instance\n"); return; }
    // The one in pNext above covers only vkCreateInstance and vkDestroyInstance; this one covers vkCreateDevice.
    auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(inst, "vkCreateDebugUtilsMessengerEXT"));
    auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(inst, "vkDestroyDebugUtilsMessengerEXT"));
    VkDebugUtilsMessengerEXT messenger;
    if (create(inst, &m, nullptr, &messenger) != VK_SUCCESS) { std::printf("  no messenger\n"); return; }
    uint32_t n = 1; VkPhysicalDevice pd;
    vkEnumeratePhysicalDevices(inst, &n, &pd);
    VkPhysicalDeviceProperties props; vkGetPhysicalDeviceProperties(pd, &props);
    std::printf("  device %s, Vulkan %u.%u.%u\n", props.deviceName, VK_API_VERSION_MAJOR(props.apiVersion),
                VK_API_VERSION_MINOR(props.apiVersion), VK_API_VERSION_PATCH(props.apiVersion));
    float prio = 1.0f;
    VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    q.queueFamilyIndex = 0; q.queueCount = 1; q.pQueuePriorities = &prio;
    VkPhysicalDeviceMaintenance4Features m4{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_4_FEATURES};
    m4.maintenance4 = VK_TRUE;
    VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, maint4 ? &m4 : nullptr};
    v13.dynamicRendering = VK_TRUE;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &v13};
    dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &q;
    VkDevice dev;
    VkResult r = vkCreateDevice(pd, &dci, nullptr, &dev);
    std::printf("  vkCreateDevice: %d\n", int(r));
    if (r == VK_SUCCESS) vkDestroyDevice(dev, nullptr);
    destroy(inst, messenger, nullptr);
    vkDestroyInstance(inst, nullptr);
}

int main() {
    uint32_t nl = 0; vkEnumerateInstanceLayerProperties(&nl, nullptr);
    VkLayerProperties layers[64]; if (nl > 64) nl = 64; vkEnumerateInstanceLayerProperties(&nl, layers);
    for (uint32_t i = 0; i < nl; ++i)
        if (std::strcmp(layers[i].layerName, "VK_LAYER_KHRONOS_validation") == 0)
            std::printf("layer %s, spec %u.%u.%u\n", layers[i].layerName, VK_API_VERSION_MAJOR(layers[i].specVersion),
                        VK_API_VERSION_MINOR(layers[i].specVersion), VK_API_VERSION_PATCH(layers[i].specVersion));
    std::printf("headers VK_HEADER_VERSION %d\n", VK_HEADER_VERSION);
    Run("A: apiVersion 1.2, VkPhysicalDeviceVulkan13Features chained", VK_API_VERSION_1_2, false);
    Run("B: apiVersion 1.3, VkPhysicalDeviceVulkan13Features and VkPhysicalDeviceMaintenance4Features", VK_API_VERSION_1_3, true);
    Run("C: apiVersion 1.3, VkPhysicalDeviceVulkan13Features alone (control)", VK_API_VERSION_1_3, false);
}
