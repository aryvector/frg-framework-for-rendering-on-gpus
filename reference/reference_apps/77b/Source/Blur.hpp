// Blur: a plaid of stripes blurred along its rows and along its columns, each way read straight from the image and
// through a tile in shared memory, each way timed on the CPU and its reads counted by the shader.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
#include <Resources/Sampler.hpp>

namespace Apps
{

class Blur final : public FRG::Framework::App
{
public:
    Blur();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// The push constant both blur shaders read: 16 bytes.
    struct Pass final
    {
        int32_t  dirX;    ///< 1, 0 along the rows; 0, 1 along the columns
        int32_t  dirY;
        uint32_t count;   ///< 1: each invocation adds its reads to the counter of its way; 0: it does not
        uint32_t way;     ///< 0 to 3: the layer, and the counter
    };

    /// What show.comp reads at set 0, binding 2, laid out as its std430 block: 32 bytes.
    struct Report final
    {
        float readsBar[4];   ///< each way's reads a texel, as a bar's length in pixels: 240 for 17
        float timeBar[4];    ///< each way's time, as a bar's length: 240 for the slowest
    };

private:
    FRG::Core::Result<void> MakeSource();
    FRG::Core::Result<void> MakeResults();
    FRG::Core::Result<void> MakeBlurs();
    FRG::Core::Result<void> Measure();
    FRG::Core::Result<void> MakePicture();

    // Options.
    uint32_t runs_{5u};

    std::optional<FRG::Resources::Image>                 source_;
    std::optional<FRG::Resources::Sampler>               sampler_;
    FRG::Resources::ImageDesc                            resultsDesc_{};
    std::optional<FRG::Resources::Image>                 results_;    ///< four layers: one a way
    std::array<std::optional<FRG::Resources::ImageView>, 4> layers_;   ///< a 2D view of each layer, for the writes
    std::optional<FRG::Resources::Buffer>                reads_;      ///< four counters
    std::optional<FRG::Resources::Buffer>                report_;
    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> blurLayout_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> showLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::array<VkDescriptorSet, 4>                       blurSets_{};
    VkDescriptorSet                                      showSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              direct_;
    std::optional<FRG::Pipelines::Pipeline>              tiled_;
    std::optional<FRG::Pipelines::Pipeline>              shower_;
    std::array<double, 4>                                milliseconds_{};
    std::array<double, 4>                                readsPerTexel_{};
    FRG::Pipelines::DispatchSize                         showGroups_{};
};

} // namespace Apps
