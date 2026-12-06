// Review probe for Lesson 108: every severity and type the layer sends, for (a) an end with none open,
// (b) a label left open, (c) a region begun in one command buffer and ended in the next, submitted in order,
// (d) the 02590 text for a name given as VK_OBJECT_TYPE_UNKNOWN. Messenger returns VK_FALSE.
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>

static VKAPI_ATTR VkBool32 VKAPI_CALL On(VkDebugUtilsMessageSeverityFlagBitsEXT s, VkDebugUtilsMessageTypeFlagsEXT t,
                                         const VkDebugUtilsMessengerCallbackDataEXT* d, void*)
{
    if (d->pMessageIdName && std::strstr(d->pMessageIdName, "Loader")) return VK_FALSE;
    std::printf("    [sev 0x%x type 0x%x] %s | %.160s\n", unsigned(s), unsigned(t), d->pMessageIdName ? d->pMessageIdName : "?",
                d->pMessage ? d->pMessage : "");
    return VK_FALSE;
}

int main()
{
    uint32_t n = 0;
    vkEnumerateInstanceLayerProperties(&n, nullptr);
    VkLayerProperties lp[64];
    if (n > 64) n = 64;
    vkEnumerateInstanceLayerProperties(&n, lp);
    for (uint32_t i = 0; i < n; ++i)
        if (!std::strcmp(lp[i].layerName, "VK_LAYER_KHRONOS_validation"))
            std::printf("layer %s spec %u.%u.%u\n", lp[i].layerName, VK_API_VERSION_MAJOR(lp[i].specVersion),
                        VK_API_VERSION_MINOR(lp[i].specVersion), VK_API_VERSION_PATCH(lp[i].specVersion));
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    const char* layer = "VK_LAYER_KHRONOS_validation";
    const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    ici.enabledLayerCount = 1;
    ici.ppEnabledLayerNames = &layer;
    ici.enabledExtensionCount = 1;
    ici.ppEnabledExtensionNames = &ext;
    VkInstance inst{};
    if (vkCreateInstance(&ici, nullptr, &inst) != VK_SUCCESS) { std::puts("no instance"); return 1; }
    auto gip = [&](const char* s) { return vkGetInstanceProcAddr(inst, s); };
    VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    mi.messageSeverity = 0x1111;
    mi.messageType = 0x7;
    mi.pfnUserCallback = On;
    VkDebugUtilsMessengerEXT m{};
    reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(gip("vkCreateDebugUtilsMessengerEXT"))(inst, &mi, nullptr, &m);
    auto begin = reinterpret_cast<PFN_vkCmdBeginDebugUtilsLabelEXT>(gip("vkCmdBeginDebugUtilsLabelEXT"));
    auto end = reinterpret_cast<PFN_vkCmdEndDebugUtilsLabelEXT>(gip("vkCmdEndDebugUtilsLabelEXT"));
    auto setName = reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(gip("vkSetDebugUtilsObjectNameEXT"));
    VkPhysicalDevice pd{};
    n = 1;
    vkEnumeratePhysicalDevices(inst, &n, &pd);
    float pr = 1.0f;
    VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qi.queueCount = 1;
    qi.pQueuePriorities = &pr;
    VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    di.queueCreateInfoCount = 1;
    di.pQueueCreateInfos = &qi;
    VkDevice dev{};
    if (vkCreateDevice(pd, &di, nullptr, &dev) != VK_SUCCESS) return 1;
    VkQueue q{};
    vkGetDeviceQueue(dev, 0, 0, &q);
    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    VkCommandPool pool{};
    vkCreateCommandPool(dev, &pci, nullptr, &pool);
    auto cb = [&]() {
        VkCommandBufferAllocateInfo a{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        a.commandPool = pool;
        a.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        a.commandBufferCount = 1;
        VkCommandBuffer c{};
        vkAllocateCommandBuffers(dev, &a, &c);
        VkCommandBufferBeginInfo b{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(c, &b);
        return c;
    };
    auto submit = [&](VkCommandBuffer c) {
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1;
        si.pCommandBuffers = &c;
        vkQueueSubmit(q, 1, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(q);
    };
    VkDebugUtilsLabelEXT l{VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT};
    l.pLabelName = "x";

    std::puts("(a) end with none open: recording");
    VkCommandBuffer a = cb();
    end(a);
    vkEndCommandBuffer(a);
    std::puts("(a) submitting");
    submit(a);
    std::puts("(b) label left open: recording");
    VkCommandBuffer b = cb();
    begin(b, &l);
    vkEndCommandBuffer(b);
    std::puts("(b) submitting");
    submit(b);
    std::puts("(b2) a fresh queue state? end in a new command buffer after (b), submitted");
    VkCommandBuffer b2 = cb();
    end(b2);
    vkEndCommandBuffer(b2);
    submit(b2);
    std::puts("(c) begin in one command buffer, end in the next, each submitted in order");
    VkCommandBuffer c1 = cb();
    begin(c1, &l);
    vkEndCommandBuffer(c1);
    submit(c1);
    VkCommandBuffer c2 = cb();
    end(c2);
    vkEndCommandBuffer(c2);
    submit(c2);
    std::puts("(d) a name with VK_OBJECT_TYPE_UNKNOWN");
    VkDebugUtilsObjectNameInfoEXT ni{VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT};
    ni.objectType = VK_OBJECT_TYPE_UNKNOWN;
    ni.objectHandle = uint64_t(pool);
    ni.pObjectName = "p";
    std::printf("    returned %d\n", int(setName(dev, &ni)));
    std::puts("(e) end of program");
    vkDestroyCommandPool(dev, pool, nullptr);
    vkDestroyDevice(dev, nullptr);
    reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(gip("vkDestroyDebugUtilsMessengerEXT"))(inst, m, nullptr);
    vkDestroyInstance(inst, nullptr);
    return 0;
}
