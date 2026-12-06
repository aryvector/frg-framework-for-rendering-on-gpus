// VeachScene: Eric Veach's test of multiple importance sampling. Four glossy plates, sharp at the back and rough at the
// front, under four round lights, small to large, each sending out the same power. Drawn three times side by side
// with ray queries from a compute shader: on the left every direction drawn from the plate's microfacet lobe (BRDF
// sampling), in the middle every direction towards a point chosen on a light (light sampling), on the right one of
// each, weighed together by the balance heuristic (multiple importance sampling).
#pragma once

#include <Descriptors/DescriptorSetLayout.hpp>
#include <Framework/App.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class VeachScene final : public FRG::Framework::App
{
public:
    VeachScene();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// The shader's push constants: 8 bytes.
    struct Push final
    {
        uint32_t samples;   ///< pairs of directions a pixel: two rays each
        uint32_t seed;      ///< mixed into every pixel's random numbers
    };

private:
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakePipeline();

    uint32_t samples_{32u};
    uint32_t seed_{141u};

    std::optional<FRG::RayTracing::AccelerationStructure> square_, ball_, scene_;
    std::optional<FRG::Resources::Image>                  picture_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              trace_;
    FRG::Pipelines::DispatchSize                         groups_{};
};

} // namespace Apps
