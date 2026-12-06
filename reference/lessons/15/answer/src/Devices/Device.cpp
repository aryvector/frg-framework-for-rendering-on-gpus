#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/Device.hpp>

using namespace FRG::Core;

namespace FRG::Devices
{
//@@ step 11
void Device::SetObjectName(VkObjectType type, uint64_t handle, std::string_view name) const noexcept
{
    if (name.empty() || handle == 0u)
        return;                                                 // nothing to name, or nothing to name it with
    const auto setName = reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(
        vkGetDeviceProcAddr(Handle(), "vkSetDebugUtilsObjectNameEXT"));
    if (!setName)
        return;                                                 // the instance has no VK_EXT_debug_utils
    const std::string terminated(name);                         // Vulkan reads up to a zero byte; a string_view has none
    VkDebugUtilsObjectNameInfoEXT info{};
    info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT;
    info.objectType = type;
    info.objectHandle = handle;
    info.pObjectName = terminated.c_str();
    setName(Handle(), &info);
}
//@@ end

//@@ step 16
Result<void> Queue::Submit(const VkSubmitInfo2& submit, VkFence fence) const
{
    FRG_CHECK(vkQueueSubmit2(handle_, 1u, &submit, fence));
    return {};
}
//@@ end
} // namespace FRG::Devices
