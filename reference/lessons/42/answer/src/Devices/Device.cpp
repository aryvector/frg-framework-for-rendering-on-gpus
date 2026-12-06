#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/Device.hpp>



namespace FRG::Devices
{

// Lesson 06's DeviceBuilder setters come before this in your file.

//@@ step 9
DeviceBuilder& DeviceBuilder::SetDescriptorIndexing(bool enabled)
{
    desc_.features.descriptorIndexing = enabled;   // Lesson 10's Device::Create turns on the features it stands for
    return *this;
}
//@@ end

} // namespace FRG::Devices
