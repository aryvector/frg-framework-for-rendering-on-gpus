//@@ step 15
// Divergence: the same rays traced twice by one compute shader with ray queries, once in order and once shuffled. In
// order, the lanes of a subgroup trace neighbouring pixels and mostly meet the same thing; shuffled, they meet
// different things and take different branches. Each subgroup counts, with ballots, how many different branches its
// lanes take, and a heat map under each picture shows it. The shuffle comes from the CPU's repeatable random numbers.
#pragma once

#include <Framework/App.hpp>
//@@ step 18
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 16
#include <RayTracing/AsBuild.hpp>
//@@ step 17
#include <Resources/Buffer.hpp>
//@@ step 18
#include <Resources/Image.hpp>
//@@ step 15

namespace Apps
{

class Divergence final : public FRG::Framework::App
{
public:
    Divergence();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 19
    FRG::Core::Result<void> Cleanup() override;
//@@ step 15

private:
    FRG::Core::Result<void> AskSubgroups();
//@@ step 16
    FRG::Core::Result<void> BuildScene();
//@@ step 17
    FRG::Core::Result<void> MakeShuffle();
//@@ step 18
    FRG::Core::Result<void> MakeResources();
    FRG::Core::Result<void> MakePipeline();
//@@ step 17

    // Option.
    uint32_t seed_{127u};
//@@ step 15

    uint32_t view_{0u};   ///< the side of each picture: half the target's width
//@@ step 16

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, ball_, scene_;
//@@ step 17
    std::optional<FRG::Resources::Buffer>                 shuffle_;   ///< the ray each lane of the shuffled half traces
//@@ step 18
    std::optional<FRG::Resources::Image>                  picture_;
//@@ step 19
    std::optional<FRG::Resources::Buffer>                 counts_;    ///< branches and subgroups, per half
//@@ step 18

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 15
};

} // namespace Apps
//@@ end
