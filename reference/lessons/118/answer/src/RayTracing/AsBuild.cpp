#include "Pch.hpp"   // the standard library, for this module (frg/src/RayTracing/Pch.hpp)
#include <RayTracing/AsBuild.hpp>
#include <Core/Log.hpp>
#include <Sync/Sync.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Sync;

namespace FRG::RayTracing
{
//@@ step 10
namespace
{
Error Refuse(ErrorCode code, std::string detail)
{
    Error error{code, std::move(detail)};
    LogError() << LogCategoryName{"AccelerationStructure"} << error << End();
    return error;
}

VkDeviceSize ScratchAlignment(VkPhysicalDevice gpu)
{
    VkPhysicalDeviceAccelerationStructurePropertiesKHR as{};
    as.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR;
    VkPhysicalDeviceProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties.pNext = &as;
    vkGetPhysicalDeviceProperties2(gpu, &properties);
    return as.minAccelerationStructureScratchOffsetAlignment;
}
} // namespace

AccelerationStructure::~AccelerationStructure()
{
    if (structure_ != VK_NULL_HANDLE && destroy_ != nullptr)
        destroy_(device_, structure_, nullptr);           // the structure first; its buffer after, as members go
}

AccelerationStructure::AccelerationStructure(AccelerationStructure&& other) noexcept
    : device_{other.device_}, destroy_{other.destroy_}, structure_{std::exchange(other.structure_, VK_NULL_HANDLE)},
      buffer_{std::move(other.buffer_)}, address_{std::exchange(other.address_, 0u)}, type_{other.type_}, size_{other.size_}
{
}

AccelerationStructure& AccelerationStructure::operator=(AccelerationStructure&& other) noexcept
{
    if (this != &other)
    {
        if (structure_ != VK_NULL_HANDLE && destroy_ != nullptr)
            destroy_(device_, structure_, nullptr);
        device_ = other.device_;
        destroy_ = other.destroy_;
        structure_ = std::exchange(other.structure_, VK_NULL_HANDLE);
        buffer_ = std::move(other.buffer_);
        address_ = std::exchange(other.address_, 0u);
        type_ = other.type_;
        size_ = other.size_;
    }
    return *this;
}

Result<AccelerationStructure> Build(const Device& device, MemoryAllocator& allocator, CommandPool& pool,
                                    const DeviceFunctions& functions, VkAccelerationStructureTypeKHR type,
                                    std::span<const VkAccelerationStructureGeometryKHR> geometries,
                                    std::span<const VkAccelerationStructureBuildRangeInfoKHR> ranges,
                                    VkBuildAccelerationStructureFlagsKHR flags, const std::string& debugName)
{
    if (!functions.Require("vkCmdBuildAccelerationStructuresKHR"))
        return Refuse(ErrorCode::NotSupported, "building an acceleration structure needs VK_KHR_acceleration_structure enabled on the device");
    if (geometries.empty() || geometries.size() != ranges.size())
        return Refuse(ErrorCode::InvalidArgument, "an acceleration structure needs at least one geometry, and one range for each");
    // The sizes.
    VkAccelerationStructureBuildGeometryInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
    info.type = type;
    info.flags = flags;
    info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    info.geometryCount = static_cast<uint32_t>(geometries.size());
    info.pGeometries = geometries.data();
    std::vector<uint32_t> counts;
    for (const auto& r : ranges) counts.push_back(r.primitiveCount);
    VkAccelerationStructureBuildSizesInfoKHR sizes{};
    sizes.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
    functions.vkGetAccelerationStructureBuildSizesKHR(device.Handle(), VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, counts.data(), &sizes);
    // The structure, in a buffer of its own.
    AccelerationStructure out;
    auto storage = BufferBuilder().SetSize(sizes.accelerationStructureSize)
                       .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                       .SetMemory(MemoryUsage::DeviceLocal).SetDebugName(debugName).Build(device, allocator);
    if (!storage) return storage.GetError();
    out.buffer_.emplace(std::move(storage).Value());
    VkAccelerationStructureCreateInfoKHR create{};
    create.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR;
    create.buffer = out.buffer_->Handle();
    create.size = sizes.accelerationStructureSize;
    create.type = type;
    if (const VkResult r = functions.vkCreateAccelerationStructureKHR(device.Handle(), &create, nullptr, &out.structure_); r != VK_SUCCESS)
    {
        Error error{ErrorCode::VulkanCallFailed, "vkCreateAccelerationStructureKHR", r};
        LogError() << LogCategoryName{"AccelerationStructure"} << error << End();
        return error;
    }
    out.device_ = device.Handle();
    out.destroy_ = functions.vkDestroyAccelerationStructureKHR;
    out.type_ = type;
    out.size_ = sizes.accelerationStructureSize;
    if (!debugName.empty())
        device.SetObjectName(VK_OBJECT_TYPE_ACCELERATION_STRUCTURE_KHR, reinterpret_cast<uint64_t>(out.structure_), debugName);
    // Scratch, its address aligned up.
    const VkDeviceSize alignment = std::max<VkDeviceSize>(ScratchAlignment(device.PhysicalHandle()), 1u);
    auto scratch = BufferBuilder().SetSize(sizes.buildScratchSize + alignment)
                       .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                       .SetMemory(MemoryUsage::DeviceLocal).Build(device, allocator);
    if (!scratch) return scratch.GetError();
    auto scratchAddress = scratch->DeviceAddress();
    if (!scratchAddress) return scratchAddress.GetError();
    info.dstAccelerationStructure = out.structure_;
    info.scratchData.deviceAddress = AlignUp(*scratchAddress, alignment);
    // The build, between two barriers, and the wait.
    auto ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                            VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
        const VkAccelerationStructureBuildRangeInfoKHR* first = ranges.data();
        functions.vkCmdBuildAccelerationStructuresKHR(cb, 1u, &info, &first);
        RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                            VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
    });
    if (!ran) return ran.GetError();
    VkAccelerationStructureDeviceAddressInfoKHR where{};
    where.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR;
    where.accelerationStructure = out.structure_;
    out.address_ = functions.vkGetAccelerationStructureDeviceAddressKHR(device.Handle(), &where);
    return out;
}

