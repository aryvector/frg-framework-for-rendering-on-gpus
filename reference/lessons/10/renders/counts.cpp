// Lesson 10: every number the page quotes about this machine, measured. Plain Vulkan, plus FRG's generated tables
// (Devices/FeatureStructs.hpp, Devices/DeviceFunctions.hpp: header-only data) to name a feature by its member.
//   Step 9 and 25: the loader's version.  Step 23: the loader's instance extensions and layers.
//   Step 24: whether the loader, vulkan-1.dll, exports the messenger functions.  Step 27: the GPU, its extensions and families.
//   Step 28: sizeof(VkPhysicalDeviceProperties).  Step 30: the three feature structures' fields and sizes.
//   Step 31: the Vulkan 1.2 features the GPU lacks.  Step 33: memory types, depth formats, sample counts.
//   Steps 36 to 38: the extensions the tests look for, and the generated tables' sizes.
#include <Devices/DeviceFunctions.hpp>
#include <Devices/FeatureStructs.hpp>
#include <vulkan/vulkan.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace FRG::Devices;

static bool HasExtension(const std::vector<VkExtensionProperties>& list, const char* name)
{
    for (const auto& e : list)
        if (std::strcmp(e.extensionName, name) == 0) return true;
    return false;
}

static std::string Version(uint32_t v)
{
    return std::to_string(VK_API_VERSION_MAJOR(v)) + "." + std::to_string(VK_API_VERSION_MINOR(v)) + "." + std::to_string(VK_API_VERSION_PATCH(v));
}

