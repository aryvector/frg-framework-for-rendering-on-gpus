//@@ step 9
// Glossy: one gold ball three times, under a sky with a sun, each pixel the Monte Carlo estimate of the light the ball
// sends to the eye. The same estimate in all three panels, f x L x cos / pdf over 64 directions a pixel; only where the
// directions come from differs: uniform over the hemisphere, cosine-weighted, and drawn from the ball's own microfacet
// lobe (importance sampling). Same answer, same cost, less and less grain from left to right.
#pragma once

//@@ step 10
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 9
#include <Framework/App.hpp>
//@@ step 10
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Image.hpp>
//@@ step 9

namespace Apps
{

class Glossy final : public FRG::Framework::App
{
public:
    Glossy();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 10

    /// The shader's push constants: 8 bytes.
    struct Push final
    {
        uint32_t samples;   ///< directions a pixel
        uint32_t seed;      ///< mixed into every pixel's random numbers
    };
//@@ step 9

private:
//@@ step 10
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakePipeline();

//@@ step 9
    uint32_t samples_{64u};
    uint32_t seed_{137u};
//@@ step 10

    std::optional<FRG::Resources::Image>                  picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              shade_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 9
};

} // namespace Apps
