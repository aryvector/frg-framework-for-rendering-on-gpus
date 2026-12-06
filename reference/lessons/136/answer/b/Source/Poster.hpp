//@@ step 14
// Poster: noise against samples. Six panels side by side, each the same ball under an even sky, estimated with 1, 4,
// 16, 64 and 256 uniform directions a pixel, and the exact answer last. Under each ball a bar: its error, measured on
// the GPU by a reduction over the ball's pixels, beside marks where one over the square root of the samples puts it.
#pragma once

//@@ step 15
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 14
#include <Framework/App.hpp>
//@@ step 15
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 18
#include <Resources/Buffer.hpp>
//@@ step 15
#include <Resources/Image.hpp>
//@@ step 14

namespace Apps
{

class Poster final : public FRG::Framework::App
{
public:
    Poster();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 18
    FRG::Core::Result<void> Cleanup() override;
//@@ step 15

    /// The shaders' push constants: 12 bytes.
    struct Push final
    {
        uint32_t width;   ///< the picture's width, the errors' row length
        uint32_t panel;   ///< a panel's width, and the height of the balls' row
        uint32_t seed;    ///< mixed into every pixel's random numbers
    };
//@@ step 14

private:
//@@ step 15
    FRG::Core::Result<void> MakeResources();
    FRG::Core::Result<void> MakePipelines();
//@@ step 14

    uint32_t seed_{0x9E3779B9u};
//@@ step 15

    std::optional<FRG::Resources::Image>  picture_;
//@@ step 18
    std::optional<FRG::Resources::Buffer> errors_, results_;
//@@ step 15

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
//@@ step 15 until 18
    std::optional<FRG::Pipelines::Pipeline>              balls_;
//@@ step 18 until 19
    std::optional<FRG::Pipelines::Pipeline>              balls_, reduce_;
//@@ step 19
    std::optional<FRG::Pipelines::Pipeline>              balls_, reduce_, bars_;
//@@ step 15
    FRG::Pipelines::DispatchSize                         groups_{};
    Push                                                 push_{};
//@@ step 14
};

} // namespace Apps
