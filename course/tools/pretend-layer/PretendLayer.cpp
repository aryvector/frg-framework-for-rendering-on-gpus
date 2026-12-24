/**
 * @file    PretendLayer.cpp
 * @brief   VK_LAYER_FRG_pretend: a Vulkan layer that makes the GPU look smaller than it is, so a test's "the device
 *          cannot do this" path can be run on a device that can (Lesson 52).
 * @details Configured by the environment variable FRG_PRETEND, entries separated by ';':
 *            no-format=VK_FORMAT_BC*,VK_FORMAT_R8G8B8_UNORM   formats with no features and no images ('*' ends a prefix)
 *            no-feature=samplerAnisotropy,imageCubeArray      VkPhysicalDeviceFeatures members reported VK_FALSE
 *            no-format-feature=VK_FORMAT_R32G32B32A32_SFLOAT:SAMPLED_IMAGE_FILTER_LINEAR
 *                                                             one feature of one format taken away, with either tiling;
 *                                                             an image whose usage needs it is then refused too
 *            max-image-2d=4096                                maxImageDimension2D, and 2D images' maxExtent, at most this
 *                                                             (and their maxMipLevels, at most a full chain of it: 13)
 *          What it changes: vkGetPhysicalDeviceFormatProperties(2), vkGetPhysicalDeviceImageFormatProperties(2),
 *          vkGetPhysicalDeviceProperties(2), vkGetPhysicalDeviceFeatures(2); and vkCreateDevice, which it refuses with
 *          VK_ERROR_FEATURE_NOT_PRESENT when a hidden feature is enabled. Nothing else: a call that uses a hidden
 *          format anyway still reaches the driver, as on a real device it would be invalid usage, not an error.
 *          Without FRG_PRETEND it changes nothing. What it pretends must still be a Vulkan device: hiding every BC
 *          format of a GPU that has no other compression family, or a 2D limit below 4096, describes a device the
 *          specification does not allow, and tests are right to fail on it. Vulkan 1.4 asks more of a device than
 *          that (imageCubeArray, samplerAnisotropy, and a 2D limit of at least 8192), so whenever FRG_PRETEND takes
 *          anything away, the pretend device reports Vulkan 1.3 at most (apiVersion in vkGetPhysicalDeviceProperties(2)):
 *          the device a test then sees is a 1.3 device, which may lack all three. The real tool for this job is the
 *          Khronos Profiles layer (VK_LAYER_KHRONOS_profiles, in the Vulkan SDK); this one exists so the course's judge
 *          needs nothing installed.
 */
#include <vulkan/vk_layer.h>
#include <vulkan/vulkan.h>

#include <Formats/FormatTable.hpp>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#ifdef _WIN32
#define FRG_LAYER_EXPORT extern "C" __declspec(dllexport)
#else
#define FRG_LAYER_EXPORT extern "C" __attribute__((visibility("default")))
#endif

namespace
{
#include "FeatureList.hpp"   // FRG_PRETEND_FEATURES(X): X(robustBufferAccess) ... X(inheritedQueries)

// ---- What FRG_PRETEND asks for -----------------------------------------------------------------------------------
struct Pretend
{
    std::vector<std::string> formatPatterns;   ///< "VK_FORMAT_BC*" or a whole name
    std::set<std::string>    features;         ///< VkPhysicalDeviceFeatures members to hide
    uint32_t                 maxImage2D{0u};   ///< 0: unchanged
    std::map<VkFormat, VkFormatFeatureFlags2> lessFeatures;   ///< features taken from one format

