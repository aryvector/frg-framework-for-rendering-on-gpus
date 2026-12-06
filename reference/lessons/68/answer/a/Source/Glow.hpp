//@@ step 8
// Glow: a neon sign in two passes. A compute shader writes the sign into level 0 of an image with a full mip chain;
// blits make each level from the one before; a fragment shader samples the chain with a sampler, the sign from level 0
// and its glow from the coarser levels. Between the passes, barriers of the app's own, each with its stages and accesses.
#pragma once

#include <Framework/App.hpp>
//@@ step 10
#include <Descriptors/DescriptorSetLayout.hpp>
#include <FrameGraph/RenderGraph.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
#include <Resources/Sampler.hpp>
//@@ step 8

namespace Apps
{

class Glow final : public FRG::Framework::App
{
public:
    Glow();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 9

private:
    FRG::Core::Result<void> MakeChain();
    FRG::Core::Result<void> MakeSampler();
//@@ step 10
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipelines();
    void RecordChain(VkCommandBuffer cb) const;
//@@ step 9

    // Options.
    float    strength_{1.f};
    uint32_t widest_{5u};

    FRG::Resources::ImageDesc                            chainDesc_{};
    uint32_t                                             levels_{0u};
    std::optional<FRG::Resources::Image>                 chain_;
    std::optional<FRG::Resources::ImageView>             level0_;
    std::optional<FRG::Resources::Sampler>               sampler_;
//@@ step 10
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              sign_;
//@@ step 11
    std::optional<FRG::Pipelines::Pipeline>              glow_;
//@@ step 8
};

} // namespace Apps
//@@ end
