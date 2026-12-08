#include "Pch.hpp"   // the standard library, for this module (frg/src/Commands/Pch.hpp)
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Commands
{
FRG_LOG_CATEGORY_FILE(Command)

// Lesson 15's pool and ImmediateSubmit, as you wrote them there, are in this file too. Step 13 changes two of them:
// CommandPool::Create and AllocateBuffers, shown here as they were until then.

//@@ before 13
Result<CommandPool> CommandPool::Create(const Device& device, const CommandPoolDesc& desc)
{
    VkCommandPoolCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    info.pNext = LinkExtensionStructs(desc.extensionStructs);
    info.flags = desc.flags;
    info.queueFamilyIndex = desc.queueFamily;
    VkCommandPool handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateCommandPool(device.Handle(), &info, nullptr, &handle); result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkCreateCommandPool", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    CommandPool pool;
    pool.pool_ = UniqueHandle<VkCommandPool, PoolDeleter>(handle, PoolDeleter{device.Handle()});
    pool.device_ = &device;
    device.SetObjectName(VK_OBJECT_TYPE_COMMAND_POOL, reinterpret_cast<uint64_t>(handle), desc.debugName);
    return pool;
}

namespace
{
// count command buffers of one level from one pool: the three Allocate functions differ only in these two numbers
Result<std::vector<VkCommandBuffer>> AllocateBuffers(VkDevice device, VkCommandPool pool, VkCommandBufferLevel level,
                                                     uint32_t count)
{
    VkCommandBufferAllocateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    info.commandPool = pool;
    info.level = level;
    info.commandBufferCount = count;
    std::vector<VkCommandBuffer> buffers(count);
    FRG_CHECK(vkAllocateCommandBuffers(device, &info, buffers.data()));
    return buffers;
}
} // namespace
//@@ end
//@@ step 13
Result<CommandPool> CommandPool::Create(const Device& device, const CommandPoolDesc& desc)
{
    const VkCommandPoolCreateInfo info = MakeCommandPoolCreateInfo(desc);   // was filled here: now Step 12's, and tested
    VkCommandPool handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateCommandPool(device.Handle(), &info, nullptr, &handle); result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkCreateCommandPool", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    CommandPool pool;
    pool.pool_ = UniqueHandle<VkCommandPool, PoolDeleter>(handle, PoolDeleter{device.Handle()});
    pool.device_ = &device;
    device.SetObjectName(VK_OBJECT_TYPE_COMMAND_POOL, reinterpret_cast<uint64_t>(handle), desc.debugName);
    return pool;
}

namespace
{
// count command buffers of one level from one pool: the three Allocate functions differ only in these two numbers
Result<std::vector<VkCommandBuffer>> AllocateBuffers(VkDevice device, VkCommandPool pool, VkCommandBufferLevel level,
                                                     uint32_t count)
{
    const VkCommandBufferAllocateInfo info = MakeCommandBufferAllocateInfo(pool, level, count);
    std::vector<VkCommandBuffer> buffers(count);
    FRG_CHECK(vkAllocateCommandBuffers(device, &info, buffers.data()));
    return buffers;
}
} // namespace
//@@ end

Result<VkCommandBuffer> CommandPool::AllocatePrimary()
{
    Result<std::vector<VkCommandBuffer>> one =
        AllocateBuffers(device_->Handle(), pool_.Get(), VK_COMMAND_BUFFER_LEVEL_PRIMARY, 1u);
    if (!one)
        return one.GetError();
    return one->front();
}

Result<std::vector<VkCommandBuffer>> CommandPool::AllocatePrimary(uint32_t count)
{
    return AllocateBuffers(device_->Handle(), pool_.Get(), VK_COMMAND_BUFFER_LEVEL_PRIMARY, count);
}

Result<std::vector<VkCommandBuffer>> CommandPool::AllocateSecondary(uint32_t count)
{
    return AllocateBuffers(device_->Handle(), pool_.Get(), VK_COMMAND_BUFFER_LEVEL_SECONDARY, count);
}

//@@ step 12
VkCommandPoolCreateInfo MakeCommandPoolCreateInfo(const CommandPoolDesc& desc) noexcept
{
    VkCommandPoolCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    info.pNext = LinkExtensionStructs(desc.extensionStructs);
    info.flags = desc.flags;
    info.queueFamilyIndex = desc.queueFamily;
    return info;
}

VkCommandBufferAllocateInfo MakeCommandBufferAllocateInfo(VkCommandPool pool, VkCommandBufferLevel level,
                                                          uint32_t count) noexcept
{
    VkCommandBufferAllocateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    info.commandPool = pool;
    info.level = level;
    info.commandBufferCount = count;
    return info;
}

VkCommandBufferBeginInfo MakeCommandBufferBeginInfo(VkCommandBufferUsageFlags usage,
                                                    const VkCommandBufferInheritanceInfo* inheritance) noexcept
{
    VkCommandBufferBeginInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    info.flags = usage;
    info.pInheritanceInfo = inheritance;                                // null for a primary buffer
    return info;
}
//@@ end

//@@ step 14
namespace
{
// one switch: its bit on or off, the others as they were
void SetFlag(VkCommandPoolCreateFlags& flags, VkCommandPoolCreateFlagBits bit, bool on) noexcept
{
    if (on)
        flags |= bit;
    else
        flags &= ~VkCommandPoolCreateFlags(bit);
}
} // namespace

CommandPoolBuilder& CommandPoolBuilder::SetQueueFamily(uint32_t index)
{
    desc_.queueFamily = index;
    return *this;
}

CommandPoolBuilder& CommandPoolBuilder::SetResettable(bool resettable)
{
    SetFlag(desc_.flags, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, resettable);
    return *this;
}

CommandPoolBuilder& CommandPoolBuilder::SetTransient(bool transient)
{
    SetFlag(desc_.flags, VK_COMMAND_POOL_CREATE_TRANSIENT_BIT, transient);
    return *this;
}

CommandPoolBuilder& CommandPoolBuilder::SetProtected(bool isProtected)
{
    SetFlag(desc_.flags, VK_COMMAND_POOL_CREATE_PROTECTED_BIT, isProtected);
    return *this;
}

CommandPoolBuilder& CommandPoolBuilder::AddFlags(VkCommandPoolCreateFlags flags)
{
    desc_.flags |= flags;
    return *this;
}

CommandPoolBuilder& CommandPoolBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}

