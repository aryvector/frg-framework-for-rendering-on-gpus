//@@ step 8
// Gradients: one gradient in three formats, each read whole by a compute shader and timed on the CPU; the picture
// shows the gradient as each format gives it back, what each format lost, its bytes a texel and its time.
#pragma once

#include <Framework/App.hpp>
//@@ step 10
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
//@@ step 9
#include <Resources/Image.hpp>
//@@ step 10
#include <Resources/Sampler.hpp>
//@@ step 8

namespace Apps
{

class Gradients final : public FRG::Framework::App
{
public:
    Gradients();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 11

    /// What show.comp reads at set 0, binding 4, laid out as its std430 block: three rows of 16 bytes, one a format.
    struct Report final
    {
        struct Row final
        {
            float    bytesBar;   ///< the bytes bar's length in pixels: 448 for 16 bytes a texel
            float    timeBar;    ///< the time bar's length in pixels: 448 for the slowest format
            uint32_t verdict;    ///< 0 not checked, 1 every sum right, 2 a sum wrong
            uint32_t unused;     ///< std430 pads nothing here; named so the block is 16 bytes a row on both sides
        };
        Row rows[3];
    };
//@@ step 9

private:
    FRG::Core::Result<void> MakeSources();
//@@ step 10
    FRG::Core::Result<void> MakeSets();
    FRG::Core::Result<void> MakeReader();
//@@ step 12
    FRG::Core::Result<void> Measure();
//@@ step 11
    FRG::Core::Result<void> MakeReport();
    FRG::Core::Result<void> MakePicture();
//@@ step 12

    // Options.
    uint32_t runs_{5u};
//@@ step 9

    std::array<std::optional<FRG::Resources::Image>, 3> sources_;    ///< RGBA32F, RGBA8, BC1: the same gradient
    std::array<std::vector<float>, 3>                   expected_;   ///< each format's 64-texel sums, worked out on the CPU
    std::array<double, 3>                               bytesPerTexel_{};
//@@ step 11
    std::array<double, 3>                               milliseconds_{};
    std::array<uint32_t, 3>                             verdicts_{};
//@@ step 10
    std::optional<FRG::Resources::Sampler>              sampler_;
    std::optional<FRG::Resources::Buffer>               sums_;
//@@ step 11
    std::optional<FRG::Resources::Buffer>               report_;
    std::optional<FRG::Resources::Image>                picture_;
//@@ step 10
    std::optional<FRG::Descriptors::DescriptorSetLayout> readLayout_;
//@@ step 11
    std::optional<FRG::Descriptors::DescriptorSetLayout> showLayout_;
//@@ step 10
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::array<VkDescriptorSet, 3>                      readSets_{};
//@@ step 11
    VkDescriptorSet                                     showSet_{VK_NULL_HANDLE};
//@@ step 10
    std::optional<FRG::Pipelines::Pipeline>             reader_;
//@@ step 11
    std::optional<FRG::Pipelines::Pipeline>             shower_;
//@@ step 10
    FRG::Pipelines::DispatchSize                        readGroups_{};
//@@ step 11
    FRG::Pipelines::DispatchSize                        showGroups_{};
//@@ step 8
};

} // namespace Apps
//@@ end
