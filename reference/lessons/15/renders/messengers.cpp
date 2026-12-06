// Lesson 15, Steps 11, 17 and 18: what a reported call does under a messenger that returns VK_FALSE (FRG's own, an app's)
// and one that returns VK_TRUE (the tests' StopReportedCalls). Raw Vulkan, no engine; from Lesson 15's review probe.
// (1) a null handle named, under VK_FALSE (mode 1) and VK_TRUE (mode 2); (0) vkGetBufferDeviceAddress without the usage,
// and vkEndCommandBuffer after a recorded buffer is destroyed, each under VK_FALSE and VK_TRUE. messengers.py runs all three.
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <cstdlib>
static VkBool32 gReturn = VK_FALSE;
static VKAPI_ATTR VkBool32 VKAPI_CALL cb(VkDebugUtilsMessageSeverityFlagBitsEXT s, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (!(s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    std::printf("  ERROR [%s]\n", d->pMessageIdName ? d->pMessageIdName : ""); std::fflush(stdout);
    return gReturn;
}
int main(int argc, char** argv) {
    const int mode = argc > 1 ? std::atoi(argv[1]) : 0;
    uint32_t lc = 0; vkEnumerateInstanceLayerProperties(&lc, nullptr); std::vector<VkLayerProperties> lp(lc); vkEnumerateInstanceLayerProperties(&lc, lp.data());
    for (auto& l : lp) if (!std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation"))
        std::printf("layer spec version %u.%u.%u\n", VK_API_VERSION_MAJOR(l.specVersion), VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
    const char* layer = "VK_LAYER_KHRONOS_validation"; const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ici.pApplicationInfo = &app; ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = &layer; ici.enabledExtensionCount = 1; ici.ppEnabledExtensionNames = &ext;
    VkInstance inst; if (vkCreateInstance(&ici, nullptr, &inst) != VK_SUCCESS) return 1;
    VkDebugUtilsMessengerCreateInfoEXT mci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT}; mci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT; mci.messageType = 7; mci.pfnUserCallback = cb;
    VkDebugUtilsMessengerEXT m; ((PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(inst, "vkCreateDebugUtilsMessengerEXT"))(inst, &mci, nullptr, &m);
    uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst, &n, &pd);
    float prio = 1; VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount = 1; q.pQueuePriorities = &prio;
    VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES}; f12.bufferDeviceAddress = VK_TRUE;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dci.pNext = &f12; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &q;
    VkDevice dev; if (vkCreateDevice(pd, &dci, nullptr, &dev) != VK_SUCCESS) return 1;
    if (mode == 1 || mode == 2) {
        gReturn = mode == 2 ? VK_TRUE : VK_FALSE;
        auto setName = (PFN_vkSetDebugUtilsObjectNameEXT)vkGetDeviceProcAddr(dev, "vkSetDebugUtilsObjectNameEXT");
        VkDebugUtilsObjectNameInfoEXT ni{VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT}; ni.objectType = VK_OBJECT_TYPE_BUFFER; ni.objectHandle = 0; ni.pObjectName = "nothing";
        std::printf("1. null handle named, messenger %s\n", gReturn ? "VK_TRUE" : "VK_FALSE"); std::fflush(stdout);
        setName(dev, &ni);
        std::printf("   returned: no crash\n");
        return 0;
    }
    for (VkBool32 r : {VK_FALSE, VK_TRUE}) {
        VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bci.size = 256; bci.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        VkBuffer b; vkCreateBuffer(dev, &bci, nullptr, &b);
        VkMemoryRequirements req; vkGetBufferMemoryRequirements(dev, b, &req);
        VkMemoryAllocateFlagsInfo fi{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO}; fi.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; ai.pNext = &fi; ai.allocationSize = req.size; VkDeviceMemory mem; vkAllocateMemory(dev, &ai, nullptr, &mem); vkBindBufferMemory(dev, b, mem, 0);
        VkBufferDeviceAddressInfo bai{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO}; bai.buffer = b;
        gReturn = r;
        std::printf("2. vkGetBufferDeviceAddress without SHADER_DEVICE_ADDRESS, messenger %s\n", r ? "VK_TRUE" : "VK_FALSE");
        const VkDeviceAddress a = vkGetBufferDeviceAddress(dev, &bai);
        std::printf("   returned %s\n", a ? "a number other than 0" : "0");
        gReturn = VK_FALSE;
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; VkCommandPool pool; vkCreateCommandPool(dev, &pci, nullptr, &pool);
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; cai.commandPool = pool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = 1; VkCommandBuffer c; vkAllocateCommandBuffers(dev, &cai, &c);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; vkBeginCommandBuffer(c, &bi);
        vkCmdFillBuffer(c, b, 0, VK_WHOLE_SIZE, 1u);
        vkDestroyBuffer(dev, b, nullptr);
        gReturn = r;
        std::printf("3. vkEndCommandBuffer after its buffer was destroyed, messenger %s\n", r ? "VK_TRUE" : "VK_FALSE");
        const VkResult e = vkEndCommandBuffer(c);
        std::printf("   returned %d\n", (int)e);
        gReturn = VK_FALSE;
        vkDestroyCommandPool(dev, pool, nullptr); vkFreeMemory(dev, mem, nullptr);
    }
    vkDestroyDevice(dev, nullptr);
    ((PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(inst, "vkDestroyDebugUtilsMessengerEXT"))(inst, m, nullptr); vkDestroyInstance(inst, nullptr);
}
