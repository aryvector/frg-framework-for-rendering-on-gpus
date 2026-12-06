#include "Pch.hpp"   // the standard library, for this module (frg/src/Descriptors/Pch.hpp)
#include <Descriptors/Robustness.hpp>

#include <Devices/Device.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Descriptors
{

//@@ step 7
RobustnessSupport QueryRobustness(VkPhysicalDevice physical)
{
    RobustnessSupport support;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
        if (std::strcmp(e.extensionName, VK_EXT_ROBUSTNESS_2_EXTENSION_NAME) == 0) support.robustness2 = true;
    VkPhysicalDeviceRobustness2FeaturesEXT features2{};
    features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT;
    VkPhysicalDeviceFeatures2 features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features.pNext = support.robustness2 ? &features2 : nullptr;   // the extension's structure only where it is known
    vkGetPhysicalDeviceFeatures2(physical, &features);
    support.robustBufferAccess = features.features.robustBufferAccess == VK_TRUE;
    if (!support.robustness2) return support;
    support.robustBufferAccess2 = features2.robustBufferAccess2 == VK_TRUE;
    support.robustImageAccess2 = features2.robustImageAccess2 == VK_TRUE;
    support.nullDescriptor = features2.nullDescriptor == VK_TRUE;
    VkPhysicalDeviceRobustness2PropertiesEXT properties2{};
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_PROPERTIES_EXT;
    VkPhysicalDeviceProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties.pNext = &properties2;
    vkGetPhysicalDeviceProperties2(physical, &properties);
    support.storageAlignment = properties2.robustStorageBufferAccessSizeAlignment;
    support.uniformAlignment = properties2.robustUniformBufferAccessSizeAlignment;
    return support;
}
//@@ end

//@@ step 8
Result<RobustnessPlan> PlanRobustness(const RobustnessSupport& support, const RobustnessRequest& request)
{
    RobustnessPlan plan;
    plan.robustBufferAccess = request.bufferAccess || request.bufferAccess2;   // robustBufferAccess2 needs it (04000)
    plan.robustBufferAccess2 = request.bufferAccess2;
    plan.robustImageAccess2 = request.imageAccess2;
    plan.nullDescriptor = request.nullDescriptor;
    plan.needsRobustness2 = plan.robustBufferAccess2 || plan.robustImageAccess2 || plan.nullDescriptor;
    std::string lacking;
    auto need = [&](bool wanted, bool supported, const char* name) {
        if (wanted && !supported) lacking += (lacking.empty() ? "" : ", ") + std::string(name);
    };
    need(plan.robustBufferAccess, support.robustBufferAccess, "robustBufferAccess");
    need(plan.robustBufferAccess2, support.robustBufferAccess2, "robustBufferAccess2");
    need(plan.robustImageAccess2, support.robustImageAccess2, "robustImageAccess2");
    need(plan.nullDescriptor, support.nullDescriptor, "nullDescriptor");
    if (!lacking.empty()) return Error(ErrorCode::FeatureUnsupported, "the device lacks " + lacking);
    return plan;
}

void ApplyRobustness(DeviceBuilder& builder, const RobustnessPlan& plan, RobustnessChain& chain)
{
    if (plan.robustBufferAccess)
    {
        chain.core.features.robustBufferAccess = VK_TRUE;
        builder.AddExtensionStruct(&chain.core);
    }
    if (plan.needsRobustness2)
    {
        chain.robustness2.robustBufferAccess2 = plan.robustBufferAccess2 ? VK_TRUE : VK_FALSE;
        chain.robustness2.robustImageAccess2 = plan.robustImageAccess2 ? VK_TRUE : VK_FALSE;
        chain.robustness2.nullDescriptor = plan.nullDescriptor ? VK_TRUE : VK_FALSE;
        builder.AddExtensionStruct(&chain.robustness2);
        builder.AddRequiredExtension(VK_EXT_ROBUSTNESS_2_EXTENSION_NAME);
    }
}
//@@ end

//@@ step 9
VkDeviceSize RobustRangeBytes(VkDeviceSize bufferBytes, VkDeviceSize offset, VkDeviceSize range, VkDeviceSize alignment) noexcept
{
    const VkDeviceSize bytes = range == VK_WHOLE_SIZE ? bufferBytes - offset : range;
    return (bytes + alignment - 1u) & ~(alignment - 1u);   // up to the next multiple of a power of two
}
//@@ end

//@@ step 10
std::vector<std::string> ValidateNullDescriptors(std::span<const VkWriteDescriptorSet> writes, bool nullDescriptorEnabled)
{
    std::vector<std::string> problems;
    for (size_t w = 0; w < writes.size(); ++w)
    {
        const VkWriteDescriptorSet& write = writes[w];
        for (uint32_t e = 0; e < write.descriptorCount; ++e)
        {
            const std::string at = "write " + std::to_string(w) + ", element " + std::to_string(e) + ": ";
            switch (write.descriptorType)
            {
            case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
            case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER:
            case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC:
            case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC:
            {
                if (write.pBufferInfo == nullptr || write.pBufferInfo[e].buffer != VK_NULL_HANDLE) break;
                const VkDescriptorBufferInfo& info = write.pBufferInfo[e];
                if (!nullDescriptorEnabled)
                    problems.push_back(at + "no buffer, and the nullDescriptor feature is not enabled "
                                            "(VUID-VkDescriptorBufferInfo-buffer-02998)");
                if (info.offset != 0u || info.range != VK_WHOLE_SIZE)
                    problems.push_back(at + "no buffer, so offset 0 and range VK_WHOLE_SIZE, not " +
                                       std::to_string(info.offset) + " and " +
                                       (info.range == VK_WHOLE_SIZE ? std::string("VK_WHOLE_SIZE") : std::to_string(info.range)) +
                                       " (VUID-VkDescriptorBufferInfo-buffer-02999)");
                break;
            }
            case VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:
            case VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
            case VK_DESCRIPTOR_TYPE_STORAGE_IMAGE:
                if (write.pImageInfo != nullptr && write.pImageInfo[e].imageView == VK_NULL_HANDLE && !nullDescriptorEnabled)
                    problems.push_back(at + "no image view, and the nullDescriptor feature is not enabled "
                                            "(VUID-VkWriteDescriptorSet-descriptorType-02997)");
                break;
            case VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT:
                if (write.pImageInfo != nullptr && write.pImageInfo[e].imageView == VK_NULL_HANDLE)
                    problems.push_back(at + "no image view for an input attachment, which the nullDescriptor feature "
                                            "does not allow (VUID-VkWriteDescriptorSet-descriptorType-07683)");
                break;
            case VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER:
            case VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER:
                if (write.pTexelBufferView != nullptr && write.pTexelBufferView[e] == VK_NULL_HANDLE && !nullDescriptorEnabled)
                    problems.push_back(at + "no texel buffer view, and the nullDescriptor feature is not enabled "
                                            "(VUID-VkWriteDescriptorSet-descriptorType-02995)");
                break;
            default:
                break;
            }
        }
    }
    return problems;
}
//@@ end

} // namespace FRG::Descriptors
