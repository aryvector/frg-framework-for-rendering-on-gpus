/**
 * @file    Buffer.hpp
 * @brief   A VkBuffer and the memory range backing it.
 * @details Design discussion: lessons/15-buffers-and-staging.html
 */
#pragma once

#include <Core/Log.hpp>

#include <GpuMemory/MemoryAllocator.hpp>
#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <cstddef>
#include <optional>
#include <vector>
#include <ranges>
#include <span>
#include <string>
#include <type_traits>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::Resources
{


struct BufferDesc final
{
    VkDeviceSize          size{0u};
    VkBufferUsageFlags    usage{0u};
    GpuMemory::MemoryUsage           memory{GpuMemory::MemoryUsage::DeviceLocal};
    std::string           debugName;               ///< Shows up in RenderDoc captures and the log.
    /// VkBufferCreateInfo::flags — raw, so bits added to Vulkan later still work.
    VkBufferCreateFlags   flags{0u};
    /// Queue families that will use the buffer. Two or more: CONCURRENT sharing between them. None or
    /// one: EXCLUSIVE — the usual, faster case.
    std::vector<uint32_t> queueFamilies;
    /// Structures of yours that extend VkBufferCreateInfo, chained in this order.
    std::vector<void*>    extensionStructs;
};

/**
 * @brief   The VkBufferCreateInfo @p desc describes: size, usage, flags; CONCURRENT sharing with the
 *          queue family list if it names two or more families, else EXCLUSIVE with none; the
 *          extension structures linked into pNext.
 * @warning The result points into @p desc — its queue family list and its structures — so @p desc
 *          must outlive it.
 */
[[nodiscard]] VkBufferCreateInfo MakeBufferCreateInfo(const BufferDesc& desc) noexcept;

/// @brief How a buffer's contents should be got onto the GPU.
enum class UploadPath
{
    Direct,      ///< Memory is host visible: write straight through the mapping.
    Staging,     ///< Device local: copy via a temporary host-visible buffer.
    Rejected,    ///< The request cannot be satisfied. See ChooseUploadPath.
};

/**
 * @brief   Decides how to get query.byteCount bytes into a buffer, from the facts in @p query (UploadQuery, below).
 *
 * @details Pure decision logic, deliberately separate from the Vulkan calls so
 *          the awkward cases can be tested without a device: a write that
 *          overflows, an offset past the end, a device-local buffer that was
 *          never given transfer usage and therefore cannot be staged into.
 */
/// The facts ChooseUploadPath decides from — named, so a call reads as what it asks:
/// ChooseUploadPath({.hostVisible = false, .bufferSize = 1024, .byteCount = 256, .offset = 0, .canTransfer = true}).
struct UploadQuery final
{
    bool         hostVisible{false};    ///< the buffer's memory can be written through a mapping
    VkDeviceSize bufferSize{0u};
    VkDeviceSize byteCount{0u};         ///< bytes to write
    VkDeviceSize offset{0u};            ///< where in the buffer they go
    bool         canTransfer{false};    ///< the buffer has TRANSFER_DST usage, so a staging copy can reach it
};
[[nodiscard]] UploadPath ChooseUploadPath(const UploadQuery& query) noexcept;

/**
 * @brief   Owns a buffer and its allocation together.
 * @note    The two are inseparable: a buffer without memory bound is unusable,
 *          and memory freed while a buffer still references it is a use-after-free.
 *          Tying them into one type makes the invalid combinations unrepresentable.
 */
class Buffer final
{
public:
    /**
     * @brief   Creates the buffer @p desc describes and binds memory for it from @p allocator.
     * @par What must hold
     * The buffer is made from MakeBufferCreateInfo(desc), with memory from @p allocator that meets its memory
     * requirements, of desc.memory, bound at the allocation's offset. It is named with
     * device.SetObjectName(VK_OBJECT_TYPE_BUFFER, ..., desc.debugName), so RenderDoc and the validation layer show it.
     * A negative result from vkCreateBuffer or vkBindBufferMemory is VulkanCallFailed, naming the call, logged once at
     * Error by Create, and returned: checked by hand, because FRG_CHECK would return it from Create before Create could
     * log it. An allocation that fails has been logged by the allocator (Lesson 11): Create returns its error with a
     * frame added (Error::Context), and does not log it again. A failure after vkCreateBuffer leaves nothing behind:
     * the buffer is destroyed and its memory given back.
     * @par What to log
     * One Debug line: "Buffer 'vertices': 65536 bytes, device local, mapped": the memory asked for, then whether the
     * allocation came back mapped ("not mapped" otherwise), since what was asked for need not be what was got.
     * Failure: each once, where it is found: a failed call by Create, a failed allocation by the allocator alone
     * (above).
     */
    [[nodiscard]] static Core::Result<Buffer> Create(const Devices::Device& device,
                                               GpuMemory::MemoryAllocator& allocator,
                                               const BufferDesc& desc);

    /// Destroys the buffer, then returns its memory to the allocator it came from.
    ~Buffer();
    Buffer(const Buffer&)            = delete;
    Buffer& operator=(const Buffer&) = delete;
    /// Moving leaves the source owning nothing, so its destructor frees nothing. Defaulted moves would copy the allocation,
    /// and both objects would return it.
    Buffer(Buffer&& other) noexcept;
    Buffer& operator=(Buffer&& other) noexcept;

    [[nodiscard]] VkBuffer     Handle() const noexcept;
    [[nodiscard]] VkDeviceSize Size() const noexcept;

    /// @brief True when the memory can be written directly by the CPU.
    [[nodiscard]] bool IsHostVisible() const noexcept;

    /// @brief The usage the buffer was made with: Vulkan cannot be asked for it, so the buffer keeps its own.
    ///        StageUpload checks it for TRANSFER_DST, DeviceAddress for SHADER_DEVICE_ADDRESS.
    [[nodiscard]] VkBufferUsageFlags Usage() const noexcept;

    /**
     * @brief   Copies bytes into a host-visible buffer.
     * @return  An error when the write does not fit, or when there is something to write and this buffer is not
     *          host visible, where a direct write is impossible and a staging copy is required instead.
     *
     * @par What must hold
     * The bounds come first, against @ref Size: an @p offset past it, or a span longer than what is left after the
     * offset, is refused with nothing written. The span's size is compared with what is left, never the offset plus the
     * size, which can wrap. A span carries its own length, so the check is a comparison rather than trusting a separate
     * argument. Then nothing to write is success, whatever the memory, as ChooseUploadPath's Direct promises; only then
     * is a buffer that is not host visible refused.
     *
     * @note    Write does not flush. In memory that is not coherent, call Flush after the writes the GPU is to see:
     *          one Flush can cover many writes, where a flush inside each Write would be one Vulkan call apiece.
     *          Lesson 16.
     */
    [[nodiscard]] Core::Result<void> Write(std::span<const std::byte> data,
                                     VkDeviceSize offset = 0u);

    /// @brief The mapped pointer, or null when not host visible.
    [[nodiscard]] void* MappedData() const noexcept;

    /// @brief After writing through the mapping: makes those bytes visible to the GPU, if the memory is not coherent.
    ///        MemoryAllocator::Flush on this buffer's allocation; @p offset is from the buffer's start. The range is
    ///        checked against Size(), not the allocation, which can be larger; VK_WHOLE_SIZE means to Size(). Lesson 16.
    [[nodiscard]] Core::Result<void> Flush(VkDeviceSize offset = 0u, VkDeviceSize size = VK_WHOLE_SIZE) const;
    /// @brief Before reading through the mapping what the GPU wrote, once its writes have reached memory (a barrier to
    ///        the HOST stage, then the fence): MemoryAllocator::Invalidate, with the range checked as Flush's. Lesson 16.
    [[nodiscard]] Core::Result<void> Invalidate(VkDeviceSize offset = 0u, VkDeviceSize size = VK_WHOLE_SIZE) const;

    /// @brief Device address, for buffer-device-address use. Requires the bufferDeviceAddress feature, memory allocated
    ///        with the device-address flag, and SHADER_DEVICE_ADDRESS in the buffer's usage - without that usage, an
    ///        InvalidArgument error, and vkGetBufferDeviceAddress is never called: asking is invalid Vulkan
    ///        (VUID-VkBufferDeviceAddressInfo-buffer-02601), and what a driver answers then is undefined.
    [[nodiscard]] Core::Result<VkDeviceAddress> DeviceAddress() const;

    /**
     * @brief   Records this buffer as vertex binding @p binding, starting @p offset bytes in: vkCmdBindVertexBuffers.
     * @par What must hold
     * A buffer made without VK_BUFFER_USAGE_VERTEX_BUFFER_BIT is a bug: AssertionFailed("vertex buffer usage", ...), and
     * nothing is recorded (Vulkan requires the usage: VUID-vkCmdBindVertexBuffers-pBuffers-00627).
     */
    void BindAsVertexBuffer(VkCommandBuffer commandBuffer, uint32_t binding = 0u, VkDeviceSize offset = 0u) const;

    /**
     * @brief   Records this buffer as the index buffer, of @p type, starting @p offset bytes in: vkCmdBindIndexBuffer.
     * @par What must hold
     * A buffer made without VK_BUFFER_USAGE_INDEX_BUFFER_BIT is a bug: AssertionFailed("index buffer usage", ...), and
     * nothing is recorded (VUID-vkCmdBindIndexBuffer-buffer-08784).
     */
    void BindAsIndexBuffer(VkCommandBuffer commandBuffer, VkIndexType type, VkDeviceSize offset = 0u) const;

private:
    Buffer() = default;

    struct BufferDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkBuffer handle) const noexcept;
    };

    Core::UniqueHandle<VkBuffer, BufferDeleter> buffer_;
    GpuMemory::MemoryAllocator* allocator_{nullptr};
    GpuMemory::Allocation       allocation_;
    VkDeviceSize     size_{0u};
    VkDevice         device_{VK_NULL_HANDLE};   ///< DeviceAddress needs it; the deleter's copy is private to UniqueHandle.
    VkBufferUsageFlags usage_{0u};              ///< Usage() returns it: Vulkan cannot be asked for a buffer's usage.
};