int main()
{
    uint32_t loader = VK_API_VERSION_1_0;
    vkEnumerateInstanceVersion(&loader);
    std::printf("loader: Vulkan %s; headers: %d\n", Version(loader).c_str(), VK_HEADER_VERSION);

    uint32_t n = 0;
    vkEnumerateInstanceExtensionProperties(nullptr, &n, nullptr);
    std::vector<VkExtensionProperties> ie(n);
    vkEnumerateInstanceExtensionProperties(nullptr, &n, ie.data());
    std::printf("instance extensions: %u\n", n);
    uint32_t ln = 0;
    vkEnumerateInstanceLayerProperties(&ln, nullptr);
    std::vector<VkLayerProperties> layers(ln);
    vkEnumerateInstanceLayerProperties(&ln, layers.data());
    std::printf("layers: %u:", ln);
    for (const auto& l : layers) std::printf(" %s", l.layerName);
    std::printf("\n");

#ifdef _WIN32
#define LOADER "vulkan-1.dll"
    HMODULE lib = LoadLibraryA(LOADER);
#else
#define LOADER "libvulkan.so.1"
#define GetProcAddress dlsym
    void* lib = dlopen(LOADER, RTLD_NOW);
#endif
    std::printf(LOADER " exports vkCreateDebugUtilsMessengerEXT: %s, vkDestroyDebugUtilsMessengerEXT: %s\n",
                lib && GetProcAddress(lib, "vkCreateDebugUtilsMessengerEXT") ? "yes" : "no",
                lib && GetProcAddress(lib, "vkDestroyDebugUtilsMessengerEXT") ? "yes" : "no");

    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ci.pApplicationInfo = &app;
    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&ci, nullptr, &instance) != VK_SUCCESS) { std::printf("no instance\n"); return 1; }
    uint32_t gn = 0;
    vkEnumeratePhysicalDevices(instance, &gn, nullptr);
    std::vector<VkPhysicalDevice> gpus(gn);
    vkEnumeratePhysicalDevices(instance, &gn, gpus.data());
    std::printf("GPUs: %u\n", gn);
    for (VkPhysicalDevice gpu : gpus)
    {
        VkPhysicalDeviceProperties p{};
        vkGetPhysicalDeviceProperties(gpu, &p);
        static const char* const kTypes[] = {"other", "integrated", "discrete", "virtual", "cpu"};
        std::printf("GPU: %s, %s, Vulkan %s\n", p.deviceName, p.deviceType <= 4 ? kTypes[p.deviceType] : "?", Version(p.apiVersion).c_str());
        uint32_t en = 0;
        vkEnumerateDeviceExtensionProperties(gpu, nullptr, &en, nullptr);
        std::vector<VkExtensionProperties> de(en);
        vkEnumerateDeviceExtensionProperties(gpu, nullptr, &en, de.data());
        std::printf("  device extensions: %u; VK_EXT_mesh_shader %s; VK_HUAWEI_cluster_culling_shader %s\n", en,
                    HasExtension(de, "VK_EXT_mesh_shader") ? "yes" : "no", HasExtension(de, "VK_HUAWEI_cluster_culling_shader") ? "yes" : "no");
        uint32_t qn = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(gpu, &qn, nullptr);
        std::vector<VkQueueFamilyProperties> q(qn);
        vkGetPhysicalDeviceQueueFamilyProperties(gpu, &qn, q.data());
        std::printf("  queue families: %u\n", qn);
        for (uint32_t i = 0; i < qn; ++i)
            std::printf("    family %u: %u queue(s); graphics %d, compute %d, transfer %d, sparse binding %d\n", i, q[i].queueCount,
                        !!(q[i].queueFlags & VK_QUEUE_GRAPHICS_BIT), !!(q[i].queueFlags & VK_QUEUE_COMPUTE_BIT),
                        !!(q[i].queueFlags & VK_QUEUE_TRANSFER_BIT), !!(q[i].queueFlags & VK_QUEUE_SPARSE_BINDING_BIT));
        VkPhysicalDeviceMemoryProperties mem{};
        vkGetPhysicalDeviceMemoryProperties(gpu, &mem);
        std::printf("  memory types: %u\n", mem.memoryTypeCount);
        for (uint32_t i = 0; i < mem.memoryTypeCount; ++i)
        {
            const VkMemoryPropertyFlags f = mem.memoryTypes[i].propertyFlags;
            std::printf("    type %u: heap %u; device-local %d, host-visible %d, host-coherent %d, host-cached %d\n", i, mem.memoryTypes[i].heapIndex,
                        !!(f & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT), !!(f & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT),
                        !!(f & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT), !!(f & VK_MEMORY_PROPERTY_HOST_CACHED_BIT));
        }
        for (VkFormat f : {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT})
        {
            VkFormatProperties fp{};
            vkGetPhysicalDeviceFormatProperties(gpu, f, &fp);
            std::printf("  format %d: depth attachment with optimal tiling %d, with linear tiling %d\n", int(f),
                        !!(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT),
                        !!(fp.linearTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT));
        }
        std::printf("  sample counts: colour 0x%x, depth 0x%x\n", p.limits.framebufferColorSampleCounts, p.limits.framebufferDepthSampleCounts);

        VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        f2.pNext = &v12;
        vkGetPhysicalDeviceFeatures2(gpu, &f2);
        const size_t first = offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge);
        std::printf("  Vulkan 1.2 features lacking (field index from samplerMirrorClampToEdge as 0):");
        for (const FeatureStructInfo& s : kFeatureStructs)
            if (s.sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES)
                for (const FeatureMember& m : s.members)
                {
                    VkBool32 v = VK_FALSE;
                    std::memcpy(&v, reinterpret_cast<const char*>(&v12) + m.offset, sizeof v);
                    if (!v) std::printf(" %zu %.*s;", (m.offset - first) / sizeof(VkBool32), int(m.name.size()), m.name.data());
                }
        std::printf("\n");
    }
    vkDestroyInstance(instance, nullptr);

    std::printf("sizeof(VkPhysicalDeviceProperties): %zu\n", sizeof(VkPhysicalDeviceProperties));
    std::printf("Vulkan 1.1 features: %zu fields, sizeof %zu\n",
                (offsetof(VkPhysicalDeviceVulkan11Features, shaderDrawParameters) - offsetof(VkPhysicalDeviceVulkan11Features, storageBuffer16BitAccess)) / 4 + 1,
                sizeof(VkPhysicalDeviceVulkan11Features));
    std::printf("Vulkan 1.2 features: %zu fields, from byte %zu to byte %zu, sizeof %zu\n",
                (offsetof(VkPhysicalDeviceVulkan12Features, subgroupBroadcastDynamicId) - offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge)) / 4 + 1,
                offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge),
                offsetof(VkPhysicalDeviceVulkan12Features, subgroupBroadcastDynamicId) + sizeof(VkBool32), sizeof(VkPhysicalDeviceVulkan12Features));
    std::printf("Vulkan 1.3 features: %zu fields, sizeof %zu\n",
                (offsetof(VkPhysicalDeviceVulkan13Features, maintenance4) - offsetof(VkPhysicalDeviceVulkan13Features, robustImageAccess)) / 4 + 1,
                sizeof(VkPhysicalDeviceVulkan13Features));
    std::printf("generated tables: %zu feature structures, %zu device extension functions\n",
                sizeof(kFeatureStructs) / sizeof(kFeatureStructs[0]), sizeof(kDeviceFunctions) / sizeof(kDeviceFunctions[0]));
    return 0;
}
