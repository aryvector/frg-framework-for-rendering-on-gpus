#include "Pch.hpp"   // the standard library, for this module (frg/src/GpuMemory/Pch.hpp)
#include <GpuMemory/MemoryAllocator.hpp>
#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::GpuMemory
{
//@@ step 9
FreeList::FreeList(VkDeviceSize blockSize) : blockSize_{blockSize}
{
    if (blockSize > 0u)
        ranges_.push_back({0u, blockSize});                     // all of it free, as one range
}

VkDeviceSize FreeList::LargestFree() const noexcept
{
    VkDeviceSize largest = 0u;
    for (const Range& range : ranges_)
        largest = std::max(largest, range.size);
    return largest;
}

VkDeviceSize FreeList::TotalFree() const noexcept
{
    VkDeviceSize total = 0u;
    for (const Range& range : ranges_)
        total += range.size;
    return total;
}

size_t FreeList::RangeCount() const noexcept
{
    return ranges_.size();
}
//@@ end

//@@ step 10
std::optional<VkDeviceSize> FreeList::Take(VkDeviceSize size, VkDeviceSize alignment)
{
    if (size == 0u)
        return std::nullopt;
    if (alignment == 0u)
        alignment = 1u;                                         // Vulkan's alignments are powers of two, at least 1
    for (size_t i = 0; i < ranges_.size(); ++i)
    {
        Range& range = ranges_[i];
        // Round the start UP to the alignment first: the bytes skipped count against this range.
        const VkDeviceSize start = (range.offset + alignment - 1u) / alignment * alignment;
        const VkDeviceSize padding = start - range.offset;
        if (padding > range.size || size > range.size - padding)
            continue;                                           // does not fit once aligned (and no sum to overflow)
        const VkDeviceSize after = range.size - padding - size; // what is left beyond the allocation
        if (padding > 0u)
        {
            range.size = padding;                               // the bytes before stay free, where they were
            if (after > 0u)
                ranges_.insert(ranges_.begin() + static_cast<std::ptrdiff_t>(i) + 1, Range{start + size, after});
        }
        else if (after > 0u)
        {
            range.offset = start + size;                        // nothing before: the range just starts later
            range.size = after;
        }
        else
        {
            ranges_.erase(ranges_.begin() + static_cast<std::ptrdiff_t>(i));   // used exactly: no range left
        }
        return start;
    }
    return std::nullopt;
}
//@@ end

//@@ step 11
void FreeList::Give(VkDeviceSize offset, VkDeviceSize size)
{
    if (size == 0u)
        return;
    // Keep the list sorted by offset: find the first range that starts after this one.
    size_t i = 0;
    while (i < ranges_.size() && ranges_[i].offset < offset)
        ++i;
    ranges_.insert(ranges_.begin() + static_cast<std::ptrdiff_t>(i), Range{offset, size});
    // The range after: if this one ends exactly where it starts, they are one range.
    if (i + 1 < ranges_.size() && ranges_[i].offset + ranges_[i].size == ranges_[i + 1].offset)
    {
        ranges_[i].size += ranges_[i + 1].size;
        ranges_.erase(ranges_.begin() + static_cast<std::ptrdiff_t>(i) + 1);
    }
    // The range before: if it ends exactly where this one starts, this one joins it.
    if (i > 0 && ranges_[i - 1].offset + ranges_[i - 1].size == ranges_[i].offset)
    {
        ranges_[i - 1].size += ranges_[i].size;
        ranges_.erase(ranges_.begin() + static_cast<std::ptrdiff_t>(i));
    }
}
//@@ end

//@@ step 12
VkMemoryAllocateInfo MakeMemoryAllocateInfo(const AllocatorDesc& desc, VkDeviceSize size, uint32_t memoryTypeIndex,
                                            VkMemoryAllocateFlagsInfo& flagsStorage)
{
    VkMemoryAllocateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    info.allocationSize = size;
    info.memoryTypeIndex = memoryTypeIndex;
    void* yours = LinkExtensionStructs(desc.extensionStructs);  // your structures, in order (Lesson 06)
    if (desc.allocateFlags != 0u)
    {
        flagsStorage = VkMemoryAllocateFlagsInfo{};
        flagsStorage.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO;
        flagsStorage.flags = desc.allocateFlags;
        flagsStorage.pNext = yours;                             // the flags first, then yours
        info.pNext = &flagsStorage;
    }
    else
    {
        info.pNext = yours;
    }
    return info;
}

AllocatorBuilder& AllocatorBuilder::SetBlockSize(VkDeviceSize bytes)
{
    if (bytes == 0u)
    {
        AssertionFailed("bytes > 0", "a memory block of 0 bytes");
        return *this;                                           // the old size stays
    }
    desc_.blockSize = bytes;
    return *this;
}

AllocatorBuilder& AllocatorBuilder::SetDeviceAddresses(bool enabled)
{
    if (enabled)
        desc_.allocateFlags |= VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
    else
        desc_.allocateFlags &= ~static_cast<VkMemoryAllocateFlags>(VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT);
    return *this;
}

AllocatorBuilder& AllocatorBuilder::AddAllocateFlags(VkMemoryAllocateFlags flags)
{
    desc_.allocateFlags |= flags;
    return *this;
}

AllocatorBuilder& AllocatorBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}

