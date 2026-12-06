#include "Pch.hpp"   // the standard library, for this module (frg/src/Descriptors/Pch.hpp)
#include <Descriptors/DescriptorCommands.hpp>

#include <Devices/Device.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Descriptors
{
//@@ step 10
bool IsDynamicBuffer(VkDescriptorType type) noexcept
{
    return type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC || type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC;
}

uint32_t CountDynamicOffsets(const std::vector<DescriptorBinding>& bindings) noexcept
{
    uint32_t count = 0u;
    for (const DescriptorBinding& b : bindings)
        if (IsDynamicBuffer(b.type))
            count += b.count;                                   // one offset per element of an array binding
    return count;
}

VkDeviceSize DynamicStride(VkDeviceSize size, VkDeviceSize alignment) noexcept
{
    if (alignment <= 1u)
        return size;
    return (size + alignment - 1u) & ~(alignment - 1u);       // alignment is a power of two (Vulkan says so for both)
}
//@@ end
//@@ step 11

std::vector<std::string> ValidateDynamicOffsets(const std::vector<DescriptorBinding>& bindings,
                                                std::span<const uint32_t> offsets, const VkPhysicalDeviceLimits& limits)
{
    std::vector<std::string> problems;
    const uint32_t expected = CountDynamicOffsets(bindings);
    if (offsets.size() != expected)
    {
        problems.push_back("dynamic offsets: " + std::to_string(offsets.size()) + " given, " + std::to_string(expected) +
                           " needed, one per dynamic descriptor (VUID-vkCmdBindDescriptorSets-dynamicOffsetCount-00359)");
        return problems;                                        // which offset is whose is unknown: nothing more to check
    }
    std::vector<const DescriptorBinding*> dynamic;
    for (const DescriptorBinding& b : bindings)
        if (IsDynamicBuffer(b.type))
            dynamic.push_back(&b);
    std::sort(dynamic.begin(), dynamic.end(),
              [](const DescriptorBinding* a, const DescriptorBinding* b) { return a->binding < b->binding; });
    size_t next = 0u;
    for (const DescriptorBinding* b : dynamic)
    {
        const bool uniform = b->type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
        const VkDeviceSize alignment = uniform ? limits.minUniformBufferOffsetAlignment : limits.minStorageBufferOffsetAlignment;
        for (uint32_t element = 0u; element < b->count; ++element, ++next)
            if (alignment > 1u && offsets[next] % alignment != 0u)
                problems.push_back("dynamic offset " + std::to_string(next) + " (binding " + std::to_string(b->binding) +
                                   ", element " + std::to_string(element) + ") is " + std::to_string(offsets[next]) +
                                   ", not a multiple of " + std::to_string(alignment) +
                                   (uniform ? " (VUID-vkCmdBindDescriptorSets-pDynamicOffsets-01971)"
                                            : " (VUID-vkCmdBindDescriptorSets-pDynamicOffsets-01972)"));
    }
    return problems;
}
//@@ end
//@@ step 12

void BindDescriptorSet(VkCommandBuffer commandBuffer, VkPipelineBindPoint bindPoint, VkPipelineLayout layout,
                       uint32_t setIndex, VkDescriptorSet set, std::span<const uint32_t> dynamicOffsets) noexcept
{
    vkCmdBindDescriptorSets(commandBuffer, bindPoint, layout, setIndex, 1u, &set,
                            static_cast<uint32_t>(dynamicOffsets.size()), dynamicOffsets.data());
}
//@@ end
//@@ step 13

uint32_t MaxPushDescriptors(const Device& device)
{
    // The structure may be chained only where the extension is supported (Vulkan's rule for every pNext structure).
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(device.PhysicalHandle(), nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(device.PhysicalHandle(), nullptr, &count, extensions.data());
    extensions.resize(count);
    const bool supported = std::any_of(extensions.begin(), extensions.end(), [](const VkExtensionProperties& e) {
        return std::strcmp(e.extensionName, VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME) == 0;
    });
    if (!supported)
        return 0u;
    VkPhysicalDevicePushDescriptorPropertiesKHR push{};
    push.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PUSH_DESCRIPTOR_PROPERTIES_KHR;
    VkPhysicalDeviceProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties.pNext = &push;
    vkGetPhysicalDeviceProperties2(device.PhysicalHandle(), &properties);
    return push.maxPushDescriptors;
}

std::vector<std::string> ValidatePushDescriptorLayout(const DescriptorSetLayoutDesc& desc, uint32_t maxPushDescriptors)
{
    std::vector<std::string> problems;
    if ((desc.flags & VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR) == 0u)
        problems.push_back("the set layout lacks VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR: add it with AddFlags");
    if ((desc.flags & VK_DESCRIPTOR_SET_LAYOUT_CREATE_HOST_ONLY_POOL_BIT_EXT) != 0u)
        problems.push_back("a push set layout cannot also have VK_DESCRIPTOR_SET_LAYOUT_CREATE_HOST_ONLY_POOL_BIT_EXT "
                           "(VUID-VkDescriptorSetLayoutCreateInfo-flags-04590)");
    uint64_t total = 0u;
    for (const DescriptorBinding& b : desc.bindings)
    {
        total += b.count;
        const char* what = IsDynamicBuffer(b.type)                          ? "a dynamic buffer (VUID-VkDescriptorSetLayoutCreateInfo-flags-00280)"
                           : b.type == VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK ? "an inline uniform block (VUID-VkDescriptorSetLayoutCreateInfo-flags-02208)"
                           : b.type == VK_DESCRIPTOR_TYPE_MUTABLE_EXT          ? "a mutable descriptor (VUID-VkDescriptorSetLayoutCreateInfo-flags-04591)"
                                                                               : nullptr;
        if (what != nullptr)
            problems.push_back("binding " + std::to_string(b.binding) + " is " + what + ", which a push set layout cannot hold");
        constexpr VkDescriptorBindingFlags notForPush = VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT |
                                                        VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT |
                                                        VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT;
        if ((b.flags & notForPush) != 0u)
            problems.push_back("binding " + std::to_string(b.binding) + " has an update-after-bind, update-unused-while-"
                               "pending or variable-count flag, which a push set layout cannot have "
                               "(VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo-flags-03003)");
    }
    if (total > maxPushDescriptors)
        problems.push_back("the set layout holds " + std::to_string(total) + " descriptors, and a push set layout at most " +
                           std::to_string(maxPushDescriptors) + " (VUID-VkDescriptorSetLayoutCreateInfo-flags-00281)");
    return problems;
}
//@@ end
//@@ step 14

Result<void> PushDescriptors(const Device& device, VkCommandBuffer commandBuffer, VkPipelineBindPoint bindPoint,
                             VkPipelineLayout layout, uint32_t set, const DescriptorWriter& writer)
{
    const auto push = reinterpret_cast<PFN_vkCmdPushDescriptorSetKHR>(
        vkGetDeviceProcAddr(device.Handle(), "vkCmdPushDescriptorSetKHR"));
    if (push == nullptr)
    {
        Error error(ErrorCode::FeatureUnsupported, "vkCmdPushDescriptorSetKHR is not available: the device was made without "
                    "VK_KHR_push_descriptor (DeviceBuilder::AddRequiredExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME))");
        LogError() << LogCategoryName{"DescriptorWriter"} << error << End();
        return error;
    }
    const std::vector<VkWriteDescriptorSet> writes = writer.MakeWrites(VK_NULL_HANDLE);   // dstSet is ignored for a push
    if (writes.empty())
    {
        Error error(ErrorCode::InvalidArgument, "the writer holds no writes, and a push needs at least one "
                    "(VUID-vkCmdPushDescriptorSet-descriptorWriteCount-arraylength)");
        LogError() << LogCategoryName{"DescriptorWriter"} << error << End();
        return error;
    }
    push(commandBuffer, bindPoint, layout, set, static_cast<uint32_t>(writes.size()), writes.data());
    return {};
}
//@@ end
//@@ step 15

std::vector<std::string> ValidateDescriptorCopy(const std::vector<DescriptorBinding>& src,
                                                const std::vector<DescriptorBinding>& dst,
                                                const DescriptorCopy& copy, bool sameSet)
{
    std::vector<std::string> problems;
    const auto find = [](const std::vector<DescriptorBinding>& bindings, uint32_t number) -> const DescriptorBinding* {
        for (const DescriptorBinding& b : bindings)
            if (b.binding == number)
                return &b;
        return nullptr;
    };
    const DescriptorBinding* from = find(src, copy.srcBinding);
    const DescriptorBinding* to = find(dst, copy.dstBinding);
    if (from == nullptr)
        problems.push_back("the source set layout has no binding " + std::to_string(copy.srcBinding) +
                           " (VUID-VkCopyDescriptorSet-srcBinding-00345)");
    else if (from->count == 0u)
        problems.push_back("source binding " + std::to_string(copy.srcBinding) +
                           " has no descriptors (VUID-VkCopyDescriptorSet-srcBinding-12533)");
    if (to == nullptr)
        problems.push_back("the destination set layout has no binding " + std::to_string(copy.dstBinding) +
                           " (VUID-VkCopyDescriptorSet-dstBinding-00347)");
    else if (to->count == 0u)
        problems.push_back("destination binding " + std::to_string(copy.dstBinding) +
                           " has no descriptors (VUID-VkCopyDescriptorSet-dstBinding-12534)");
    if (copy.count == 0u)
        problems.push_back("a copy of no descriptors");
    if (from == nullptr || to == nullptr || from->count == 0u || to->count == 0u || copy.count == 0u)
        return problems;                                        // no ranges or types to compare
    if (uint64_t(copy.srcElement) + copy.count > from->count)
        problems.push_back("the copy reads elements " + std::to_string(copy.srcElement) + " to " +
                           std::to_string(uint64_t(copy.srcElement) + copy.count - 1u) + " of source binding " +
                           std::to_string(copy.srcBinding) + ", which has " + std::to_string(from->count) +
                           " (VUID-VkCopyDescriptorSet-srcArrayElement-00346)");
    if (uint64_t(copy.dstElement) + copy.count > to->count)
        problems.push_back("the copy writes elements " + std::to_string(copy.dstElement) + " to " +
                           std::to_string(uint64_t(copy.dstElement) + copy.count - 1u) + " of destination binding " +
                           std::to_string(copy.dstBinding) + ", which has " + std::to_string(to->count) +
                           " (VUID-VkCopyDescriptorSet-dstArrayElement-00348)");
    if (from->type != to->type)
        problems.push_back("source binding " + std::to_string(copy.srcBinding) + " and destination binding " +
                           std::to_string(copy.dstBinding) + " are of different types (VUID-VkCopyDescriptorSet-dstBinding-02632)");
    if (to->type == VK_DESCRIPTOR_TYPE_SAMPLER && !to->immutableSamplers.empty())
        problems.push_back("destination binding " + std::to_string(copy.dstBinding) + " has immutable samplers, which a "
                           "copy may not replace (VUID-VkCopyDescriptorSet-dstBinding-02753)");
    if (sameSet && copy.srcBinding == copy.dstBinding && copy.srcElement < uint64_t(copy.dstElement) + copy.count &&
        copy.dstElement < uint64_t(copy.srcElement) + copy.count)
        problems.push_back("within one set, the copy's source and destination elements overlap "
                           "(VUID-VkCopyDescriptorSet-srcSet-00349)");
    return problems;
}
//@@ end
//@@ step 16

VkCopyDescriptorSet MakeDescriptorCopy(VkDescriptorSet src, VkDescriptorSet dst, const DescriptorCopy& copy) noexcept
{
    VkCopyDescriptorSet c{};
    c.sType = VK_STRUCTURE_TYPE_COPY_DESCRIPTOR_SET;
    c.srcSet = src;
    c.srcBinding = copy.srcBinding;
    c.srcArrayElement = copy.srcElement;
    c.dstSet = dst;
    c.dstBinding = copy.dstBinding;
    c.dstArrayElement = copy.dstElement;
    c.descriptorCount = copy.count;
    return c;
}

void CopyDescriptors(const Device& device, VkDescriptorSet src, VkDescriptorSet dst, std::span<const DescriptorCopy> copies)
{
    std::vector<VkCopyDescriptorSet> made;
    made.reserve(copies.size());
    for (const DescriptorCopy& copy : copies)
        made.push_back(MakeDescriptorCopy(src, dst, copy));
    vkUpdateDescriptorSets(device.Handle(), 0u, nullptr, static_cast<uint32_t>(made.size()), made.data());
}
//@@ end

} // namespace FRG::Descriptors
