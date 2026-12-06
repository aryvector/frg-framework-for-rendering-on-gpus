#include "Pch.hpp"   // the standard library, for this module (frg/src/Resources/Pch.hpp)
#include <Resources/Sampler.hpp>

#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Resources
{
//@@ step 22
namespace
{
VkFilter ToVulkan(Filter filter) noexcept
{
    return filter == Filter::Nearest ? VK_FILTER_NEAREST : VK_FILTER_LINEAR;
}

VkSamplerAddressMode ToVulkan(AddressMode mode) noexcept
{
    switch (mode)
    {
    case AddressMode::Repeat:         return VK_SAMPLER_ADDRESS_MODE_REPEAT;
    case AddressMode::MirroredRepeat: return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
    case AddressMode::ClampToEdge:    return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    default:                          return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    }
}

bool Clamps(AddressMode mode) noexcept
{
    return mode == AddressMode::ClampToEdge || mode == AddressMode::ClampToBorder;
}
} // namespace

VkSamplerCreateInfo MakeSamplerCreateInfo(const SamplerDesc& desc) noexcept
{
    VkSamplerCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    info.pNext = LinkExtensionStructs(desc.extensionStructs);
    info.flags = desc.flags;
    info.magFilter = ToVulkan(desc.magFilter);
    info.minFilter = ToVulkan(desc.minFilter);
    info.mipmapMode = desc.mipmapMode == MipmapMode::Nearest ? VK_SAMPLER_MIPMAP_MODE_NEAREST : VK_SAMPLER_MIPMAP_MODE_LINEAR;
    info.addressModeU = ToVulkan(desc.addressU);
    info.addressModeV = ToVulkan(desc.addressV);
    info.addressModeW = ToVulkan(desc.addressW);
    info.mipLodBias = desc.mipLodBias;
    info.anisotropyEnable = desc.maxAnisotropy > 1.0f ? VK_TRUE : VK_FALSE;   // one value, which cannot disagree with itself
    info.maxAnisotropy = desc.maxAnisotropy;
    info.compareEnable = desc.compareEnable ? VK_TRUE : VK_FALSE;
    info.compareOp = desc.compareOp;
    info.minLod = desc.minLod;
    info.maxLod = desc.maxLod;
    info.borderColor = desc.borderColor;
    info.unnormalizedCoordinates = desc.unnormalizedCoordinates ? VK_TRUE : VK_FALSE;
    return info;
}

std::vector<std::string> ValidateSampler(const SamplerDesc& desc)
{
    std::vector<std::string> problems;
    if (!desc.unnormalizedCoordinates)
        return problems;                                        // the rules are for texel coordinates only
    if (desc.minFilter != desc.magFilter)
        problems.push_back("unnormalised coordinates need the same min and mag filter (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01072)");
    if (desc.mipmapMode != MipmapMode::Nearest)
        problems.push_back("unnormalised coordinates need Nearest mipmapping (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01073)");
    if (desc.minLod != 0.0f || desc.maxLod != 0.0f)
        problems.push_back("unnormalised coordinates need both LODs to be 0 (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01074)");
    if (!Clamps(desc.addressU) || !Clamps(desc.addressV))
        problems.push_back("unnormalised coordinates need U and V to clamp, to the edge or the border "
                           "(VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01075)");
    if (desc.maxAnisotropy > 1.0f)
        problems.push_back("unnormalised coordinates cannot use anisotropic filtering (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01076)");
    if (desc.compareEnable)
        problems.push_back("unnormalised coordinates cannot use comparison (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01077)");
    return problems;
}

SamplerBuilder& SamplerBuilder::SetFilter(Filter both)
{
    desc_.magFilter = both;
    desc_.minFilter = both;
    return *this;
}

SamplerBuilder& SamplerBuilder::SetMagFilter(Filter filter)
{
    desc_.magFilter = filter;
    return *this;
}

SamplerBuilder& SamplerBuilder::SetMinFilter(Filter filter)
{
    desc_.minFilter = filter;
    return *this;
}

SamplerBuilder& SamplerBuilder::SetMipmapMode(MipmapMode mode)
{
    desc_.mipmapMode = mode;
    return *this;
}

SamplerBuilder& SamplerBuilder::SetAddressMode(AddressMode all)
{
    desc_.addressU = all;
    desc_.addressV = all;
    desc_.addressW = all;
    return *this;
}

SamplerBuilder& SamplerBuilder::SetAddressModes(AddressMode u, AddressMode v, AddressMode w)
{
    desc_.addressU = u;
    desc_.addressV = v;
    desc_.addressW = w;
    return *this;
}

SamplerBuilder& SamplerBuilder::SetAnisotropy(float maxAnisotropy)
{
    if (maxAnisotropy < 1.0f)
    {
        AssertionFailed("maxAnisotropy >= 1", "an anisotropy below 1");
        return *this;
    }
    desc_.maxAnisotropy = maxAnisotropy;
    return *this;
}

SamplerBuilder& SamplerBuilder::SetLodBias(float bias)
{
    desc_.mipLodBias = bias;
    return *this;
}

SamplerBuilder& SamplerBuilder::SetLodRange(float minLod, float maxLod)
{
    if (minLod > maxLod)
    {
        AssertionFailed("minLod <= maxLod", "a LOD range whose minimum is above its maximum");
        return *this;
    }
    desc_.minLod = minLod;
    desc_.maxLod = maxLod;
    return *this;
}

SamplerBuilder& SamplerBuilder::SetCompare(bool enabled, VkCompareOp op)
{
    desc_.compareEnable = enabled;
    desc_.compareOp = op;
    return *this;
}

SamplerBuilder& SamplerBuilder::SetBorderColor(VkBorderColor color)
{
    desc_.borderColor = color;
    return *this;
}

SamplerBuilder& SamplerBuilder::SetUnnormalizedCoordinates(bool enabled)
{
    desc_.unnormalizedCoordinates = enabled;
    return *this;
}

SamplerBuilder& SamplerBuilder::AddFlags(VkSamplerCreateFlags flags)
{
    desc_.flags |= flags;
    return *this;
}

SamplerBuilder& SamplerBuilder::SetDebugName(std::string name)
{
    desc_.debugName = std::move(name);
    return *this;
}

SamplerBuilder& SamplerBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}
//@@ end
//@@ step 23

