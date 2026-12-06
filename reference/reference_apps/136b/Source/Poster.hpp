// Poster: noise against samples. Six panels side by side, each the same ball under an even sky, estimated with 1, 4,
// 16, 64 and 256 uniform directions a pixel, and the exact answer last. Under each ball a bar: its error, measured on
// the GPU by a reduction over the ball's pixels, beside marks where one over the square root of the samples puts it.
#pragma once

#include <Descriptors/DescriptorSetLayout.hpp>
#include <Framework/App.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class Poster final : public FRG::Framework::App
{
public:
    Poster();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
    FRG::Core::Result<void> Cleanup() override;

    /// The shaders' push constants: 12 bytes.
    struct Push final
    {
        uint32_t width;   ///< the picture's width, the errors' row length
        uint32_t panel;   ///< a panel's width, and the height of the balls' row
        uint32_t seed;    ///< mixed into every pixel's random numbers
    };

private:
    FRG::Core::Result<void> MakeResources();
    FRG::Core::Result<void> MakePipelines();

    uint32_t seed_{0x9E3779B9u};

    std::optional<FRG::Resources::Image>  picture_;
    std::optional<FRG::Resources::Buffer> errors_, results_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              balls_, reduce_, bars_;
    FRG::Pipelines::DispatchSize                         groups_{};
    Push                                                 push_{};
};

} // namespace Apps
