// Converge: two Monte Carlo estimates side by side, each a share of random throws that land. On the left, darts thrown
// at a unit square: the share inside the quarter circle is pi / 4. On the right, a ball floating over a floor, traced
// by ray queries from a compute shader: the share of a point's rays that reach the sky is how open it is, its ambient
// occlusion. Both are averaged by hand over the frames, with new random numbers each frame.
#pragma once

#include <Common/CpuRandom.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Framework/App.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class Converge final : public FRG::Framework::App
{
public:
    Converge();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// The shader's push constants: 12 bytes.
    struct Push final
    {
        uint32_t frame;       ///< 0, 1, 2 ...: how many frames the average already holds
        uint32_t frameSeed;   ///< this frame's random seed, from the CPU's generator
        uint32_t samples;     ///< darts, and occlusion rays, a pixel a frame
    };

private:
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakeImages();
    FRG::Core::Result<void> MakePipeline();

    uint32_t samples_{4u};
    uint32_t seed_{136u};
    FRG::Common::CpuRandom random_;

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, ball_, scene_;
    std::optional<FRG::Resources::Image>                  picture_, average_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              estimate_;
    FRG::Pipelines::DispatchSize                         groups_{};
};

} // namespace Apps
