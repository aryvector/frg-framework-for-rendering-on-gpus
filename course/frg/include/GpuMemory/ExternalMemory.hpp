/**
 * @file    ExternalMemory.hpp
 * @brief   Memory shared with another device or process through a file descriptor or an NT handle, and what the
 *          device says it can share: buffers' memory and semaphores.
 * @details Design discussion: lessons/79-external-memory-and-semaphores.html
 *
 *          One device exports a VkDeviceMemory as a file descriptor (VK_KHR_external_memory_fd); another device,
 *          in this process or another, imports it and reads and writes the same bytes. An OPAQUE_FD handle crosses only
 *          between devices whose deviceUUID and driverUUID both match, and its import must use the allocation size and
 *          memory type it was made with, so those travel with it in ExportedMemory. A successful import takes the file
 *          descriptor: "The application must not perform any operations on the file descriptor after a successful
 *          import."
 *
 *          An NT handle (VK_KHR_external_memory_win32, OPAQUE_WIN32) shares the same memory, with the same rules for
 *          the identifiers, the size and the type (VUID-VkMemoryAllocateInfo-allocationSize-01743), and the opposite
 *          rule for the handle: "Importing memory object payloads from Windows handles does not transfer ownership of
 *          the handle to the Vulkan implementation." The caller closes it with CloseHandle, after an import too.
 */
#pragma once

