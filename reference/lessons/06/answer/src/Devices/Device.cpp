#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;

namespace FRG::Devices
{
//@@ step 15
DeviceBuilder& DeviceBuilder::SetPhysicalDevice(VkPhysicalDevice device)
{
    desc_.physicalDevice = device;
    physicalChosen_ = true;              // Build uses this GPU and does not select one
    return *this;
}

DeviceBuilder& DeviceBuilder::SetQueueFamily(uint32_t index)
{
    desc_.queueFamilyIndex = index;
    queueChosen_ = true;
    return *this;
}

DeviceBuilder& DeviceBuilder::SetQueuePriority(float priority)
{
    if (!(priority >= 0.0f && priority <= 1.0f))     // written this way, a NaN fails the check too
    {
        AssertionFailed("0 <= priority <= 1", "a queue priority must be from 0 to 1, got " + std::to_string(priority));
        return *this;
    }
    desc_.queuePriority = priority;
    return *this;
}

DeviceBuilder& DeviceBuilder::SetMinimumApiVersion(ApiVersion version)
{
    requirements_.minimumApiVersion = version;
    return *this;
}

DeviceBuilder& DeviceBuilder::SetPresentRequired(bool required)
{
    requirements_.needsPresent = required;
    return *this;
}

DeviceBuilder& DeviceBuilder::SetComputeRequired(bool required)
{
    requirements_.needsCompute = required;
    return *this;
}

DeviceBuilder& DeviceBuilder::AddRequiredSubgroupOps(SubgroupOps ops)
{
    requirements_.requiredSubgroupOps |= ops;
    return *this;
}

DeviceBuilder& DeviceBuilder::AddRequiredExtension(std::string name)
{
    requirements_.requiredExtensions.push_back(name);     // selection needs it...
    desc_.requiredExtensions.push_back(std::move(name));  // ...and creation turns it on
    return *this;
}

DeviceBuilder& DeviceBuilder::AddOptionalExtension(std::string name)
{
    desc_.optionalExtensions.push_back(std::move(name));
    return *this;
}

DeviceBuilder& DeviceBuilder::SetDynamicRendering(bool enabled)
{
    desc_.features.dynamicRendering = enabled;
    return *this;
}

DeviceBuilder& DeviceBuilder::SetSynchronization2(bool enabled)
{
    desc_.features.synchronization2 = enabled;
    return *this;
}

DeviceBuilder& DeviceBuilder::SetTimelineSemaphores(bool enabled)
{
    desc_.features.timelineSemaphores = enabled;
    return *this;
}

DeviceBuilder& DeviceBuilder::SetBufferDeviceAddress(bool enabled)
{
    desc_.features.bufferDeviceAddress = enabled;
    return *this;
}

DeviceBuilder& DeviceBuilder::SetShaderFloat16(bool enabled)
{
    desc_.features.shaderFloat16 = enabled;
    return *this;
}

DeviceBuilder& DeviceBuilder::SetViewportIndexFromVertex(bool enabled)
{
    desc_.features.viewportIndexFromVertex = enabled;
    return *this;
}

DeviceBuilder& DeviceBuilder::SetMultiview(bool enabled)
{
    desc_.features.multiview = enabled;
    return *this;
}

DeviceBuilder& DeviceBuilder::SetFeatures(const DeviceFeatures& features)
{
    desc_.features = features;
    return *this;
}

DeviceBuilder& DeviceBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}
//@@ end
} // namespace FRG::Devices