/**
 * @brief   A host-visible buffer of exactly @p data's size, with @p usage, holding @p data: what most small buffers an
 *          app makes are (a triangle's vertices, a uniform block).
 * @details Built with BufferBuilder (MemoryUsage::HostVisible, the name @p debugName), then written with Write.
 * @par What must hold
 * Empty @p data is an error, InvalidArgument "HostBuffer of no data", logged once (category Buffer): no buffer can have
 * 0 bytes, and the data may come from a file, so this is a failure, not a bug. A failure of Create or Write comes back
 * as it was.
 */
[[nodiscard]] Core::Result<Buffer> HostBuffer(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator,
                                              std::span<const std::byte> data, VkBufferUsageFlags usage,
                                              std::string debugName = {});

/**
 * @brief   HostBuffer of any contiguous container of trivially copyable elements: a std::vector, a std::array, a
 *          plain array or a std::span of any extent, const or not. `HostBuffer(device, allocator, vertices, usage)` and
 *          `HostBuffer(device, allocator, std::span(vertices), usage)` both work. It passes the elements' bytes on.
 */
template <std::ranges::contiguous_range Range>
    requires std::ranges::sized_range<Range> && std::is_trivially_copyable_v<std::ranges::range_value_t<Range>>
[[nodiscard]] Core::Result<Buffer> HostBuffer(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator,
                                              const Range& data, VkBufferUsageFlags usage, std::string debugName = {})
{
    return HostBuffer(device, allocator, std::as_bytes(std::span(std::ranges::data(data), std::ranges::size(data))), usage,
                      std::move(debugName));
}

