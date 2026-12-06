// SkyLight: a white ball lit by an environment map, a sky at sunset with a small bright sun. The map is made on the
// GPU, and so is the table that draws directions in proportion to its light: a prefix sum along every row, then one
// down the rows' totals. On the left the ball is estimated with cosine-weighted directions, on the right with
// directions drawn from the map's own light (importance sampling); above, the map itself and the two sums as strips.
#pragma once

#include <Descriptors/DescriptorSetLayout.hpp>
#include <Framework/App.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class SkyLight final : public FRG::Framework::App
{
public:
    SkyLight();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// The shaders' push constants: 8 bytes.
    struct Push final
    {
        uint32_t samples;   ///< directions a pixel of each ball
        uint32_t seed;      ///< mixed into every pixel's random numbers
    };

private:
    FRG::Core::Result<void> MakeResources();
    FRG::Core::Result<void> MakePipelines();

    uint32_t samples_{64u};
    uint32_t seed_{137u};

    std::optional<FRG::Resources::Image>  picture_;
    std::optional<FRG::Resources::Buffer> map_, rows_, marginal_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              rowSums_, rowTotals_, draw_;
    FRG::Pipelines::DispatchSize                         groups_{};
};

} // namespace Apps
