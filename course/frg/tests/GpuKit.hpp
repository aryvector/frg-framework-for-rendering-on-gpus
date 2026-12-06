/**
 * @file    GpuKit.hpp
 * @brief   What GPU tests from Lesson 15 on share: your device, allocator and command pool, and a way to see what the GPU wrote.
 * @details On the heap, and the device in place before the allocator and pool are made: both keep a pointer to it, so moving
 *          it afterwards leaves them pointing at an empty shell (measured in Lesson 15: vkAllocateCommandBuffers: Invalid device).
 */
#pragma once

#include "GpuDevice.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <GpuMemory/MemoryAllocator.hpp>

#include <cstring>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace FRG::Test
{
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;

struct Kit final
{
    Gpu                            gpu;
    std::optional<MemoryAllocator> allocator;
    std::optional<MemoryAllocator> ownBlocks;   ///< one block per buffer: acceleration-structure build input (MakeBuffer)
    std::optional<CommandPool>     pool;
    explicit Kit(Gpu&& g) : gpu(std::move(g)) {}
    Kit(const Kit&) = delete;
    Kit& operator=(const Kit&) = delete;
    ~Kit() { pool.reset(); ownBlocks.reset(); allocator.reset(); }
};

/// @p synchronizationValidation: the validation layer checks every barrier too (Lesson 26; MakeGpu).
inline std::unique_ptr<Kit> MakeKit(const std::function<void(DeviceBuilder&)>& tweak = {}, bool deviceAddresses = false,
                                    bool synchronizationValidation = false)
{
    auto kit = std::make_unique<Kit>(MakeGpu(tweak, synchronizationValidation));
    auto allocator = AllocatorBuilder().SetDeviceAddresses(deviceAddresses).Build(kit->gpu.device);
    REQUIRE_MESSAGE(allocator, "no allocator: " << (allocator ? "" : allocator.GetError().Detail()));
    kit->allocator.emplace(std::move(allocator).Value());
    auto own = AllocatorBuilder().SetDeviceAddresses(deviceAddresses).SetBlockSize(1u).Build(kit->gpu.device);
    REQUIRE_MESSAGE(own, "no allocator: " << (own ? "" : own.GetError().Detail()));
    kit->ownBlocks.emplace(std::move(own).Value());
    CommandPoolDesc desc;
    desc.queueFamily = kit->gpu.device.GraphicsQueue().FamilyIndex();
    auto pool = CommandPool::Create(kit->gpu.device, desc);
    REQUIRE_MESSAGE(pool, "no command pool: " << (pool ? "" : pool.GetError().Detail()));
    kit->pool.emplace(std::move(pool).Value());
    return kit;
}

inline Buffer MakeBuffer(Kit& kit, VkDeviceSize size, VkBufferUsageFlags usage, MemoryUsage memory)
{
    // Build input of an acceleration structure: instances must start on a multiple of 16 bytes
    // (VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715), and the buffer's own alignment need not give that: on an
    // AMD Radeon RX 9070 XT one came out at ...6cc (9 November). A block of its own starts the buffer at the block's
    // start, which vkAllocateMemory aligns for any resource.
    const bool buildInput = (usage & VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR) != 0u;
    auto b = BufferBuilder().SetSize(size).AddUsage(usage).SetMemory(memory).Build(kit.gpu.device, buildInput ? *kit.ownBlocks : *kit.allocator);
    REQUIRE_MESSAGE(b, "no buffer: " << (b ? "" : b.GetError().Detail()));
    return std::move(b).Value();
}

/// Records, submits and waits; a failure is a failed REQUIRE naming why.
inline void Run(Kit& kit, const std::function<void(VkCommandBuffer)>& record)
{
    auto ran = ImmediateSubmit(kit.gpu.device, *kit.pool, record);
    REQUIRE_MESSAGE(ran, "the commands did not run: " << (ran ? "" : ran.GetError().Detail()));
}

/// The 32-bit words a host-visible buffer holds. Read without Buffer::Invalidate: the course's GPU's memory is coherent
/// (Lesson 16), and a test from Lesson 15 cannot call Lesson 16's function. On memory that is not coherent, a read-back
/// needs the invalidate after the fence.
inline std::vector<uint32_t> Words(const Buffer& b, size_t count)
{
    std::vector<uint32_t> out(count);
    std::memcpy(out.data(), b.MappedData(), count * 4u);
    return out;
}

} // namespace FRG::Test