/**
 * @brief   Uploads to a device-local buffer through a temporary staging buffer.
 * @param   commandBuffer  A buffer already in the recording state.
 * @return  The staging buffer; an InvalidArgument error, and nothing made or recorded, when @p destination was made
 *          without TRANSFER_DST usage (no copy may write it, VUID-vkCmdCopyBuffer-dstBuffer-00120) or is smaller
 *          than @p data.
 * @details The staging buffer must stay alive until the copy has executed, not
 *          merely until this returns. Returning it makes that the caller's
 *          explicit problem rather than a silent one.
 */
[[nodiscard]] Core::Result<Buffer> StageUpload(const Devices::Device& device,
                                         GpuMemory::MemoryAllocator& allocator,
                                         VkCommandBuffer commandBuffer,
                                         Buffer& destination,
                                         std::span<const std::byte> data);


/**
 * @brief   A ring of host-visible memory that hands out upload regions.
 *
 * @details Optional, a workshop item: TestEngine's bonus tests check it, and no lesson's tests need it. Creating a staging buffer per upload
 *          spends most of its time in @c vkCreateBuffer and
 *          @c vkAllocateMemory. A ring allocates once and hands out offsets.
 *
 * @warning A region cannot be reused until the GPU has finished reading it,
 *          which is Lesson 37's rule applied to byte ranges. The ring therefore
 *          tracks which frame each region was handed out on, and reclaims only
 *          once that frame has completed.
 */
