#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/Device.hpp>
#include <Devices/Extensions.hpp>
#include <Devices/FeatureChain.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Devices/Queues.hpp>
#include <Core/VkNames.hpp>

using namespace FRG::Core;

namespace FRG::Devices
{
FRG_LOG_CATEGORY_FILE(Device)

// Your Device.cpp as Lesson 45 left it: Lesson 10's helpers, the table of Vulkan 1.0's features (Lessons 23 to
// 45) and its helpers, and Create. Its other functions are not shown.
namespace
{
// What the GPU supports, by the three structures that gather a version's features. A structure the device's version
// does not know is not chained (Lesson 06's gates), and stays all false.
struct Supported
{
    VkPhysicalDeviceVulkan11Features v11{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
    VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
};

Supported QuerySupported(VkPhysicalDevice gpu, ApiVersion version)
{
    Supported have;
    FeatureChain query;
    if (CanChainVulkan11Features(version)) query.Add(reinterpret_cast<ChainNode*>(&have.v11));
    if (CanChainVulkan12Features(version)) query.Add(reinterpret_cast<ChainNode*>(&have.v12));
    if (CanChainVulkan13Features(version)) query.Add(reinterpret_cast<ChainNode*>(&have.v13));
    VkPhysicalDeviceFeatures2 features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features.pNext = query.Head();
    vkGetPhysicalDeviceFeatures2(gpu, &features);
    return have;
}

// The fields the engine's descriptorIndexing switches on together, for BindlessTable (Lesson 42).
bool AllDescriptorIndexing(const VkPhysicalDeviceVulkan12Features& f)
{
    return f.descriptorIndexing && f.runtimeDescriptorArray && f.descriptorBindingPartiallyBound &&
           f.descriptorBindingSampledImageUpdateAfterBind && f.descriptorBindingUpdateUnusedWhilePending &&
           f.descriptorBindingVariableDescriptorCount && f.shaderSampledImageArrayNonUniformIndexing;
}

// Every feature asked for that the GPU does not have, by name: "timelineSemaphores, multiview". Empty: all there.
std::string Lacking(const DeviceFeatures& want, const Supported& have)
{
    std::string lacking;
    const auto need = [&](bool wanted, bool available, const char* name) {
        if (wanted && !available) lacking += (lacking.empty() ? "" : ", ") + std::string(name);
    };
    need(want.dynamicRendering, have.v13.dynamicRendering, "dynamicRendering");
    need(want.synchronization2, have.v13.synchronization2, "synchronization2");
    need(want.shaderDemoteToHelperInvocation, have.v13.shaderDemoteToHelperInvocation, "shaderDemoteToHelperInvocation");
    need(want.timelineSemaphores, have.v12.timelineSemaphore, "timelineSemaphores");
    need(want.bufferDeviceAddress, have.v12.bufferDeviceAddress, "bufferDeviceAddress");
    need(want.shaderFloat16, have.v12.shaderFloat16, "shaderFloat16");
    need(want.multiview, have.v11.multiview, "multiview");
    need(want.descriptorIndexing, AllDescriptorIndexing(have.v12), "descriptorIndexing");
    need(want.viewportIndexFromVertex, have.v12.shaderOutputViewportIndex && have.v12.shaderOutputLayer,
         "viewportIndexFromVertex");
    return lacking;
}
} // namespace

namespace
{
// The engine's own feature structures, with exactly what was asked for switched on.
Supported Wanted(const DeviceFeatures& want)
{
    Supported on;
    on.v11.multiview = want.multiview;
    on.v12.timelineSemaphore = want.timelineSemaphores;
    on.v12.bufferDeviceAddress = want.bufferDeviceAddress;
    on.v12.shaderFloat16 = want.shaderFloat16;
    on.v12.shaderOutputViewportIndex = want.viewportIndexFromVertex;
    on.v12.shaderOutputLayer = want.viewportIndexFromVertex;
    if (want.descriptorIndexing)
    {
        on.v12.descriptorIndexing = on.v12.runtimeDescriptorArray = on.v12.descriptorBindingPartiallyBound = VK_TRUE;
        on.v12.descriptorBindingSampledImageUpdateAfterBind = on.v12.descriptorBindingUpdateUnusedWhilePending = VK_TRUE;
        on.v12.descriptorBindingVariableDescriptorCount = on.v12.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
    }
    on.v13.dynamicRendering = want.dynamicRendering;
    on.v13.synchronization2 = want.synchronization2;
    on.v13.shaderDemoteToHelperInvocation = want.shaderDemoteToHelperInvocation;
    return on;
}

// ORs a caller's structure of one of those three types into the engine's, field by field. After sType and pNext they
// are nothing but VkBool32s: from byte offset @p first (the first field) up to @p end (just past the last field), not
// up to sizeof, which counts the padding at the end. Each field asked for that the GPU lacks is added to @p lacking.
template <typename S>
void Merge(S& into, const S& from, const S& have, size_t first, size_t end, const char* version, std::string& lacking)
{
    const auto field = [&](const S& s, size_t k) { return reinterpret_cast<const VkBool32*>(reinterpret_cast<const char*>(&s) + first)[k]; };
    VkBool32* target = reinterpret_cast<VkBool32*>(reinterpret_cast<char*>(&into) + first);
    for (size_t k = 0; k < (end - first) / sizeof(VkBool32); ++k)
    {
        if (!field(from, k)) continue;
        target[k] = VK_TRUE;
        if (!field(have, k))
            lacking += (lacking.empty() ? "" : ", ") + std::string("feature ") + std::to_string(k) + " of " + version;
    }
}
} // namespace

namespace
{
// Vulkan 1.0's features the engine asks for by name: where each lives in DeviceFeatures, where in
// VkPhysicalDeviceFeatures, and its name for a message. One row a feature; the functions below walk the rows.
struct Feature10
{
    bool DeviceFeatures::*want;                                 // a pointer to a member: which field, of any DeviceFeatures
    VkBool32 VkPhysicalDeviceFeatures::*vulkan;
    const char* name;
};
constexpr Feature10 kFeatures10[] = {
    {&DeviceFeatures::fillModeNonSolid, &VkPhysicalDeviceFeatures::fillModeNonSolid, "fillModeNonSolid"},
    {&DeviceFeatures::wideLines, &VkPhysicalDeviceFeatures::wideLines, "wideLines"},
    {&DeviceFeatures::largePoints, &VkPhysicalDeviceFeatures::largePoints, "largePoints"},
    {&DeviceFeatures::depthClamp, &VkPhysicalDeviceFeatures::depthClamp, "depthClamp"},                       // Lesson 24
    {&DeviceFeatures::shaderClipDistance, &VkPhysicalDeviceFeatures::shaderClipDistance, "shaderClipDistance"},
    {&DeviceFeatures::shaderCullDistance, &VkPhysicalDeviceFeatures::shaderCullDistance, "shaderCullDistance"},
    {&DeviceFeatures::depthBiasClamp, &VkPhysicalDeviceFeatures::depthBiasClamp, "depthBiasClamp"},                 // Lesson 25
    {&DeviceFeatures::samplerAnisotropy, &VkPhysicalDeviceFeatures::samplerAnisotropy, "samplerAnisotropy"},    // Lesson 26
    {&DeviceFeatures::imageCubeArray, &VkPhysicalDeviceFeatures::imageCubeArray, "imageCubeArray"},
    {&DeviceFeatures::sampleRateShading, &VkPhysicalDeviceFeatures::sampleRateShading, "sampleRateShading"},    // Lesson 45
    {&DeviceFeatures::alphaToOne, &VkPhysicalDeviceFeatures::alphaToOne, "alphaToOne"},
};

// Those asked for that the GPU lacks, by name: "fillModeNonSolid, wideLines". Empty: all there.
std::string Lacking10(const DeviceFeatures& want, const VkPhysicalDeviceFeatures& have)
{
    std::string lacking;
    for (const Feature10& f : kFeatures10)
        if (want.*f.want && !(have.*f.vulkan))
            lacking += (lacking.empty() ? "" : ", ") + std::string(f.name);
    return lacking;
}

// The engine's own VkPhysicalDeviceFeatures2, with exactly what was asked for switched on.
VkPhysicalDeviceFeatures2 Wanted10(const DeviceFeatures& want)
{
    VkPhysicalDeviceFeatures2 on{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    for (const Feature10& f : kFeatures10)
        on.features.*f.vulkan = want.*f.want ? VK_TRUE : VK_FALSE;
    return on;
}

// Whether any of them was asked for: the structure is chained only then.
bool AnyWanted10(const DeviceFeatures& want)
{
    for (const Feature10& f : kFeatures10)
        if (want.*f.want) return true;
    return false;
}

// What EnabledFeatures reports of them: what the chained structure turned on, yours merged in.
void Report10(DeviceFeatures& out, const VkPhysicalDeviceFeatures& on)
{
    for (const Feature10& f : kFeatures10)
        out.*f.want = on.*f.vulkan == VK_TRUE;
}

// The four feature structures Create merges into its own rather than chains: their requests are ORed in, so a chain
// hanging off one of them (pNext) would never reach the device.
bool MergedType(VkStructureType type)
{
    return type == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 || type == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES ||
           type == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES || type == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
}
} // namespace

//@@ before 20
Result<Device> Device::Create(const Instance& instance, const DeviceDesc& desc)
{
    (void)instance;   // the GPU in desc came from this instance; nothing more is needed of it here
    const auto fail = [](Error error) {
        LogError() << LogCategory() << error << End();
        return error;
    };

    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(desc.physicalDevice, &properties);
    const ApiVersion version = ApiVersion::FromPacked(properties.apiVersion);
    const bool v11 = CanChainVulkan11Features(version);
    const bool v12 = CanChainVulkan12Features(version);
    const bool v13 = CanChainVulkan13Features(version);

    // 2: refuse what the GPU cannot do, by name, before the driver refuses without one.
    const Supported have = QuerySupported(desc.physicalDevice, version);
    if (std::string lacking = Lacking(desc.features, have); !lacking.empty())
        return fail(Error(ErrorCode::FeatureUnsupported, std::string(properties.deviceName) + " lacks: " + lacking));
    // Vulkan 1.0's features (Lesson 23): their own structure, read whatever the device's version.
    VkPhysicalDeviceFeatures2 have10{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    vkGetPhysicalDeviceFeatures(desc.physicalDevice, &have10.features);
    if (std::string lacking = Lacking10(desc.features, have10.features); !lacking.empty())
        return fail(Error(ErrorCode::FeatureUnsupported, std::string(properties.deviceName) + " lacks: " + lacking));

    // 3: the engine's structures, with your Vulkan 1.1, 1.2 or 1.3 structure merged in; anything else of yours is kept
    // to link in front of them.
    Supported on = Wanted(desc.features);
    VkPhysicalDeviceFeatures2 on10 = Wanted10(desc.features);
    bool merged10 = false, merged11 = false, merged12 = false, merged13 = false;
    std::vector<void*> yours;
    std::string lacking;
    for (void* structure : desc.extensionStructs)
    {
        const auto* base = static_cast<const VkBaseOutStructure*>(structure);
        if (MergedType(base->sType) && base->pNext != nullptr)    // merged, its own chain would be lost: say so
            return fail(Error(ErrorCode::InvalidArgument,
                              "a feature structure of yours (VK_STRUCTURE_TYPE " + std::to_string(static_cast<int>(base->sType)) +
                                  ") points at more structures through pNext; the engine merges it into its own, so they "
                                  "would never reach the device: give each to AddExtensionStruct on its own"));
        switch (static_cast<VkBaseOutStructure*>(structure)->sType)
        {
        case VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2:
        {
            // Its features field holds Vulkan 1.0's 55 VkBool32s, robustBufferAccess first and inheritedQueries last.
            const size_t features = offsetof(VkPhysicalDeviceFeatures2, features);
            Merge(on10, *static_cast<VkPhysicalDeviceFeatures2*>(structure), have10,
                  features + offsetof(VkPhysicalDeviceFeatures, robustBufferAccess),
                  features + offsetof(VkPhysicalDeviceFeatures, inheritedQueries) + sizeof(VkBool32),
                  "Vulkan 1.0 (0 is robustBufferAccess)", lacking);
            merged10 = true;
            break;
        }
        case VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES:
            Merge(on.v11, *static_cast<VkPhysicalDeviceVulkan11Features*>(structure), have.v11,
                  offsetof(VkPhysicalDeviceVulkan11Features, storageBuffer16BitAccess),
                  offsetof(VkPhysicalDeviceVulkan11Features, shaderDrawParameters) + sizeof(VkBool32),
                  "Vulkan 1.1 (0 is storageBuffer16BitAccess)", lacking);
            merged11 = true;
            break;
        case VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES:
            Merge(on.v12, *static_cast<VkPhysicalDeviceVulkan12Features*>(structure), have.v12,
                  offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge),
                  offsetof(VkPhysicalDeviceVulkan12Features, subgroupBroadcastDynamicId) + sizeof(VkBool32),
                  "Vulkan 1.2 (0 is samplerMirrorClampToEdge)", lacking);
            merged12 = true;
            break;
        case VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES:
            if (!v13)
            {
                lacking += (lacking.empty() ? "" : ", ") + std::string("Vulkan 1.3 features on a Vulkan ") +
                           std::to_string(version.Major()) + "." + std::to_string(version.Minor()) + " device";
                break;
            }
            Merge(on.v13, *static_cast<VkPhysicalDeviceVulkan13Features*>(structure), have.v13,
                  offsetof(VkPhysicalDeviceVulkan13Features, robustImageAccess),
                  offsetof(VkPhysicalDeviceVulkan13Features, maintenance4) + sizeof(VkBool32),
                  "Vulkan 1.3 (0 is robustImageAccess)", lacking);
            merged13 = true;
            break;
        default:
            yours.push_back(structure);
        }
    }
    if (!lacking.empty())
        return fail(Error(ErrorCode::FeatureUnsupported, std::string(properties.deviceName) + " lacks: " + lacking));

    // A DeviceDesc filled by hand never met AppendExtensionStruct, so its one rule is checked again here.
    for (size_t i = 0; i < yours.size(); ++i)
        for (size_t j = 0; j < i; ++j)
        {
            const VkStructureType type = static_cast<VkBaseOutStructure*>(yours[i])->sType;
            if (yours[i] == yours[j] || (type == static_cast<VkBaseOutStructure*>(yours[j])->sType && !MayRepeatInChain(type)))
                return fail(Error(ErrorCode::InvalidArgument, "desc.extensionStructs holds a structure of type VK_STRUCTURE_TYPE " +
                                                                  std::to_string(static_cast<int>(type)) +
                                                                  " twice, and Vulkan allows that type only once"));
        }

    // Each engine structure only where the version knows it and something in it was asked for: a FeatureChain.
    FeatureChain chain;
    if (AnyWanted10(desc.features) || merged10)
        chain.Add(reinterpret_cast<ChainNode*>(&on10));           // every Vulkan version has Vulkan 1.0's features
    if (v11 && (desc.features.multiview || merged11)) chain.Add(reinterpret_cast<ChainNode*>(&on.v11));
    if (v12 && (desc.features.timelineSemaphores || desc.features.bufferDeviceAddress || desc.features.shaderFloat16 ||
                desc.features.viewportIndexFromVertex || desc.features.descriptorIndexing || merged12))
        chain.Add(reinterpret_cast<ChainNode*>(&on.v12));
    if (v13 && (desc.features.dynamicRendering || desc.features.synchronization2 ||
                desc.features.shaderDemoteToHelperInvocation || merged13))
        chain.Add(reinterpret_cast<ChainNode*>(&on.v13));

    // 4: the extensions, checked again: if you chose the GPU yourself, selection never ran.
    uint32_t count = 0;
    vkEnumerateDeviceExtensionProperties(desc.physicalDevice, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> offered(count);
    vkEnumerateDeviceExtensionProperties(desc.physicalDevice, nullptr, &count, offered.data());
    std::vector<std::string> available;
    for (uint32_t i = 0; i < count; ++i)
        available.emplace_back(offered[i].extensionName);
    const ExtensionPlan plan = PlanExtensions(available, desc.requiredExtensions, desc.optionalExtensions);
    if (!plan.missingRequired.empty())
    {
        std::string all;
        for (const std::string& name : plan.missingRequired) all += (all.empty() ? "" : ", ") + name;
        return fail(Error(ErrorCode::ExtensionMissing, std::string(properties.deviceName) + " lacks required extensions: " + all));
    }
    std::vector<const char*> names;
    for (const std::string& name : plan.enable)
        names.push_back(name.c_str());

    // 5: one queue, at your priority, in the family chosen.
    VkDeviceQueueCreateInfo queue{};
    queue.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue.queueFamilyIndex = desc.queueFamilyIndex;
    queue.queueCount = 1;
    queue.pQueuePriorities = &desc.queuePriority;              // desc lives until Create returns

    VkDeviceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    info.pNext = LinkExtensionStructs(yours, chain.Head());     // yours first, then the engine's chain as the tail
    info.queueCreateInfoCount = 1;
    info.pQueueCreateInfos = &queue;
    info.enabledExtensionCount = static_cast<uint32_t>(names.size());
    info.ppEnabledExtensionNames = names.data();

    VkDevice handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateDevice(desc.physicalDevice, &info, nullptr, &handle); result < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateDevice", result));

    // 6: keep the device, its GPU and what it has; fetch queue 0 of the family.
    Device out;
    out.device_.Reset(handle);
    out.physical_ = desc.physicalDevice;
    // What EnabledFeatures reports is what reached the device: Lesson 10's features as asked (each was chained, or
    // refused above), and Vulkan 1.0's from Create's own structure alone, so a feature with no row reads false.
    out.enabledFeatures_ = DeviceFeatures{};                    // every Vulkan 1.0 field false
    out.enabledFeatures_.dynamicRendering = desc.features.dynamicRendering;
    out.enabledFeatures_.synchronization2 = desc.features.synchronization2;
    out.enabledFeatures_.shaderDemoteToHelperInvocation = desc.features.shaderDemoteToHelperInvocation;
    out.enabledFeatures_.timelineSemaphores = desc.features.timelineSemaphores;
    out.enabledFeatures_.bufferDeviceAddress = desc.features.bufferDeviceAddress;
    out.enabledFeatures_.descriptorIndexing = desc.features.descriptorIndexing;
    out.enabledFeatures_.shaderFloat16 = desc.features.shaderFloat16;
    out.enabledFeatures_.viewportIndexFromVertex = desc.features.viewportIndexFromVertex;
    out.enabledFeatures_.multiview = desc.features.multiview;
    Report10(out.enabledFeatures_, on10.features);              // yours merged in too
    if (v12) { out.enabledVulkan12_ = on.v12; out.enabledVulkan12_.pNext = nullptr; }   // what BindlessTable reads (Lesson 42)
    out.properties_ = properties;
    VkQueue graphics = VK_NULL_HANDLE;
    vkGetDeviceQueue(handle, desc.queueFamilyIndex, 0, &graphics);
    out.graphicsQueue_ = Queue(graphics, desc.queueFamilyIndex);
    LogInfo() << LogCategory() << "Device created: " << properties.deviceName << ", "
              << static_cast<uint64_t>(plan.enable.size()) << (plan.enable.size() == 1 ? " extension" : " extensions")
              << ", queue family " << desc.queueFamilyIndex << End();
    return out;
}
//@@ end
//@@ step 19
std::vector<VkDeviceQueueCreateInfo> MakeQueueCreateInfos(const DeviceDesc& desc, std::optional<uint32_t> computeFamily)
{
    VkDeviceQueueCreateInfo graphics{};
    graphics.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    graphics.queueFamilyIndex = desc.queueFamilyIndex;
    graphics.queueCount = 1;
    graphics.pQueuePriorities = &desc.queuePriority;            // desc lives until Create returns
    std::vector<VkDeviceQueueCreateInfo> infos{graphics};
    if (computeFamily && *computeFamily != desc.queueFamilyIndex)   // each family once (02802)
    {
        VkDeviceQueueCreateInfo compute = graphics;             // the same, but for its family
        compute.queueFamilyIndex = *computeFamily;
        infos.push_back(compute);
    }
    return infos;
}
//@@ end
//@@ step 20
namespace
{
// The GPU's queue families, as Queues.hpp's choices read them. Presenting is not asked about here: no choice made from
// this list needs it.
std::vector<QueueFamily> QueueFamiliesOf(VkPhysicalDevice gpu)
{
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, nullptr);
    std::vector<VkQueueFamilyProperties> properties(count);
    vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, properties.data());
    std::vector<QueueFamily> families;
    for (uint32_t i = 0; i < count; ++i)
        families.push_back({i, properties[i].queueFlags, properties[i].queueCount, false});
    return families;
}
} // namespace

Result<Device> Device::Create(const Instance& instance, const DeviceDesc& desc)
{
    (void)instance;   // the GPU in desc came from this instance; nothing more is needed of it here
    const auto fail = [](Error error) {
        LogError() << LogCategory() << error << End();
        return error;
    };

    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(desc.physicalDevice, &properties);
    const ApiVersion version = ApiVersion::FromPacked(properties.apiVersion);
    const bool v11 = CanChainVulkan11Features(version);
    const bool v12 = CanChainVulkan12Features(version);
    const bool v13 = CanChainVulkan13Features(version);

    // 2: refuse what the GPU cannot do, by name, before the driver refuses without one.
    const Supported have = QuerySupported(desc.physicalDevice, version);
    if (std::string lacking = Lacking(desc.features, have); !lacking.empty())
        return fail(Error(ErrorCode::FeatureUnsupported, std::string(properties.deviceName) + " lacks: " + lacking));
    // Vulkan 1.0's features (Lesson 23): their own structure, read whatever the device's version.
    VkPhysicalDeviceFeatures2 have10{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    vkGetPhysicalDeviceFeatures(desc.physicalDevice, &have10.features);
    if (std::string lacking = Lacking10(desc.features, have10.features); !lacking.empty())
        return fail(Error(ErrorCode::FeatureUnsupported, std::string(properties.deviceName) + " lacks: " + lacking));

    // 3: the engine's structures, with your Vulkan 1.1, 1.2 or 1.3 structure merged in; anything else of yours is kept
    // to link in front of them.
    Supported on = Wanted(desc.features);
    VkPhysicalDeviceFeatures2 on10 = Wanted10(desc.features);
    bool merged10 = false, merged11 = false, merged12 = false, merged13 = false;
    std::vector<void*> yours;
    std::string lacking;
    for (void* structure : desc.extensionStructs)
    {
        const auto* base = static_cast<const VkBaseOutStructure*>(structure);
        if (MergedType(base->sType) && base->pNext != nullptr)    // merged, its own chain would be lost: say so
            return fail(Error(ErrorCode::InvalidArgument,
                              "a feature structure of yours (VK_STRUCTURE_TYPE " + std::to_string(static_cast<int>(base->sType)) +
                                  ") points at more structures through pNext; the engine merges it into its own, so they "
                                  "would never reach the device: give each to AddExtensionStruct on its own"));
        switch (static_cast<VkBaseOutStructure*>(structure)->sType)
        {
        case VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2:
        {
            // Its features field holds Vulkan 1.0's 55 VkBool32s, robustBufferAccess first and inheritedQueries last.
            const size_t features = offsetof(VkPhysicalDeviceFeatures2, features);
            Merge(on10, *static_cast<VkPhysicalDeviceFeatures2*>(structure), have10,
                  features + offsetof(VkPhysicalDeviceFeatures, robustBufferAccess),
                  features + offsetof(VkPhysicalDeviceFeatures, inheritedQueries) + sizeof(VkBool32),
                  "Vulkan 1.0 (0 is robustBufferAccess)", lacking);
            merged10 = true;
            break;
        }
        case VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES:
            Merge(on.v11, *static_cast<VkPhysicalDeviceVulkan11Features*>(structure), have.v11,
                  offsetof(VkPhysicalDeviceVulkan11Features, storageBuffer16BitAccess),
                  offsetof(VkPhysicalDeviceVulkan11Features, shaderDrawParameters) + sizeof(VkBool32),
                  "Vulkan 1.1 (0 is storageBuffer16BitAccess)", lacking);
            merged11 = true;
            break;
        case VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES:
            Merge(on.v12, *static_cast<VkPhysicalDeviceVulkan12Features*>(structure), have.v12,
                  offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge),
                  offsetof(VkPhysicalDeviceVulkan12Features, subgroupBroadcastDynamicId) + sizeof(VkBool32),
                  "Vulkan 1.2 (0 is samplerMirrorClampToEdge)", lacking);
            merged12 = true;
            break;
        case VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES:
            if (!v13)
            {
                lacking += (lacking.empty() ? "" : ", ") + std::string("Vulkan 1.3 features on a Vulkan ") +
                           std::to_string(version.Major()) + "." + std::to_string(version.Minor()) + " device";
                break;
            }
            Merge(on.v13, *static_cast<VkPhysicalDeviceVulkan13Features*>(structure), have.v13,
                  offsetof(VkPhysicalDeviceVulkan13Features, robustImageAccess),
                  offsetof(VkPhysicalDeviceVulkan13Features, maintenance4) + sizeof(VkBool32),
                  "Vulkan 1.3 (0 is robustImageAccess)", lacking);
            merged13 = true;
            break;
        default:
            yours.push_back(structure);
        }
    }
    if (!lacking.empty())
        return fail(Error(ErrorCode::FeatureUnsupported, std::string(properties.deviceName) + " lacks: " + lacking));

    // A DeviceDesc filled by hand never met AppendExtensionStruct, so its one rule is checked again here.
    for (size_t i = 0; i < yours.size(); ++i)
        for (size_t j = 0; j < i; ++j)
        {
            const VkStructureType type = static_cast<VkBaseOutStructure*>(yours[i])->sType;
            if (yours[i] == yours[j] || (type == static_cast<VkBaseOutStructure*>(yours[j])->sType && !MayRepeatInChain(type)))
                return fail(Error(ErrorCode::InvalidArgument, "desc.extensionStructs holds a structure of type VK_STRUCTURE_TYPE " +
                                                                  std::to_string(static_cast<int>(type)) +
                                                                  " twice, and Vulkan allows that type only once"));
        }

    // Each engine structure only where the version knows it and something in it was asked for: a FeatureChain.
    FeatureChain chain;
    if (AnyWanted10(desc.features) || merged10)
        chain.Add(reinterpret_cast<ChainNode*>(&on10));           // every Vulkan version has Vulkan 1.0's features
    if (v11 && (desc.features.multiview || merged11)) chain.Add(reinterpret_cast<ChainNode*>(&on.v11));
    if (v12 && (desc.features.timelineSemaphores || desc.features.bufferDeviceAddress || desc.features.shaderFloat16 ||
                desc.features.viewportIndexFromVertex || desc.features.descriptorIndexing || merged12))
        chain.Add(reinterpret_cast<ChainNode*>(&on.v12));
    if (v13 && (desc.features.dynamicRendering || desc.features.synchronization2 ||
                desc.features.shaderDemoteToHelperInvocation || merged13))
        chain.Add(reinterpret_cast<ChainNode*>(&on.v13));

    // 4: the extensions, checked again: if you chose the GPU yourself, selection never ran.
    uint32_t count = 0;
    vkEnumerateDeviceExtensionProperties(desc.physicalDevice, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> offered(count);
    vkEnumerateDeviceExtensionProperties(desc.physicalDevice, nullptr, &count, offered.data());
    std::vector<std::string> available;
    for (uint32_t i = 0; i < count; ++i)
        available.emplace_back(offered[i].extensionName);
    const ExtensionPlan plan = PlanExtensions(available, desc.requiredExtensions, desc.optionalExtensions);
    if (!plan.missingRequired.empty())
    {
        std::string all;
        for (const std::string& name : plan.missingRequired) all += (all.empty() ? "" : ", ") + name;
        return fail(Error(ErrorCode::ExtensionMissing, std::string(properties.deviceName) + " lacks required extensions: " + all));
    }
    std::vector<const char*> names;
    for (const std::string& name : plan.enable)
        names.push_back(name.c_str());

    // 5: the queues. One at your priority, in the family chosen; with desc.asyncCompute (Lesson 59), a second, for
    // compute, in another family where the GPU has one. Each family in one create-info at most
    // (VUID-VkDeviceCreateInfo-queueFamilyIndex-02802).
    std::optional<uint32_t> computeFamily;
    if (desc.asyncCompute)
        computeFamily = FindSeparateComputeFamily(QueueFamiliesOf(desc.physicalDevice), desc.queueFamilyIndex);
    const std::vector<VkDeviceQueueCreateInfo> queues = MakeQueueCreateInfos(desc, computeFamily);   // Step 19

    VkDeviceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    info.pNext = LinkExtensionStructs(yours, chain.Head());     // yours first, then the engine's chain as the tail
    info.queueCreateInfoCount = static_cast<uint32_t>(queues.size());   // two only when there is a family for it
    info.pQueueCreateInfos = queues.data();
    info.enabledExtensionCount = static_cast<uint32_t>(names.size());
    info.ppEnabledExtensionNames = names.data();

    VkDevice handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateDevice(desc.physicalDevice, &info, nullptr, &handle); result < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateDevice", result));

    // 6: keep the device, its GPU and what it has; fetch queue 0 of each family asked for.
    Device out;
    out.device_.Reset(handle);
    out.physical_ = desc.physicalDevice;
    // What EnabledFeatures reports is what reached the device: Lesson 10's features as asked (each was chained, or
    // refused above), and Vulkan 1.0's from Create's own structure alone, so a feature with no row reads false.
    out.enabledFeatures_ = DeviceFeatures{};                    // every Vulkan 1.0 field false
    out.enabledFeatures_.dynamicRendering = desc.features.dynamicRendering;
    out.enabledFeatures_.synchronization2 = desc.features.synchronization2;
    out.enabledFeatures_.shaderDemoteToHelperInvocation = desc.features.shaderDemoteToHelperInvocation;
    out.enabledFeatures_.timelineSemaphores = desc.features.timelineSemaphores;
    out.enabledFeatures_.bufferDeviceAddress = desc.features.bufferDeviceAddress;
    out.enabledFeatures_.descriptorIndexing = desc.features.descriptorIndexing;
    out.enabledFeatures_.shaderFloat16 = desc.features.shaderFloat16;
    out.enabledFeatures_.viewportIndexFromVertex = desc.features.viewportIndexFromVertex;
    out.enabledFeatures_.multiview = desc.features.multiview;
    Report10(out.enabledFeatures_, on10.features);              // yours merged in too
    if (v12) { out.enabledVulkan12_ = on.v12; out.enabledVulkan12_.pNext = nullptr; }   // what BindlessTable reads (Lesson 42)
    out.properties_ = properties;
    VkQueue graphics = VK_NULL_HANDLE;
    vkGetDeviceQueue(handle, desc.queueFamilyIndex, 0, &graphics);
    out.graphicsQueue_ = Queue(graphics, desc.queueFamilyIndex);
    if (computeFamily)
    {
        VkQueue compute = VK_NULL_HANDLE;
        vkGetDeviceQueue(handle, *computeFamily, 0, &compute);
        out.computeQueue_ = Queue(compute, *computeFamily);
    }
    LogInfo() << LogCategory() << "Device created: " << properties.deviceName << ", "
              << static_cast<uint64_t>(plan.enable.size()) << (plan.enable.size() == 1 ? " extension" : " extensions")
              << ", queue family " << desc.queueFamilyIndex
              << (computeFamily ? ", compute queue family " + std::to_string(*computeFamily) : std::string()) << End();
    return out;
}

const Queue& Device::ComputeQueue() const noexcept
{
    return computeQueue_.Handle() != VK_NULL_HANDLE ? computeQueue_ : graphicsQueue_;   // its own, or the frame's
}

bool Device::HasAsyncComputeQueue() const noexcept
{
    return computeQueue_.Handle() != VK_NULL_HANDLE;
}
//@@ end


} // namespace FRG::Devices
