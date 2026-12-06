/**
 * @file    Sampler.hpp
 * @brief   How a shader reads from an image.
 * @details A sampler carries no image data. It is the filtering, addressing and
 *          mip-selection policy applied when a shader samples one, which is why
 *          a handful of samplers usually serve every texture in an application.
 *          Design discussion: lessons/26-images-and-layouts.html; what each filter does to a picture:
 *          lessons/28-samplers-and-filtering.html
 */
#pragma once

#include <Core/Log.hpp>

#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
struct DeviceFeatures;
} // namespace FRG::Devices

namespace FRG::Resources
{


enum class Filter      { Nearest, Linear };
enum class MipmapMode  { Nearest, Linear };
enum class AddressMode { Repeat, MirroredRepeat, ClampToEdge, ClampToBorder };

struct SamplerDesc final
{
    Filter      magFilter{Filter::Linear};
    Filter      minFilter{Filter::Linear};
    MipmapMode  mipmapMode{MipmapMode::Linear};
    AddressMode addressU{AddressMode::Repeat};
    AddressMode addressV{AddressMode::Repeat};
    AddressMode addressW{AddressMode::Repeat};
    /// Anisotropic filtering is on when this is above 1 — the value and the switch cannot disagree.
    float maxAnisotropy{1.0f};
    float mipLodBias{0.0f};
    float minLod{0.0f};
    float maxLod{VK_LOD_CLAMP_NONE};
    bool        compareEnable{false};             ///< a shadow-map sampler
    VkCompareOp compareOp{VK_COMPARE_OP_LESS};
    VkBorderColor borderColor{VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK};   ///< for ClampToBorder
    bool        unnormalizedCoordinates{false};   ///< texel coordinates; see ValidateSampler
    VkSamplerCreateFlags flags{0u};
    std::vector<void*>   extensionStructs;        ///< VkSamplerReductionModeCreateInfo (min/max filtering), say
    std::string debugName;
};

/// @brief   The VkSamplerCreateInfo @p desc describes. Points into @p desc: keep it alive.
[[nodiscard]] VkSamplerCreateInfo MakeSamplerCreateInfo(const SamplerDesc& desc) noexcept;

/**
 * @brief   The rules Vulkan sets for unnormalised coordinates, one message per rule broken, its VUID in it: the min and
 *          mag filters the same (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01072), mipmapping Nearest (01073),
 *          both LODs 0 (01074), U and V clamping, to the edge or the border (01075), no anisotropy (01076), no comparison
 *          (01077). Empty when the description is usable.
 */
[[nodiscard]] std::vector<std::string> ValidateSampler(const SamplerDesc& desc);

/**
 * @brief   What @p desc needs that the device does not give, one message each: anisotropy above 1 needs the
 *          samplerAnisotropy feature (VUID-VkSamplerCreateInfo-anisotropyEnable-01070), with the DeviceBuilder setter
 *          that turns it on in the message; and must not be above @p limits.maxSamplerAnisotropy (01071). An app made
 *          with App::CreateDevice turns the feature on in its DeviceFeatureSet instead,
 *          `.Require(&VkPhysicalDeviceFeatures::samplerAnisotropy)`, and passes Device().EnabledFeatures() as @p enabled.
 * @return  Empty when the device can make the sampler.
 */
[[nodiscard]] std::vector<std::string> MissingSamplerSupport(const SamplerDesc& desc, const Devices::DeviceFeatures& enabled,
                                                             const VkPhysicalDeviceLimits& limits);

/// @brief Owns a VkSampler.
class Sampler final
{
public:
    /**
     * @brief   Creates the sampler @p desc describes.
     * @par What must hold
     * The sampler is made from MakeSamplerCreateInfo(desc), and named for the debugger when desc.debugName is set. A
     * negative result from vkCreateSampler is VulkanCallFailed, naming the call, logged once at Error by Create, and
     * returned: checked by hand, because FRG_CHECK would return it from Create before Create could log it.
     * @par What to log
     * One Debug line, the minification filter and the anisotropy: "Sampler 'shadow': linear, anisotropy 1". Failure: once.
     */
    [[nodiscard]] static Core::Result<Sampler> Create(const Devices::Device& device,
                                                const SamplerDesc& desc);

    ~Sampler() = default;
    Sampler(const Sampler&)            = delete;
    Sampler& operator=(const Sampler&) = delete;
    Sampler(Sampler&&) noexcept        = default;
    Sampler& operator=(Sampler&&) noexcept = default;

    [[nodiscard]] VkSampler Handle() const noexcept;

private:
    Sampler() = default;

    struct SamplerDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkSampler handle) const noexcept;
    };

    Core::UniqueHandle<VkSampler, SamplerDeleter> sampler_;
};

/// @brief   Declares a sampler setting by setting. Build validates, then calls Sampler::Create.
class SamplerBuilder final
{
public:
    /// The class's log category: every member function's LogCategory() says "Sampler".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"Sampler"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    SamplerBuilder& SetFilter(Filter both);                          ///< magnification and minification
    SamplerBuilder& SetMagFilter(Filter filter);   ///< the filter when a texel covers more than a pixel; linear by default
    SamplerBuilder& SetMinFilter(Filter filter);   ///< the filter when a pixel covers more than a texel; linear by default
    SamplerBuilder& SetMipmapMode(MipmapMode mode);   ///< linear (the default) blends two mip levels; nearest picks one
    SamplerBuilder& SetAddressMode(AddressMode all);                 ///< U, V and W
    SamplerBuilder& SetAddressModes(AddressMode u, AddressMode v, AddressMode w);   ///< what happens past the edge, per axis; repeat by default
    SamplerBuilder& SetAnisotropy(float maxAnisotropy);              ///< below 1 is a bug; 1 is off
    SamplerBuilder& SetLodBias(float bias);   ///< added to the mip level chosen: negative is sharper, positive blurrier; 0 by default
    SamplerBuilder& SetLodRange(float minLod, float maxLod);         ///< min above max is a bug
    SamplerBuilder& SetCompare(bool enabled, VkCompareOp op = VK_COMPARE_OP_LESS);
    SamplerBuilder& SetBorderColor(VkBorderColor color);
    SamplerBuilder& SetUnnormalizedCoordinates(bool enabled);   ///< coordinates in texels rather than 0 to 1; restrictive - see ValidateSampler; off by default
    SamplerBuilder& AddFlags(VkSamplerCreateFlags flags);
    SamplerBuilder& SetDebugName(std::string name);
    SamplerBuilder& AddExtensionStruct(void* structure);

    [[nodiscard]] const SamplerDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] SamplerDesc Desc() && { return std::move(desc_); }
    /// ValidateSampler first: any problem is one InvalidArgument error listing them, logged once. Then
    /// MissingSamplerSupport against the device's EnabledFeatures and limits: one FeatureUnsupported error listing it all.
    [[nodiscard]] Core::Result<Sampler> Build(const Devices::Device& device) const;

private:
    SamplerDesc desc_;
};

} // namespace FRG::Resources