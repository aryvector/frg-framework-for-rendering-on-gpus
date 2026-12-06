//@@ step 9
// MirrorBox: a closed box of glossy metal, five sharp mirrors and a rough floor, lit by one small ball of light and by
// strips along its edges, seen from inside. Light goes round such a box for many bounces: head on, a wall gives back
// 0.45 to 0.95 of each colour. Drawn twice side by side with ray queries from a compute shader: on the left every path
// stops after its third wall; on the right, after three sure walls, Russian roulette decides whether a path goes on. Every wall a path reaches is
// lit by multiple importance sampling, and the frames are averaged into one picture.
#pragma once

//@@ step 11
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 9
#include <Framework/App.hpp>
//@@ step 14
#include <PathTracing/Accumulation.hpp>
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

class MirrorBox final : public FRG::Framework::App
{
public:
    MirrorBox();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 11

    /// The shader's push constants: 16 bytes.
    struct Push final
    {
        uint32_t samples;   ///< paths a pixel in this frame
        uint32_t seed;      ///< mixed into every pixel's random numbers
        uint32_t frame;     ///< this frame's number: new random numbers every frame
        float    weight;    ///< this frame's share of the average
    };
//@@ step 9

private:
//@@ step 10
    FRG::Core::Result<void> BuildScene();
//@@ step 11
    FRG::Core::Result<void> MakePictures();
    FRG::Core::Result<void> MakePipeline();
//@@ step 9

    uint32_t samples_{16u};
    uint32_t seed_{142u};
//@@ step 10

    std::optional<FRG::RayTracing::AccelerationStructure> box_, ball_, scene_;
//@@ step 11 until 14
    std::optional<FRG::Resources::Image>                  picture_;
//@@ step 14
    std::optional<FRG::Resources::Image>                  picture_, average_;
//@@ step 11

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              trace_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 14

    FRG::PathTracing::AccumulationState accumulated_{};
//@@ step 9
};

} // namespace Apps
