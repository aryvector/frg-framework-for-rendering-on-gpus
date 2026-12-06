#include "Pch.hpp"   // the standard library, for this module (frg/src/Commands/Pch.hpp)
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Core/Log.hpp>
#include <Sync/Sync.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Sync;

namespace FRG::Commands
{
//@@ step 13
FRG_LOG_CATEGORY_FILE(Command)

void CommandPool::PoolDeleter::operator()(VkCommandPool handle) const noexcept
{
    if (handle && owner)
        vkDestroyCommandPool(owner, handle, nullptr);
}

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

VkCommandPool CommandPool::Handle() const noexcept
{
    return pool_.Get();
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

Result<void> CommandPool::Reset(VkCommandPoolResetFlags flags)
{
    FRG_CHECK(vkResetCommandPool(device_->Handle(), pool_.Get(), flags));
    return {};
}
//@@ end

//@@ step 16
Result<void> ImmediateSubmit(const Device& device, CommandPool& pool, const std::function<void(VkCommandBuffer)>& record)
{
    Result<VkCommandBuffer> allocated = pool.AllocatePrimary();
    if (!allocated)
        return allocated.GetError();
    const VkCommandBuffer commandBuffer = *allocated;
    // Freed on every way out, failures included: a failed submit still leaves the command buffer ours.
    struct FreeOnExit
    {
        VkDevice device;
        VkCommandPool pool;
        VkCommandBuffer commandBuffer;
        ~FreeOnExit() { vkFreeCommandBuffers(device, pool, 1u, &commandBuffer); }
    } freeOnExit{device.Handle(), pool.Handle(), commandBuffer};

    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    FRG_CHECK(vkBeginCommandBuffer(commandBuffer, &begin));
    record(commandBuffer);
    FRG_CHECK(vkEndCommandBuffer(commandBuffer));

    Result<Fence> fence = Fence::Create(device);
    if (!fence)
        return fence.GetError();
    VkCommandBufferSubmitInfo commandInfo{};
    commandInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    commandInfo.commandBuffer = commandBuffer;
    VkSubmitInfo2 submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    submit.commandBufferInfoCount = 1u;
    submit.pCommandBufferInfos = &commandInfo;
    const Result<void> submitted = device.GraphicsQueue().Submit(submit, fence->Handle());
    // ValidationFailed: the driver took the work and the layer objected, so it is running. Wait for it anyway, or the
    // command buffer and the fence are freed under it.
    if (!submitted && submitted.GetError().Code() != ErrorCode::ValidationFailed)
        return submitted.GetError();
    const Result<void> waited = fence->Wait();
    if (!submitted)
        return submitted.GetError();
    return waited;
}
//@@ end
} // namespace FRG::Commands
