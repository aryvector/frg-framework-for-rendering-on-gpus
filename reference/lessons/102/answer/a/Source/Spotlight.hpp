//@@ step 8
// Spotlight: a cobbled street at night under one lamp, shaded at full rate in the lamp's pool of light and coarsely in
// the dark. A compute shader decides each 8 x 8 tile's rate from the lamp's beam and writes it into a rate image, a
// storage image; the street's fragment shader then runs at those rates: applied by the GPU where it offers
// VK_KHR_fragment_shading_rate, emulated in the shader where it does not. The beam's shape is a 1D image.
#pragma once

#include <Framework/App.hpp>
//@@ step 10
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
//@@ step 8

namespace Apps
{

class Spotlight final : public FRG::Framework::App
{
public:
    Spotlight();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 13

    /// How the rates are applied: by the GPU if it can (auto), or always in the street's fragment shader (emulate).
    enum class Rates
    {
        Auto,
        Emulate,
    };
//@@ step 10

    /// The lamp, as both shaders' push block reads it: 16 bytes.
    struct Lamp final
    {
        float x, y;     ///< the point of the street under the lamp, in pixels
        float height;   ///< how high the lamp hangs over the street, in pixels
        float radius;   ///< the radius of its pool of light on the street, in pixels: where the beam's u is 1
    };
//@@ step 8

private:
//@@ step 13
    FRG::Core::Result<void> ChooseRates();
//@@ step 9
    FRG::Core::Result<void> MakeBeam();
//@@ step 10
    FRG::Core::Result<void> MakeRateImage();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipelines();
//@@ step 8

//@@ step 13
    Rates rates_{Rates::Auto};
    bool  deviceRates_{false};   ///< true: the GPU applies the rate image; false: the fragment shader emulates it
//@@ step 8
    float lampX_{300.f};
    float lampY_{228.f};
//@@ step 9

//@@ step 10
    VkExtent2D                                           tiles_{};     ///< the rate image: a texel for each 8 x 8 tile
//@@ step 9
    std::optional<FRG::Resources::Image>                 beam_;        ///< 256 texels, 1D, R8_UNORM
    std::optional<FRG::Resources::Sampler>               sampler_;     ///< linear, clamped to the edge
//@@ step 10
    std::optional<FRG::Resources::Image>                 rateImage_;   ///< R8_UINT, written by rates.comp
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              decide_;      ///< rates.comp
//@@ step 11
    std::optional<FRG::Pipelines::Pipeline>              street_;      ///< street.vert, street.frag
//@@ step 13
    VkPipelineFragmentShadingRateStateCreateInfoKHR      shadingRate_{};   ///< the street pipeline's, with device rates
//@@ step 8
};

} // namespace Apps
//@@ end