#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::GpuMemory
{


/// @brief What the device says of sharing one kind of object through one handle type.
struct ExternalSupport final
{
    bool exportable{false};
    bool importable{false};
    bool dedicatedOnly{false};   ///< memory only: an export or import must be a dedicated allocation
};

/// @brief What @p physical says of the memory of a buffer of @p usage, shared through @p handleType.
[[nodiscard]] ExternalSupport QueryExternalBufferSupport(VkPhysicalDevice physical, VkBufferUsageFlags usage,
                                                        VkExternalMemoryHandleTypeFlagBits handleType);

/// @brief What @p physical says of a semaphore shared through @p handleType (dedicatedOnly is always false).
[[nodiscard]] ExternalSupport QueryExternalSemaphoreSupport(VkPhysicalDevice physical,
                                                           VkExternalSemaphoreHandleTypeFlagBits handleType);

/// @brief The two identifiers that decide whether an OPAQUE_FD handle can cross from one device to another.
struct DeviceIds final
{
    std::array<uint8_t, VK_UUID_SIZE> device{};   ///< VkPhysicalDeviceIDProperties::deviceUUID
    std::array<uint8_t, VK_UUID_SIZE> driver{};   ///< VkPhysicalDeviceIDProperties::driverUUID
};

/// @brief The deviceUUID and driverUUID of @p physical.
[[nodiscard]] DeviceIds QueryDeviceIds(VkPhysicalDevice physical);

/// @brief Exported memory and everything an importer needs with it: the handle alone is not enough.
struct ExportedMemory final
{
    int          fd{-1};                 ///< OPAQUE_FD: -1 for none, or taken by a successful import
    void*        win32Handle{nullptr};   ///< OPAQUE_WIN32: the NT handle (a HANDLE), the caller's to close, after an import too
    VkExternalMemoryHandleTypeFlagBits handleType{VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT};
    VkDeviceSize allocationSize{0u};     ///< as allocated by the exporter
    uint32_t     memoryTypeIndex{0u};    ///< as allocated by the exporter
    DeviceIds    ids;                    ///< the exporter's
};

/// @brief What an importer is about to do with an ExportedMemory.
struct MemoryImport final
{
    VkDeviceSize allocationSize{0u};
    uint32_t     memoryTypeIndex{0u};
    DeviceIds    ids;                                   ///< the importer's
    VkExternalMemoryHandleTypeFlags bufferHandleTypes{0u};   ///< the buffer to bind: its VkExternalMemoryBufferCreateInfo
};

/**
 * @brief   What is wrong with importing @p exported as @p import; empty when nothing is. Each problem ends with the rule
 *          it breaks:
 *          * no handle: for OPAQUE_WIN32 and OPAQUE_WIN32_KMT a null win32Handle, for every other type an fd below 0;
 *          * OPAQUE_FD, OPAQUE_WIN32 and OPAQUE_WIN32_KMT only: a deviceUUID or a driverUUID that differs ("Must match",
 *            the specification's compatibility table); an allocation size or a memory type other than the exporter's
 *            (VUID-VkMemoryAllocateInfo-allocationSize-01742 for OPAQUE_FD, -01743 for the two Windows types);
 *          * a buffer whose handle types lack the exported one (VUID-vkBindBufferMemory-memory-02985).
 *          DMA_BUF has "No restriction" on the identifiers and is not held to the exporter's size and type.
 */
[[nodiscard]] std::vector<std::string> ValidateMemoryImport(const ExportedMemory& exported, const MemoryImport& import);

/// @brief Memory allocated for export, and what it was allocated with.
struct ExportableMemory final
{
    VkDeviceMemory memory{VK_NULL_HANDLE};
    VkDeviceSize   allocationSize{0u};
    uint32_t       memoryTypeIndex{0u};
};

/**
 * @brief   Memory for @p buffer that can be exported as @p handleType: the first memory type its requirements allow
 *          with all of @p properties, a VkExportMemoryAllocateInfo naming @p handleType in the chain, and a
 *          VkMemoryDedicatedAllocateInfo for @p buffer when @p dedicated. Not bound: the caller binds it. @p buffer
 *          must have been made with VkExternalMemoryBufferCreateInfo naming @p handleType.
 * @return  FeatureUnsupported when no memory type fits; the VkResult of vkAllocateMemory as VulkanCallFailed.
 */
[[nodiscard]] Core::Result<ExportableMemory> AllocateExportable(
    const Devices::Device& device, VkBuffer buffer, VkMemoryPropertyFlags properties, bool dedicated,
    VkExternalMemoryHandleTypeFlagBits handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT);

/**
 * @brief   @p memory exported as an OPAQUE_FD file descriptor, with its size, type and the device's identifiers. The
 *          descriptor is the caller's: to import, to pass on, or to close.
 * @return  FeatureUnsupported when the device was made without VK_KHR_external_memory_fd (its vkGetMemoryFdKHR is
 *          null); the VkResult of vkGetMemoryFdKHR as VulkanCallFailed.
 */
[[nodiscard]] Core::Result<ExportedMemory> ExportMemoryFd(const Devices::Device& device, const ExportableMemory& memory);

/**
 * @brief   @p exported imported into @p device, for a buffer made with @p bufferHandleTypes. First ValidateMemoryImport,
 *          with this device's identifiers and the exporter's size and type: any problem is InvalidArgument, its detail
 *          the problems joined by "; ", and nothing is imported. On success the descriptor is Vulkan's: exported.fd
 *          becomes -1. On a failed vkAllocateMemory it is still the caller's.
 * @return  The imported memory, the caller's to bind and to free; VulkanCallFailed with vkAllocateMemory's VkResult.
 */
[[nodiscard]] Core::Result<VkDeviceMemory> ImportMemoryFd(const Devices::Device& device, ExportedMemory& exported,
                                                    VkExternalMemoryHandleTypeFlags bufferHandleTypes);

// The Windows pair: write it on Windows. On Linux nothing calls it, and Windows' types are not there to write it with.

/**
 * @brief   @p memory exported as an OPAQUE_WIN32 NT handle, in win32Handle, with its size, type and the device's
 *          identifiers. The handle is the caller's, to import, to pass on, and to close with CloseHandle in the end.
 *          @p memory must have been allocated for OPAQUE_WIN32 (AllocateExportable's handleType).
 * @return  FeatureUnsupported when the device was made without VK_KHR_external_memory_win32 (its
 *          vkGetMemoryWin32HandleKHR is null); the VkResult of vkGetMemoryWin32HandleKHR as VulkanCallFailed.
 */
[[nodiscard]] Core::Result<ExportedMemory> ExportMemoryWin32(const Devices::Device& device, const ExportableMemory& memory);

/**
 * @brief   @p exported imported into @p device through its win32Handle, for a buffer made with @p bufferHandleTypes.
 *          First ValidateMemoryImport, as ImportMemoryFd does: any problem is InvalidArgument, and nothing is imported.
 *          The handle stays the caller's either way, which is why @p exported is const: close it with CloseHandle when
 *          no other import needs it. The imported memory holds its own reference to the payload.
 * @return  The imported memory, the caller's to bind and to free; FeatureUnsupported as ExportMemoryWin32;
 *          VulkanCallFailed with vkAllocateMemory's VkResult.
 */
[[nodiscard]] Core::Result<VkDeviceMemory> ImportMemoryWin32(const Devices::Device& device, const ExportedMemory& exported,
                                                       VkExternalMemoryHandleTypeFlags bufferHandleTypes);

} // namespace FRG::GpuMemory