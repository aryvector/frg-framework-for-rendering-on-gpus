#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/DeviceFunctions.hpp>

using namespace FRG::Core;

namespace FRG::Devices
{
//@@ step 38
namespace
{
// The pointer DeviceFunctions keeps for one entry. Every PFN_vk... is a function pointer of the same size, so it is
// read and written as PFN_vkVoidFunction, through memcpy rather than a cast.
PFN_vkVoidFunction Read(const DeviceFunctions& f, const DeviceFunctionEntry& e) noexcept
{
    PFN_vkVoidFunction p = nullptr;
    std::memcpy(&p, reinterpret_cast<const std::byte*>(&f) + e.offset, sizeof p);
    return p;
}
} // namespace

DeviceFunctions DeviceFunctions::Load(VkDevice device)
{
    DeviceFunctions f;
    for (const DeviceFunctionEntry& e : kDeviceFunctions)
    {
        const PFN_vkVoidFunction p = vkGetDeviceProcAddr(device, e.name);   // null: the device does not have it
        std::memcpy(reinterpret_cast<std::byte*>(&f) + e.offset, &p, sizeof p);
    }
    return f;
}

Result<void> DeviceFunctions::Require(std::string_view name) const
{
    for (const DeviceFunctionEntry& e : kDeviceFunctions)
    {
        if (name != e.name)
            continue;
        if (Read(*this, e) != nullptr)
            return Ok();
        return Error{ErrorCode::NotSupported,
                     std::string(name) + " was not loaded: enable " + std::string(e.extension) + " on the device"};
    }
    return Error{ErrorCode::InvalidArgument, std::string(name) + " is not a device extension function"};
}

size_t DeviceFunctions::LoadedCount() const noexcept
{
    size_t count = 0u;
    for (const DeviceFunctionEntry& e : kDeviceFunctions)
        count += Read(*this, e) != nullptr ? 1u : 0u;
    return count;
}
//@@ end
} // namespace FRG::Devices
