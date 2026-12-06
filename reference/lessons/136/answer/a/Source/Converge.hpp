//@@ step 9
// Converge: two Monte Carlo estimates side by side, each a share of random throws that land. On the left, darts thrown
// at a unit square: the share inside the quarter circle is pi / 4. On the right, a ball floating over a floor, traced
// by ray queries from a compute shader: the share of a point's rays that reach the sky is how open it is, its ambient
// occlusion. Both are averaged by hand over the frames, with new random numbers each frame.
#pragma once

//@@ step 13
#include <Common/CpuRandom.hpp>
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

class Converge final : public FRG::Framework::App
{
public:
    Converge();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 11

    /// The shader's push constants: 12 bytes.
    struct Push final
    {
        uint32_t frame;       ///< 0, 1, 2 ...: how many frames the average already holds
        uint32_t frameSeed;   ///< this frame's random seed, from the CPU's generator
        uint32_t samples;     ///< darts, and occlusion rays, a pixel a frame
    };
//@@ step 9

private:
//@@ step 10
    FRG::Core::Result<void> BuildScene();
//@@ step 11
    FRG::Core::Result<void> MakeImages();
    FRG::Core::Result<void> MakePipeline();
//@@ step 9

    uint32_t samples_{4u};
    uint32_t seed_{136u};
//@@ step 13
    FRG::Common::CpuRandom random_;
//@@ step 10

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, ball_, scene_;
//@@ step 11 until 13
    std::optional<FRG::Resources::Image>                  picture_;
//@@ step 13
    std::optional<FRG::Resources::Image>                  picture_, average_;
//@@ step 11

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              estimate_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 9
};

} // namespace Apps
