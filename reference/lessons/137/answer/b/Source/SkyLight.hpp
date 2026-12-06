//@@ step 13
// SkyLight: a white ball lit by an environment map, a sky at sunset with a small bright sun. The map is made on the
// GPU, and so is the table that draws directions in proportion to its light: a prefix sum along every row, then one
// down the rows' totals. On the left the ball is estimated with cosine-weighted directions, on the right with
// directions drawn from the map's own light (importance sampling); above, the map itself and the two sums as strips.
#pragma once

//@@ step 14
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 13
#include <Framework/App.hpp>
//@@ step 14
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
//@@ step 13

namespace Apps
{

class SkyLight final : public FRG::Framework::App
{
public:
    SkyLight();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 14

    /// The shaders' push constants: 8 bytes.
    struct Push final
    {
        uint32_t samples;   ///< directions a pixel of each ball
        uint32_t seed;      ///< mixed into every pixel's random numbers
    };
//@@ step 13

private:
//@@ step 14
    FRG::Core::Result<void> MakeResources();
    FRG::Core::Result<void> MakePipelines();

//@@ step 13
    uint32_t samples_{64u};
    uint32_t seed_{137u};
//@@ step 14

    std::optional<FRG::Resources::Image>  picture_;
    std::optional<FRG::Resources::Buffer> map_, rows_, marginal_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
//@@ step 14 until 15
    std::optional<FRG::Pipelines::Pipeline>              rowSums_, draw_;
//@@ step 15
    std::optional<FRG::Pipelines::Pipeline>              rowSums_, rowTotals_, draw_;
//@@ step 14
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 13
};

} // namespace Apps
