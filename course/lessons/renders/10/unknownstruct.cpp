// Lesson 10, Step 36: a feature structure this GPU cannot know (its extension missing), chained into
// vkGetPhysicalDeviceFeatures2 anyway. The validation layer is on, with a messenger of every severity that answers
// VK_FALSE, as FRG's does; every message heard during the call is printed. Plain Vulkan, no FRG.
//   cl /nologo /std:c++20 /EHsc /W3 /I "%VULKAN_SDK%\Include" unknownstruct.cpp /link /LIBPATH:"%VULKAN_SDK%\Lib" vulkan-1.lib && unknownstruct
//   (in a Command Prompt where cl runs: a VS Developer prompt)
#include <vulkan/vulkan.h>
#include <cstdio>
#include <string_view>
#include <vector>

static bool listening = false;
static int heard = 0;

static VKAPI_ATTR VkBool32 VKAPI_CALL Heard(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                            const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!listening) return VK_FALSE;
    ++heard;
    std::printf("heard (severity 0x%x): %s\n", static_cast<unsigned>(severity), data && data->pMessage ? data->pMessage : "");
    return VK_FALSE;
}

int main()
{
    uint32_t n = 0;
    vkEnumerateInstanceLayerProperties(&n, nullptr);
    std::vector<VkLayerProperties> layers(n);
    vkEnumerateInstanceLayerProperties(&n, layers.data());
    for (const VkLayerProperties& l : layers)
        if (std::string_view(l.layerName) == "VK_LAYER_KHRONOS_validation")
            std::printf("validation layer: Vulkan %u.%u.%u\n", VK_API_VERSION_MAJOR(l.specVersion),
                        VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));

    const char* layer = "VK_LAYER_KHRONOS_validation";
    const char* extension = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    VkDebugUtilsMessengerCreateInfoEXT messenger{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    messenger.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT |
                                VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    messenger.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                            VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    messenger.pfnUserCallback = Heard;
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_4;
    VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    info.pApplicationInfo = &app;
    info.enabledLayerCount = 1;
    info.ppEnabledLayerNames = &layer;
    info.enabledExtensionCount = 1;
    info.ppEnabledExtensionNames = &extension;
    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&info, nullptr, &instance) != VK_SUCCESS) { std::puts("no instance with the validation layer"); return 1; }
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
    const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
    VkDebugUtilsMessengerEXT handle = VK_NULL_HANDLE;
    create(instance, &messenger, nullptr, &handle);

    uint32_t count = 1;
    VkPhysicalDevice gpu = VK_NULL_HANDLE;
    vkEnumeratePhysicalDevices(instance, &count, &gpu);
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(gpu, &properties);
    uint32_t e = 0;
    vkEnumerateDeviceExtensionProperties(gpu, nullptr, &e, nullptr);
    std::vector<VkExtensionProperties> extensions(e);
    vkEnumerateDeviceExtensionProperties(gpu, nullptr, &e, extensions.data());
    bool has = false;
    for (uint32_t i = 0; i < e; ++i) has |= std::string_view(extensions[i].extensionName) == "VK_HUAWEI_cluster_culling_shader";
    std::printf("GPU: %s; VK_HUAWEI_cluster_culling_shader: %s\n", properties.deviceName, has ? "yes" : "no");

    VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI huawei{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CLUSTER_CULLING_SHADER_FEATURES_HUAWEI};
    VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    features.pNext = &huawei;
    listening = true;
    vkGetPhysicalDeviceFeatures2(gpu, &features);
    listening = false;
    std::printf("vkGetPhysicalDeviceFeatures2 with its structure chained: %d message(s); clustercullingShader reads %u\n",
                heard, huawei.clustercullingShader);

    destroy(instance, handle, nullptr);
    vkDestroyInstance(instance, nullptr);
}
