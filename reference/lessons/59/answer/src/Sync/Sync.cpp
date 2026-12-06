#include "Pch.hpp"   // the standard library, for this module (frg/src/Sync/Pch.hpp)
#include <Sync/Sync.hpp>
#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Sync
{
FRG_LOG_CATEGORY_FILE(Sync)

// Lesson 15's fences and Lesson 36's semaphores, as you wrote them there, are in this file too. Step 13 changes two
// of them: Fence::Create and Semaphore::Create, shown here as they were until then.

Result<Semaphore> Semaphore::Create(const Device& device)
{
    return Create(device, SemaphoreDesc{});                           // binary, unnamed
}

//@@ before 13
Result<Fence> Fence::Create(const Device& device, const FenceDesc& desc)
{
    VkFenceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    info.pNext = LinkExtensionStructs(desc.extensionStructs);
    info.flags = desc.signalled ? VkFenceCreateFlags{VK_FENCE_CREATE_SIGNALED_BIT} : VkFenceCreateFlags{0u};
    VkFence handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateFence(device.Handle(), &info, nullptr, &handle); result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkCreateFence", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    Fence fence;
    fence.fence_ = UniqueHandle<VkFence, FenceDeleter>(handle, FenceDeleter{device.Handle()});
    fence.device_ = device.Handle();
    device.SetObjectName(VK_OBJECT_TYPE_FENCE, reinterpret_cast<uint64_t>(handle), desc.debugName);
    return fence;
}

Result<Semaphore> Semaphore::Create(const Device& device, const SemaphoreDesc& desc)
{
    void* const yours = LinkExtensionStructs(desc.extensionStructs);
    VkSemaphoreTypeCreateInfo type{};                                 // lives until vkCreateSemaphore returns
    VkSemaphoreCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    info.pNext = yours;
    if (desc.timeline)                                                // a timeline: its type first, your structures after
    {
        type.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
        type.pNext = yours;
        type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
        type.initialValue = desc.initialValue;
        info.pNext = &type;
    }
    VkSemaphore handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateSemaphore(device.Handle(), &info, nullptr, &handle); result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkCreateSemaphore", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    Semaphore semaphore;
    semaphore.semaphore_ = UniqueHandle<VkSemaphore, SemaphoreDeleter>(handle, SemaphoreDeleter{device.Handle()});
    semaphore.timeline_ = desc.timeline;
    semaphore.device_ = device.Handle();
    device.SetObjectName(VK_OBJECT_TYPE_SEMAPHORE, reinterpret_cast<uint64_t>(handle), desc.debugName);
    return semaphore;
}
//@@ end
//@@ step 13
Result<Fence> Fence::Create(const Device& device, const FenceDesc& desc)
{
    const VkFenceCreateInfo info = MakeFenceCreateInfo(desc);           // was filled here: now Step 12's, and tested
    VkFence handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateFence(device.Handle(), &info, nullptr, &handle); result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkCreateFence", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    Fence fence;
    fence.fence_ = UniqueHandle<VkFence, FenceDeleter>(handle, FenceDeleter{device.Handle()});
    fence.device_ = device.Handle();
    device.SetObjectName(VK_OBJECT_TYPE_FENCE, reinterpret_cast<uint64_t>(handle), desc.debugName);
    return fence;
}

Result<Semaphore> Semaphore::Create(const Device& device, const SemaphoreDesc& desc)
{
    VkSemaphoreTypeCreateInfo type{};                                   // lives until vkCreateSemaphore returns
    const VkSemaphoreCreateInfo info = MakeSemaphoreCreateInfo(desc, type);
    VkSemaphore handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateSemaphore(device.Handle(), &info, nullptr, &handle); result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkCreateSemaphore", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    Semaphore semaphore;
    semaphore.semaphore_ = UniqueHandle<VkSemaphore, SemaphoreDeleter>(handle, SemaphoreDeleter{device.Handle()});
    semaphore.timeline_ = desc.timeline;
    semaphore.device_ = device.Handle();
    device.SetObjectName(VK_OBJECT_TYPE_SEMAPHORE, reinterpret_cast<uint64_t>(handle), desc.debugName);
    return semaphore;
}
//@@ end

//@@ step 12
VkFenceCreateInfo MakeFenceCreateInfo(const FenceDesc& desc) noexcept
{
    VkFenceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    info.pNext = LinkExtensionStructs(desc.extensionStructs);
    info.flags = desc.signalled ? VkFenceCreateFlags{VK_FENCE_CREATE_SIGNALED_BIT} : VkFenceCreateFlags{0u};
    return info;
}

VkSemaphoreCreateInfo MakeSemaphoreCreateInfo(const SemaphoreDesc& desc, VkSemaphoreTypeCreateInfo& typeStorage) noexcept
{
    VkSemaphoreCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    info.pNext = LinkExtensionStructs(desc.extensionStructs);
    if (desc.timeline)                                                  // a timeline: its type first, your structures after
    {
        typeStorage = VkSemaphoreTypeCreateInfo{};
        typeStorage.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
        typeStorage.pNext = info.pNext;
        typeStorage.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
        typeStorage.initialValue = desc.initialValue;
        info.pNext = &typeStorage;
    }
    return info;
}
//@@ end

//@@ step 17
void TimelineSemaphore::SemaphoreDeleter::operator()(VkSemaphore handle) const noexcept
{
    if (handle && owner)
        vkDestroySemaphore(owner, handle, nullptr);
}

Result<TimelineSemaphore> TimelineSemaphore::Create(const Device& device, uint64_t initialValue)
{
    SemaphoreDesc desc;
    desc.timeline = true;
    desc.initialValue = initialValue;
    VkSemaphoreTypeCreateInfo type{};
    const VkSemaphoreCreateInfo info = MakeSemaphoreCreateInfo(desc, type);
    VkSemaphore handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateSemaphore(device.Handle(), &info, nullptr, &handle); result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkCreateSemaphore (timeline)", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    TimelineSemaphore timeline;
    timeline.semaphore_ = UniqueHandle<VkSemaphore, SemaphoreDeleter>(handle, SemaphoreDeleter{device.Handle()});
    timeline.device_ = device.Handle();
    return timeline;
}

VkSemaphore TimelineSemaphore::Handle() const noexcept
{
    return semaphore_.Get();
}

Result<uint64_t> TimelineSemaphore::Value() const
{
    uint64_t value = 0u;
    FRG_CHECK(vkGetSemaphoreCounterValue(device_, semaphore_.Get(), &value));
    return value;
}

namespace
{
// One timeline value, waited for from the host: as Fence::Wait, VK_TIMEOUT is an answer, not a failure.
Result<void> WaitForValue(VkDevice device, VkSemaphore semaphore, uint64_t value, uint64_t timeoutNanoseconds)
{
    VkSemaphoreWaitInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
    info.semaphoreCount = 1u;
    info.pSemaphores = &semaphore;
    info.pValues = &value;
    const VkResult result = vkWaitSemaphores(device, &info, timeoutNanoseconds);
    if (result == VK_SUCCESS)
        return {};
    if (result == VK_TIMEOUT)                                           // not there yet: not logged
        return Error(ErrorCode::Timeout, "the timeline did not reach " + std::to_string(value) + " in time", result);
    Error error(result == VK_ERROR_DEVICE_LOST ? ErrorCode::DeviceLostDuringWait : ErrorCode::VulkanCallFailed,
                "vkWaitSemaphores", result);
    LogError() << LogCategory() << error << End();
    return error;
}
} // namespace

Result<void> TimelineSemaphore::WaitFor(uint64_t value, uint64_t timeoutNanoseconds) const
{
    return WaitForValue(device_, semaphore_.Get(), value, timeoutNanoseconds);
}

Result<void> TimelineSemaphore::Signal(uint64_t value)
{
    Result<uint64_t> now = Value();
    if (!now)
        return now.GetError();
    if (value <= *now)                                                  // Vulkan requires more; the driver lost the device
        return Error(ErrorCode::InvalidArgument, "Signal(" + std::to_string(value) + ") on a timeline at " +
                                                     std::to_string(*now) + ": a timeline only rises");
    VkSemaphoreSignalInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO;
    info.semaphore = semaphore_.Get();
    info.value = value;
    FRG_CHECK(vkSignalSemaphore(device_, &info));
    return {};
}

Result<Semaphore> Semaphore::CreateTimeline(const Device& device, uint64_t initialValue)
{
    SemaphoreDesc desc;
    desc.timeline = true;
    desc.initialValue = initialValue;
    return Create(device, desc);
}

Result<void> Semaphore::WaitValue(uint64_t value, uint64_t timeoutNanoseconds) const
{
    if (!timeline_)
        return Error(ErrorCode::InvalidArgument, "WaitValue on a binary semaphore: only a timeline has a value to wait for");
    return WaitForValue(device_, semaphore_.Get(), value, timeoutNanoseconds);
}

SemaphoreBuilder& SemaphoreBuilder::SetTimeline(uint64_t initialValue)
{
    desc_.timeline = true;
    desc_.initialValue = initialValue;
    return *this;
}

SemaphoreBuilder& SemaphoreBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}
//@@ end

