// Lesson 108's measurements, in plain Vulkan with the validation layer: what an error's report carries with names and
// labels and without them, when its objects are a buffer, a command buffer, or the queue; labels ended that were never
// begun or left open; what the course's GPU offers of VK_EXT_device_fault; a name given with no type; and where the six
// commands are found.
#include <vulkan/vulkan.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{
const char* TypeName(VkObjectType t)
{
    switch (t)
    {
        case VK_OBJECT_TYPE_BUFFER: return "VkBuffer";
        case VK_OBJECT_TYPE_COMMAND_BUFFER: return "VkCommandBuffer";
        case VK_OBJECT_TYPE_QUEUE: return "VkQueue";
        case VK_OBJECT_TYPE_IMAGE: return "VkImage";
        case VK_OBJECT_TYPE_DEVICE: return "VkDevice";
        case VK_OBJECT_TYPE_FENCE: return "VkFence";
        default: return "another object";
    }
}

int g_errors = 0;

// Every error the layer reports: its id; whether its text names an object by the name given it; the command buffer's
// labels and the queue's, in the order the layer lists them (innermost first, measured), each with its colour when it
// has one; and the objects, each with its name if it has one.
int g_stop = 0;   // case 11: 1, stop a report on vkQueueSubmit; case 12: 2, stop every report
VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* d, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    ++g_errors;
    const bool stop = g_stop == 2 || (g_stop == 1 && d->pMessageIdName && std::strstr(d->pMessageIdName, "vkQueueSubmit"));
    const std::string text = d->pMessage ? d->pMessage : "";
    std::printf("    the layer: %s\n", d->pMessageIdName ? d->pMessageIdName : "?");
    std::printf("      the text names \"particles\": %s; a label: %s\n", text.find("particles") != std::string::npos ? "yes" : "no",
                text.find("upload") != std::string::npos || text.find("submit 7") != std::string::npos ? "yes" : "no");
    std::string labels;
    for (uint32_t i = 0; i < d->cmdBufLabelCount; ++i)
    {
        const float* c = d->pCmdBufLabels[i].color;
        labels += std::string(i ? ", " : "") + "\"" + d->pCmdBufLabels[i].pLabelName + "\"";
        if (c[0] != 0.0f || c[1] != 0.0f || c[2] != 0.0f || c[3] != 0.0f)
        {
            char colour[64];
            std::snprintf(colour, sizeof colour, " (colour %g, %g, %g, %g)", c[0], c[1], c[2], c[3]);
            labels += colour;
        }
    }
    std::printf("      command buffer labels: %s\n", d->cmdBufLabelCount ? labels.c_str() : "none");
    std::string queue;
    for (uint32_t i = 0; i < d->queueLabelCount; ++i)
        queue += std::string(i ? ", " : "") + "\"" + d->pQueueLabels[i].pLabelName + "\"";
    std::printf("      queue labels: %s\n", d->queueLabelCount ? queue.c_str() : "none");
    for (uint32_t i = 0; i < d->objectCount; ++i)
        std::printf("      object %u: %s, %s\n", i, TypeName(d->pObjects[i].objectType),
                    d->pObjects[i].pObjectName ? (std::string("named \"") + d->pObjects[i].pObjectName + "\"").c_str() : "no name");
    std::fflush(stdout);
    return stop ? VK_TRUE : VK_FALSE;   // cases 11 and 12
}

struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    VkCommandPool pool{};
    PFN_vkSetDebugUtilsObjectNameEXT name{};
    PFN_vkCmdBeginDebugUtilsLabelEXT begin{};
    PFN_vkCmdEndDebugUtilsLabelEXT end{};
    PFN_vkCmdInsertDebugUtilsLabelEXT insert{};
    PFN_vkQueueBeginDebugUtilsLabelEXT queueBegin{};
    PFN_vkQueueEndDebugUtilsLabelEXT queueEnd{};

    Gpu()
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = 1u;
        ici.ppEnabledLayerNames = &layer;
        ici.enabledExtensionCount = 1u;
        ici.ppEnabledExtensionNames = &ext;
        if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) std::exit(1);
        auto load = [&](const char* n) { return vkGetInstanceProcAddr(instance, n); };
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = OnMessage;
        reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(load("vkCreateDebugUtilsMessengerEXT"))(instance, &mi, nullptr, &messenger);
        name = reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(load("vkSetDebugUtilsObjectNameEXT"));
        begin = reinterpret_cast<PFN_vkCmdBeginDebugUtilsLabelEXT>(load("vkCmdBeginDebugUtilsLabelEXT"));
        end = reinterpret_cast<PFN_vkCmdEndDebugUtilsLabelEXT>(load("vkCmdEndDebugUtilsLabelEXT"));
        insert = reinterpret_cast<PFN_vkCmdInsertDebugUtilsLabelEXT>(load("vkCmdInsertDebugUtilsLabelEXT"));
        queueBegin = reinterpret_cast<PFN_vkQueueBeginDebugUtilsLabelEXT>(load("vkQueueBeginDebugUtilsLabelEXT"));
        queueEnd = reinterpret_cast<PFN_vkQueueEndDebugUtilsLabelEXT>(load("vkQueueEndDebugUtilsLabelEXT"));
        uint32_t n = 1u;
        vkEnumeratePhysicalDevices(instance, &n, &physical);
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueCount = 1u;
        qi.pQueuePriorities = &priority;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        vkCreateCommandPool(device, &pci, nullptr, &pool);
    }
    ~Gpu()
    {
        vkDeviceWaitIdle(device);
        vkDestroyCommandPool(device, pool, nullptr);
        vkDestroyDevice(device, nullptr);
        reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))(
            instance, messenger, nullptr);
        vkDestroyInstance(instance, nullptr);
    }
    VkCommandBuffer Begin()
    {
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = pool;
        cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cai.commandBufferCount = 1u;
        VkCommandBuffer cb{};
        vkAllocateCommandBuffers(device, &cai, &cb);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cb, &bi);
        return cb;
    }
    void Label(VkCommandBuffer cb, const char* text, float r = 0.0f, float g = 0.0f, float b = 0.0f, float a = 0.0f) const
    {
        VkDebugUtilsLabelEXT l{VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT};
        l.pLabelName = text;
        l.color[0] = r;
        l.color[1] = g;
        l.color[2] = b;
        l.color[3] = a;
        begin(cb, &l);
    }
    VkResult Name(VkObjectType type, uint64_t handle, const char* text) const
    {
        VkDebugUtilsObjectNameInfoEXT ni{VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT};
        ni.objectType = type;
        ni.objectHandle = handle;
        ni.pObjectName = text;
        return name(device, &ni);
    }
};

VkBuffer MakeBuffer(const Gpu& g, VkDeviceMemory& memory)
{
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = 256u;
    bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VkBuffer b{};
    vkCreateBuffer(g.device, &bi, nullptr, &b);
    VkMemoryRequirements r;
    vkGetBufferMemoryRequirements(g.device, b, &r);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = r.size;
    uint32_t type = 0u;
    while (!((r.memoryTypeBits >> type) & 1u)) ++type;
    ai.memoryTypeIndex = type;
    vkAllocateMemory(g.device, &ai, nullptr, &memory);
    vkBindBufferMemory(g.device, b, memory, 0u);
    return b;
}
} // namespace

