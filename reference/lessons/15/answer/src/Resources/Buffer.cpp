#include "Pch.hpp"   // the standard library, for this module (frg/src/Resources/Pch.hpp)
#include <Resources/Buffer.hpp>
#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;

namespace FRG::Resources
{
//@@ step 9
UploadPath ChooseUploadPath(const UploadQuery& query) noexcept
{
    // Bounds first, written so nothing can overflow: offset alone, then what is left after it.
    if (query.offset > query.bufferSize)
        return UploadPath::Rejected;
    if (query.byteCount > query.bufferSize - query.offset)
        return UploadPath::Rejected;
    if (query.byteCount == 0u)
        return UploadPath::Direct;                              // nothing to copy: no staging, no transfer usage needed
    if (query.hostVisible)
        return UploadPath::Direct;
    if (!query.canTransfer)
        return UploadPath::Rejected;                            // device-local with no TRANSFER_DST: no way in
    return UploadPath::Staging;
}
//@@ end

//@@ step 10
VkBufferCreateInfo MakeBufferCreateInfo(const BufferDesc& desc) noexcept
{
    VkBufferCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    info.pNext = LinkExtensionStructs(desc.extensionStructs);
    info.flags = desc.flags;
    info.size = desc.size;
    info.usage = desc.usage;
    if (desc.queueFamilies.size() >= 2u)
    {
        info.sharingMode = VK_SHARING_MODE_CONCURRENT;          // shared by several families: every one listed
        info.queueFamilyIndexCount = static_cast<uint32_t>(desc.queueFamilies.size());
        info.pQueueFamilyIndices = desc.queueFamilies.data();
    }
    else
    {
        info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;           // one family, or none named: count 0, no pointer
    }
    return info;
}

BufferBuilder& BufferBuilder::SetSize(VkDeviceSize bytes)
{
    if (bytes == 0u)
    {
        AssertionFailed("bytes > 0", "a buffer of 0 bytes");
        return *this;
    }
    desc_.size = bytes;
    return *this;
}

BufferBuilder& BufferBuilder::AddUsage(VkBufferUsageFlags usage)
{
    desc_.usage |= usage;
    return *this;
}

BufferBuilder& BufferBuilder::SetMemory(MemoryUsage memory)
{
    desc_.memory = memory;
    return *this;
}

BufferBuilder& BufferBuilder::SetDebugName(std::string name)
{
    desc_.debugName = std::move(name);
    return *this;
}

BufferBuilder& BufferBuilder::AddFlags(VkBufferCreateFlags flags)
{
    desc_.flags |= flags;
    return *this;
}

BufferBuilder& BufferBuilder::AddQueueFamily(uint32_t index)
{
    if (std::find(desc_.queueFamilies.begin(), desc_.queueFamilies.end(), index) != desc_.queueFamilies.end())
    {
        AssertionFailed("unique queue family", "queue family " + std::to_string(index) + " named twice");
        return *this;
    }
    desc_.queueFamilies.push_back(index);
    return *this;
}

BufferBuilder& BufferBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}
//@@ end

//@@ step 14
FRG_LOG_CATEGORY_FILE(Buffer)

namespace
{
const char* MemoryName(MemoryUsage memory)
{
    switch (memory)
    {
    case MemoryUsage::HostVisible: return "host visible";
    case MemoryUsage::HostCached:  return "host cached";
    default:                       return "device local";
    }
}
} // namespace

void Buffer::BufferDeleter::operator()(VkBuffer handle) const noexcept
{
    if (handle && owner)
        vkDestroyBuffer(owner, handle, nullptr);
}