class StagingRing final
{
public:
    /// @param capacity       Total bytes in the ring.
    /// @param framesInFlight How long a region must wait before reuse.
    StagingRing(uint64_t capacity, uint32_t framesInFlight) noexcept;

    /**
     * @brief   Reserves @p bytes, aligned to @p alignment.
     * @return  The offset, or nothing when the ring cannot satisfy it yet.
     * @par What must hold
     * The offset is aligned to @p alignment, and the region ends within the ring. A request that does not fit before
     * the end may wrap to offset 0 only if the region at the start has already been reclaimed — otherwise it would
     * overwrite an upload in flight.
     */
    [[nodiscard]] std::optional<uint64_t> Allocate(uint64_t bytes, uint64_t alignment);

    /// @brief Advances the frame counter, reclaiming regions old enough to reuse.
    void EndFrame() noexcept;

    [[nodiscard]] uint64_t Capacity() const noexcept;
    /// @brief Bytes currently handed out, including regions awaiting reclaim.
    [[nodiscard]] uint64_t InUse() const noexcept;

private:
    struct Region final
    {
        uint64_t offset{0u};
        uint64_t bytes{0u};
        uint64_t frame{0u};
    };

    uint64_t            capacity_{0u};
    uint32_t            framesInFlight_{2u};
    uint64_t            head_{0u};
    uint64_t            frame_{0u};
    uint64_t            inUse_{0u};
    std::vector<Region> live_;
};

/**
 * @brief   Declares a buffer setting by setting. Build calls Buffer::Create, which logs.
 * @details Buffer::Create logs each buffer at Debug — its name, size and memory — not Info: a
 *          program makes hundreds, and Info is one line per meaningful event.
 */
class BufferBuilder final
{
public:
    /// The class's log category: every member function's LogCategory() says "Buffer".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"Buffer"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    BufferBuilder& SetSize(VkDeviceSize bytes);                  ///< 0 is a bug: FRG_ASSERT
    BufferBuilder& AddUsage(VkBufferUsageFlags usage);           ///< ORed into what is there
    BufferBuilder& SetMemory(GpuMemory::MemoryUsage memory);
    BufferBuilder& SetDebugName(std::string name);
    BufferBuilder& AddFlags(VkBufferCreateFlags flags);          ///< ORed into what is there
    BufferBuilder& AddQueueFamily(uint32_t index);               ///< the same family twice is a bug
    BufferBuilder& AddExtensionStruct(void* structure);          ///< AppendExtensionStruct (Lesson 06)

    [[nodiscard]] const BufferDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] BufferDesc Desc() && { return std::move(desc_); }
    [[nodiscard]] Core::Result<Buffer> Build(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator) const;

private:
    BufferDesc desc_;
};

} // namespace FRG::Resources