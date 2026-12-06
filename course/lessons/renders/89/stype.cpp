// Lesson 89, Step 7: VkPhysicalDeviceMeshShaderFeaturesEXT with sType 0 in vkGetPhysicalDeviceFeatures2's chain, under the
// validation layer, the callback returning VK_TRUE as the tests' does. Prints every message and the features.
#include <vulkan/vulkan.h>
#include <cstdio>
#include <vector>
#include <string_view>
static int g_err = 0;
static VKAPI_ATTR VkBool32 VKAPI_CALL On(VkDebugUtilsMessageSeverityFlagBitsEXT s, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* d, void*)
{
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) ++g_err;
    std::printf("  message (severity %d): %s\n", int(s), d->pMessageIdName ? d->pMessageIdName : "?");
    return VK_TRUE;
}
int main()
{
    const char* layer = "VK_LAYER_KHRONOS_validation";
    const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
    mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT;
    mi.pfnUserCallback = On;
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_4;
    VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, &mi};
    ci.pApplicationInfo = &app;
    ci.enabledLayerCount = 1; ci.ppEnabledLayerNames = &layer;
    ci.enabledExtensionCount = 1; ci.ppEnabledExtensionNames = &ext;
    VkInstance inst{};
    if (vkCreateInstance(&ci, nullptr, &inst) != VK_SUCCESS) { std::printf("no instance\n"); return 1; }
    uint32_t lc = 0; vkEnumerateInstanceLayerProperties(&lc, nullptr);
    std::vector<VkLayerProperties> lp(lc); vkEnumerateInstanceLayerProperties(&lc, lp.data());
    for (auto& l : lp) if (std::string_view(l.layerName) == layer)
        std::printf("layer %u.%u.%u\n", VK_API_VERSION_MAJOR(l.specVersion), VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
    auto mk = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(inst, "vkCreateDebugUtilsMessengerEXT");
    VkDebugUtilsMessengerEXT m{}; mk(inst, &mi, nullptr, &m);
    uint32_t n = 1; VkPhysicalDevice pd{}; vkEnumeratePhysicalDevices(inst, &n, &pd);
    for (int withSType = 1; withSType >= 0; --withSType)
    {
        VkPhysicalDeviceMeshShaderFeaturesEXT f{};
        if (withSType) f.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f};
        g_err = 0;
        std::printf("sType %s:\n", withSType ? "set" : "left 0");
        vkGetPhysicalDeviceFeatures2(pd, &f2);
        std::printf("  errors %d; meshShader %u, taskShader %u\n", g_err, f.meshShader, f.taskShader);
    }
    ((PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(inst, "vkDestroyDebugUtilsMessengerEXT"))(inst, m, nullptr);
    vkDestroyInstance(inst, nullptr);
}
