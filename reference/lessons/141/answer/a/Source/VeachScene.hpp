//@@ step 9
// VeachScene: Eric Veach's test of multiple importance sampling. Four glossy plates, sharp at the back and rough at the
// front, under four round lights, small to large, each sending out the same power. Drawn three times side by side
// with ray queries from a compute shader: on the left every direction drawn from the plate's microfacet lobe (BRDF
// sampling), in the middle every direction towards a point chosen on a light (light sampling), on the right one of
// each, weighed together by the balance heuristic (multiple importance sampling).
#pragma once

//@@ step 11
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 9
#include <Framework/App.hpp>
//@@ step 11
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 10
#include <RayTracing/AsBuild.hpp>
//@@ step 11
#include <Resources/Image.hpp>
//@@ step 9

namespace Apps
{

class VeachScene final : public FRG::Framework::App
{
public:
    VeachScene();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 11

    /// The shader's push constants: 8 bytes.
    struct Push final
    {
        uint32_t samples;   ///< pairs of directions a pixel: two rays each
        uint32_t seed;      ///< mixed into every pixel's random numbers
    };
//@@ step 9

private:
//@@ step 10
    FRG::Core::Result<void> BuildScene();
//@@ step 11
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakePipeline();
//@@ step 9

    uint32_t samples_{32u};
    uint32_t seed_{141u};
//@@ step 10

    std::optional<FRG::RayTracing::AccelerationStructure> square_, ball_, scene_;
//@@ step 11
    std::optional<FRG::Resources::Image>                  picture_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              trace_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 9
};

} // namespace Apps
