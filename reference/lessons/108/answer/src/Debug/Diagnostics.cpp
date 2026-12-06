#include "Pch.hpp"   // the standard library, for this module (frg/src/Debug/Pch.hpp)
#include <Debug/Diagnostics.hpp>

using namespace FRG::Core;

namespace FRG::Debug
{

//@@ step 7
Result<DebugUtils> DebugUtils::Load(VkInstance instance)
{
    DebugUtils out;
    auto load = [instance](const char* name) { return vkGetInstanceProcAddr(instance, name); };
    out.name_ = reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(load("vkSetDebugUtilsObjectNameEXT"));
    out.begin_ = reinterpret_cast<PFN_vkCmdBeginDebugUtilsLabelEXT>(load("vkCmdBeginDebugUtilsLabelEXT"));
    out.end_ = reinterpret_cast<PFN_vkCmdEndDebugUtilsLabelEXT>(load("vkCmdEndDebugUtilsLabelEXT"));
    out.insert_ = reinterpret_cast<PFN_vkCmdInsertDebugUtilsLabelEXT>(load("vkCmdInsertDebugUtilsLabelEXT"));
    out.queueBegin_ = reinterpret_cast<PFN_vkQueueBeginDebugUtilsLabelEXT>(load("vkQueueBeginDebugUtilsLabelEXT"));
    out.queueEnd_ = reinterpret_cast<PFN_vkQueueEndDebugUtilsLabelEXT>(load("vkQueueEndDebugUtilsLabelEXT"));
    if (!out.name_ || !out.begin_ || !out.end_ || !out.insert_ || !out.queueBegin_ || !out.queueEnd_)
        return Error(ErrorCode::FeatureUnsupported, "the instance was made without VK_EXT_debug_utils");
    return out;
}

VkResult DebugUtils::Name(VkDevice device, VkObjectType type, uint64_t handle, const char* name) const
{
    VkDebugUtilsObjectNameInfoEXT info{};
    info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT;
    info.objectType = type;
    info.objectHandle = handle;
    info.pObjectName = name;
    return name_(device, &info);
}

void DebugUtils::Begin(VkCommandBuffer cmd, const char* name, std::array<float, 4> colour) const
{
    VkDebugUtilsLabelEXT label{};
    label.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT;
    label.pLabelName = name;
    std::memcpy(label.color, colour.data(), sizeof label.color);
    begin_(cmd, &label);
}

void DebugUtils::End(VkCommandBuffer cmd) const
{
    end_(cmd);
}

void DebugUtils::Insert(VkCommandBuffer cmd, const char* name) const
{
    VkDebugUtilsLabelEXT label{};
    label.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT;
    label.pLabelName = name;
    insert_(cmd, &label);
}

void DebugUtils::BeginQueue(VkQueue queue, const char* name) const
{
    VkDebugUtilsLabelEXT label{};
    label.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT;
    label.pLabelName = name;
    queueBegin_(queue, &label);
}

void DebugUtils::EndQueue(VkQueue queue) const
{
    queueEnd_(queue);
}
//@@ end

//@@ step 8
std::vector<std::string> QueueLabels::Submit(std::span<const LabelEvent> events)
{
    std::vector<std::string> problems;
    for (const LabelEvent& e : events)
    {
        if (e.begin)
        {
            open_.push_back(e.name);
            continue;
        }
        if (open_.empty())
        {
            problems.push_back("a label ended with none open on the queue (VUID-vkCmdEndDebugUtilsLabelEXT-commandBuffer-01912)");
            continue;
        }
        open_.pop_back();   // the innermost
    }
    return problems;
}

std::string QueueLabels::Where() const
{
    std::string where;
    for (const std::string& name : open_) where += (where.empty() ? "" : " > ") + name;
    return where;
}

bool IsDeviceLost(VkResult result) noexcept
{
    return result == VK_ERROR_DEVICE_LOST;
}
//@@ end

//@@ step 9
DeviceFaultSupport QueryDeviceFault(VkPhysicalDevice physical)
{
    DeviceFaultSupport support;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
        if (std::strcmp(e.extensionName, VK_EXT_DEVICE_FAULT_EXTENSION_NAME) == 0) support.extension = true;
    if (!support.extension) return support;
    VkPhysicalDeviceFaultFeaturesEXT fault{};
    fault.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_EXT;
    VkPhysicalDeviceFeatures2 features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features.pNext = &fault;
    vkGetPhysicalDeviceFeatures2(physical, &features);
    support.deviceFault = fault.deviceFault == VK_TRUE;
    support.deviceFaultVendorBinary = fault.deviceFaultVendorBinary == VK_TRUE;
    return support;
}

AddressRange FaultAddressRange(VkDeviceAddress reported, VkDeviceSize precision) noexcept
{
    const VkDeviceSize p = precision == 0u ? 1u : precision;
    return AddressRange{reported & ~(p - 1u), reported | (p - 1u)};
}

namespace
{
const char* AddressTypeName(VkDeviceFaultAddressTypeEXT type)
{
    switch (type)
    {
        case VK_DEVICE_FAULT_ADDRESS_TYPE_NONE_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_NONE_EXT";
        case VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT";
        case VK_DEVICE_FAULT_ADDRESS_TYPE_WRITE_INVALID_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_WRITE_INVALID_EXT";
        case VK_DEVICE_FAULT_ADDRESS_TYPE_EXECUTE_INVALID_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_EXECUTE_INVALID_EXT";
        case VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_UNKNOWN_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_UNKNOWN_EXT";
        case VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_INVALID_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_INVALID_EXT";
        case VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_FAULT_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_FAULT_EXT";
        default: return "an address type this framework does not know";
    }
}

std::string Hex(uint64_t value)
{
    char text[24];
    std::snprintf(text, sizeof text, "0x%llx", static_cast<unsigned long long>(value));
    return text;
}
} // namespace

std::vector<std::string> DescribeFault(std::string_view description, std::span<const VkDeviceFaultAddressInfoEXT> addresses,
                                       std::span<const VkDeviceFaultVendorInfoEXT> vendor, std::span<const KnownRegion> regions)
{
    std::vector<std::string> lines;
    lines.push_back("device fault: " + std::string(description));
    for (const VkDeviceFaultAddressInfoEXT& a : addresses)
    {
        const AddressRange r = FaultAddressRange(a.reportedAddress, a.addressPrecision);
        std::string line = std::string(AddressTypeName(a.addressType)) + " " + Hex(r.lower) + " to " + Hex(r.upper);
        std::string in;
        for (const KnownRegion& k : regions)
            if (k.size > 0u && r.lower <= k.address + (k.size - 1u) && k.address <= r.upper)   // the two ranges overlap
                in += (in.empty() ? "" : ", ") + ("'" + k.name + "'");
        line += in.empty() ? ", in no known buffer" : ", in " + in;
        lines.push_back(line);
    }
    for (const VkDeviceFaultVendorInfoEXT& v : vendor)
        lines.push_back("vendor fault: " + std::string(v.description) + ", code " + Hex(v.vendorFaultCode) + ", data " +
                        Hex(v.vendorFaultData));
    return lines;
}
//@@ end

} // namespace FRG::Debug
