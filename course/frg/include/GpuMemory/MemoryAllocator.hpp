/**
 * @file    MemoryAllocator.hpp
 * @brief   Sub-allocating device memory from a small number of large blocks.
 * @details One vkAllocateMemory per resource hits maxMemoryAllocationCount,
 *          commonly 4096, and wastes time. This allocator takes large blocks
 *          and hands out ranges within them.
 *          Design discussion: lessons/11-memory-allocator.html
 */
#pragma once

#include <Core/Log.hpp>

#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::GpuMemory
{


/// @brief Where a resource's memory should live.
enum class MemoryUsage
{
    DeviceLocal,   ///< Fastest for the GPU; may be host-visible too (the course's machine has one type, with every property).
    HostVisible,   ///< CPU writable, slower for the GPU. Staging and uniforms.
    HostCached,    ///< CPU readable efficiently. Readback.
};

/**
 * @brief   A range within a block. Returned by the allocator, passed back to free.
 * @note    Deliberately a plain value: an Allocation does not own anything and
 *          copying one is harmless. Ownership lives in Buffer and Image.
 */
struct Allocation final
{
    VkDeviceMemory memory{VK_NULL_HANDLE};  ///< The block this came from.
    VkDeviceSize   offset{0u};              ///< Start of the range, already aligned.
    VkDeviceSize   size{0u};                ///< Usable bytes.
    void*          mapped{nullptr};         ///< Non-null only for host-visible blocks.
    uint32_t       blockIndex{0u};          ///< Which block, for the free path.

    /// true when the allocation holds memory; a default-made or failed one does not
    [[nodiscard]] bool IsValid() const noexcept { return memory != VK_NULL_HANDLE; }
};

/// @brief Numbers worth watching while tuning. Cheap to gather, so always on.
struct AllocatorStats final
{
    uint64_t blockCount{0u};
    uint64_t totalBytes{0u};
    uint64_t usedBytes{0u};
    uint64_t liveAllocations{0u};
    uint64_t largestFreeRange{0u};
};

/**
 * @brief   The range bookkeeping inside one block, with no Vulkan in it.
 *
 * @details Pulled out of MemoryAllocator deliberately. All the interesting
 *          mistakes live in this maths &mdash; alignment eating space, adjacent
 *          ranges failing to merge &mdash; and separating it means they can be
 *          tested without a device, in microseconds, with sizes no real GPU
 *          would give you.
 *
 * @note    Ranges are kept sorted by offset and always merged. A free list that
 *          does not merge is what turns a long-running application into one
 *          that cannot allocate despite having plenty free.
 */
class FreeList final
{
public:
    struct Range final
    {
        VkDeviceSize offset{0u};
        VkDeviceSize size{0u};
    };

    /// @brief Starts with one range covering the whole block.
    explicit FreeList(VkDeviceSize blockSize);

    /**
     * @brief   Takes @p size bytes aligned to @p alignment.
     * @return  The offset, or nothing if no range can satisfy it.
     * @warning Aligning an offset upward consumes bytes, so a free range of
     *          exactly @p size may still not fit. That is the bug this returns
     *          nothing for rather than handing back a misaligned offset.
     */
    [[nodiscard]] std::optional<VkDeviceSize> Take(VkDeviceSize size,
                                                   VkDeviceSize alignment);

    /// @brief Returns a range and merges it with any neighbour it now touches.
    void Give(VkDeviceSize offset, VkDeviceSize size);

    [[nodiscard]] VkDeviceSize LargestFree() const noexcept;
    [[nodiscard]] VkDeviceSize TotalFree() const noexcept;
    [[nodiscard]] size_t RangeCount() const noexcept;

private:
    VkDeviceSize       blockSize_{0u};
    std::vector<Range> ranges_;   ///< Sorted by offset, always merged.
};

/// Everything that shapes how the allocator asks Vulkan for memory.
struct AllocatorDesc final
{
    /// Bytes per block. Larger wastes more, allocates less often. An allocation larger than this gets
    /// a block of its own.
    VkDeviceSize          blockSize{64u << 20};
    /// VkMemoryAllocateFlagsInfo::flags for every block — VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT, needed
    /// before any buffer in the block can have a device address (Lesson 75). Raw, so later bits work.
    VkMemoryAllocateFlags allocateFlags{0u};
    /// Structures of yours that extend VkMemoryAllocateInfo — VkMemoryPriorityAllocateInfoEXT, say —
    /// chained after the flags structure, in this order, on every allocation.
    std::vector<void*>    extensionStructs;
};

/**
 * @brief   The VkMemoryAllocateInfo for one block: @p size bytes of type @p memoryTypeIndex. If
 *          desc.allocateFlags is not zero, @p flagsStorage is filled with them and chained first; the
 *          structures in desc.extensionStructs follow, in order.
 * @details The flags structure is YOURS to keep alive — an argument, not a member of what is
 *          returned — because a structure whose pNext pointed at its own member would, once copied,
 *          point into the copy's original: a dangling pointer that looks perfectly fine.
 */
[[nodiscard]] VkMemoryAllocateInfo MakeMemoryAllocateInfo(const AllocatorDesc& desc, VkDeviceSize size,
                                                          uint32_t memoryTypeIndex,
                                                          VkMemoryAllocateFlagsInfo& flagsStorage);

/**
 * @brief   The alignment an allocation needs in memory of @p properties: @p alignment, or, for memory that is
 *          host-visible and not host-coherent, the larger of it and @p atomSize (nonCoherentAtomSize). Lesson 16.
 * @details Flushes and invalidates work in whole atoms (MakeMappedRange). Two allocations that shared an atom could
 *          not be invalidated apart: invalidating one would throw away the other's unflushed writes. Starting every
 *          allocation in such memory on an atom boundary keeps atoms unshared. Both arguments are powers of two.
 */
[[nodiscard]] VkDeviceSize MappedAlignment(VkDeviceSize alignment, VkMemoryPropertyFlags properties,
                                           VkDeviceSize atomSize) noexcept;

/**
 * @brief   The VkMappedMemoryRange to flush or invalidate @p size bytes at @p offset of @p memory, which is
 *          @p memorySize bytes long and mapped whole, widened to whole atoms of @p atomSize bytes. Lesson 16.
 * @details Vulkan requires the range's offset to be a multiple of nonCoherentAtomSize, and its size to be one too,
 *          unless it ends at the end of the memory (VUID-VkMappedMemoryRange-offset-00687, -size-01390). So the
 *          offset is rounded down to an atom, the end rounded up to one and kept inside the memory. A @p size of
 *          VK_WHOLE_SIZE stays VK_WHOLE_SIZE: everything from the offset to the end of the mapping, which is the end of
 *          the memory when it is mapped whole (VUID-VkMappedMemoryRange-size-01389). An @p offset at or past
 *          @p memorySize has nothing in range: the size is 0, and that range must not be handed to Vulkan
 *          (VUID-VkMappedMemoryRange-size-00685, -00686). No sum is formed that could pass the memory's end or wrap.
 */
[[nodiscard]] VkMappedMemoryRange MakeMappedRange(VkDeviceMemory memory, VkDeviceSize memorySize, VkDeviceSize offset,
                                                  VkDeviceSize size, VkDeviceSize atomSize) noexcept;

/**
 * @brief   Suballocates from blocks it owns.
 *
 * @details Each block's free ranges are a FreeList: a sorted std::vector, kept
 *          merged, so it stays short. Lesson 11 ("Going deeper") measures it
 *          against a linked list, and says when each one is the faster.
 *
 * @warning Not thread safe. Wrap externally if you allocate from several threads.
 */
class MemoryAllocator final
{
public:
    /// The class's log category: every member function's LogCategory() says "Memory".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"Memory"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    /**
     * @brief   An allocator for @p device, allocating as @p desc says.
     * @par What to log
     * Info on creation: "Memory allocator created: 64 MiB blocks, device addresses on". Debug for each new
     * block: its size, memory type and kind. Warning when an allocation is larger than a block and gets
     * one of its own — a sign the block size is wrong for this program. On failure, the error, once.
     */
    [[nodiscard]] static Core::Result<MemoryAllocator> Create(const Devices::Device& device, const AllocatorDesc& desc = {});

    /// Frees every block. A defaulted destructor could not: the blocks are raw VkDeviceMemory, and the validation layer
    /// reports each one still alive when the device is destroyed.
    ~MemoryAllocator();
    MemoryAllocator(const MemoryAllocator&)            = delete;
    MemoryAllocator& operator=(const MemoryAllocator&) = delete;
    /// Moving leaves the source with no blocks. Buffers and images keep a pointer to their allocator: do not move one
    /// while anything allocated from it is alive.
    MemoryAllocator(MemoryAllocator&& other) noexcept;
    MemoryAllocator& operator=(MemoryAllocator&& other) noexcept;

    /**
     * @brief   Finds or makes room for @p size bytes.
     * @param   size       Bytes needed.
     * @param   alignment  Required alignment, from VkMemoryRequirements.
     * @param   typeBits   Acceptable memory types, from VkMemoryRequirements.
     * @param   usage      Which memory properties to prefer.
     *
     * @par What must hold
     * An existing block of the chosen memory type serves the allocation whenever one has a free range that fits once
     * aligned: each block's FreeList::Take judges that. A new block is allocated only when no existing one can serve,
     * and when @p size exceeds the block size, the allocation gets a block of its own. A @p size of 0 is a bug,
     * reported with AssertionFailed, and the allocation fails with InvalidArgument. No
     * memory type in @p typeBits suits @p usage: NotSupported, naming the usage.
     */
    [[nodiscard]] Core::Result<Allocation> Allocate(VkDeviceSize size,
                                              VkDeviceSize alignment,
                                              uint32_t typeBits,
                                              MemoryUsage usage);

    /**
     * @brief   Returns a range to its block.
     * @par What must hold
     * The range is back in its block's FreeList, merged with any neighbour it now touches. Skipping the merge is what
     * turns a long-running application into one that cannot allocate despite having free memory. A default-made or
     * failed allocation changes nothing. One whose block was trimmed is refused when that block's memory is no longer
     * the allocation's: a guard, not a guarantee, since Vulkan may hand back the same handle value (Lesson 11).
     * Freeing an allocation twice is the caller's bug, and is not detected.
     */
    void Free(const Allocation& allocation) noexcept;

    [[nodiscard]] AllocatorStats Stats() const noexcept;

    /// @brief Releases blocks with nothing live in them.
    void TrimEmptyBlocks();

    /// @brief Whether @p allocation's memory is host-coherent: the CPU's writes and the GPU's reach each other with no
    ///        flush or invalidate. False for an allocation this allocator does not hold. Read from the block's
    ///        properties, kept when it was allocated: no Vulkan call. Lesson 16.
    [[nodiscard]] bool IsCoherent(const Allocation& allocation) const noexcept;

    /**
     * @brief   Makes the CPU's writes to @p size bytes at @p offset of @p allocation visible to the GPU. Lesson 16.
     * @par What must hold
     * An allocation that is not mapped or not this allocator's, or a range not inside it, is InvalidArgument. Coherent
     * memory, or nothing to flush: success, and no Vulkan call at all. Otherwise exactly one vkFlushMappedMemoryRanges,
     * its failure returned as FRG_CHECK returns it, of MakeMappedRange over the block, at the allocation's offset plus
     * @p offset, in atoms of nonCoherentAtomSize. A @p size of VK_WHOLE_SIZE means the rest of the allocation.
     */
    [[nodiscard]] Core::Result<void> Flush(const Allocation& allocation, VkDeviceSize offset = 0u,
                                     VkDeviceSize size = VK_WHOLE_SIZE) const;
    /// @brief Makes the GPU's writes to that range visible to the CPU, before it reads them: as Flush, with
    ///        vkInvalidateMappedMemoryRanges. Call it after the GPU's writes have reached memory (a barrier to the
    ///        HOST stage, then the fence), never before: the cache could fetch the old bytes again. Lesson 16.
    [[nodiscard]] Core::Result<void> Invalidate(const Allocation& allocation, VkDeviceSize offset = 0u,
                                          VkDeviceSize size = VK_WHOLE_SIZE) const;

private:
    MemoryAllocator() = default;

    struct Block final
    {
        VkDeviceMemory memory{VK_NULL_HANDLE};   ///< null: an empty slot, left by TrimEmptyBlocks
        VkDeviceSize   size{0u};
        uint32_t       memoryTypeIndex{0u};
        VkMemoryPropertyFlags properties{0u};    ///< the memory type's flags, kept by Allocate from Lesson 16 on
        void*          mapped{nullptr};          ///< the whole block, mapped once, if it is host-visible
        uint32_t       liveCount{0u};
        FreeList       ranges{0u};               ///< which bytes of it are free: the FreeList, tested on its own
    };

    const Devices::Device*      device_{nullptr};
    AllocatorDesc      desc_;       ///< block size, allocate flags, your structures
    std::vector<Block> blocks_;
};

/**
 * @brief   Declares an allocator setting by setting. Build calls MemoryAllocator::Create, which logs.
 */
class AllocatorBuilder final
{
public:
    /// The class's log category: every member function's LogCategory() says "Memory".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"Memory"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    AllocatorBuilder& SetBlockSize(VkDeviceSize bytes);               ///< 0 is a bug: AssertionFailed
    AllocatorBuilder& SetDeviceAddresses(bool enabled);               ///< sets or clears the device-address bit
    AllocatorBuilder& AddAllocateFlags(VkMemoryAllocateFlags flags);  ///< ORed into what is there
    AllocatorBuilder& AddExtensionStruct(void* structure);            ///< AppendExtensionStruct (Lesson 06)

    [[nodiscard]] const AllocatorDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] AllocatorDesc Desc() && { return std::move(desc_); }
    [[nodiscard]] Core::Result<MemoryAllocator> Build(const Devices::Device& device) const;

private:
    AllocatorDesc desc_;
};

} // namespace FRG::GpuMemory