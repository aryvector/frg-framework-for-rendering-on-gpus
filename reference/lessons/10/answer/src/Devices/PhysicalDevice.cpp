#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/PhysicalDevice.hpp>

#include <vulkan/vulkan.h>



namespace FRG::Devices
{
//@@ step 27
namespace
{
DeviceType TypeOf(VkPhysicalDeviceType type)
{
    switch (type)
    {
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:   return DeviceType::DiscreteGpu;
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: return DeviceType::IntegratedGpu;
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:    return DeviceType::VirtualGpu;
    case VK_PHYSICAL_DEVICE_TYPE_CPU:            return DeviceType::Cpu;
    default:                                     return DeviceType::Other;
    }
}
} // namespace

DeviceDescription DescribePhysicalDevice(VkPhysicalDevice device, VkSurfaceKHR surface)
{
    DeviceDescription out;
    out.handle = device;

    // The properties, with the subgroup properties chained on: a structure Vulkan 1.1 added to the query.
    VkPhysicalDeviceSubgroupProperties subgroup{};
    subgroup.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES;
    VkPhysicalDeviceProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties.pNext = &subgroup;
    vkGetPhysicalDeviceProperties2(device, &properties);
    out.name = properties.properties.deviceName;
    out.type = TypeOf(properties.properties.deviceType);
    out.apiVersion = ApiVersion::FromPacked(properties.properties.apiVersion);
    out.subgroupSize = subgroup.subgroupSize;
    out.subgroupOps = SubgroupOps::FromMask(subgroup.supportedOperations);   // SubgroupOp's values are Vulkan's bits

    // Memory: the total of the heaps on the device itself.
    VkPhysicalDeviceMemoryProperties memory{};
    vkGetPhysicalDeviceMemoryProperties(device, &memory);
    for (uint32_t i = 0; i < memory.memoryHeapCount; ++i)
        if (memory.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)
            out.deviceLocalBytes += memory.memoryHeaps[i].size;

    // Extensions: Step 23's two calls; a failed first call, or a negative second one, leaves the list empty.
    uint32_t count = 0;
    if (vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr) == VK_SUCCESS)
    {
        std::vector<VkExtensionProperties> extensions(count);
        if (vkEnumerateDeviceExtensionProperties(device, nullptr, &count, extensions.data()) >= 0)
            for (uint32_t i = 0; i < count; ++i)     // count is what the second call filled
                out.extensions.emplace_back(extensions[i].extensionName);
    }

    // Queue families: two calls again, then what each can do.
    uint32_t familyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &familyCount, nullptr);
    std::vector<VkQueueFamilyProperties> families(familyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &familyCount, families.data());
    for (uint32_t i = 0; i < familyCount; ++i)
    {
        const VkQueueFlags flags = families[i].queueFlags;
        QueueFamilyDescription family;
        family.graphics = (flags & VK_QUEUE_GRAPHICS_BIT) != 0;
        family.compute = (flags & VK_QUEUE_COMPUTE_BIT) != 0;
        // A family that can draw or compute can also transfer, whether or not it says so (the specification's rule).
        family.transfer = (flags & (VK_QUEUE_TRANSFER_BIT | VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) != 0;
        VkBool32 present = VK_FALSE;
        if (surface)
            vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &present);
        family.present = present == VK_TRUE;
        family.queueCount = families[i].queueCount;
        out.queueFamilies.push_back(family);
    }
    return out;
}
//@@ end
} // namespace FRG::Devices
