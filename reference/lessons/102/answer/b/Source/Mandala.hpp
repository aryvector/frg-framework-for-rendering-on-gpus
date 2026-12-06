//@@ step 14
// Mandala: three rings of petals over a deep blue ground, drawn at four samples a pixel and resolved into the target,
// shaded at full rate in the middle, where the eye looks, and more coarsely ring by ring outwards: foveated shading.
// The rates are a rate image made once on the CPU; the GPU applies it where it offers VK_KHR_fragment_shading_rate,
// and the fragment shader emulates it where it does not. The ground and the three rings are four slices of one
// uniform buffer, one set bound four times with four dynamic offsets.
#pragma once

#include <Framework/App.hpp>
//@@ step 16
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 15
#include <Resources/Buffer.hpp>
//@@ step 14
#include <Resources/Image.hpp>
//@@ step 15
#include <Resources/Sampler.hpp>
//@@ step 16

#include <glm/glm.hpp>
//@@ step 14

namespace Apps
{

class Mandala final : public FRG::Framework::App
{
public:
    Mandala();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 18

    /// How the rates are applied: by the GPU if it can (auto), or always in the fragment shader (emulate).
    enum class Rates
    {
        Auto,
        Emulate,
    };
//@@ step 16

    /// One draw's slice of the uniform buffer, as the shaders' block reads it: 32 bytes in std140.
    struct Slice final
    {
        glm::vec4 colour;   ///< rgb; a is unused
        glm::vec4 shape;    ///< petals (0: the ground, over the whole target), inner radius, outer radius, turn
    };
//@@ step 14

private:
//@@ step 18
    FRG::Core::Result<void> ChooseRates();
//@@ step 14
    FRG::Core::Result<void> MakeSamples();
//@@ step 15
    FRG::Core::Result<void> MakeRateImage();
//@@ step 16
    FRG::Core::Result<void> MakeSlices();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
//@@ step 14

//@@ step 18
    Rates rates_{Rates::Auto};
    bool  deviceRates_{false};   ///< true: the GPU applies the rate image; false: the fragment shader emulates it

//@@ step 14
    VkSampleCountFlagBits                                samples_{VK_SAMPLE_COUNT_1_BIT};
    std::optional<FRG::Resources::Image>                 colour_;      ///< four samples a pixel, resolved into the target
//@@ step 15
    VkExtent2D                                           tiles_{};     ///< the rate image: a texel for each 8 x 8 tile
    std::optional<FRG::Resources::Image>                 rateImage_;   ///< R8_UINT, made on the CPU
    std::optional<FRG::Resources::Sampler>               nearest_;     ///< for the emulation's texelFetch
//@@ step 16
    std::optional<FRG::Resources::Buffer>                slices_;      ///< four slices, stride_ bytes apart
    VkDeviceSize                                         stride_{0u};
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              mandala_;     ///< petal.vert, petal.frag
//@@ step 18
    VkPipelineFragmentShadingRateStateCreateInfoKHR      shadingRate_{};   ///< the pipeline's, with device rates
//@@ step 14
};

} // namespace Apps
//@@ end