//@@ step 18
VkSubmitInfo2 MakeSubmitInfo(const SubmitDesc& desc) noexcept
{
    VkSubmitInfo2 info{};
    info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    info.pNext = LinkExtensionStructs(desc.extensionStructs);
    info.flags = desc.flags;
    info.waitSemaphoreInfoCount = static_cast<uint32_t>(desc.waits.size());
    info.pWaitSemaphoreInfos = desc.waits.data();
    info.commandBufferInfoCount = static_cast<uint32_t>(desc.commandBuffers.size());
    info.pCommandBufferInfos = desc.commandBuffers.data();
    info.signalSemaphoreInfoCount = static_cast<uint32_t>(desc.signals.size());
    info.pSignalSemaphoreInfos = desc.signals.data();
    return info;
}

namespace
{
VkSemaphoreSubmitInfo SemaphoreAt(VkSemaphore semaphore, VkPipelineStageFlags2 stages, uint64_t value) noexcept
{
    VkSemaphoreSubmitInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    info.semaphore = semaphore;
    info.stageMask = stages;
    info.value = value;                                                 // a timeline's; a binary semaphore ignores it
    return info;
}
} // namespace

SubmitBuilder& SubmitBuilder::AddWait(VkSemaphore semaphore, VkPipelineStageFlags2 stages, uint64_t value)
{
    for (const VkSemaphoreSubmitInfo& wait : desc_.waits)
        if (wait.semaphore == semaphore)
        {
            AssertionFailed("wait once per semaphore", "a submission waits on the same semaphore twice");
            return *this;
        }
    desc_.waits.push_back(SemaphoreAt(semaphore, stages, value));
    return *this;
}

SubmitBuilder& SubmitBuilder::AddCommandBuffer(VkCommandBuffer commandBuffer)
{
    VkCommandBufferSubmitInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    info.commandBuffer = commandBuffer;
    desc_.commandBuffers.push_back(info);
    return *this;
}

SubmitBuilder& SubmitBuilder::AddSignal(VkSemaphore semaphore, VkPipelineStageFlags2 stages, uint64_t value)
{
    desc_.signals.push_back(SemaphoreAt(semaphore, stages, value));
    return *this;
}

SubmitBuilder& SubmitBuilder::AddFlags(VkSubmitFlags flags)
{
    desc_.flags |= flags;
    return *this;
}

SubmitBuilder& SubmitBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}

Result<void> SubmitBuilder::Submit(const Queue& queue, VkFence fence) const
{
    Result<void> sent = queue.Submit(MakeSubmitInfo(desc_), fence);
    if (!sent)
        LogError() << LogCategory() << sent.GetError() << End();       // a lost device shows here first
    return sent;
}
//@@ end
} // namespace FRG::Sync