int main()
{
    Gpu gpu;
    VkDeviceMemory memory{};
    const VkBuffer buffer = MakeBuffer(gpu, memory);

    std::printf("1. A fill at offset 2, which must be a multiple of 4: no names, no labels\n");
    {
        VkCommandBuffer cb = gpu.Begin();
        vkCmdFillBuffer(cb, buffer, 2u, 16u, 0u);
        vkEndCommandBuffer(cb);
    }
    std::printf("2. The same, the buffer named \"particles\", the command buffer \"frame 12\",\n"
                "   inside the labels \"frame\" and \"upload\"\n");
    {
        gpu.Name(VK_OBJECT_TYPE_BUFFER, uint64_t(buffer), "particles");
        VkCommandBuffer cb = gpu.Begin();
        gpu.Name(VK_OBJECT_TYPE_COMMAND_BUFFER, uint64_t(reinterpret_cast<uintptr_t>(cb)), "frame 12");
        gpu.Label(cb, "frame");
        gpu.Label(cb, "upload");
        vkCmdFillBuffer(cb, buffer, 2u, 16u, 0u);
        gpu.end(cb);
        gpu.end(cb);
        vkEndCommandBuffer(cb);
    }
    std::printf("3. A one-time-submit command buffer submitted twice, the queue inside the label\n"
                "   \"submit 7\"\n");
    {
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = gpu.pool;
        cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cai.commandBufferCount = 1u;
        VkCommandBuffer cb{};
        vkAllocateCommandBuffers(gpu.device, &cai, &cb);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vkBeginCommandBuffer(cb, &bi);
        vkCmdFillBuffer(cb, buffer, 0u, 16u, 0u);
        vkEndCommandBuffer(cb);
        VkDebugUtilsLabelEXT ql{VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT};
        ql.pLabelName = "submit 7";
        gpu.queueBegin(gpu.queue, &ql);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u;
        si.pCommandBuffers = &cb;
        vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(gpu.queue);
        vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(gpu.queue);
        gpu.queueEnd(gpu.queue);
    }
    std::printf("4. A dispatch with no pipeline bound, in the command buffer \"frame 12\", inside\n"
                "   \"frame\" (a colour) and \"upload\", after the point label \"here\"\n");
    {
        VkCommandBuffer cb = gpu.Begin();
        gpu.Name(VK_OBJECT_TYPE_COMMAND_BUFFER, uint64_t(reinterpret_cast<uintptr_t>(cb)), "frame 12");
        gpu.Label(cb, "frame", 1.0f, 0.5f, 0.0f, 1.0f);
        gpu.Label(cb, "upload");
        VkDebugUtilsLabelEXT point{VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT};
        point.pLabelName = "here";
        gpu.insert(cb, &point);
        vkCmdDispatch(cb, 1u, 1u, 1u);
        gpu.end(cb);
        gpu.end(cb);
        vkEndCommandBuffer(cb);
    }
    std::printf("5. A submit with a fence that is already signalled, the queue inside the label\n"
                "   \"submit 7\"; then the same after that label is ended\n");
    {
        // Each fence is submitted once only: a second submit of the same signalled fence ended the process
        // (std::future_error, "Promise already satisfied"), the first time this was run, on an earlier lavapipe.
        // Case 13 does it again on the lavapipe of the day.
        VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        VkFence fences[2]{};
        vkCreateFence(gpu.device, &fci, nullptr, &fences[0]);
        vkCreateFence(gpu.device, &fci, nullptr, &fences[1]);
        VkDebugUtilsLabelEXT ql{VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT};
        ql.pLabelName = "submit 7";
        gpu.queueBegin(gpu.queue, &ql);
        const VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        std::printf("  inside \"submit 7\"\n");
        std::fflush(stdout);
        vkQueueSubmit(gpu.queue, 1u, &si, fences[0]);
        vkQueueWaitIdle(gpu.queue);
        gpu.queueEnd(gpu.queue);
        std::printf("  after it ended\n");
        std::fflush(stdout);
        vkQueueSubmit(gpu.queue, 1u, &si, fences[1]);
        vkQueueWaitIdle(gpu.queue);
        vkDestroyFence(gpu.device, fences[0], nullptr);
        vkDestroyFence(gpu.device, fences[1], nullptr);
    }
    std::printf("6. A label ended that was never begun: recorded, then submitted\n");
    {
        const int before = g_errors;
        VkCommandBuffer cb = gpu.Begin();
        gpu.end(cb);
        vkEndCommandBuffer(cb);
        std::printf("  recorded\n");
        if (g_errors == before) std::printf("    the layer: nothing\n");
        const int recorded = g_errors;
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u;
        si.pCommandBuffers = &cb;
        std::printf("  submitted\n");
        std::fflush(stdout);
        vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(gpu.queue);
        if (g_errors == recorded) std::printf("    the layer: nothing\n");
    }
    std::printf("7. A label begun and never ended: recorded, then submitted\n");
    {
        const int before = g_errors;
        VkCommandBuffer cb = gpu.Begin();
        gpu.Label(cb, "left open");
        vkEndCommandBuffer(cb);
        std::printf("  recorded\n");
        if (g_errors == before) std::printf("    the layer: nothing\n");
        const int recorded = g_errors;
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u;
        si.pCommandBuffers = &cb;
        std::printf("  submitted\n");
        std::fflush(stdout);
        vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(gpu.queue);
        if (g_errors == recorded) std::printf("    the layer: nothing\n");
    }
    std::printf("8. What the course's GPU offers of VK_EXT_device_fault\n");
    {
        uint32_t n = 0u;
        vkEnumerateDeviceExtensionProperties(gpu.physical, nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> ext(n);
        vkEnumerateDeviceExtensionProperties(gpu.physical, nullptr, &n, ext.data());
        bool has = false;
        for (const VkExtensionProperties& e : ext) has = has || std::strcmp(e.extensionName, VK_EXT_DEVICE_FAULT_EXTENSION_NAME) == 0;
        std::printf("    the extension: %s\n", has ? "offered" : "not offered");
    }
    std::printf("9. The buffer named again, with VK_OBJECT_TYPE_UNKNOWN as its type\n");
    {
        const int before = g_errors;
        const VkResult r = gpu.Name(VK_OBJECT_TYPE_UNKNOWN, uint64_t(buffer), "particles");
        if (g_errors == before) std::printf("    the layer: nothing\n");
        std::printf("    vkSetDebugUtilsObjectNameEXT returned %s\n", r == VK_SUCCESS ? "VK_SUCCESS" : "an error");
    }
    std::printf("10. The six commands, from vkGetInstanceProcAddr, on instances made with and without\n"
                "    VK_EXT_debug_utils; and vkSetDebugUtilsObjectNameEXT from vkGetDeviceProcAddr\n");
    {
        const char* six[6] = {"vkSetDebugUtilsObjectNameEXT", "vkCmdBeginDebugUtilsLabelEXT", "vkCmdEndDebugUtilsLabelEXT",
                              "vkCmdInsertDebugUtilsLabelEXT", "vkQueueBeginDebugUtilsLabelEXT", "vkQueueEndDebugUtilsLabelEXT"};
        auto found = [&](VkInstance instance) {
            int n = 0;
            for (const char* name : six) n += vkGetInstanceProcAddr(instance, name) ? 1 : 0;
            return n;
        };
        std::printf("    with the extension and the layer: %d of 6 found\n", found(gpu.instance));
        for (int k = 0; k < 3; ++k)   // without the extension, with the layer and without; the extension without the layer
        {
            const bool layered = k == 0, extended = k == 2;
            VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
            app.apiVersion = VK_API_VERSION_1_3;
            const char* layer = "VK_LAYER_KHRONOS_validation";
            const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
            VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
            ici.pApplicationInfo = &app;
            ici.enabledLayerCount = layered ? 1u : 0u;
            ici.ppEnabledLayerNames = &layer;
            ici.enabledExtensionCount = extended ? 1u : 0u;
            ici.ppEnabledExtensionNames = &ext;
            const char* what = k == 0 ? "without the extension, with the layer"
                             : k == 1 ? "without the extension, without the layer"
                                      : "with the extension, without the layer";
            VkInstance other{};
            if (vkCreateInstance(&ici, nullptr, &other) != VK_SUCCESS)
            {
                std::printf("    %s: the instance could not be made\n", what);
                continue;
            }
            std::printf("    %s: %d of 6 found\n", what, found(other));
            vkDestroyInstance(other, nullptr);
        }
        std::printf("    vkGetDeviceProcAddr, vkSetDebugUtilsObjectNameEXT: %s\n",
                    vkGetDeviceProcAddr(gpu.device, "vkSetDebugUtilsObjectNameEXT") ? "found" : "not found");
    }
    std::printf("11. Case 5's submit three times with one signalled fence, the messenger returning\n"
                "    VK_TRUE for a report on vkQueueSubmit\n");
    {
        g_stop = 1;
        VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        VkFence fence{};
        vkCreateFence(gpu.device, &fci, nullptr, &fence);
        const VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        for (int k = 1; k <= 3; ++k)
        {
            const VkResult r = vkQueueSubmit(gpu.queue, 1u, &si, fence);
            std::printf("    submit %d returned %s\n", k,
                        r == VK_ERROR_VALIDATION_FAILED_EXT ? "VK_ERROR_VALIDATION_FAILED_EXT" : r == VK_SUCCESS ? "VK_SUCCESS" : "another result");
            std::fflush(stdout);
        }
        vkQueueWaitIdle(gpu.queue);
        vkDestroyFence(gpu.device, fence, nullptr);
        g_stop = 0;
        std::printf("    the program went on\n");
    }
    std::printf("12. Case 1's fill, 0xFFFFFFFF at offset 2 of a buffer of zeros, recorded and\n"
                "    submitted, the messenger returning VK_FALSE, then VK_TRUE, for every report;\n"
                "    bytes 0 to 19 read back\n");
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = 256u;
        bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        VkBuffer b{};
        vkCreateBuffer(gpu.device, &bi, nullptr, &b);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(gpu.device, b, &r);
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(gpu.physical, &mp);
        const VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        uint32_t type = 0u;
        while (!(((r.memoryTypeBits >> type) & 1u) && (mp.memoryTypes[type].propertyFlags & want) == want)) ++type;
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = type;
        VkDeviceMemory m{};
        vkAllocateMemory(gpu.device, &ai, nullptr, &m);
        vkBindBufferMemory(gpu.device, b, m, 0u);
        unsigned char* bytes = nullptr;
        vkMapMemory(gpu.device, m, 0u, VK_WHOLE_SIZE, 0u, reinterpret_cast<void**>(&bytes));
        for (int mode = 0; mode < 2; ++mode)
        {
            std::memset(bytes, 0, 256u);
            g_stop = mode == 0 ? 0 : 2;
            std::printf("  the messenger returning %s\n", mode == 0 ? "VK_FALSE" : "VK_TRUE");
            std::fflush(stdout);
            VkCommandBuffer cb = gpu.Begin();
            vkCmdFillBuffer(cb, b, 2u, 16u, 0xFFFFFFFFu);
            vkEndCommandBuffer(cb);
            g_stop = 0;
            VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
            si.commandBufferCount = 1u;
            si.pCommandBuffers = &cb;
            vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
            vkQueueWaitIdle(gpu.queue);
            std::printf("    bytes 0 to 19:");
            for (int i = 0; i < 20; ++i) std::printf(" %02x", bytes[i]);
            std::printf("\n");
            vkFreeCommandBuffers(gpu.device, gpu.pool, 1u, &cb);
        }
        vkUnmapMemory(gpu.device, m);
        vkDestroyBuffer(gpu.device, b, nullptr);
        vkFreeMemory(gpu.device, m, nullptr);
    }
    std::printf("13. Case 5's submit twice with one signalled fence, the messenger returning\n"
                "    VK_FALSE, so the layer lets both reach the driver\n");
    {
        VkPhysicalDeviceProperties pp;
        vkGetPhysicalDeviceProperties(gpu.physical, &pp);
        std::printf("    the driver: %s, Vulkan %u.%u.%u\n", pp.deviceName, VK_API_VERSION_MAJOR(pp.apiVersion),
                    VK_API_VERSION_MINOR(pp.apiVersion), VK_API_VERSION_PATCH(pp.apiVersion));
        VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        VkFence fence{};
        vkCreateFence(gpu.device, &fci, nullptr, &fence);
        const VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        for (int k = 1; k <= 2; ++k)
        {
            const VkResult r = vkQueueSubmit(gpu.queue, 1u, &si, fence);
            std::printf("    submit %d returned %s\n", k,
                        r == VK_ERROR_VALIDATION_FAILED_EXT ? "VK_ERROR_VALIDATION_FAILED_EXT" : r == VK_SUCCESS ? "VK_SUCCESS" : "another result");
            std::fflush(stdout);
            vkQueueWaitIdle(gpu.queue);
        }
        vkDestroyFence(gpu.device, fence, nullptr);
        std::printf("    the program went on\n");
    }
    vkDestroyBuffer(gpu.device, buffer, nullptr);
    vkFreeMemory(gpu.device, memory, nullptr);
    return 0;
}
