// Spotlight: a cobbled street at night under one lamp, shaded at full rate in the lamp's pool of light and coarsely in
// the dark. A compute shader decides each 8 x 8 tile's rate from the lamp's beam and writes it into a rate image, a
// storage image; the street's fragment shader then runs at those rates: applied by the GPU where it offers
// VK_KHR_fragment_shading_rate, emulated in the shader where it does not. The beam's shape is a 1D image.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>

namespace Apps
{

class Spotlight final : public FRG::Framework::App
{
public:
    Spotlight();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// How the rates are applied: by the GPU if it can (auto), or always in the street's fragment shader (emulate).
    enum class Rates
    {
        Auto,
        Emulate,
    };

    /// The lamp, as both shaders' push block reads it: 16 bytes.
    struct Lamp final
    {
        float x, y;     ///< the point of the street under the lamp, in pixels
        float height;   ///< how high the lamp hangs over the street, in pixels
        float radius;   ///< the radius of its pool of light on the street, in pixels: where the beam's u is 1
    };

private:
    FRG::Core::Result<void> ChooseRates();
    FRG::Core::Result<void> MakeBeam();
    FRG::Core::Result<void> MakeRateImage();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipelines();

    Rates rates_{Rates::Auto};
    bool  deviceRates_{false};   ///< true: the GPU applies the rate image; false: the fragment shader emulates it
    float lampX_{300.f};
    float lampY_{228.f};

    VkExtent2D                                           tiles_{};     ///< the rate image: a texel for each 8 x 8 tile
    std::optional<FRG::Resources::Image>                 beam_;        ///< 256 texels, 1D, R8_UNORM
    std::optional<FRG::Resources::Sampler>               sampler_;     ///< linear, clamped to the edge
    std::optional<FRG::Resources::Image>                 rateImage_;   ///< R8_UINT, written by rates.comp
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              decide_;      ///< rates.comp
    std::optional<FRG::Pipelines::Pipeline>              street_;      ///< street.vert, street.frag
    VkPipelineFragmentShadingRateStateCreateInfoKHR      shadingRate_{};   ///< the street pipeline's, with device rates
};

} // namespace Apps
