// VariancePoster: four ways to end a path, side by side, in a furnace whose exact answer is known: a closed box whose
// every wall emits 0.1 and reflects 0.8, so that every pixel is worth 0.5. Band A stops every path after 4 bounces,
// band B after 64; band C plays Russian roulette from the first wall, band D after 3 sure bounces. Under each band,
// every pixel's standard error, worked out from its own paths, and a bar: the time the band took on the GPU, measured
// with timestamps in the frame before.
#pragma once

#include <Descriptors/DescriptorSetLayout.hpp>
#include <Framework/App.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Profiling/Timestamps.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class VariancePoster final : public FRG::Framework::App
{
public:
    VariancePoster();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// The shader's push constants: 24 bytes.
    struct Push final
    {
        uint32_t band;      ///< 0 to 3: A, B, C, D
        uint32_t samples;   ///< paths a pixel
        uint32_t seed;      ///< mixed into every pixel's random numbers
        uint32_t frame;     ///< this frame's number
        float    share;     ///< the band's time over the longest band's, in the frame before
        uint32_t timed;     ///< 1 when the band's time is a time, 0 when there is none
    };

private:
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> MakeTimer();
    FRG::Core::Result<void> ReadTimes();

    uint32_t samples_{16u};
    uint32_t seed_{142u};

    std::optional<FRG::Resources::Image> picture_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              poster_;
    FRG::Pipelines::DispatchSize                         groups_{};

    std::optional<FRG::Profiling::GpuTimer> timer_;
    std::array<float, 4>    share_{};   ///< each band's time over the longest, from the frame before
    std::array<uint32_t, 4> timed_{};   ///< whether each band's time was a time
};

} // namespace Apps
