//@@ step 9
// Sparkle: a sky of tiles; in each, the lanes find the brightest star with subgroup operations, and it sparkles.
#pragma once

#include <Framework/App.hpp>
//@@ step 11
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Image.hpp>
//@@ step 9

namespace Apps
{

class Sparkle final : public FRG::Framework::App
{
public:
    Sparkle();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 10

    /// What the shader reads as push constants: the subgroup sizes the device says it may use, and the sky's seed.
    struct Lanes final
    {
        uint32_t fewest{0u};   ///< minSubgroupSize
        uint32_t most{0u};     ///< maxSubgroupSize
        uint32_t seed{0u};     ///< which sky
    };

private:
    FRG::Core::Result<void> AskSubgroups();
//@@ step 11
    FRG::Core::Result<void> MakeSky();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
//@@ step 10

    uint32_t seed_{62u};

    Lanes                                                lanes_{};
//@@ step 11
    std::optional<FRG::Resources::Image>                 sky_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
//@@ step 9
};

} // namespace Apps
//@@ end
