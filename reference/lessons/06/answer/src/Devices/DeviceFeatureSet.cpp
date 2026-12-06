#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/DeviceFeatureSet.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;

namespace FRG::Devices
{
//@@ step 16
namespace
{
// The registry's description of a structure type, or nullptr if it is not a feature structure.
const FeatureStructInfo* FindFeatureStruct(VkStructureType sType) noexcept
{
    for (const FeatureStructInfo& s : kFeatureStructs)
        if (s.sType == sType)
            return &s;
    return nullptr;
}

// The member at this offset, or nullptr if no VkBool32 member starts there.
const FeatureMember* FindFeatureMember(const FeatureStructInfo& s, size_t offset) noexcept
{
    for (const FeatureMember& m : s.members)
        if (m.offset == offset)
            return &m;
    return nullptr;
}

bool Listed(const std::vector<std::string>& names, std::string_view name)
{
    return std::find(names.begin(), names.end(), name) != names.end();
}
} // namespace

DeviceFeatureSet& DeviceFeatureSet::GraphicsOperations() &
{
    graphics_ = true;
    return *this;
}

DeviceFeatureSet& DeviceFeatureSet::ComputeOperations() &
{
    compute_ = true;
    return *this;
}

DeviceFeatureSet& DeviceFeatureSet::DescriptorIndexing() &
{
    // The six a BindlessTable needs (Lesson 42), as apps 95 and 96 ask for them.
    return Require(&VkPhysicalDeviceVulkan12Features::runtimeDescriptorArray)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingPartiallyBound)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingSampledImageUpdateAfterBind)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingUpdateUnusedWhilePending)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingVariableDescriptorCount)
        .Require(&VkPhysicalDeviceVulkan12Features::shaderSampledImageArrayNonUniformIndexing);
}

DeviceFeatureSet& DeviceFeatureSet::RequireExtension(std::string name) &
{
    std::erase(optionalExtensions_, name);                 // required now: no longer optional
    if (!Listed(requiredExtensions_, name))
        requiredExtensions_.push_back(std::move(name));
    return *this;
}

DeviceFeatureSet& DeviceFeatureSet::OptionalExtension(std::string name) &
{
    if (!Listed(requiredExtensions_, name) && !Listed(optionalExtensions_, name))
        optionalExtensions_.push_back(std::move(name));
    return *this;
}

DeviceFeatureSet& DeviceFeatureSet::AddFeature(VkStructureType sType, size_t offset, bool required)
{
    const FeatureStructInfo* s = FindFeatureStruct(sType);
    if (s == nullptr || FindFeatureMember(*s, offset) == nullptr)
    {
        AssertionFailed("a feature member", "structure type " + std::to_string(static_cast<int>(sType)) + ", offset " +
                                                std::to_string(offset) + " is not a feature");
        return *this;
    }
    for (FeatureRequest& f : features_)
    {
        if (f.sType == sType && f.offset == offset)
        {
            f.required = f.required || required;           // once, in its first place; required if either asking was
            return *this;
        }
    }
    features_.push_back(FeatureRequest{sType, offset, required});
    return *this;
}
//@@ end

//@@ step 17
std::string DeviceFeatureSet::NameOf(const FeatureRequest& request)
{
    const FeatureStructInfo* s = FindFeatureStruct(request.sType);
    const FeatureMember* m = s != nullptr ? FindFeatureMember(*s, request.offset) : nullptr;
    if (m == nullptr)
        return "unknown feature";
    const std::string from = s->extension.empty() ? "Vulkan " + std::string(s->version) : std::string(s->extension);
    return std::string(m->name) + " (" + from + ")";
}

void* FeatureStructures::Find(VkStructureType sType) const noexcept
{
    for (const Owned& o : structures_)
        if (o.sType == sType)
            return o.bytes.get();
    return nullptr;
}

std::vector<void*> FeatureStructures::Pointers() const
{
    std::vector<void*> out;
    for (const Owned& o : structures_)
        out.push_back(o.bytes.get());
    return out;
}

FeatureStructures DeviceFeatureSet::MakeStructures(std::span<const FeatureRequest> features)
{
    FeatureStructures out;
    for (const FeatureRequest& r : features)
    {
        const FeatureStructInfo* s = FindFeatureStruct(r.sType);
        if (s == nullptr || FindFeatureMember(*s, r.offset) == nullptr)
            continue;                                      // no feature there: writing would hit another member, or past the block
        void* structure = out.Find(r.sType);
        if (structure == nullptr)                          // the first time this type appears: a zeroed one, typed
        {
            auto bytes = std::make_unique<std::byte[]>(s->size);   // make_unique<T[]> value-initialises: all zero
            reinterpret_cast<VkBaseOutStructure*>(bytes.get())->sType = r.sType;
            structure = bytes.get();
            out.structures_.push_back(FeatureStructures::Owned{r.sType, std::move(bytes)});
        }
        const VkBool32 on = VK_TRUE;
        std::memcpy(static_cast<std::byte*>(structure) + r.offset, &on, sizeof on);
    }
    return out;
}
//@@ end
} // namespace FRG::Devices