Result<MemoryAllocator> AllocatorBuilder::Build(const Device& device) const
{
    return MemoryAllocator::Create(device, desc_);
}
//@@ end

//@@ step 13
Result<MemoryAllocator> MemoryAllocator::Create(const Device& device, const AllocatorDesc& desc)
{
    MemoryAllocator allocator;
    allocator.device_ = &device;
    allocator.desc_ = desc;                                     // no memory yet: blocks come with the first allocation
    const bool addresses = (desc.allocateFlags & VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT) != 0u;
    LogInfo() << LogCategory() << "Memory allocator created: " << static_cast<uint64_t>(desc.blockSize >> 20)
              << " MiB blocks, device addresses " << (addresses ? "on" : "off") << End();
    return allocator;
}

MemoryAllocator::~MemoryAllocator()
{
    if (!device_)
        return;                                                 // moved from: it owns nothing
    for (Block& block : blocks_)
    {
        if (!block.memory)
            continue;                                           // a slot TrimEmptyBlocks emptied
        if (block.mapped)
            vkUnmapMemory(device_->Handle(), block.memory);
        vkFreeMemory(device_->Handle(), block.memory, nullptr);
    }
}

MemoryAllocator::MemoryAllocator(MemoryAllocator&& other) noexcept
    : device_{other.device_}, desc_{std::move(other.desc_)}, blocks_{std::move(other.blocks_)}
{
    other.blocks_.clear();                                      // the source owns nothing now
    other.device_ = nullptr;
}

MemoryAllocator& MemoryAllocator::operator=(MemoryAllocator&& other) noexcept
{
    if (this != &other)
    {
        MemoryAllocator old(std::move(*this));                  // takes this one's blocks; frees them when it goes
        device_ = other.device_;
        desc_ = std::move(other.desc_);
        blocks_ = std::move(other.blocks_);
        other.blocks_.clear();
        other.device_ = nullptr;
    }
    return *this;
}

AllocatorStats MemoryAllocator::Stats() const noexcept
{
    AllocatorStats stats;
    for (const Block& block : blocks_)
    {
        if (!block.memory)
            continue;
        ++stats.blockCount;
        stats.totalBytes += block.size;
        stats.usedBytes += block.size - block.ranges.TotalFree();
        stats.liveAllocations += block.liveCount;
        stats.largestFreeRange = std::max<uint64_t>(stats.largestFreeRange, block.ranges.LargestFree());
    }
    return stats;
}
//@@ end

//@@ step 14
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

//@@ step 15
void MemoryAllocator::Free(const Allocation& allocation) noexcept
{
    if (allocation.blockIndex >= blocks_.size() || !allocation.memory)
        return;                                                 // a default-made or failed allocation: nothing to give back
    Block& block = blocks_[allocation.blockIndex];
    if (block.memory != allocation.memory)
        return;                                                 // not this block's memory: given back after a trim
    block.ranges.Give(allocation.offset, allocation.size);
    if (block.liveCount > 0u)
        --block.liveCount;
}

void MemoryAllocator::TrimEmptyBlocks()
{
    for (Block& block : blocks_)
    {
        if (!block.memory || block.liveCount != 0u)
            continue;
        if (block.mapped)
            vkUnmapMemory(device_->Handle(), block.memory);
        vkFreeMemory(device_->Handle(), block.memory, nullptr);
        block = Block{};                                        // an empty slot: the other blocks keep their indices
    }
}
//@@ end
} // namespace FRG::GpuMemory
