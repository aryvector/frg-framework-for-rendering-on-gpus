#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/Device.hpp>



namespace FRG::Devices
{
// Lessons 10 to 26's builder and Create, as you wrote them there, come before this in your file.

//@@ step 14
DeviceBuilder& DeviceBuilder::SetSurface(VkSurfaceKHR surface)
{
    surface_ = surface;     // Build then keeps only a GPU, and a queue family, that can present to it
    return *this;
}
//@@ end
} // namespace FRG::Devices
