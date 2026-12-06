//@@ step 15
// Ripple: 64 rings around the middle of the target. A compute shader works out each ring's width, smooths the widths
// with subgroup shuffles and adds both up into radii; a fragment shader on one triangle over the target draws the rings
// as made on the left half and smoothed on the right.
#pragma once

#include <Framework/App.hpp>
//@@ step 19
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 16
#include <Pipelines/Pipeline.hpp>
//@@ step 19
#include <Resources/Buffer.hpp>
//@@ step 15

namespace Apps
{

class Ripple final : public FRG::Framework::App
{
public:
    Ripple();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

private:
    FRG::Core::Result<void> CheckSubgroups();
//@@ step 19
    FRG::Core::Result<void> MakeRings();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakeComputePipeline();
//@@ step 16
    FRG::Core::Result<void> MakeDrawPipeline();
//@@ step 19

    // Options.
    uint32_t seed_{63u};

    std::optional<FRG::Resources::Buffer>                rings_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              compute_;
//@@ step 16
    std::optional<FRG::Pipelines::Pipeline>              draw_;
//@@ step 15
};

} // namespace Apps
//@@ end