std::vector<std::string> MissingSamplerSupport(const SamplerDesc& desc, const DeviceFeatures& enabled,
                                               const VkPhysicalDeviceLimits& limits)
{
    std::vector<std::string> missing;
    if (desc.maxAnisotropy <= 1.0f)
        return missing;                                         // no anisotropy: nothing asked of the device
    char value[32];
    std::snprintf(value, sizeof value, "%g", static_cast<double>(desc.maxAnisotropy));
    if (!enabled.samplerAnisotropy)
        missing.push_back(std::string("an anisotropy of ") + value +
                          " needs the samplerAnisotropy feature: DeviceBuilder::SetSamplerAnisotropy(true) "
                          "(VUID-VkSamplerCreateInfo-anisotropyEnable-01070)");
    if (desc.maxAnisotropy > limits.maxSamplerAnisotropy)
    {
        char limit[32];
        std::snprintf(limit, sizeof limit, "%g", static_cast<double>(limits.maxSamplerAnisotropy));
        missing.push_back(std::string("an anisotropy of ") + value + " is above the device's maxSamplerAnisotropy, " + limit +
                          " (VUID-VkSamplerCreateInfo-anisotropyEnable-01071)");
    }
    return missing;
}
//@@ end
//@@ step 24

FRG_LOG_CATEGORY_FILE(Sampler)

void Sampler::SamplerDeleter::operator()(VkSampler handle) const noexcept
{
    if (handle && owner)
        vkDestroySampler(owner, handle, nullptr);
}

Result<Sampler> Sampler::Create(const Device& device, const SamplerDesc& desc)
{
    const VkSamplerCreateInfo info = MakeSamplerCreateInfo(desc);
    VkSampler handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateSampler(device.Handle(), &info, nullptr, &handle); result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkCreateSampler", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    Sampler sampler;
    sampler.sampler_ = UniqueHandle<VkSampler, SamplerDeleter>(handle, SamplerDeleter{device.Handle()});
    device.SetObjectName(VK_OBJECT_TYPE_SAMPLER, reinterpret_cast<uint64_t>(handle), desc.debugName);
    LogDebug() << LogCategory() << "Sampler '" << desc.debugName << "': " << (desc.minFilter == Filter::Linear ? "linear" : "nearest")
               << ", anisotropy " << static_cast<double>(desc.maxAnisotropy) << End();
    return sampler;
}

VkSampler Sampler::Handle() const noexcept
{
    return sampler_.Get();
}

Result<Sampler> SamplerBuilder::Build(const Device& device) const
{
    const auto fail = [](ErrorCode code, const std::string& what, const std::vector<std::string>& problems) {
        std::string all;
        for (const std::string& p : problems)
            all += "\n  " + p;
        Error error(code, what + all);
        LogError() << LogCategory() << error << End();
        return error;
    };
    if (const auto problems = ValidateSampler(desc_); !problems.empty())
        return fail(ErrorCode::InvalidArgument, "the sampler is not valid:", problems);
    if (const auto missing = MissingSamplerSupport(desc_, device.EnabledFeatures(), device.Properties().limits); !missing.empty())
        return fail(ErrorCode::FeatureUnsupported, "the device cannot make the sampler:", missing);
    return Sampler::Create(device, desc_);
}
//@@ end

} // namespace FRG::Resources