Result<Buffer> Buffer::Create(const Device& device, MemoryAllocator& allocator, const BufferDesc& desc)
{
    const auto fail = [](Error error) {
        LogError() << LogCategory() << error << End();
        return error;
    };
    const VkBufferCreateInfo info = MakeBufferCreateInfo(desc);
    VkBuffer handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateBuffer(device.Handle(), &info, nullptr, &handle); result < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateBuffer", result));

    Buffer buffer;                                              // owns the handle from here: every return below frees it
    buffer.buffer_ = UniqueHandle<VkBuffer, BufferDeleter>(handle, BufferDeleter{device.Handle()});
    buffer.size_ = desc.size;
    buffer.device_ = device.Handle();
    buffer.usage_ = desc.usage;

    VkMemoryRequirements requirements{};
    vkGetBufferMemoryRequirements(device.Handle(), handle, &requirements);
    Result<Allocation> allocation = allocator.Allocate(requirements.size, requirements.alignment,
                                                       requirements.memoryTypeBits, desc.memory);
    if (!allocation)                                            // logged by Allocate: a frame added, not logged again
        return std::move(allocation).GetError().Context("allocating the buffer's memory");
    buffer.allocator_ = &allocator;                             // owns the range too: the destructor gives it back
    buffer.allocation_ = *allocation;

    if (const VkResult result = vkBindBufferMemory(device.Handle(), handle, allocation->memory, allocation->offset);
        result < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkBindBufferMemory", result));

    device.SetObjectName(VK_OBJECT_TYPE_BUFFER, reinterpret_cast<uint64_t>(handle), desc.debugName);
    LogDebug() << LogCategory() << "Buffer '" << desc.debugName << "': " << static_cast<uint64_t>(desc.size)
               << " bytes, " << MemoryName(desc.memory)
               << (allocation->mapped ? ", mapped" : ", not mapped") << End();   // asked for, then got: they can differ
    return buffer;
}

Buffer::~Buffer()
{
    buffer_.Reset();                                            // the buffer first: memory must outlive what is bound to it
    if (allocator_)
        allocator_->Free(allocation_);
}

Buffer::Buffer(Buffer&& other) noexcept
    : buffer_{std::move(other.buffer_)}, allocator_{other.allocator_}, allocation_{other.allocation_},
      size_{other.size_}, device_{other.device_}, usage_{other.usage_}
{
    other.allocator_ = nullptr;                                 // the source returns nothing when it is destroyed
    other.allocation_ = {};
    other.size_ = 0u;
    other.usage_ = 0u;
}

Buffer& Buffer::operator=(Buffer&& other) noexcept
{
    if (this != &other)
    {
        buffer_.Reset();                                        // what this buffer held goes first, as in the destructor
        if (allocator_)
            allocator_->Free(allocation_);
        buffer_ = std::move(other.buffer_);
        allocator_ = other.allocator_;
        allocation_ = other.allocation_;
        size_ = other.size_;
        device_ = other.device_;
        usage_ = other.usage_;
        other.allocator_ = nullptr;
        other.allocation_ = {};
        other.size_ = 0u;
        other.usage_ = 0u;
    }
    return *this;
}

Result<Buffer> BufferBuilder::Build(const Device& device, MemoryAllocator& allocator) const
{
    return Buffer::Create(device, allocator, desc_);
}
//@@ end

//@@ step 15
VkBuffer Buffer::Handle() const noexcept
{
    return buffer_.Get();
}

VkDeviceSize Buffer::Size() const noexcept
{
    return size_;
}

bool Buffer::IsHostVisible() const noexcept
{
    return allocation_.mapped != nullptr;                       // what the memory is, not what was asked for
}

VkBufferUsageFlags Buffer::Usage() const noexcept
{
    return usage_;
}

void* Buffer::MappedData() const noexcept
{
    return allocation_.mapped;
}

Result<void> Buffer::Write(std::span<const std::byte> data, VkDeviceSize offset)
{
    if (offset > size_ || data.size() > size_ - offset)
        return Error(ErrorCode::InvalidArgument, "the write runs past the buffer's end");
    if (data.empty())
        return {};                                              // nothing to write: fine whatever the memory (Step 9)
    if (!allocation_.mapped)
        return Error(ErrorCode::InvalidArgument, "this buffer is not host visible: write it with a staging copy");
    std::memcpy(static_cast<std::byte*>(allocation_.mapped) + offset, data.data(), data.size());
    return {};
}
//@@ end

//@@ step 17
Result<Buffer> StageUpload(const Device& device, MemoryAllocator& allocator, VkCommandBuffer commandBuffer,
                           Buffer& destination, std::span<const std::byte> data)
{
    // No copy may write a buffer made without TRANSFER_DST (VUID-vkCmdCopyBuffer-dstBuffer-00120): refuse it here.
    if (!(destination.Usage() & VK_BUFFER_USAGE_TRANSFER_DST_BIT))
        return Error(ErrorCode::InvalidArgument,
                     "the destination was made without VK_BUFFER_USAGE_TRANSFER_DST_BIT, so no copy can write it");
    if (data.size() > destination.Size())
        return Error(ErrorCode::InvalidArgument, "the upload is larger than the destination buffer");
    BufferDesc desc;
    desc.size = std::max<VkDeviceSize>(data.size(), 1u);       // a buffer of 0 bytes is invalid, even for nothing
    desc.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    desc.memory = MemoryUsage::HostVisible;
    desc.debugName = "staging";
    Result<Buffer> staging = Buffer::Create(device, allocator, desc);
    if (!staging)
        return staging.GetError();
    if (Result<void> written = staging->Write(data); !written)
        return written.GetError();
    if (!data.empty())
    {
        const VkBufferCopy region{0u, 0u, data.size()};
        vkCmdCopyBuffer(commandBuffer, staging->Handle(), destination.Handle(), 1u, &region);
    }
    return staging;                                             // alive until the copy has run: the caller keeps it
}
//@@ end

//@@ step 18
Result<VkDeviceAddress> Buffer::DeviceAddress() const
{
    // Asking for the address of a buffer made without the usage is invalid (VUID-VkBufferDeviceAddressInfo-buffer-02601),
    // and Vulkan cannot be asked for a buffer's usage: the buffer remembers its own.
    if (!(usage_ & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT))
        return Error(ErrorCode::InvalidArgument,
                     "this buffer was made without VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, so it has no device address");
    VkBufferDeviceAddressInfo info{};
    info.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
    info.buffer = buffer_.Get();
    const VkDeviceAddress address = vkGetBufferDeviceAddress(device_, &info);
    if (address == 0u)
        return Error(ErrorCode::FeatureUnsupported,
                     "vkGetBufferDeviceAddress returned 0: is bufferDeviceAddress enabled on the device?");
    return address;
}
//@@ end
//@@ step 19
Result<Buffer> HostBuffer(const Device& device, MemoryAllocator& allocator, std::span<const std::byte> data,
                          VkBufferUsageFlags usage, std::string debugName)
{
    if (data.empty())
    {
        Error error{ErrorCode::InvalidArgument, "HostBuffer of no data"};
        LogError() << LogCategoryName{"Buffer"} << error << End();   // a failure, found here: logged here
        return error;
    }
    auto buffer = BufferBuilder()
                      .SetSize(data.size())
                      .AddUsage(usage)
                      .SetMemory(MemoryUsage::HostVisible)
                      .SetDebugName(std::move(debugName))
                      .Build(device, allocator);
    if (!buffer)
        return buffer.GetError();                         // Build logged it
    if (auto written = buffer->Write(data); !written)
        return written.GetError();
    return buffer;
}
//@@ end
} // namespace FRG::Resources
