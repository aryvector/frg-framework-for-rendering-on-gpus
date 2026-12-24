#include "Pch.hpp"   // the standard library, for this module (frg/src/GpuMemory/Pch.hpp)
#include <GpuMemory/ExternalMemory.hpp>

#include <Devices/Device.hpp>

//@@ step 11
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN   // HANDLE and CloseHandle, without the rest of Windows
#endif
#ifndef NOMINMAX
#define NOMINMAX              // and without its min and max macros
#endif
#include <windows.h>
#include <vulkan/vulkan_win32.h>   // vkGetMemoryWin32HandleKHR's types, which vulkan.h leaves out
#endif
//@@ end

using namespace FRG::Core;      // Result, Error, ErrorCode
using namespace FRG::Devices;   // Device

namespace FRG::GpuMemory
{

//@@ step 7
ExternalSupport QueryExternalBufferSupport(VkPhysicalDevice physical, VkBufferUsageFlags usage,
                                           VkExternalMemoryHandleTypeFlagBits handleType)
{
    VkPhysicalDeviceExternalBufferInfo info{};
    info.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_BUFFER_INFO;
    info.usage = usage;
    info.handleType = handleType;
    VkExternalBufferProperties properties{};
    properties.sType = VK_STRUCTURE_TYPE_EXTERNAL_BUFFER_PROPERTIES;
    vkGetPhysicalDeviceExternalBufferProperties(physical, &info, &properties);
    const VkExternalMemoryFeatureFlags f = properties.externalMemoryProperties.externalMemoryFeatures;
    return {(f & VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT) != 0u, (f & VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT) != 0u,
            (f & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT) != 0u};
}

ExternalSupport QueryExternalSemaphoreSupport(VkPhysicalDevice physical, VkExternalSemaphoreHandleTypeFlagBits handleType)
{
    VkPhysicalDeviceExternalSemaphoreInfo info{};
    info.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_SEMAPHORE_INFO;
    info.handleType = handleType;
    VkExternalSemaphoreProperties properties{};
    properties.sType = VK_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_PROPERTIES;
    vkGetPhysicalDeviceExternalSemaphoreProperties(physical, &info, &properties);
    const VkExternalSemaphoreFeatureFlags f = properties.externalSemaphoreFeatures;
    return {(f & VK_EXTERNAL_SEMAPHORE_FEATURE_EXPORTABLE_BIT) != 0u, (f & VK_EXTERNAL_SEMAPHORE_FEATURE_IMPORTABLE_BIT) != 0u,
            false};
}

DeviceIds QueryDeviceIds(VkPhysicalDevice physical)
{
    VkPhysicalDeviceIDProperties id{};
    id.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES;
    VkPhysicalDeviceProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties.pNext = &id;
    vkGetPhysicalDeviceProperties2(physical, &properties);
    DeviceIds ids;
    for (uint32_t k = 0; k < VK_UUID_SIZE; ++k)
    {
        ids.device[k] = id.deviceUUID[k];
        ids.driver[k] = id.driverUUID[k];
    }
    return ids;
}
//@@ end

//@@ step 8
std::vector<std::string> ValidateMemoryImport(const ExportedMemory& exported, const MemoryImport& import)
{
    std::vector<std::string> problems;
    const bool windows = exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT ||
                         exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_KMT_BIT;
    if (windows && exported.win32Handle == nullptr)
        problems.push_back("no handle: none was exported, or it was closed");
    if (!windows && exported.fd < 0) problems.push_back("no file descriptor: none was exported, or an import has taken it");
    if (windows || exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT)
    {
        // The specification's compatibility table: for OPAQUE_FD and the two OPAQUE_WIN32 types, driverUUID and
        // deviceUUID "Must match"; 01742 holds OPAQUE_FD to the exporter's size and type, 01743 the Windows two.
        const std::string vuid = windows ? "01743" : "01742";
        if (exported.ids.device != import.ids.device)
            problems.push_back("the deviceUUIDs differ: an opaque handle crosses only to the same device");
        if (exported.ids.driver != import.ids.driver)
            problems.push_back("the driverUUIDs differ: an opaque handle crosses only to the same driver build");
        if (import.allocationSize != exported.allocationSize)
            problems.push_back("an allocation size of " + std::to_string(import.allocationSize) + ", not the exporter's " +
                               std::to_string(exported.allocationSize) + " (VUID-VkMemoryAllocateInfo-allocationSize-" +
                               vuid + ")");
        if (import.memoryTypeIndex != exported.memoryTypeIndex)
            problems.push_back("memory type " + std::to_string(import.memoryTypeIndex) + ", not the exporter's " +
                               std::to_string(exported.memoryTypeIndex) + " (VUID-VkMemoryAllocateInfo-allocationSize-" +
                               vuid + ")");
    }
    if ((import.bufferHandleTypes & exported.handleType) == 0u)
        problems.push_back("the buffer was not made for this handle type (VUID-vkBindBufferMemory-memory-02985)");
    return problems;
}
//@@ end

//@@ step 9
Result<ExportableMemory> AllocateExportable(const Device& device, VkBuffer buffer, VkMemoryPropertyFlags properties,
                                            bool dedicated, VkExternalMemoryHandleTypeFlagBits handleType)
{
    VkMemoryRequirements requirements;
    vkGetBufferMemoryRequirements(device.Handle(), buffer, &requirements);
    VkPhysicalDeviceMemoryProperties memory;
    vkGetPhysicalDeviceMemoryProperties(device.PhysicalHandle(), &memory);
    uint32_t type = 0u;
    while (type < memory.memoryTypeCount &&
           !(((requirements.memoryTypeBits >> type) & 1u) && (memory.memoryTypes[type].propertyFlags & properties) == properties))
        ++type;
    if (type == memory.memoryTypeCount)
        return Error(ErrorCode::FeatureUnsupported, "no memory type the buffer allows has the properties asked for");
    VkMemoryDedicatedAllocateInfo only{};
    only.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO;
    only.buffer = buffer;
    VkExportMemoryAllocateInfo exportInfo{};
    exportInfo.sType = VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO;
    exportInfo.pNext = dedicated ? &only : nullptr;
    exportInfo.handleTypes = handleType;
    VkMemoryAllocateInfo allocate{};
    allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocate.pNext = &exportInfo;
    allocate.allocationSize = requirements.size;
    allocate.memoryTypeIndex = type;
    ExportableMemory out{VK_NULL_HANDLE, requirements.size, type};
    const VkResult r = vkAllocateMemory(device.Handle(), &allocate, nullptr, &out.memory);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkAllocateMemory for export", r);
    return out;
}

Result<ExportedMemory> ExportMemoryFd(const Device& device, const ExportableMemory& memory)
{
    const auto getFd = reinterpret_cast<PFN_vkGetMemoryFdKHR>(vkGetDeviceProcAddr(device.Handle(), "vkGetMemoryFdKHR"));
    if (getFd == nullptr)
        return Error(ErrorCode::FeatureUnsupported, "the device was made without VK_KHR_external_memory_fd");
    VkMemoryGetFdInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_MEMORY_GET_FD_INFO_KHR;
    info.memory = memory.memory;
    info.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
    ExportedMemory out;
    const VkResult r = getFd(device.Handle(), &info, &out.fd);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkGetMemoryFdKHR", r);
    out.allocationSize = memory.allocationSize;   // what an import must use (01742)
    out.memoryTypeIndex = memory.memoryTypeIndex;
    out.ids = QueryDeviceIds(device.PhysicalHandle());
    return out;
}
//@@ end

//@@ step 10
Result<VkDeviceMemory> ImportMemoryFd(const Device& device, ExportedMemory& exported, VkExternalMemoryHandleTypeFlags bufferHandleTypes)
{
    const MemoryImport import{exported.allocationSize, exported.memoryTypeIndex, QueryDeviceIds(device.PhysicalHandle()),
                              bufferHandleTypes};
    const std::vector<std::string> problems = ValidateMemoryImport(exported, import);
    if (!problems.empty())
    {
        std::string detail;
        for (const std::string& p : problems) detail += (detail.empty() ? "" : "; ") + p;
        return Error(ErrorCode::InvalidArgument, detail);
    }
    VkImportMemoryFdInfoKHR importInfo{};
    importInfo.sType = VK_STRUCTURE_TYPE_IMPORT_MEMORY_FD_INFO_KHR;
    importInfo.handleType = exported.handleType;
    importInfo.fd = exported.fd;
    VkMemoryAllocateInfo allocate{};
    allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocate.pNext = &importInfo;
    allocate.allocationSize = exported.allocationSize;
    allocate.memoryTypeIndex = exported.memoryTypeIndex;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    const VkResult r = vkAllocateMemory(device.Handle(), &allocate, nullptr, &memory);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkAllocateMemory importing a file descriptor", r);
    exported.fd = -1;   // Vulkan's now: "must not perform any operations on the file descriptor after a successful import"
    return memory;
}
//@@ end

//@@ step 11
#ifdef _WIN32
Result<ExportedMemory> ExportMemoryWin32(const Device& device, const ExportableMemory& memory)
{
    const auto getHandle = reinterpret_cast<PFN_vkGetMemoryWin32HandleKHR>(
        vkGetDeviceProcAddr(device.Handle(), "vkGetMemoryWin32HandleKHR"));
    if (getHandle == nullptr)
        return Error(ErrorCode::FeatureUnsupported, "the device was made without VK_KHR_external_memory_win32");
    VkMemoryGetWin32HandleInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_MEMORY_GET_WIN32_HANDLE_INFO_KHR;
    info.memory = memory.memory;
    info.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
    ExportedMemory out;
    out.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
    HANDLE handle = nullptr;
    const VkResult r = getHandle(device.Handle(), &info, &handle);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkGetMemoryWin32HandleKHR", r);
    out.win32Handle = handle;                      // the caller's, to close with CloseHandle
    out.allocationSize = memory.allocationSize;    // what an import must use (01743)
    out.memoryTypeIndex = memory.memoryTypeIndex;
    out.ids = QueryDeviceIds(device.PhysicalHandle());
    return out;
}

Result<VkDeviceMemory> ImportMemoryWin32(const Device& device, const ExportedMemory& exported,
                                         VkExternalMemoryHandleTypeFlags bufferHandleTypes)
{
    const MemoryImport import{exported.allocationSize, exported.memoryTypeIndex, QueryDeviceIds(device.PhysicalHandle()),
                              bufferHandleTypes};
    const std::vector<std::string> problems = ValidateMemoryImport(exported, import);
    if (!problems.empty())
    {
        std::string detail;
        for (const std::string& p : problems) detail += (detail.empty() ? "" : "; ") + p;
        return Error(ErrorCode::InvalidArgument, detail);
    }
    VkImportMemoryWin32HandleInfoKHR importInfo{};
    importInfo.sType = VK_STRUCTURE_TYPE_IMPORT_MEMORY_WIN32_HANDLE_INFO_KHR;
    importInfo.handleType = exported.handleType;
    importInfo.handle = static_cast<HANDLE>(exported.win32Handle);
    VkMemoryAllocateInfo allocate{};
    allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocate.pNext = &importInfo;
    allocate.allocationSize = exported.allocationSize;
    allocate.memoryTypeIndex = exported.memoryTypeIndex;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    const VkResult r = vkAllocateMemory(device.Handle(), &allocate, nullptr, &memory);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkAllocateMemory importing an NT handle", r);
    return memory;   // the handle is still the caller's: an import from a Windows handle does not take it
}
#endif
//@@ end

} // namespace FRG::GpuMemory
