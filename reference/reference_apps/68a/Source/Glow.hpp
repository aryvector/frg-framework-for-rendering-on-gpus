// Glow: a neon sign in two passes. A compute shader writes the sign into level 0 of an image with a full mip chain;
// blits make each level from the one before; a fragment shader samples the chain with a sampler, the sign from level 0
// and its glow from the coarser levels. Between the passes, barriers of the app's own, each with its stages and accesses.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <FrameGraph/RenderGraph.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
#include <Resources/Sampler.hpp>

namespace Apps
{

class Glow final : public FRG::Framework::App
{
public:
    Glow();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

private:
    FRG::Core::Result<void> MakeChain();
    FRG::Core::Result<void> MakeSampler();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipelines();
    void RecordChain(VkCommandBuffer cb) const;

    // Options.
    float    strength_{1.f};
    uint32_t widest_{5u};

    FRG::Resources::ImageDesc                            chainDesc_{};
    uint32_t                                             levels_{0u};
    std::optional<FRG::Resources::Image>                 chain_;
    std::optional<FRG::Resources::ImageView>             level0_;
    std::optional<FRG::Resources::Sampler>               sampler_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              sign_;
    std::optional<FRG::Pipelines::Pipeline>              glow_;
};

} // namespace Apps