Result<AccelerationStructure> BuildBottomLevel(const Device& device, MemoryAllocator& allocator, CommandPool& pool,
                                               const DeviceFunctions& functions, std::span<const BlasGeometry> geometries,
                                               std::string debugName)
{
    std::vector<VkAccelerationStructureGeometryKHR> parts;
    std::vector<VkAccelerationStructureBuildRangeInfoKHR> ranges;
    for (const BlasGeometry& g : geometries)
    {
        parts.push_back(g.geometry);
        ranges.push_back(g.range);
    }
    return Build(device, allocator, pool, functions, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, parts, ranges,
                 VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR, debugName);
}

Result<AccelerationStructure> BuildTopLevel(const Device& device, MemoryAllocator& allocator, CommandPool& pool,
                                            const DeviceFunctions& functions,
                                            std::span<const VkAccelerationStructureInstanceKHR> instances, std::string debugName)
{
    if (instances.empty())
        return Refuse(ErrorCode::InvalidArgument, "a top level needs at least one instance");
    const VkDeviceSize bytes = instances.size_bytes();
    auto input = BufferBuilder().SetSize(bytes + 15u)
                     .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                     .SetMemory(MemoryUsage::HostVisible).Build(device, allocator);
    if (!input) return input.GetError();
    auto address = input->DeviceAddress();
    if (!address) return address.GetError();
    const VkDeviceAddress aligned = AlignUp(*address, 16u);                       // instances start on a multiple of 16
    if (auto written = input->Write(std::as_bytes(instances), aligned - *address); !written) return written.GetError();
    VkAccelerationStructureGeometryKHR geometry{};
    geometry.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
    geometry.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    geometry.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    geometry.geometry.instances.data.deviceAddress = aligned;
    VkAccelerationStructureBuildRangeInfoKHR range{};
    range.primitiveCount = static_cast<uint32_t>(instances.size());
    return Build(device, allocator, pool, functions, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR,
                 std::span<const VkAccelerationStructureGeometryKHR>(&geometry, 1u),
                 std::span<const VkAccelerationStructureBuildRangeInfoKHR>(&range, 1u),
                 VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR, debugName);
}
//@@ end
} // namespace FRG::RayTracing
