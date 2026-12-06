#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/DeviceFeatureSet.hpp>
#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;

namespace FRG::Devices
{
// Lesson 10's helpers, as you wrote them there.
namespace
{
const FeatureStructInfo* FindFeatureStruct(VkStructureType sType) noexcept
{
    for (const FeatureStructInfo& s : kFeatureStructs)
        if (s.sType == sType)
            return &s;
    return nullptr;
}

bool Listed(const std::vector<std::string>& names, std::string_view name)
{
    return std::find(names.begin(), names.end(), name) != names.end();
}

std::vector<std::string> ExtensionsOf(VkPhysicalDevice gpu)
{
    // Step 23's two calls: a failed first call, or a negative second one, gives an empty list.
    uint32_t count = 0u;
    if (vkEnumerateDeviceExtensionProperties(gpu, nullptr, &count, nullptr) != VK_SUCCESS)
        return {};
    std::vector<VkExtensionProperties> properties(count);
    if (vkEnumerateDeviceExtensionProperties(gpu, nullptr, &count, properties.data()) < 0)
        return {};
    std::vector<std::string> names;
    for (uint32_t i = 0; i < count; ++i)             // count is what the second call filled
        names.emplace_back(properties[i].extensionName);
    return names;
}

// For each feature in asked: does the GPU have it? One vkGetPhysicalDeviceFeatures2 for them all.
std::vector<bool> HasFeatures(VkPhysicalDevice gpu, std::span<const FeatureRequest> asked,
                              const std::vector<std::string>& extensions)
{
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(gpu, &properties);
    const ApiVersion version = ApiVersion::FromPacked(properties.apiVersion);
    // A structure the GPU cannot know must not be chained: its extension missing, or its Vulkan newer than the GPU's.
    auto knows = [&](const FeatureStructInfo& s) {
        if (!s.extension.empty())
            return Listed(extensions, s.extension);
        const uint32_t minor = static_cast<uint32_t>(s.version.back() - '0');   // "1.0" to "1.4"
        return ApiVersion{1u, minor, 0u} <= version;
    };
    // The structures to ask with: MakeStructures types them; zero them again after the header, to be filled in.
    std::vector<FeatureRequest> askable;
    for (const FeatureRequest& r : asked)
    {
        const FeatureStructInfo* s = FindFeatureStruct(r.sType);
        if (s != nullptr && knows(*s) && r.sType != VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2)
            askable.push_back(r);
    }
    FeatureStructures query = DeviceFeatureSet::MakeStructures(askable);
    for (void* structure : query.Pointers())
    {
        const FeatureStructInfo* s = FindFeatureStruct(static_cast<VkBaseOutStructure*>(structure)->sType);
        std::memset(static_cast<std::byte*>(structure) + sizeof(VkBaseOutStructure), 0, s->size - sizeof(VkBaseOutStructure));
    }
    VkPhysicalDeviceFeatures2 head{};                      // Vulkan 1.0's features are in the head itself
    head.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    head.pNext = LinkExtensionStructs(query.Pointers());
    vkGetPhysicalDeviceFeatures2(gpu, &head);

    std::vector<bool> has;
    for (const FeatureRequest& r : asked)
    {
        const FeatureStructInfo* s = FindFeatureStruct(r.sType);
        if (s == nullptr || !knows(*s))
        {
            has.push_back(false);                          // not asked: the GPU cannot have it
            continue;
        }
        const void* from = r.sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 ? static_cast<const void*>(&head)
                                                                                     : query.Find(r.sType);
        VkBool32 value = VK_FALSE;
        std::memcpy(&value, static_cast<const std::byte*>(from) + r.offset, sizeof value);
        has.push_back(value == VK_TRUE);
    }
    return has;
}
} // namespace

//@@ before 20
Result<void> DeviceFeatureSet::ApplyTo(DeviceBuilder& builder, VkPhysicalDevice gpu)
{
    const std::vector<std::string> missing = Missing(gpu);
    if (!missing.empty())
    {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(gpu, &properties);
        std::string list;
        for (const std::string& m : missing)
            list += (list.empty() ? "" : ", ") + m;
        Error error{ErrorCode::FeatureUnsupported, std::string(properties.deviceName) + " lacks: " + list};
        LogError() << LogCategoryName{"Device"} << error << End();
        return error;
    }
    const std::vector<std::string> extensions = ExtensionsOf(gpu);
    builder.SetPhysicalDevice(gpu).SetComputeRequired(compute_);
    enabledExtensions_.clear();
    for (const std::string& e : requiredExtensions_)
        enabledExtensions_.push_back(e);
    for (const std::string& e : optionalExtensions_)
        if (Listed(extensions, e))
            enabledExtensions_.push_back(e);
    for (const std::string& e : enabledExtensions_)
        builder.AddRequiredExtension(e);                   // optional ones too: the GPU is known to have them

    const std::vector<bool> has = HasFeatures(gpu, features_, extensions);
    enabled_.clear();
    for (size_t i = 0; i < features_.size(); ++i)
        if (features_[i].required || has[i])
            enabled_.push_back(features_[i]);
    structures_ = MakeStructures(enabled_);                // kept here: Build reads them later
    for (void* structure : structures_.Pointers())
        builder.AddExtensionStruct(structure);
    return Ok();
}
//@@ end
//@@ step 20
Result<void> DeviceFeatureSet::ApplyTo(DeviceBuilder& builder, VkPhysicalDevice gpu)
{
    const std::vector<std::string> missing = Missing(gpu);
    if (!missing.empty())
    {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(gpu, &properties);
        std::string list;
        for (const std::string& m : missing)
            list += (list.empty() ? "" : ", ") + m;
        Error error{ErrorCode::FeatureUnsupported, std::string(properties.deviceName) + " lacks: " + list};
        LogError() << LogCategoryName{"Device"} << error << End();
        return error;
    }
    const std::vector<std::string> extensions = ExtensionsOf(gpu);
    builder.SetPhysicalDevice(gpu).SetComputeRequired(compute_).SetAsyncCompute(asyncCompute_);   // Lesson 59
    enabledExtensions_.clear();
    for (const std::string& e : requiredExtensions_)
        enabledExtensions_.push_back(e);
    for (const std::string& e : optionalExtensions_)
        if (Listed(extensions, e))
            enabledExtensions_.push_back(e);
    for (const std::string& e : enabledExtensions_)
        builder.AddRequiredExtension(e);                   // optional ones too: the GPU is known to have them

    const std::vector<bool> has = HasFeatures(gpu, features_, extensions);
    enabled_.clear();
    for (size_t i = 0; i < features_.size(); ++i)
        if (features_[i].required || has[i])
            enabled_.push_back(features_[i]);
    structures_ = MakeStructures(enabled_);                // kept here: Build reads them later
    for (void* structure : structures_.Pointers())
        builder.AddExtensionStruct(structure);
    return Ok();
}
//@@ end
} // namespace FRG::Devices
