// Lesson 52's measurements, in plain Vulkan: what the device in this world says, and what Vulkan says when a test does
// not ask. Run by make.py once per world (the world is the environment: FRG_PRETEND and the layers).
#include <vulkan/vulkan.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{
int gErrors = 0;
bool gStop = false;   // "stop": return VK_TRUE, as the tests' messenger does (frg/tests/GpuDevice.hpp): the layer skips the call
VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
    {
        ++gErrors;
        std::printf("  validation: %s\n", data->pMessageIdName ? data->pMessageIdName : "?");
    }
    return gStop ? VK_TRUE : VK_FALSE;
}
} // namespace

int main(int argc, char** argv)
{
    const bool validation = argc > 1 && std::strcmp(argv[1], "validation") == 0;
    gStop = argc > 2 && std::strcmp(argv[2], "stop") == 0;
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkDebugUtilsMessengerCreateInfoEXT messenger{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    messenger.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    messenger.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    messenger.pfnUserCallback = OnMessage;
    const char* layer = "VK_LAYER_KHRONOS_validation";
    const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ci.pApplicationInfo = &app;
    if (validation)
    {
        ci.enabledLayerCount = 1u;
        ci.ppEnabledLayerNames = &layer;
        ci.enabledExtensionCount = 1u;
        ci.ppEnabledExtensionNames = &ext;
    }
    // Which validation layer the loader finds here: its version, as its manifest gives it.
    uint32_t layers = 0u;
    vkEnumerateInstanceLayerProperties(&layers, nullptr);
    std::vector<VkLayerProperties> all(layers);
    vkEnumerateInstanceLayerProperties(&layers, all.data());
    for (const VkLayerProperties& l : all)
        if (std::strcmp(l.layerName, layer) == 0)
            std::printf("  %s %u.%u.%u\n", l.layerName, VK_API_VERSION_MAJOR(l.specVersion), VK_API_VERSION_MINOR(l.specVersion),
                        VK_API_VERSION_PATCH(l.specVersion));
    VkInstance instance;
    if (vkCreateInstance(&ci, nullptr, &instance) != VK_SUCCESS) return 1;
    VkDebugUtilsMessengerEXT watch = VK_NULL_HANDLE;
    if (validation)
        reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"))(
            instance, &messenger, nullptr, &watch);
    uint32_t count = 1u;
    VkPhysicalDevice physical;
    vkEnumeratePhysicalDevices(instance, &count, &physical);

    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(physical, &props);
    VkPhysicalDeviceFeatures gpuHas{};
    vkGetPhysicalDeviceFeatures(physical, &gpuHas);
    std::printf("  the device's apiVersion %u.%u.%u\n", VK_API_VERSION_MAJOR(props.apiVersion), VK_API_VERSION_MINOR(props.apiVersion),
                VK_API_VERSION_PATCH(props.apiVersion));
    std::printf("  maxImageDimension2D %u, maxSamplerAnisotropy %g\n", props.limits.maxImageDimension2D, props.limits.maxSamplerAnisotropy);
    std::printf("  imageCubeArray %s, samplerAnisotropy %s\n", gpuHas.imageCubeArray ? "true" : "false", gpuHas.samplerAnisotropy ? "true" : "false");
    for (auto [f, name] : {std::pair{VK_FORMAT_R32G32B32A32_SFLOAT, "R32G32B32A32_SFLOAT"}, std::pair{VK_FORMAT_R16G16B16A16_SFLOAT, "R16G16B16A16_SFLOAT"}})
    {
        VkFormatProperties3 three{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3};
        VkFormatProperties2 two{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2, &three};
        vkGetPhysicalDeviceFormatProperties2(physical, f, &two);
        std::printf("  %s optimal features 0x%llx: FILTER_LINEAR %s\n", name, static_cast<unsigned long long>(three.optimalTilingFeatures),
                    (three.optimalTilingFeatures & VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT) ? "yes" : "no");
    }
    VkImageFormatProperties ip{};
    const VkImageUsageFlags usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    VkResult r = vkGetPhysicalDeviceImageFormatProperties(physical, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_TYPE_2D, VK_IMAGE_TILING_OPTIMAL, usage, 0u, &ip);
    std::printf("  a 2D texture of R8G8B8A8_UNORM: %d, at most %u x %u, %u mip levels\n", r, ip.maxExtent.width, ip.maxExtent.height, ip.maxMipLevels);

    // A device that turns on imageCubeArray, as a test that did not ask would make one.
    float priority = 1.0f;
    VkDeviceQueueCreateInfo queue{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    queue.queueCount = 1u;
    queue.pQueuePriorities = &priority;
    VkPhysicalDeviceFeatures want{};
    want.imageCubeArray = VK_TRUE;
    VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    di.queueCreateInfoCount = 1u;
    di.pQueueCreateInfos = &queue;
    di.pEnabledFeatures = &want;
    VkDevice device = VK_NULL_HANDLE;
    r = vkCreateDevice(physical, &di, nullptr, &device);
    std::printf("  vkCreateDevice with imageCubeArray on: %d\n", r);
    if (device) vkDestroyDevice(device, nullptr);

    // A sampled image of R16G16B16A16_UNORM, which Vulkan does not require to be sampled: allowed only where the device
    // says SAMPLED_IMAGE.
    di.pEnabledFeatures = nullptr;
    if (vkCreateDevice(physical, &di, nullptr, &device) == VK_SUCCESS)
    {
        VkFormatProperties p16;
        vkGetPhysicalDeviceFormatProperties(physical, VK_FORMAT_R16G16B16A16_UNORM, &p16);
        VkImageCreateInfo ic{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ic.imageType = VK_IMAGE_TYPE_2D;
        ic.format = VK_FORMAT_R16G16B16A16_UNORM;
        ic.extent = {16u, 16u, 1u};
        ic.mipLevels = 1u;
        ic.arrayLayers = 1u;
        ic.samples = VK_SAMPLE_COUNT_1_BIT;
        ic.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
        VkImage image = VK_NULL_HANDLE;
        const int before = gErrors;
        r = vkCreateImage(device, &ic, nullptr, &image);
        std::printf("  R16G16B16A16_UNORM: SAMPLED_IMAGE %s; a sampled image of it: %d, %d validation error(s)\n",
                    (p16.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) ? "yes" : "no", r, gErrors - before);
        if (image) vkDestroyImage(device, image, nullptr);
        vkDestroyDevice(device, nullptr);
    }

    // A device made WITHOUT imageCubeArray, and a CUBE_ARRAY view of 12 layers on it.
    if (vkCreateDevice(physical, &di, nullptr, &device) == VK_SUCCESS)
    {
        VkImageCreateInfo ic{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ic.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
        ic.imageType = VK_IMAGE_TYPE_2D;
        ic.format = VK_FORMAT_R8G8B8A8_UNORM;
        ic.extent = {16u, 16u, 1u};
        ic.mipLevels = 1u;
        ic.arrayLayers = 12u;
        ic.samples = VK_SAMPLE_COUNT_1_BIT;
        ic.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
        VkImage image;
        vkCreateImage(device, &ic, nullptr, &image);
        VkMemoryRequirements need;
        vkGetImageMemoryRequirements(device, image, &need);
        VkPhysicalDeviceMemoryProperties mem;
        vkGetPhysicalDeviceMemoryProperties(physical, &mem);
        uint32_t type = 0u;
        while (!(need.memoryTypeBits & (1u << type))) ++type;
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = need.size;
        ai.memoryTypeIndex = type;
        VkDeviceMemory memory;
        vkAllocateMemory(device, &ai, nullptr, &memory);
        vkBindImageMemory(device, image, memory, 0u);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;
        vi.format = ic.format;
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 12u};
        VkImageView view = VK_NULL_HANDLE;
        const int before = gErrors;
        r = vkCreateImageView(device, &vi, nullptr, &view);
        std::printf("  a CUBE_ARRAY view on a device made without imageCubeArray: %d, %d validation error(s)\n", r, gErrors - before);
        if (view) vkDestroyImageView(device, view, nullptr);
        vkDestroyImage(device, image, nullptr);
        vkFreeMemory(device, memory, nullptr);
        vkDestroyDevice(device, nullptr);
    }
    if (watch)
        reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))(instance, watch, nullptr);
    vkDestroyInstance(instance, nullptr);
    return 0;
}