    /// Whether anything is taken away: then the device is no longer the one the driver describes.
    bool Any() const { return !formatPatterns.empty() || !features.empty() || maxImage2D != 0u || !lessFeatures.empty(); }
};

// The format features no-format-feature can name: Vulkan 1.0's, whose bits are the same in VkFormatFeatureFlags2.
VkFormatFeatureFlags2 FeatureBit(std::string_view name)
{
    static const std::pair<const char*, VkFormatFeatureFlags2> bits[] = {
        {"SAMPLED_IMAGE", VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT}, {"STORAGE_IMAGE", VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT},
        {"STORAGE_IMAGE_ATOMIC", VK_FORMAT_FEATURE_2_STORAGE_IMAGE_ATOMIC_BIT}, {"COLOR_ATTACHMENT", VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT},
        {"COLOR_ATTACHMENT_BLEND", VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BLEND_BIT},
        {"DEPTH_STENCIL_ATTACHMENT", VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT}, {"BLIT_SRC", VK_FORMAT_FEATURE_2_BLIT_SRC_BIT},
        {"BLIT_DST", VK_FORMAT_FEATURE_2_BLIT_DST_BIT}, {"SAMPLED_IMAGE_FILTER_LINEAR", VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT},
        {"TRANSFER_SRC", VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT}, {"TRANSFER_DST", VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT},
    };
    for (const auto& [n, bit] : bits)
        if (name == n) return bit;
    return 0u;
}

VkFormat FormatNamed(std::string_view name)
{
    for (const FRG::Formats::FormatInfo& f : FRG::Formats::AllFormats())
        if (name == f.name) return f.format;
    return VK_FORMAT_UNDEFINED;
}

std::vector<std::string> Split(std::string_view text, char by)
{
    std::vector<std::string> out;
    size_t start = 0;
    while (start <= text.size())
    {
        size_t end = text.find(by, start);
        if (end == std::string_view::npos) end = text.size();
        std::string part(text.substr(start, end - start));
        part.erase(0, part.find_first_not_of(" \t"));
        part.erase(part.find_last_not_of(" \t") + 1u);
        if (!part.empty()) out.push_back(part);
        start = end + 1u;
    }
    return out;
}

const Pretend& Config()
{
    static const Pretend config = [] {
        Pretend p;
        const char* text = std::getenv("FRG_PRETEND");
        if (text == nullptr) return p;
        for (const std::string& entry : Split(text, ';'))
        {
            const size_t eq = entry.find('=');
            const std::string key = entry.substr(0, eq), value = eq == std::string::npos ? std::string() : entry.substr(eq + 1u);
            if (key == "no-format")
                for (const std::string& f : Split(value, ',')) p.formatPatterns.push_back(f);
            else if (key == "no-feature")
                for (const std::string& f : Split(value, ',')) p.features.insert(f);
            else if (key == "no-format-feature")
                for (const std::string& f : Split(value, ','))
                {
                    const size_t colon = f.find(':');
                    if (colon == std::string::npos) continue;
                    const VkFormat format = FormatNamed(f.substr(0, colon));
                    if (format != VK_FORMAT_UNDEFINED) p.lessFeatures[format] |= FeatureBit(f.substr(colon + 1u));
                }
            else if (key == "max-image-2d")
                p.maxImage2D = static_cast<uint32_t>(std::strtoul(value.c_str(), nullptr, 10));
        }
        return p;
    }();
    return config;
}

bool Hidden(VkFormat format)
{
    const FRG::Formats::FormatInfo* info = FRG::Formats::FindFormat(format);
    if (info == nullptr) return false;
    const std::string_view name = info->name;
    for (const std::string& pattern : Config().formatPatterns)
    {
        if (!pattern.empty() && pattern.back() == '*')
        {
            if (name.substr(0, pattern.size() - 1u) == std::string_view(pattern).substr(0, pattern.size() - 1u)) return true;
        }
        else if (name == pattern)
            return true;
    }
    return false;
}

void HideFeatures(VkPhysicalDeviceFeatures& f)
{
    const std::set<std::string>& hide = Config().features;
#define FRG_HIDE(name) if (hide.count(#name)) f.name = VK_FALSE;
    FRG_PRETEND_FEATURES(FRG_HIDE)
#undef FRG_HIDE
}

bool AsksForHidden(const VkPhysicalDeviceFeatures& f)
{
    const std::set<std::string>& hide = Config().features;
#define FRG_ASKS(name) if (f.name == VK_TRUE && hide.count(#name)) return true;
    FRG_PRETEND_FEATURES(FRG_ASKS)
#undef FRG_ASKS
    return false;
}

// ---- The next layer's functions, per instance and per device ------------------------------------------------------
struct InstanceTable
{
    PFN_vkGetInstanceProcAddr                     gipa{};
    PFN_vkDestroyInstance                         destroy{};
    PFN_vkGetPhysicalDeviceFormatProperties       formatProperties{};
    PFN_vkGetPhysicalDeviceFormatProperties2      formatProperties2{};
    PFN_vkGetPhysicalDeviceImageFormatProperties  imageFormatProperties{};
    PFN_vkGetPhysicalDeviceImageFormatProperties2 imageFormatProperties2{};
    PFN_vkGetPhysicalDeviceProperties             properties{};
    PFN_vkGetPhysicalDeviceProperties2            properties2{};
    PFN_vkGetPhysicalDeviceFeatures               features{};
    PFN_vkGetPhysicalDeviceFeatures2              features2{};
};

std::mutex                          gLock;
std::map<void*, InstanceTable>      gInstances;   // by dispatch key; a physical device shares its instance's
std::map<void*, PFN_vkGetDeviceProcAddr> gDevices;

template <typename H> void* Key(H handle) { return *reinterpret_cast<void**>(handle); }

InstanceTable TableOf(void* key)
{
    std::lock_guard<std::mutex> lock(gLock);
    auto it = gInstances.find(key);
    return it == gInstances.end() ? InstanceTable{} : it->second;
}

// ---- The functions this layer changes -----------------------------------------------------------------------------
VkFormatFeatureFlags2 Less(VkFormat format)
{
    auto it = Config().lessFeatures.find(format);
    return it == Config().lessFeatures.end() ? 0u : it->second;
}

VKAPI_ATTR void VKAPI_CALL FormatProperties(VkPhysicalDevice physical, VkFormat format, VkFormatProperties* out)
{
    TableOf(Key(physical)).formatProperties(physical, format, out);
    if (Hidden(format)) *out = VkFormatProperties{};
    const auto less = static_cast<VkFormatFeatureFlags>(Less(format));   // bits below 31: the same in both
    out->linearTilingFeatures &= ~less;
    out->optimalTilingFeatures &= ~less;
}

VKAPI_ATTR void VKAPI_CALL FormatProperties2(VkPhysicalDevice physical, VkFormat format, VkFormatProperties2* out)
{
    TableOf(Key(physical)).formatProperties2(physical, format, out);
    const bool hidden = Hidden(format);
    const VkFormatFeatureFlags2 less = Less(format);
    if (!hidden && less == 0u) return;
    VkFormatProperties& one = out->formatProperties;
    if (hidden) one = VkFormatProperties{};
    one.linearTilingFeatures &= ~static_cast<VkFormatFeatureFlags>(less);
    one.optimalTilingFeatures &= ~static_cast<VkFormatFeatureFlags>(less);
    for (auto* s = static_cast<VkBaseOutStructure*>(out->pNext); s != nullptr; s = s->pNext)
        if (s->sType == VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3)
        {
            auto* three = reinterpret_cast<VkFormatProperties3*>(s);
            if (hidden) three->linearTilingFeatures = three->optimalTilingFeatures = three->bufferFeatures = 0u;
            three->linearTilingFeatures &= ~less;
            three->optimalTilingFeatures &= ~less;
        }
}

void Clamp2D(VkImageType type, VkImageFormatProperties& p)
{
    const uint32_t most = Config().maxImage2D;
    if (most == 0u || type != VK_IMAGE_TYPE_2D) return;
    p.maxExtent.width = std::min(p.maxExtent.width, most);
    p.maxExtent.height = std::min(p.maxExtent.height, most);
    uint32_t levels = 1u;                          // a full chain of the largest image: floor(log2(most)) + 1
    while ((most >> levels) != 0u) ++levels;
    p.maxMipLevels = std::min(p.maxMipLevels, levels);
}

// Whether an image of @p usage needs a feature taken from @p format: then the device makes no such image, as a real
// device without the feature would not.
bool NeedsTakenFeature(VkFormat format, VkImageUsageFlags usage)
{
    const VkFormatFeatureFlags2 less = Less(format);
    const std::pair<VkImageUsageFlags, VkFormatFeatureFlags2> needs[] = {
        {VK_IMAGE_USAGE_SAMPLED_BIT, VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT}, {VK_IMAGE_USAGE_STORAGE_BIT, VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT},
        {VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT},
        {VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT},
        {VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT}, {VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT},
    };
    for (const auto& [u, f] : needs)
        if ((usage & u) != 0u && (less & f) != 0u) return true;
    return false;
}

VKAPI_ATTR VkResult VKAPI_CALL ImageFormatProperties(VkPhysicalDevice physical, VkFormat format, VkImageType type, VkImageTiling tiling,
                                                     VkImageUsageFlags usage, VkImageCreateFlags flags, VkImageFormatProperties* out)
{
    if (Hidden(format) || NeedsTakenFeature(format, usage))
    {
        *out = VkImageFormatProperties{};
        return VK_ERROR_FORMAT_NOT_SUPPORTED;
    }
    const VkResult r = TableOf(Key(physical)).imageFormatProperties(physical, format, type, tiling, usage, flags, out);
    if (r == VK_SUCCESS) Clamp2D(type, *out);
    return r;
}

VKAPI_ATTR VkResult VKAPI_CALL ImageFormatProperties2(VkPhysicalDevice physical, const VkPhysicalDeviceImageFormatInfo2* info,
                                                      VkImageFormatProperties2* out)
{
    if (Hidden(info->format) || NeedsTakenFeature(info->format, info->usage))
    {
        out->imageFormatProperties = VkImageFormatProperties{};
        return VK_ERROR_FORMAT_NOT_SUPPORTED;
    }
    const VkResult r = TableOf(Key(physical)).imageFormatProperties2(physical, info, out);
    if (r == VK_SUCCESS) Clamp2D(info->type, out->imageFormatProperties);
    return r;
}

void ClampLimits(VkPhysicalDeviceProperties& p)
{
    if (Config().maxImage2D != 0u) p.limits.maxImageDimension2D = std::min(p.limits.maxImageDimension2D, Config().maxImage2D);
    // Vulkan 1.4 requires imageCubeArray, samplerAnisotropy and a 2D limit of 8192; 1.3 requires none of the three.
    if (Config().Any() && p.apiVersion >= VK_MAKE_API_VERSION(0, 1, 4, 0)) p.apiVersion = VK_API_VERSION_1_3;
}

VKAPI_ATTR void VKAPI_CALL Properties(VkPhysicalDevice physical, VkPhysicalDeviceProperties* out)
{
    TableOf(Key(physical)).properties(physical, out);
    ClampLimits(*out);
}

VKAPI_ATTR void VKAPI_CALL Properties2(VkPhysicalDevice physical, VkPhysicalDeviceProperties2* out)
{
    TableOf(Key(physical)).properties2(physical, out);
    ClampLimits(out->properties);
}

VKAPI_ATTR void VKAPI_CALL Features(VkPhysicalDevice physical, VkPhysicalDeviceFeatures* out)
{
    TableOf(Key(physical)).features(physical, out);
    HideFeatures(*out);
}

VKAPI_ATTR void VKAPI_CALL Features2(VkPhysicalDevice physical, VkPhysicalDeviceFeatures2* out)
{
    TableOf(Key(physical)).features2(physical, out);
    HideFeatures(out->features);
}

// ---- Joining the chain --------------------------------------------------------------------------------------------
template <typename Info> Info* LinkInfo(const void* pNext, VkStructureType type)
{
    for (auto* s = static_cast<const VkBaseInStructure*>(pNext); s != nullptr; s = s->pNext)
        if (s->sType == type && reinterpret_cast<const Info*>(s)->function == VK_LAYER_LINK_INFO)
            return const_cast<Info*>(reinterpret_cast<const Info*>(s));
    return nullptr;
}

VKAPI_ATTR VkResult VKAPI_CALL CreateInstance(const VkInstanceCreateInfo* info, const VkAllocationCallbacks* allocator, VkInstance* instance)
{
    auto* link = LinkInfo<VkLayerInstanceCreateInfo>(info->pNext, VK_STRUCTURE_TYPE_LOADER_INSTANCE_CREATE_INFO);
    if (link == nullptr || link->u.pLayerInfo == nullptr) return VK_ERROR_INITIALIZATION_FAILED;
    const PFN_vkGetInstanceProcAddr gipa = link->u.pLayerInfo->pfnNextGetInstanceProcAddr;
    link->u.pLayerInfo = link->u.pLayerInfo->pNext;   // the next layer finds its own link
    auto create = reinterpret_cast<PFN_vkCreateInstance>(gipa(VK_NULL_HANDLE, "vkCreateInstance"));
    const VkResult r = create(info, allocator, instance);
    if (r != VK_SUCCESS) return r;
    InstanceTable t;
    t.gipa = gipa;
#define FRG_NEXT(member, name) t.member = reinterpret_cast<decltype(t.member)>(gipa(*instance, name))
    FRG_NEXT(destroy, "vkDestroyInstance");
    FRG_NEXT(formatProperties, "vkGetPhysicalDeviceFormatProperties");
    FRG_NEXT(formatProperties2, "vkGetPhysicalDeviceFormatProperties2");
    FRG_NEXT(imageFormatProperties, "vkGetPhysicalDeviceImageFormatProperties");
    FRG_NEXT(imageFormatProperties2, "vkGetPhysicalDeviceImageFormatProperties2");
    FRG_NEXT(properties, "vkGetPhysicalDeviceProperties");
    FRG_NEXT(properties2, "vkGetPhysicalDeviceProperties2");
    FRG_NEXT(features, "vkGetPhysicalDeviceFeatures");
    FRG_NEXT(features2, "vkGetPhysicalDeviceFeatures2");
#undef FRG_NEXT
    std::lock_guard<std::mutex> lock(gLock);
    gInstances[Key(*instance)] = t;
    return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL DestroyInstance(VkInstance instance, const VkAllocationCallbacks* allocator)
{
    if (instance == VK_NULL_HANDLE) return;
    const InstanceTable t = TableOf(Key(instance));
    t.destroy(instance, allocator);
    std::lock_guard<std::mutex> lock(gLock);
    gInstances.erase(Key(instance));
}

VKAPI_ATTR VkResult VKAPI_CALL CreateDevice(VkPhysicalDevice physical, const VkDeviceCreateInfo* info, const VkAllocationCallbacks* allocator,
                                            VkDevice* device)
{
    if (info->pEnabledFeatures != nullptr && AsksForHidden(*info->pEnabledFeatures)) return VK_ERROR_FEATURE_NOT_PRESENT;
    for (auto* s = static_cast<const VkBaseInStructure*>(info->pNext); s != nullptr; s = s->pNext)
        if (s->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 &&
            AsksForHidden(reinterpret_cast<const VkPhysicalDeviceFeatures2*>(s)->features))
            return VK_ERROR_FEATURE_NOT_PRESENT;
    auto* link = LinkInfo<VkLayerDeviceCreateInfo>(info->pNext, VK_STRUCTURE_TYPE_LOADER_DEVICE_CREATE_INFO);
    if (link == nullptr || link->u.pLayerInfo == nullptr) return VK_ERROR_INITIALIZATION_FAILED;
    const PFN_vkGetInstanceProcAddr gipa = link->u.pLayerInfo->pfnNextGetInstanceProcAddr;
    const PFN_vkGetDeviceProcAddr gdpa = link->u.pLayerInfo->pfnNextGetDeviceProcAddr;
    link->u.pLayerInfo = link->u.pLayerInfo->pNext;
    auto create = reinterpret_cast<PFN_vkCreateDevice>(gipa(VK_NULL_HANDLE, "vkCreateDevice"));
    const VkResult r = create(physical, info, allocator, device);
    if (r != VK_SUCCESS) return r;
    std::lock_guard<std::mutex> lock(gLock);
    gDevices[Key(*device)] = gdpa;
    return VK_SUCCESS;
}

PFN_vkVoidFunction Ours(const char* name)
{
    static const std::pair<const char*, PFN_vkVoidFunction> ours[] = {
        {"vkCreateInstance", reinterpret_cast<PFN_vkVoidFunction>(&CreateInstance)},
        {"vkDestroyInstance", reinterpret_cast<PFN_vkVoidFunction>(&DestroyInstance)},
        {"vkCreateDevice", reinterpret_cast<PFN_vkVoidFunction>(&CreateDevice)},
        {"vkGetPhysicalDeviceFormatProperties", reinterpret_cast<PFN_vkVoidFunction>(&FormatProperties)},
        {"vkGetPhysicalDeviceFormatProperties2", reinterpret_cast<PFN_vkVoidFunction>(&FormatProperties2)},
        {"vkGetPhysicalDeviceFormatProperties2KHR", reinterpret_cast<PFN_vkVoidFunction>(&FormatProperties2)},
        {"vkGetPhysicalDeviceImageFormatProperties", reinterpret_cast<PFN_vkVoidFunction>(&ImageFormatProperties)},
        {"vkGetPhysicalDeviceImageFormatProperties2", reinterpret_cast<PFN_vkVoidFunction>(&ImageFormatProperties2)},
        {"vkGetPhysicalDeviceImageFormatProperties2KHR", reinterpret_cast<PFN_vkVoidFunction>(&ImageFormatProperties2)},
        {"vkGetPhysicalDeviceProperties", reinterpret_cast<PFN_vkVoidFunction>(&Properties)},
        {"vkGetPhysicalDeviceProperties2", reinterpret_cast<PFN_vkVoidFunction>(&Properties2)},
        {"vkGetPhysicalDeviceProperties2KHR", reinterpret_cast<PFN_vkVoidFunction>(&Properties2)},
        {"vkGetPhysicalDeviceFeatures", reinterpret_cast<PFN_vkVoidFunction>(&Features)},
        {"vkGetPhysicalDeviceFeatures2", reinterpret_cast<PFN_vkVoidFunction>(&Features2)},
        {"vkGetPhysicalDeviceFeatures2KHR", reinterpret_cast<PFN_vkVoidFunction>(&Features2)},
    };
    for (const auto& [n, f] : ours)
        if (std::strcmp(n, name) == 0) return f;
    return nullptr;
}
} // namespace

FRG_LAYER_EXPORT VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL FrgPretend_GetDeviceProcAddr(VkDevice device, const char* name);

FRG_LAYER_EXPORT VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL FrgPretend_GetInstanceProcAddr(VkInstance instance, const char* name)
{
    if (std::strcmp(name, "vkGetInstanceProcAddr") == 0) return reinterpret_cast<PFN_vkVoidFunction>(&FrgPretend_GetInstanceProcAddr);
    if (std::strcmp(name, "vkGetDeviceProcAddr") == 0) return reinterpret_cast<PFN_vkVoidFunction>(&FrgPretend_GetDeviceProcAddr);
    if (PFN_vkVoidFunction f = Ours(name)) return f;
    if (instance == VK_NULL_HANDLE) return nullptr;
    const InstanceTable t = TableOf(Key(instance));
    return t.gipa == nullptr ? nullptr : t.gipa(instance, name);
}

FRG_LAYER_EXPORT VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL FrgPretend_GetDeviceProcAddr(VkDevice device, const char* name)
{
    if (std::strcmp(name, "vkGetDeviceProcAddr") == 0) return reinterpret_cast<PFN_vkVoidFunction>(&FrgPretend_GetDeviceProcAddr);
    PFN_vkGetDeviceProcAddr next = nullptr;
    {
        std::lock_guard<std::mutex> lock(gLock);
        auto it = gDevices.find(Key(device));
        if (it != gDevices.end()) next = it->second;
    }
    return next == nullptr ? nullptr : next(device, name);
}

// vk_layer.h (SDK 1.4.357) declares this one without dllexport, and MSVC will not add it at the definition (error C2375,
// "different linkage"; measured 3 December 2026): the linker exports it instead.
#ifdef _WIN32
#pragma comment(linker, "/EXPORT:vkNegotiateLoaderLayerInterfaceVersion")
extern "C" VKAPI_ATTR VkResult VKAPI_CALL vkNegotiateLoaderLayerInterfaceVersion(VkNegotiateLayerInterface* v)
#else
FRG_LAYER_EXPORT VKAPI_ATTR VkResult VKAPI_CALL vkNegotiateLoaderLayerInterfaceVersion(VkNegotiateLayerInterface* v)
#endif
{
    if (v == nullptr || v->sType != LAYER_NEGOTIATE_INTERFACE_STRUCT) return VK_ERROR_INITIALIZATION_FAILED;
    if (v->loaderLayerInterfaceVersion >= 2u)
    {
        v->pfnGetInstanceProcAddr = &FrgPretend_GetInstanceProcAddr;
        v->pfnGetDeviceProcAddr = &FrgPretend_GetDeviceProcAddr;
        v->pfnGetPhysicalDeviceProcAddr = nullptr;
        v->loaderLayerInterfaceVersion = 2u;
    }
    return VK_SUCCESS;
}
