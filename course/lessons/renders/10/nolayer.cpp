// With the validation layer hidden, does an instance with VK_EXT_debug_utils and a messenger still come up?
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#ifndef _WIN32
#define _putenv_s(name, value) setenv(name, value, 1)
#endif
int main() {
    _putenv_s("VK_LOADER_LAYERS_DISABLE", "VK_LAYER_KHRONOS_validation");
    uint32_t n = 0; vkEnumerateInstanceExtensionProperties(nullptr, &n, nullptr);
    std::vector<VkExtensionProperties> e(n); vkEnumerateInstanceExtensionProperties(nullptr, &n, e.data());
    bool utils = false; for (auto& x : e) if (!std::strcmp(x.extensionName, VK_EXT_DEBUG_UTILS_EXTENSION_NAME)) utils = true;
    std::printf("layer hidden: %u instance extensions, VK_EXT_debug_utils %s\n", n, utils ? "listed" : "not listed");
    VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT; mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    mi.pfnUserCallback = [](VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT*, void*) -> VkBool32 { return VK_FALSE; };
    const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ci.pNext = &mi; ci.enabledExtensionCount = 1; ci.ppEnabledExtensionNames = &ext;
    VkInstance inst; VkResult r = vkCreateInstance(&ci, nullptr, &inst);
    std::printf("vkCreateInstance with the messenger chained: %d\n", r);
    auto create = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(inst, "vkCreateDebugUtilsMessengerEXT");
    VkDebugUtilsMessengerEXT m; r = create ? create(inst, &mi, nullptr, &m) : VK_ERROR_EXTENSION_NOT_PRESENT;
    std::printf("vkCreateDebugUtilsMessengerEXT: %s, %d\n", create ? "found" : "not found", r);
}
