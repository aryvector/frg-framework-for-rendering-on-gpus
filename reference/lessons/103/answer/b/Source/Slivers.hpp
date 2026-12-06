//@@ step 13
// Slivers: a fan of 48 thin triangles on a grid of 32 x 32 cells, counted twice side by side: on the left by the
// ordinary rasterizer, which covers each cell's centre once; on the right conservatively, every sliver that touches a
// cell counted in it. The slivers' edges are drawn over both, in polygon mode LINE.
#pragma once

#include <Framework/App.hpp>
//@@ step 14
#include <Common/Maths.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
//@@ step 13

namespace Apps
{

class Slivers final : public FRG::Framework::App
{
public:
    Slivers();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 14

    /// The fan: the hub, then each sliver's two corners on the rim, three corners a sliver, the README's code.
    static std::vector<glm::vec2> MakeFan();
//@@ step 13

    /// --conservative: the GPU's own mode when it has it, or the emulation always.
    enum class Mode
    {
        Auto,
        Emulate
    };

private:
    FRG::Core::Result<void> MakeDevice();
//@@ step 14
    FRG::Core::Result<void> MakeFanBuffer();
    FRG::Core::Result<void> MakeCoverage();
    FRG::Core::Result<void> MakeCountPipelines();
//@@ step 15
    FRG::Core::Result<void> MakeShowPipeline();
//@@ step 17
    FRG::Core::Result<void> MakeWirePipeline();
//@@ step 13

    Mode                                                 mode_{Mode::Auto};
    bool                                                 gpuConservative_{false};   ///< the GPU's own mode, or the emulation
//@@ step 14
    uint32_t                                             sliverCount_{0u};
    std::optional<FRG::Resources::Buffer>                fan_;         ///< three corners a sliver
    std::optional<FRG::Resources::Image>                 coverage_;    ///< 64 x 32 R16_SFLOAT: the two maps, side by side
    std::optional<FRG::Resources::Sampler>               sampler_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              countPipeline_;          ///< the ordinary rasterizer
//@@ step 16
    std::optional<FRG::Pipelines::Pipeline>              conservativePipeline_;   ///< the GPU's own mode, when it has it
//@@ step 15
    std::optional<FRG::Pipelines::Pipeline>              showPipeline_;
//@@ step 17
    std::optional<FRG::Pipelines::Pipeline>              wirePipeline_;
//@@ step 13
};

} // namespace Apps
//@@ end