CommandPoolBuilder& CommandPoolBuilder::SetDebugName(std::string name)
{
    desc_.debugName = std::move(name);
    return *this;
}

Result<CommandPool> CommandPoolBuilder::Build(const Device& device) const
{
    return CommandPool::Create(device, desc_);
}
//@@ end

//@@ step 15
bool IsLegalTransition(RecordingState from, RecordingState to) noexcept
{
    switch (to)
    {
        case RecordingState::Initial:                                   // a reset: from anything the GPU is not reading
            return from != RecordingState::Pending;
        case RecordingState::Recording:                                 // begin
            return from == RecordingState::Initial;
        case RecordingState::Executable:                                // end; or the execution completes
            return from == RecordingState::Recording || from == RecordingState::Pending;
        case RecordingState::Pending:                                   // submit
            return from == RecordingState::Executable;
        case RecordingState::Invalid:                                   // something it recorded changed; a one-time run ended
            return from == RecordingState::Recording || from == RecordingState::Executable ||
                   from == RecordingState::Pending;
    }
    return false;
}
//@@ end

//@@ step 16
namespace
{
const char* StateName(RecordingState state) noexcept
{
    switch (state)
    {
        case RecordingState::Initial:    return "initial";
        case RecordingState::Recording:  return "recording";
        case RecordingState::Executable: return "executable";
        case RecordingState::Pending:    return "pending";
        case RecordingState::Invalid:    return "invalid";
    }
    return "unknown";
}
} // namespace

CommandBuffer::CommandBuffer(VkCommandBuffer handle) noexcept
    : handle_{handle}
{
}

VkCommandBuffer CommandBuffer::Handle() const noexcept
{
    return handle_;
}

RecordingState CommandBuffer::State() const noexcept
{
    return state_;
}

Result<void> CommandBuffer::Begin(VkCommandBufferUsageFlags usage, const VkCommandBufferInheritanceInfo* inheritance)
{
    if (!IsLegalTransition(state_, RecordingState::Recording))
    {
        const bool needsReset = state_ == RecordingState::Executable || state_ == RecordingState::Invalid;
        return Error(ErrorCode::InvalidArgument, std::string("Begin on a ") + StateName(state_) + " command buffer: " +
                                                     (needsReset ? "Reset it first" : "only an initial one can begin"));
    }
    const VkCommandBufferBeginInfo info = MakeCommandBufferBeginInfo(usage, inheritance);
    FRG_CHECK(vkBeginCommandBuffer(handle_, &info));
    usage_ = usage;                                                     // MarkComplete needs ONE_TIME_SUBMIT
    state_ = RecordingState::Recording;
    return {};
}

Result<void> CommandBuffer::End()
{
    if (state_ != RecordingState::Recording)                            // Pending to Executable is completion, not End
        return Error(ErrorCode::InvalidArgument,
                     std::string("End on a ") + StateName(state_) + " command buffer: only a recording one can end");
    FRG_CHECK(vkEndCommandBuffer(handle_));
    state_ = RecordingState::Executable;
    return {};
}

Result<void> CommandBuffer::Reset(VkCommandBufferResetFlags flags)
{
    if (!IsLegalTransition(state_, RecordingState::Initial))
        return Error(ErrorCode::InvalidArgument, "Reset on a pending command buffer: wait for its execution to complete first");
    FRG_CHECK(vkResetCommandBuffer(handle_, flags));
    state_ = RecordingState::Initial;
    return {};
}

void CommandBuffer::MarkSubmitted() noexcept
{
    const bool legal = IsLegalTransition(state_, RecordingState::Pending);
    FRG_ASSERT(legal, "MarkSubmitted on a command buffer that was not executable");
    if (legal)
        state_ = RecordingState::Pending;
}

void CommandBuffer::MarkComplete() noexcept
{
    const bool pending = state_ == RecordingState::Pending;
    FRG_ASSERT(pending, "MarkComplete on a command buffer that was not pending");
    if (pending)
        state_ = (usage_ & VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT) ? RecordingState::Invalid : RecordingState::Executable;
}
//@@ end
} // namespace FRG::Commands
