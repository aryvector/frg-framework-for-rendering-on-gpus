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

// Lesson 15's fences, as you wrote them there, come before this in your file.

//@@ step 14
void Semaphore::SemaphoreDeleter::operator()(VkSemaphore handle) const noexcept
{
    if (handle && owner)
        vkDestroySemaphore(owner, handle, nullptr);
}

Result<Semaphore> Semaphore::Create(const Device& device)
{
    return Create(device, SemaphoreDesc{});                           // binary, unnamed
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

VkSemaphore Semaphore::Handle() const noexcept
{
    return semaphore_.Get();
}

bool Semaphore::IsTimeline() const noexcept
{
    return timeline_;
}

SemaphoreBuilder& SemaphoreBuilder::SetDebugName(std::string name)
{
    desc_.debugName = std::move(name);
    return *this;
}

Result<Semaphore> SemaphoreBuilder::Build(const Device& device) const
{
    return Semaphore::Create(device, desc_);
}
//@@ end
} // namespace FRG::Sync
