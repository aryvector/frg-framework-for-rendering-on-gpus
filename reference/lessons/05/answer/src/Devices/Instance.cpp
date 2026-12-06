#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/Instance.hpp>
#include <Core/VkNames.hpp>

using namespace FRG::Core;

namespace FRG::Devices
{
//@@ step 17
LogLevel LogLevelFor(MessageSeverity severity) noexcept
{
    switch (severity)
    {
    case MessageSeverity::Verbose: return LogLevel::Debug;
    case MessageSeverity::Info:    return LogLevel::Info;
    case MessageSeverity::Warning: return LogLevel::Warning;
    case MessageSeverity::Error:   return LogLevel::Error;
    }
    return LogLevel::Error;
}
//@@ end

//@@ step 19
InstanceBuilder& InstanceBuilder::SetApplicationName(std::string name)
{
    desc_.applicationName = std::move(name);
    return *this;
}

InstanceBuilder& InstanceBuilder::SetApplicationVersion(uint32_t major, uint32_t minor, uint32_t patch)
{
    desc_.applicationVersion = VK_MAKE_API_VERSION(0, major, minor, patch);
    return *this;
}

InstanceBuilder& InstanceBuilder::SetEngineName(std::string name)
{
    desc_.engineName = std::move(name);
    return *this;
}

InstanceBuilder& InstanceBuilder::SetEngineVersion(uint32_t major, uint32_t minor, uint32_t patch)
{
    desc_.engineVersion = VK_MAKE_API_VERSION(0, major, minor, patch);
    return *this;
}

InstanceBuilder& InstanceBuilder::SetDesiredApiVersion(ApiVersion version)
{
    desc_.desiredApiVersion = version;
    return *this;
}

InstanceBuilder& InstanceBuilder::SetMinimumApiVersion(ApiVersion version)
{
    desc_.minimumApiVersion = version;
    return *this;
}

InstanceBuilder& InstanceBuilder::AddRequiredExtension(std::string name)
{
    desc_.requiredExtensions.push_back(std::move(name));
    return *this;
}

InstanceBuilder& InstanceBuilder::AddOptionalExtension(std::string name)
{
    desc_.optionalExtensions.push_back(std::move(name));
    return *this;
}

InstanceBuilder& InstanceBuilder::AddRequiredLayer(std::string name)
{
    desc_.requiredLayers.push_back(std::move(name));
    return *this;
}

InstanceBuilder& InstanceBuilder::AddOptionalLayer(std::string name)
{
    desc_.optionalLayers.push_back(std::move(name));
    return *this;
}

InstanceBuilder& InstanceBuilder::SetValidation(bool enabled)
{
    desc_.enableValidation = enabled;
    return *this;
}

InstanceBuilder& InstanceBuilder::SetMessageSeverities(VkDebugUtilsMessageSeverityFlagsEXT severities)
{
    desc_.messageSeverities = severities;
    return *this;
}

InstanceBuilder& InstanceBuilder::SetDebugCallback(DebugCallback callback)
{
    desc_.debugCallback = std::move(callback);
    return *this;
}

InstanceBuilder& InstanceBuilder::AddFlags(VkInstanceCreateFlags flags)
{
    desc_.flags |= flags;
    return *this;
}
//@@ end

//@@ step 20
InstanceBuilder& InstanceBuilder::AddExtensionStruct(void* structure)
{
    if (!structure)
    {
        AssertionFailed("structure != nullptr", "AddExtensionStruct was given a null structure");
        return *this;
    }
    // Every Vulkan structure begins with sType and pNext, so any of them can be read as a VkBaseInStructure.
    const VkStructureType type = static_cast<const VkBaseInStructure*>(structure)->sType;
    for (void* added : desc_.extensionStructs)
    {
        if (added == structure)
        {
            AssertionFailed("unique sType", "the same structure was added twice");
            return *this;
        }
        // Only a few types may appear twice in one chain (MayRepeatInChain, from the Vulkan registry).
        if (static_cast<const VkBaseInStructure*>(added)->sType == type && !MayRepeatInChain(type))
        {
            AssertionFailed("unique sType", "a structure of type VK_STRUCTURE_TYPE " + std::to_string(int(type)) +
                                                " is already in the chain, and Vulkan allows that type only once");
            return *this;
        }
    }
    desc_.extensionStructs.push_back(structure);
    return *this;
}
//@@ end
} // namespace FRG::Devices
