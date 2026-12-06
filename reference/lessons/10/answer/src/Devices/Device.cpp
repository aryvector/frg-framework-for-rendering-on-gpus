#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/Device.hpp>
#include <Devices/Extensions.hpp>
#include <Devices/FeatureChain.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Core/VkNames.hpp>

using namespace FRG::Core;

namespace FRG::Devices
{
//@@ step 28
FRG_LOG_CATEGORY_FILE(Device)

void Device::DeviceDeleter::operator()(VkDevice handle) const noexcept
{
    if (handle)
        vkDestroyDevice(handle, nullptr);
}

VkDevice Device::Handle() const noexcept
{
    return device_.Get();
}

VkPhysicalDevice Device::PhysicalHandle() const noexcept
{
    return physical_;
}

const Queue& Device::GraphicsQueue() const noexcept
{
    return graphicsQueue_;
}

const DeviceFeatures& Device::EnabledFeatures() const noexcept
{
    return enabledFeatures_;
}

const VkPhysicalDeviceProperties& Device::Properties() const noexcept
{
    return properties_;
}
//@@ end

//@@ step 29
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
//@@ end

//@@ step 30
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
//@@ end

//@@ step 31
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

    // 3: the engine's structures, with your Vulkan 1.1, 1.2 or 1.3 structure merged in; anything else of yours is kept
    // to link in front of them.
    Supported on = Wanted(desc.features);
    bool merged11 = false, merged12 = false, merged13 = false;
    std::vector<void*> yours;
    std::string lacking;
    for (void* structure : desc.extensionStructs)
    {
        switch (static_cast<VkBaseOutStructure*>(structure)->sType)
        {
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
    if (v11 && (desc.features.multiview || merged11)) chain.Add(reinterpret_cast<ChainNode*>(&on.v11));
    if (v12 && (desc.features.timelineSemaphores || desc.features.bufferDeviceAddress || desc.features.shaderFloat16 ||
                desc.features.viewportIndexFromVertex || desc.features.descriptorIndexing || merged12))
        chain.Add(reinterpret_cast<ChainNode*>(&on.v12));
    if (v13 && (desc.features.dynamicRendering || desc.features.synchronization2 ||
                desc.features.shaderDemoteToHelperInvocation || merged13))
        chain.Add(reinterpret_cast<ChainNode*>(&on.v13));

    // 4: the extensions, checked again: if you chose the GPU yourself, selection never ran.
    // Step 23's two calls: a failed first call, or a negative second one, leaves the list empty.
    uint32_t count = 0;
    std::vector<std::string> available;
    if (vkEnumerateDeviceExtensionProperties(desc.physicalDevice, nullptr, &count, nullptr) == VK_SUCCESS)
    {
        std::vector<VkExtensionProperties> offered(count);
        if (vkEnumerateDeviceExtensionProperties(desc.physicalDevice, nullptr, &count, offered.data()) >= 0)
            for (uint32_t i = 0; i < count; ++i)     // count is what the second call filled
                available.emplace_back(offered[i].extensionName);
    }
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
    out.enabledFeatures_ = desc.features;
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

//@@ step 32
Result<Device> DeviceBuilder::Build(const Instance& instance) const
{
    DeviceDesc desc = desc_;
    if (!physicalChosen_)
    {
        // Choose with Lesson 06's functions: every GPU described, the best suitable one, ties to the first.
        std::vector<DeviceDescription> all;
        for (VkPhysicalDevice gpu : instance.EnumeratePhysicalDevices())
            all.push_back(DescribePhysicalDevice(gpu, surface_));
        const std::optional<size_t> best = SelectBestDevice(all, requirements_);
        if (!best)
        {
            std::string reasons = all.empty() ? std::string("no GPU found\n") : DescribeRejections(all, requirements_);
            reasons.pop_back();                                 // the last line's "\n"
            Error error(ErrorCode::NoSuitableDevice, "no physical device meets the requirements:\n" + reasons);
            LogError() << LogCategory() << error << End();
            return error;
        }
        const DeviceDescription& chosen = all[*best];
        desc.physicalDevice = chosen.handle;
        if (!queueChosen_)
            desc.queueFamilyIndex = ScoreDevice(chosen, requirements_).queueFamily.value_or(0u);
        // Which GPU, and why: on a machine with two, the first question asked about any bug.
        static const char* const kTypes[] = {"other", "integrated", "discrete", "virtual", "cpu"};
        LogInfo() << LogCategory() << "Selected " << chosen.name << ": " << kTypes[static_cast<int>(chosen.type)]
                  << ", Vulkan " << chosen.apiVersion.Major() << "." << chosen.apiVersion.Minor() << ", queue family "
                  << desc.queueFamilyIndex << End();
    }
    else if (!queueChosen_)
    {
        // A GPU of yours, but its queue family still to find: judged the same way, so it must also be suitable.
        const DeviceVerdict verdict = ScoreDevice(DescribePhysicalDevice(desc.physicalDevice, surface_), requirements_);
        if (!verdict.suitable || !verdict.queueFamily)
        {
            Error error(ErrorCode::NoSuitableDevice, "the chosen physical device does not meet the requirements: " +
                                                         verdict.rejectReason);
            LogError() << LogCategory() << error << End();
            return error;
        }
        desc.queueFamilyIndex = *verdict.queueFamily;
    }
    return Device::Create(instance, desc);
}
//@@ end

//@@ step 33
Result<uint32_t> Device::FindMemoryType(uint32_t typeBits, VkMemoryPropertyFlags properties) const
{
    VkPhysicalDeviceMemoryProperties memory{};
    vkGetPhysicalDeviceMemoryProperties(physical_, &memory);
    for (uint32_t i = 0; i < memory.memoryTypeCount; ++i)
    {
        const bool allowed = (typeBits >> i) & 1u;
        const bool hasAll = (memory.memoryTypes[i].propertyFlags & properties) == properties;
        if (allowed && hasAll)
            return i;                                           // the first that fits: Vulkan lists the best first
    }
    char text[96];                                          // the longest message is 75 characters
    std::snprintf(text, sizeof text, "no memory type allowed by typeBits 0x%x has the properties 0x%x", typeBits, properties);
    return Error(ErrorCode::NotSupported, text);
}

Result<VkFormat> Device::FindSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling,
                                             VkFormatFeatureFlags features) const
{
    std::string tried;
    for (VkFormat format : candidates)
    {
        VkFormatProperties supported{};
        vkGetPhysicalDeviceFormatProperties(physical_, format, &supported);
        // An image's tiling decides which list of features applies to it.
        const VkFormatFeatureFlags has = tiling == VK_IMAGE_TILING_LINEAR ? supported.linearTilingFeatures
                                                                          : supported.optimalTilingFeatures;
        if ((has & features) == features)
            return format;
        const std::string_view name = NameOf(format);
        tried += (tried.empty() ? "" : ", ") + (name.empty() ? "VkFormat " + std::to_string(static_cast<int>(format)) : std::string(name));
    }
    return Error(ErrorCode::NotSupported, "no candidate format supports the features asked for; tried " + tried);
}

Result<VkFormat> Device::FindSupportedDepthFormat() const
{
    return FindSupportedFormat({VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT},
                               VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
}

VkSampleCountFlagBits Device::MaxUsableSampleCount() const noexcept
{
    // Colour and depth are used together, so the count must be one both allow.
    const VkSampleCountFlags both =
        properties_.limits.framebufferColorSampleCounts & properties_.limits.framebufferDepthSampleCounts;
    for (VkSampleCountFlagBits count : {VK_SAMPLE_COUNT_64_BIT, VK_SAMPLE_COUNT_32_BIT, VK_SAMPLE_COUNT_16_BIT,
                                        VK_SAMPLE_COUNT_8_BIT, VK_SAMPLE_COUNT_4_BIT, VK_SAMPLE_COUNT_2_BIT})
        if (both & count)
            return count;
    return VK_SAMPLE_COUNT_1_BIT;                               // every device allows 1
}
//@@ end

//@@ step 34
Result<void> Device::WaitIdle() const
{
    FRG_CHECK(vkDeviceWaitIdle(device_.Get()));
    return {};
}

Result<void> Queue::WaitIdle() const
{
    FRG_CHECK(vkQueueWaitIdle(handle_));
    return {};
}
//@@ end
} // namespace FRG::Devices
