// Lesson 15 (22 November): raw Vulkan, no engine, the validation layer the loader finds (its version printed).
//   1. A buffer named "named-probe", made without TRANSFER_DST, then filled: a message whose text names the buffer.
//      Printed: the message ID, the text (first 300 characters) and each of the report's objects with its pObjectName.
//   2. Two copies the layer must report: into a buffer made without TRANSFER_DST, from one made without TRANSFER_SRC.
//   3. vkQueueSubmit2 with a fence that is already signalled (VUID-vkQueueSubmit2-fence-04894), once with a messenger
//      that returns VK_FALSE (FRG's own does), once with one that returns VK_TRUE (the tests' does): what it returns.
//   4. (27 November) named-probe filled at offset 2, which must be a multiple of 4: a message whose text names no object,
//      and the report's objects with their names.
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstring>
#include <vector>
static VkBool32 gReturn = VK_FALSE;
static VKAPI_ATTR VkBool32 VKAPI_CALL cb(VkDebugUtilsMessageSeverityFlagBitsEXT s, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (!(s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    std::printf("ERROR [%s]: %.300s\n", d->pMessageIdName ? d->pMessageIdName : "", d->pMessage);
    for (uint32_t i = 0; i < d->objectCount; ++i)
        std::printf("  pObjects[%u]: type %d, pObjectName %s\n", i, (int)d->pObjects[i].objectType, d->pObjects[i].pObjectName ? d->pObjects[i].pObjectName : "(none)");
    return gReturn;
}
int main() {
    uint32_t lc = 0; vkEnumerateInstanceLayerProperties(&lc, nullptr); std::vector<VkLayerProperties> lp(lc); vkEnumerateInstanceLayerProperties(&lc, lp.data());
    for (auto& l : lp) if (!std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation"))
        std::printf("layer %s, spec version %u.%u.%u\n", l.layerName, VK_API_VERSION_MAJOR(l.specVersion), VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
    const char* layer = "VK_LAYER_KHRONOS_validation"; const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ici.pApplicationInfo = &app; ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = &layer; ici.enabledExtensionCount = 1; ici.ppEnabledExtensionNames = &ext;
    VkInstance inst; if (vkCreateInstance(&ici, nullptr, &inst) != VK_SUCCESS) { std::printf("no instance\n"); return 1; }
    VkDebugUtilsMessengerCreateInfoEXT mci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT}; mci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT; mci.messageType = 7; mci.pfnUserCallback = cb;
    VkDebugUtilsMessengerEXT m; ((PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(inst, "vkCreateDebugUtilsMessengerEXT"))(inst, &mci, nullptr, &m);
    uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst, &n, &pd);
    VkPhysicalDeviceProperties props; vkGetPhysicalDeviceProperties(pd, &props);
    std::printf("device %s, Vulkan %u.%u.%u\n", props.deviceName, VK_API_VERSION_MAJOR(props.apiVersion), VK_API_VERSION_MINOR(props.apiVersion), VK_API_VERSION_PATCH(props.apiVersion));
    float prio = 1; VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount = 1; q.pQueuePriorities = &prio;
    VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES}; f13.synchronization2 = VK_TRUE;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dci.pNext = &f13; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &q;
    VkDevice dev; if (vkCreateDevice(pd, &dci, nullptr, &dev) != VK_SUCCESS) { std::printf("no device\n"); return 1; }
    // 1.
    VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bci.size = 64; bci.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    VkBuffer b; vkCreateBuffer(dev, &bci, nullptr, &b);
    auto setName = (PFN_vkSetDebugUtilsObjectNameEXT)vkGetDeviceProcAddr(dev, "vkSetDebugUtilsObjectNameEXT");
    VkDebugUtilsObjectNameInfoEXT ni{VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT}; ni.objectType = VK_OBJECT_TYPE_BUFFER; ni.objectHandle = (uint64_t)b; ni.pObjectName = "named-probe";
    if (setName) setName(dev, &ni);
    VkMemoryRequirements req; vkGetBufferMemoryRequirements(dev, b, &req);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; ai.allocationSize = req.size; VkDeviceMemory mem; vkAllocateMemory(dev, &ai, nullptr, &mem); vkBindBufferMemory(dev, b, mem, 0);
    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; VkCommandPool pool; vkCreateCommandPool(dev, &pci, nullptr, &pool);
    VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; cai.commandPool = pool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = 1; VkCommandBuffer c; vkAllocateCommandBuffers(dev, &cai, &c);
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; vkBeginCommandBuffer(c, &bi);
    std::printf("1. vkCmdFillBuffer into a buffer named named-probe, made without TRANSFER_DST:\n");
    vkCmdFillBuffer(c, b, 0, 4, 0);
    bci.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT; VkBuffer storageOnly; vkCreateBuffer(dev, &bci, nullptr, &storageOnly);
    bci.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;   VkBuffer dstOnly;     vkCreateBuffer(dev, &bci, nullptr, &dstOnly);
    ai.allocationSize = 256; VkDeviceMemory mem2; vkAllocateMemory(dev, &ai, nullptr, &mem2);   // separate ranges: no overlap report
    vkBindBufferMemory(dev, storageOnly, mem2, 0); vkBindBufferMemory(dev, dstOnly, mem2, 64);
    const VkBufferCopy region{0, 0, 16};
    std::printf("2a. vkCmdCopyBuffer from named-probe (TRANSFER_SRC) into a STORAGE_BUFFER-only buffer:\n");
    vkCmdCopyBuffer(c, b, storageOnly, 1, &region);
    std::printf("2b. vkCmdCopyBuffer from a TRANSFER_DST-only buffer into another TRANSFER_DST-only buffer:\n");
    VkBuffer dstOnly2; vkCreateBuffer(dev, &bci, nullptr, &dstOnly2); vkBindBufferMemory(dev, dstOnly2, mem2, 128);
    vkCmdCopyBuffer(c, dstOnly, dstOnly2, 1, &region);
    vkEndCommandBuffer(c);
    // 2.
    VkQueue queue; vkGetDeviceQueue(dev, 0, 0, &queue);
    VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    VkSubmitInfo2 si{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
    for (VkBool32 r : {VK_FALSE, VK_TRUE}) {
        gReturn = r;
        VkFence fence; vkCreateFence(dev, &fci, nullptr, &fence);
        std::printf("3. vkQueueSubmit2 with a signalled fence, the messenger returning %s:\n", r ? "VK_TRUE" : "VK_FALSE");
        const VkResult res = vkQueueSubmit2(queue, 1, &si, fence);
        std::printf("   vkQueueSubmit2 returned %d%s\n", (int)res, res == VK_ERROR_VALIDATION_FAILED_EXT ? " (VK_ERROR_VALIDATION_FAILED_EXT)" : res == VK_SUCCESS ? " (VK_SUCCESS)" : "");
        gReturn = VK_FALSE;
        vkQueueWaitIdle(queue);
        vkDestroyFence(dev, fence, nullptr);
    }
    VkCommandBuffer c2; vkAllocateCommandBuffers(dev, &cai, &c2); vkBeginCommandBuffer(c2, &bi);
    std::printf("4. vkCmdFillBuffer at offset 2 into named-probe:\n");
    vkCmdFillBuffer(c2, b, 2, 4, 0);
    vkEndCommandBuffer(c2);
    vkDestroyCommandPool(dev, pool, nullptr); vkDestroyBuffer(dev, b, nullptr); vkDestroyBuffer(dev, storageOnly, nullptr); vkDestroyBuffer(dev, dstOnly, nullptr); vkDestroyBuffer(dev, dstOnly2, nullptr); vkFreeMemory(dev, mem, nullptr); vkFreeMemory(dev, mem2, nullptr); vkDestroyDevice(dev, nullptr);
    ((PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(inst, "vkDestroyDebugUtilsMessengerEXT"))(inst, m, nullptr); vkDestroyInstance(inst, nullptr);
}
