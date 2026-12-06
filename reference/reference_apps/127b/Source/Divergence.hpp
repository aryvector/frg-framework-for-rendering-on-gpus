// Divergence: the same rays traced twice by one compute shader with ray queries, once in order and once shuffled. In
// order, the lanes of a subgroup trace neighbouring pixels and mostly meet the same thing; shuffled, they meet
// different things and take different branches. Each subgroup counts, with ballots, how many different branches its
// lanes take, and a heat map under each picture shows it. The shuffle comes from the CPU's repeatable random numbers.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class Divergence final : public FRG::Framework::App
{
public:
    Divergence();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
    FRG::Core::Result<void> Cleanup() override;

private:
    FRG::Core::Result<void> AskSubgroups();
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakeShuffle();
    FRG::Core::Result<void> MakeResources();
    FRG::Core::Result<void> MakePipeline();

    // Option.
    uint32_t seed_{127u};

    uint32_t view_{0u};   ///< the side of each picture: half the target's width

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, ball_, scene_;
    std::optional<FRG::Resources::Buffer>                 shuffle_;   ///< the ray each lane of the shuffled half traces
    std::optional<FRG::Resources::Image>                  picture_;
    std::optional<FRG::Resources::Buffer>                 counts_;    ///< branches and subgroups, per half

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
    FRG::Pipelines::DispatchSize                         groups_{};
};

} // namespace Apps
