// Gradients: one gradient in three formats, each read whole by a compute shader and timed on the CPU; the picture
// shows the gradient as each format gives it back, what each format lost, its bytes a texel and its time.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>

namespace Apps
{

class Gradients final : public FRG::Framework::App
{
public:
    Gradients();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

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

private:
    FRG::Core::Result<void> MakeSources();
    FRG::Core::Result<void> MakeSets();
    FRG::Core::Result<void> MakeReader();
    FRG::Core::Result<void> Measure();
    FRG::Core::Result<void> MakeReport();
    FRG::Core::Result<void> MakePicture();

    // Options.
    uint32_t runs_{5u};

    std::array<std::optional<FRG::Resources::Image>, 3> sources_;    ///< RGBA32F, RGBA8, BC1: the same gradient
    std::array<std::vector<float>, 3>                   expected_;   ///< each format's 64-texel sums, worked out on the CPU
    std::array<double, 3>                               bytesPerTexel_{};
    std::array<double, 3>                               milliseconds_{};
    std::array<uint32_t, 3>                             verdicts_{};
    std::optional<FRG::Resources::Sampler>              sampler_;
    std::optional<FRG::Resources::Buffer>               sums_;
    std::optional<FRG::Resources::Buffer>               report_;
    std::optional<FRG::Resources::Image>                picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> readLayout_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> showLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::array<VkDescriptorSet, 3>                      readSets_{};
    VkDescriptorSet                                     showSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>             reader_;
    std::optional<FRG::Pipelines::Pipeline>             shower_;
    FRG::Pipelines::DispatchSize                        readGroups_{};
    FRG::Pipelines::DispatchSize                        showGroups_{};
};

} // namespace Apps
