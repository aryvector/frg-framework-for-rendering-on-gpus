#include "Pch.hpp"   // the standard library, for this module (frg/src/GpuMemory/Pch.hpp)
#include <GpuMemory/MemoryAllocator.hpp>
#include <Devices/Device.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::GpuMemory
{
// Lesson 11's helpers, as in your file: the new code below uses them.
namespace
{
// What each kind of use asks of a memory type, best first: the first set some type has every property of wins.
std::vector<VkMemoryPropertyFlags> Preferences(MemoryUsage usage)
{
    switch (usage)
    {
    case MemoryUsage::HostVisible:
        return {VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT};
    case MemoryUsage::HostCached:
        return {VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT};
    case MemoryUsage::DeviceLocal:
    default:
        return {VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, 0u};       // 0: any type at all, if none is device-local
    }
}

const char* UsageName(MemoryUsage usage)
{
    switch (usage)
    {
    case MemoryUsage::HostVisible: return "host visible";
    case MemoryUsage::HostCached:  return "host cached";
    default:                       return "device local";
    }
}
} // namespace

//@@ step 9
VkDeviceSize MappedAlignment(VkDeviceSize alignment, VkMemoryPropertyFlags properties, VkDeviceSize atomSize) noexcept
{
    const bool hostVisible = (properties & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0u;
    const bool coherent = (properties & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0u;
    return hostVisible && !coherent ? std::max(alignment, atomSize) : alignment;   // both powers of two
}
//@@ end

//@@ step 10
VkMappedMemoryRange MakeMappedRange(VkDeviceMemory memory, VkDeviceSize memorySize, VkDeviceSize offset,
                                    VkDeviceSize size, VkDeviceSize atomSize) noexcept
{
    const VkDeviceSize atom = atomSize > 0u ? atomSize : 1u;
    VkMappedMemoryRange range{};
    range.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
    range.memory = memory;
    range.offset = offset / atom * atom;                        // down to the atom the first byte is in
    if (offset >= memorySize)
    {
        range.size = 0u;                                        // nothing of the memory is in range: not for Vulkan
        return range;
    }
    if (size == VK_WHOLE_SIZE)
    {
        range.size = VK_WHOLE_SIZE;                             // from there to the end of the mapping
        return range;
    }
    // The end, kept inside the memory without adding offset and size where that could pass it.
    const VkDeviceSize end = size > memorySize - offset ? memorySize : offset + size;
    // Up to the end of its atom, unless that passes the memory's end: then the memory's end (a short last atom).
    VkDeviceSize roundedEnd = end;
    if (const VkDeviceSize rest = end % atom; rest != 0u)
        roundedEnd = atom - rest > memorySize - end ? memorySize : end + (atom - rest);
    range.size = roundedEnd - range.offset;
    return range;
}
//@@ end

//@@ before 11
// Lesson 11's Allocate, as the learner has it until Step 11 changes it (the simulation keeps it in place until then).
Result<Allocation> MemoryAllocator::Allocate(VkDeviceSize size, VkDeviceSize alignment, uint32_t typeBits, MemoryUsage usage)
{
    if (size == 0u)
    {
        AssertionFailed("size > 0", "an allocation of 0 bytes");
        return Error(ErrorCode::InvalidArgument, "an allocation of 0 bytes");
    }

    // 1. The memory type: the usage's preferences in order, through FindMemoryType (Lesson 10).
    std::optional<uint32_t> typeIndex;
    for (VkMemoryPropertyFlags wanted : Preferences(usage))
    {
        if (const Result<uint32_t> found = device_->FindMemoryType(typeBits, wanted))
        {
            typeIndex = *found;
            break;
        }
    }
    if (!typeIndex)
    {
        Error error(ErrorCode::NotSupported, std::string("no memory type suits ") + UsageName(usage));
        LogError() << LogCategory() << error << End();
        return error;
    }

    // 2. A range in a block of that type, if one has room once aligned.
    const auto carve = [&](uint32_t index) -> std::optional<Allocation> {
        Block& block = blocks_[index];
        const std::optional<VkDeviceSize> offset = block.ranges.Take(size, alignment);
        if (!offset)
            return std::nullopt;
        ++block.liveCount;
        Allocation allocation;
        allocation.memory = block.memory;
        allocation.offset = *offset;
        allocation.size = size;
        allocation.blockIndex = index;
        allocation.mapped = block.mapped ? static_cast<char*>(block.mapped) + *offset : nullptr;
        return allocation;
    };
    for (uint32_t index = 0; index < blocks_.size(); ++index)
        if (blocks_[index].memory && blocks_[index].memoryTypeIndex == *typeIndex)
            if (std::optional<Allocation> allocation = carve(index))
                return *allocation;

    // 3. None has room: a new block, the block size or, for a larger allocation, its own size.
    const VkDeviceSize blockSize = std::max(desc_.blockSize, size);
    if (size > desc_.blockSize)
        LogWarning() << LogCategory() << "an allocation of " << static_cast<uint64_t>(size)
                     << " bytes is larger than a block (" << static_cast<uint64_t>(desc_.blockSize)
                     << "): it gets a block of its own" << End();
    // Everything that can throw comes before vkAllocateMemory, so a bad_alloc cannot leave memory no one holds.
    uint32_t slot = static_cast<uint32_t>(blocks_.size());      // an empty slot if TrimEmptyBlocks left one, else the end
    for (uint32_t index = 0; index < blocks_.size(); ++index)
        if (!blocks_[index].memory)
        {
            slot = index;
            break;
        }
    if (slot == blocks_.size())
        blocks_.reserve(blocks_.size() + 1u);                   // so the push_back below cannot throw
    Block block;
    block.size = blockSize;
    block.memoryTypeIndex = *typeIndex;
    block.ranges = FreeList(blockSize);
    VkMemoryAllocateFlagsInfo flags{};                          // lives until vkAllocateMemory returns
    const VkMemoryAllocateInfo info = MakeMemoryAllocateInfo(desc_, blockSize, *typeIndex, flags);
    if (const VkResult result = vkAllocateMemory(device_->Handle(), &info, nullptr, &block.memory); result < 0)
    {
        Error error(ErrorCode::OutOfMemory, "vkAllocateMemory", result);
        LogError() << LogCategory() << error << End();
        return error;
    }

    // 4. Host-visible memory is mapped once, now, for the block's whole life.
    VkPhysicalDeviceMemoryProperties memory{};
    vkGetPhysicalDeviceMemoryProperties(device_->PhysicalHandle(), &memory);
    if (memory.memoryTypes[*typeIndex].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)
    {
        if (const VkResult result = vkMapMemory(device_->Handle(), block.memory, 0, VK_WHOLE_SIZE, 0, &block.mapped); result < 0)
        {
            vkFreeMemory(device_->Handle(), block.memory, nullptr);
            Error error(ErrorCode::VulkanCallFailed, "vkMapMemory", result);
            LogError() << LogCategory() << error << End();
            return error;
        }
    }

    // 5. Into the slot found above, so no other block's index changes.
    if (slot == blocks_.size())
        blocks_.push_back(std::move(block));
    else
        blocks_[slot] = std::move(block);
    LogDebug() << LogCategory() << "new block: " << static_cast<uint64_t>(blockSize) << " bytes, memory type "
               << *typeIndex << ", " << UsageName(usage) << End();
    return *carve(slot);                                        // offset 0 is aligned to anything, and the block is big enough
}
//@@ end

//@@ step 11
Result<Allocation> MemoryAllocator::Allocate(VkDeviceSize size, VkDeviceSize alignment, uint32_t typeBits, MemoryUsage usage)
{
    if (size == 0u)
    {
        AssertionFailed("size > 0", "an allocation of 0 bytes");
        return Error(ErrorCode::InvalidArgument, "an allocation of 0 bytes");
    }

    // 1. The memory type: the usage's preferences in order, through FindMemoryType (Lesson 10).
    std::optional<uint32_t> typeIndex;
    for (VkMemoryPropertyFlags wanted : Preferences(usage))
    {
        if (const Result<uint32_t> found = device_->FindMemoryType(typeBits, wanted))
        {
            typeIndex = *found;
            break;
        }
    }
    if (!typeIndex)
    {
        Error error(ErrorCode::NotSupported, std::string("no memory type suits ") + UsageName(usage));
        LogError() << LogCategory() << error << End();
        return error;
    }

    // Lesson 16: in host-visible memory that is not coherent, every allocation starts on an atom, so that no two
    // allocations share one and each can be flushed and invalidated on its own.
    // The memory types are asked for here now, once: the alignment needs them, the new block keeps the chosen type's
    // flags (for IsCoherent), and step 4 below uses the same answer.
    VkPhysicalDeviceMemoryProperties types{};
    vkGetPhysicalDeviceMemoryProperties(device_->PhysicalHandle(), &types);
    const VkMemoryPropertyFlags properties = types.memoryTypes[*typeIndex].propertyFlags;
    alignment = MappedAlignment(alignment, properties, device_->Properties().limits.nonCoherentAtomSize);

    // 2. A range in a block of that type, if one has room once aligned.
    const auto carve = [&](uint32_t index) -> std::optional<Allocation> {
        Block& block = blocks_[index];
        const std::optional<VkDeviceSize> offset = block.ranges.Take(size, alignment);
        if (!offset)
            return std::nullopt;
        ++block.liveCount;
        Allocation allocation;
        allocation.memory = block.memory;
        allocation.offset = *offset;
        allocation.size = size;
        allocation.blockIndex = index;
        allocation.mapped = block.mapped ? static_cast<char*>(block.mapped) + *offset : nullptr;
        return allocation;
    };
    for (uint32_t index = 0; index < blocks_.size(); ++index)
        if (blocks_[index].memory && blocks_[index].memoryTypeIndex == *typeIndex)
            if (std::optional<Allocation> allocation = carve(index))
                return *allocation;

    // 3. None has room: a new block, the block size or, for a larger allocation, its own size.
    const VkDeviceSize blockSize = std::max(desc_.blockSize, size);
    if (size > desc_.blockSize)
        LogWarning() << LogCategory() << "an allocation of " << static_cast<uint64_t>(size)
                     << " bytes is larger than a block (" << static_cast<uint64_t>(desc_.blockSize)
                     << "): it gets a block of its own" << End();
    // Everything that can throw comes before vkAllocateMemory, so a bad_alloc cannot leave memory no one holds.
    uint32_t slot = static_cast<uint32_t>(blocks_.size());      // an empty slot if TrimEmptyBlocks left one, else the end
    for (uint32_t index = 0; index < blocks_.size(); ++index)
        if (!blocks_[index].memory)
        {
            slot = index;
            break;
        }
    if (slot == blocks_.size())
        blocks_.reserve(blocks_.size() + 1u);                   // so the push_back below cannot throw
    Block block;
    block.size = blockSize;
    block.memoryTypeIndex = *typeIndex;
    block.properties = properties;                              // Lesson 16: what IsCoherent reads
    block.ranges = FreeList(blockSize);
    VkMemoryAllocateFlagsInfo flags{};                          // lives until vkAllocateMemory returns
    const VkMemoryAllocateInfo info = MakeMemoryAllocateInfo(desc_, blockSize, *typeIndex, flags);
    if (const VkResult result = vkAllocateMemory(device_->Handle(), &info, nullptr, &block.memory); result < 0)
    {
        Error error(ErrorCode::OutOfMemory, "vkAllocateMemory", result);
        LogError() << LogCategory() << error << End();
        return error;
    }

    // 4. Host-visible memory is mapped once, now, for the block's whole life.
    if (properties & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)
    {
        if (const VkResult result = vkMapMemory(device_->Handle(), block.memory, 0, VK_WHOLE_SIZE, 0, &block.mapped); result < 0)
        {
            vkFreeMemory(device_->Handle(), block.memory, nullptr);
            Error error(ErrorCode::VulkanCallFailed, "vkMapMemory", result);
            LogError() << LogCategory() << error << End();
            return error;
        }
    }

    // 5. Into the slot found above, so no other block's index changes.
    if (slot == blocks_.size())
        blocks_.push_back(std::move(block));
    else
        blocks_[slot] = std::move(block);
    LogDebug() << LogCategory() << "new block: " << static_cast<uint64_t>(blockSize) << " bytes, memory type "
               << *typeIndex << ", " << UsageName(usage) << End();
    return *carve(slot);                                        // offset 0 is aligned to anything, and the block is big enough
}
//@@ end

//@@ step 12
bool MemoryAllocator::IsCoherent(const Allocation& allocation) const noexcept
{
    if (!device_ || allocation.blockIndex >= blocks_.size() || !allocation.memory
        || blocks_[allocation.blockIndex].memory != allocation.memory)
        return false;                                           // not one of this allocator's
    return (blocks_[allocation.blockIndex].properties & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0u;   // no Vulkan call
}

namespace
{
// Flush and Invalidate differ only in the Vulkan call at the end, so one function does both: the range checked against
// the allocation, nothing done on coherent memory or for no bytes, else the range widened to atoms and handed to Vulkan.
Result<void> SyncMapped(const Device& device, VkDeviceMemory memory, VkDeviceSize blockSize, bool coherent,
                        const Allocation& allocation, VkDeviceSize offset, VkDeviceSize size, bool flush)
{
    if (!allocation.mapped)
        return Error(ErrorCode::InvalidArgument, "the allocation is not mapped: there is nothing to flush or invalidate");
    if (offset > allocation.size || (size != VK_WHOLE_SIZE && size > allocation.size - offset))
        return Error(ErrorCode::InvalidArgument, "the range runs past the allocation's end");
    const VkDeviceSize bytes = size == VK_WHOLE_SIZE ? allocation.size - offset : size;
    if (bytes == 0u || coherent)
        return {};                                              // nothing to do, and no Vulkan call
    const VkMappedMemoryRange range = MakeMappedRange(memory, blockSize, allocation.offset + offset, bytes,
                                                      device.Properties().limits.nonCoherentAtomSize);
    if (flush)
        FRG_CHECK(vkFlushMappedMemoryRanges(device.Handle(), 1u, &range));
    else
        FRG_CHECK(vkInvalidateMappedMemoryRanges(device.Handle(), 1u, &range));
    return {};
}
} // namespace

Result<void> MemoryAllocator::Flush(const Allocation& allocation, VkDeviceSize offset, VkDeviceSize size) const
{
    if (!device_ || allocation.blockIndex >= blocks_.size() || !allocation.memory
        || blocks_[allocation.blockIndex].memory != allocation.memory)
        return Error(ErrorCode::InvalidArgument, "the allocation is not one of this allocator's");
    const Block& block = blocks_[allocation.blockIndex];
    return SyncMapped(*device_, block.memory, block.size, IsCoherent(allocation), allocation, offset, size, true);
}

Result<void> MemoryAllocator::Invalidate(const Allocation& allocation, VkDeviceSize offset, VkDeviceSize size) const
{
    if (!device_ || allocation.blockIndex >= blocks_.size() || !allocation.memory
        || blocks_[allocation.blockIndex].memory != allocation.memory)
        return Error(ErrorCode::InvalidArgument, "the allocation is not one of this allocator's");
    const Block& block = blocks_[allocation.blockIndex];
    return SyncMapped(*device_, block.memory, block.size, IsCoherent(allocation), allocation, offset, size, false);
}
//@@ end
} // namespace FRG::GpuMemory
