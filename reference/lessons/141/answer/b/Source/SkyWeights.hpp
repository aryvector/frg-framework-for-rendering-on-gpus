//@@ step 15
// SkyWeights: a white ball under a sunset sky, its light estimated by multiple importance sampling, and the estimate
// taken apart. Each pixel draws pairs of directions, one cosine-weighted (BRDF sampling) and one from the sky map's
// light (importance sampling of the map), each weighed by the balance heuristic. On the left the sum; in the middle
// only what the cosine-weighted directions brought; on the right only what the map's directions brought.
#pragma once

//@@ step 16
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 15
#include <Framework/App.hpp>
//@@ step 16
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
//@@ step 15

namespace Apps
{

class SkyWeights final : public FRG::Framework::App
{
public:
    SkyWeights();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 16

    /// The shader's push constants: 8 bytes.
    struct Push final
    {
        uint32_t samples;   ///< pairs of directions a pixel: one of each strategy
        uint32_t seed;      ///< mixed into every pixel's random numbers
    };

    static constexpr uint32_t kMapWidth = 256u, kMapHeight = 128u;   ///< the sky map: longitude across, latitude down

    /// The rows' running sum and the map's total, as the shader reads them: 129 floats.
    struct Marginal final
    {
        float cdf[kMapHeight];   ///< the rows' totals, summed from row 0, over the map's total: the last is 1
        float total;             ///< the map's total weight
    };
//@@ step 15

private:
//@@ step 16
    FRG::Core::Result<void> MakeMap();
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakePipeline();
//@@ step 15

    uint32_t samples_{32u};
    uint32_t seed_{141u};
//@@ step 16

    std::optional<FRG::Resources::Buffer> map_, rows_, marginal_;
    std::optional<FRG::Resources::Image>  picture_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              draw_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 15
};

} // namespace Apps
