#include "Pch.hpp"   // the standard library, for this module (frg/src/Sync/Pch.hpp)
#include <Sync/Sync.hpp>
#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Sync
{
//@@ step 12
FRG_LOG_CATEGORY_FILE(Sync)

void Fence::FenceDeleter::operator()(VkFence handle) const noexcept
{
    if (handle && owner)
        vkDestroyFence(owner, handle, nullptr);
}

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

VkFence Fence::Handle() const noexcept
{
    return fence_.Get();
}

Result<void> Fence::Wait(uint64_t timeoutNanoseconds) const
{
    const VkFence handle = fence_.Get();
    const VkResult result = vkWaitForFences(device_, 1u, &handle, VK_TRUE, timeoutNanoseconds);
    if (result == VK_SUCCESS)
        return {};
    if (result == VK_TIMEOUT)
        return Error(ErrorCode::Timeout, "the fence was not signalled in time", result);   // an answer: not logged
    Error error(result == VK_ERROR_DEVICE_LOST ? ErrorCode::DeviceLostDuringWait : ErrorCode::VulkanCallFailed,
                "vkWaitForFences", result);
    LogError() << LogCategory() << error << End();
    return error;
}

Result<void> Fence::Reset() const
{
    const VkFence handle = fence_.Get();
    FRG_CHECK(vkResetFences(device_, 1u, &handle));
    return {};
}

bool Fence::IsSignalled() const noexcept
{
    return vkGetFenceStatus(device_, fence_.Get()) == VK_SUCCESS;
}

FenceBuilder& FenceBuilder::SetSignalled(bool signalled)
{
    desc_.signalled = signalled;
    return *this;
}

FenceBuilder& FenceBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}

FenceBuilder& FenceBuilder::SetDebugName(std::string name)
{
    desc_.debugName = std::move(name);
    return *this;
}

Result<Fence> FenceBuilder::Build(const Device& device) const
{
    return Fence::Create(device, desc_);
}
//@@ end
} // namespace FRG::Sync
