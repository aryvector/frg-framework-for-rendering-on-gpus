// Lesson 47, Step 7: vkCreatePipelineCache with EXTERNALLY_SYNCHRONIZED on a device without pipelineCreationCacheControl,
// under the validation layer, once with a messenger that returns VK_FALSE (as FRG's own does: the call goes on) and once
// with one that returns VK_TRUE (as the tests' StopReportedCalls does: the layer skips the call). Plain Vulkan, no FRG.
//   python messenger47.py > messenger47.out
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static VkBool32 g_answer = VK_FALSE;
static std::vector<std::string> g_seen;

static VkBool32 VKAPI_CALL Callback(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
                                    const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    g_seen.push_back(data->pMessageIdName ? data->pMessageIdName : "(no id)");
    return g_answer;
}

static const char* Name(VkResult r)
{
    switch (r)
    {
    case VK_SUCCESS: return "VK_SUCCESS";
    case VK_ERROR_VALIDATION_FAILED_EXT: return "VK_ERROR_VALIDATION_FAILED";
    default: return "another result";
    }
}

int main()
{
    uint32_t n = 0;
    vkEnumerateInstanceLayerProperties(&n, nullptr);
    std::vector<VkLayerProperties> layers(n);
    vkEnumerateInstanceLayerProperties(&n, layers.data());
    for (const auto& l : layers)
        if (std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation") == 0)
            std::printf("layer VK_LAYER_KHRONOS_validation %u.%u.%u\n", VK_API_VERSION_MAJOR(l.specVersion),
                        VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));

    for (VkBool32 answer : {VK_FALSE, VK_TRUE})
    {
        g_answer = answer;
        g_seen.clear();
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = 1;
        ici.ppEnabledLayerNames = &layer;
        ici.enabledExtensionCount = 1;
        ici.ppEnabledExtensionNames = &ext;
        VkInstance instance = VK_NULL_HANDLE;
        if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) { std::printf("no instance\n"); return 1; }
        auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
        auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = Callback;
        VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
        create(instance, &mi, nullptr, &messenger);

        uint32_t count = 1;
        VkPhysicalDevice gpu = VK_NULL_HANDLE;
        vkEnumeratePhysicalDevices(instance, &count, &gpu);
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueCount = 1;
        qi.pQueuePriorities = &priority;
        VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};   // no features: pipelineCreationCacheControl off
        dci.queueCreateInfoCount = 1;
        dci.pQueueCreateInfos = &qi;
        VkDevice device = VK_NULL_HANDLE;
        if (vkCreateDevice(gpu, &dci, nullptr, &device) != VK_SUCCESS) { std::printf("no device\n"); return 1; }

        VkPipelineCacheCreateInfo info{VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};
        info.flags = VK_PIPELINE_CACHE_CREATE_EXTERNALLY_SYNCHRONIZED_BIT;
        VkPipelineCache cache = VK_NULL_HANDLE;
        const VkResult r = vkCreatePipelineCache(device, &info, nullptr, &cache);
        std::printf("messenger returns %s: result %s, cache %s\n", answer ? "VK_TRUE " : "VK_FALSE", Name(r),
                    cache != VK_NULL_HANDLE ? "made" : "not made");
        for (const auto& s : g_seen) std::printf("  reported: %s\n", s.c_str());
        if (cache != VK_NULL_HANDLE) vkDestroyPipelineCache(device, cache, nullptr);
        vkDestroyDevice(device, nullptr);
        destroy(instance, messenger, nullptr);
        vkDestroyInstance(instance, nullptr);
    }
}
