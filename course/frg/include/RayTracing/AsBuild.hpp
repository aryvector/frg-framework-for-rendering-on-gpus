/**
 * @file    AsBuild.hpp
 * @brief   Building an acceleration structure in one call: the bottom level of some triangle meshes, the top level of
 *          some instances. What Lesson 118's GPU test does by hand, kept for every app after it.
 * @details Design discussion: lessons/118-as-memory-management.html
 *
 *          A build is the same ceremony each time: ask the sizes, make a storage buffer and the structure in it, make
 *          scratch memory at the device's alignment, record the build, wait. The choices that are the topic stay the
 *          caller's: the geometry (DescribeTriangles, Lesson 114), the instances (MakeInstance), and the build flags.
 *
 *              const BlasGeometry triangle = DescribeTriangles(mesh);
 *              auto blas = BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&triangle, 1u));
 *              AsInstanceDesc one; one.transform = identity; one.blas = blas->Address();
 *              const auto instance = MakeInstance(one);
 *              auto tlas = BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&*instance, 1u));
 *
 *          Each build is its own submission, waited for. A barrier at its end makes the structure's bytes visible to
 *          every later command that reads acceleration structures, in this submission order: a top level built after,
 *          a shader that traces.
 */
#pragma once

#include <Commands/Command.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/DeviceFunctions.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <RayTracing/AccelerationInputs.hpp>
#include <Resources/Buffer.hpp>

#include <optional>
#include <span>
#include <string>

#include <vulkan/vulkan.h>

namespace FRG::RayTracing
{

/// An acceleration structure and the buffer it lives in, owned together, and its device address.
class AccelerationStructure final
{
public:
    ~AccelerationStructure();
    AccelerationStructure(const AccelerationStructure&) = delete;
    AccelerationStructure& operator=(const AccelerationStructure&) = delete;
    AccelerationStructure(AccelerationStructure&& other) noexcept;
    AccelerationStructure& operator=(AccelerationStructure&& other) noexcept;

    [[nodiscard]] VkAccelerationStructureKHR     Handle() const noexcept { return structure_; }
    /// @brief  What an instance's blas and a shader's acceleration-structure descriptor point at.
    [[nodiscard]] VkDeviceAddress                Address() const noexcept { return address_; }
    [[nodiscard]] VkAccelerationStructureTypeKHR Type() const noexcept { return type_; }
    /// @brief  The bytes the structure takes in its buffer.
    [[nodiscard]] VkDeviceSize                   Size() const noexcept { return size_; }

private:
    friend Core::Result<AccelerationStructure> Build(const Devices::Device&, GpuMemory::MemoryAllocator&, Commands::CommandPool&,
                                                     const Devices::DeviceFunctions&, VkAccelerationStructureTypeKHR,
                                                     std::span<const VkAccelerationStructureGeometryKHR>,
                                                     std::span<const VkAccelerationStructureBuildRangeInfoKHR>,
                                                     VkBuildAccelerationStructureFlagsKHR, const std::string&);
    AccelerationStructure() = default;

    VkDevice                                   device_{VK_NULL_HANDLE};
    PFN_vkDestroyAccelerationStructureKHR      destroy_{nullptr};
    VkAccelerationStructureKHR                 structure_{VK_NULL_HANDLE};
    std::optional<Resources::Buffer>           buffer_;
    VkDeviceAddress                            address_{0u};
    VkAccelerationStructureTypeKHR             type_{VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR};
    VkDeviceSize                               size_{0u};
};

/**
 * @brief   Builds one acceleration structure of @p type from @p geometries and their @p ranges (one each), and waits.
 * @par What must hold
 * In order: the sizes (vkGetAccelerationStructureBuildSizesKHR, with each range's primitiveCount); a device-local
 * buffer of the structure's size with ACCELERATION_STRUCTURE_STORAGE and SHADER_DEVICE_ADDRESS usage; the structure in
 * it at offset 0; a scratch buffer with STORAGE_BUFFER and SHADER_DEVICE_ADDRESS usage, its address aligned up to the
 * device's minAccelerationStructureScratchOffsetAlignment (the buffer made that much larger); then one ImmediateSubmit
 * through @p pool recording: a memory barrier from earlier builds' writes (ACCELERATION_STRUCTURE_BUILD,
 * ACCELERATION_STRUCTURE_WRITE) to this build's reads (ACCELERATION_STRUCTURE_BUILD, ACCELERATION_STRUCTURE_READ), the
 * build, and a barrier from its writes to every later command's reads (ALL_COMMANDS, ACCELERATION_STRUCTURE_READ).
 * Fails, logged once (category AccelerationStructure), with NotSupported if @p functions lacks the extension's
 * functions; with InvalidArgument if @p geometries and @p ranges differ in size, or are empty; a failure of a buffer or
 * of the submit comes back as it was. The allocator must have device addresses on (AllocatorBuilder::SetDeviceAddresses).
 */
[[nodiscard]] Core::Result<AccelerationStructure> Build(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator,
                                                        Commands::CommandPool& pool, const Devices::DeviceFunctions& functions,
                                                        VkAccelerationStructureTypeKHR type,
                                                        std::span<const VkAccelerationStructureGeometryKHR> geometries,
                                                        std::span<const VkAccelerationStructureBuildRangeInfoKHR> ranges,
                                                        VkBuildAccelerationStructureFlagsKHR flags, const std::string& debugName);

/**
 * @brief   A bottom level of @p geometries (DescribeTriangles' results), built for fast tracing
 *          (PREFER_FAST_TRACE), and waited for: Build with each geometry's geometry and range.
 */
[[nodiscard]] Core::Result<AccelerationStructure> BuildBottomLevel(const Devices::Device& device,
                                                                   GpuMemory::MemoryAllocator& allocator,
                                                                   Commands::CommandPool& pool,
                                                                   const Devices::DeviceFunctions& functions,
                                                                   std::span<const BlasGeometry> geometries,
                                                                   std::string debugName = {});

/**
 * @brief   A top level of @p instances (MakeInstance's results), built for fast tracing, and waited for.
 * @par What must hold
 * The instances are copied into a host-visible buffer with ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY and
 * SHADER_DEVICE_ADDRESS usage, at an address that is a multiple of 16 (VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715:
 * the buffer is made 15 bytes larger and the data placed at the first aligned address); the one geometry is of type
 * INSTANCES, its range's primitiveCount the number of instances. No instances is InvalidArgument, logged.
 */
[[nodiscard]] Core::Result<AccelerationStructure> BuildTopLevel(const Devices::Device& device,
                                                                GpuMemory::MemoryAllocator& allocator,
                                                                Commands::CommandPool& pool,
                                                                const Devices::DeviceFunctions& functions,
                                                                std::span<const VkAccelerationStructureInstanceKHR> instances,
                                                                std::string debugName = {});

} // namespace FRG::RayTracing
