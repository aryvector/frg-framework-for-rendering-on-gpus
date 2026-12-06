//@@ step 13
// Blur: a plaid of stripes blurred along its rows and along its columns, each way read straight from the image and
// through a tile in shared memory, each way timed on the CPU and its reads counted by the shader.
#pragma once

#include <Framework/App.hpp>
//@@ step 15
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 14
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
#include <Resources/Sampler.hpp>
//@@ step 13

namespace Apps
{

class Blur final : public FRG::Framework::App
{
public:
    Blur();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 15

    /// The push constant both blur shaders read: 16 bytes.
    struct Pass final
    {
        int32_t  dirX;    ///< 1, 0 along the rows; 0, 1 along the columns
        int32_t  dirY;
        uint32_t count;   ///< 1: each invocation adds its reads to the counter of its way; 0: it does not
        uint32_t way;     ///< 0 to 3: the layer, and the counter
    };
//@@ step 18

    /// What show.comp reads at set 0, binding 2, laid out as its std430 block: 32 bytes.
    struct Report final
    {
        float readsBar[4];   ///< each way's reads a texel, as a bar's length in pixels: 240 for 17
        float timeBar[4];    ///< each way's time, as a bar's length: 240 for the slowest
    };
//@@ step 14

private:
    FRG::Core::Result<void> MakeSource();
    FRG::Core::Result<void> MakeResults();
//@@ step 15
    FRG::Core::Result<void> MakeBlurs();
//@@ step 17
    FRG::Core::Result<void> Measure();
//@@ step 18
    FRG::Core::Result<void> MakePicture();
//@@ step 17

    // Options.
    uint32_t runs_{5u};
//@@ step 14

    std::optional<FRG::Resources::Image>                 source_;
    std::optional<FRG::Resources::Sampler>               sampler_;
    FRG::Resources::ImageDesc                            resultsDesc_{};
    std::optional<FRG::Resources::Image>                 results_;    ///< four layers: one a way
    std::array<std::optional<FRG::Resources::ImageView>, 4> layers_;   ///< a 2D view of each layer, for the writes
    std::optional<FRG::Resources::Buffer>                reads_;      ///< four counters
//@@ step 18
    std::optional<FRG::Resources::Buffer>                report_;
    std::optional<FRG::Resources::Image>                 picture_;
//@@ step 15
    std::optional<FRG::Descriptors::DescriptorSetLayout> blurLayout_;
//@@ step 18
    std::optional<FRG::Descriptors::DescriptorSetLayout> showLayout_;
//@@ step 15
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::array<VkDescriptorSet, 4>                       blurSets_{};
//@@ step 18
    VkDescriptorSet                                      showSet_{VK_NULL_HANDLE};
//@@ step 15
    std::optional<FRG::Pipelines::Pipeline>              direct_;
//@@ step 16
    std::optional<FRG::Pipelines::Pipeline>              tiled_;
//@@ step 18
    std::optional<FRG::Pipelines::Pipeline>              shower_;
//@@ step 17
    std::array<double, 4>                                milliseconds_{};
    std::array<double, 4>                                readsPerTexel_{};
//@@ step 18
    FRG::Pipelines::DispatchSize                         showGroups_{};
//@@ step 13
};

} // namespace Apps
//@@ end
