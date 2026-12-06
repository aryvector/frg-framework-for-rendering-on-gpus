//@@ step 7
// Clouds: a sky with clouds, the clouds made by a compute submission and the sky by a graphics submission, a timeline
// semaphore between them.
#pragma once

#include <Framework/App.hpp>
//@@ step 9
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Image.hpp>
//@@ step 10
#include <Resources/Sampler.hpp>
//@@ step 7

namespace Apps
{

class Clouds final : public FRG::Framework::App
{
public:
    Clouds();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 11
    FRG::Core::Result<void> Cleanup() override;
//@@ step 7

private:
//@@ step 8
    FRG::Core::Result<void> MakeQueues();
//@@ step 9
    FRG::Core::Result<void> MakeImages();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipelines();
//@@ step 11
    FRG::Core::Result<void> FinishLastFrame(uint64_t k);
//@@ step 9
    FRG::Core::Result<void> SubmitClouds(uint64_t k);
//@@ step 10
    FRG::Core::Result<void> SubmitSky(uint64_t k);
//@@ step 7
    FRG::Core::Result<void> SubmitTarget(FRG::Framework::Frame& frame);
//@@ step 9

    // Options.
    float speed_{0.35f};   // how far the clouds move in the noise each frame
//@@ step 8

    // The two sides: each its queue, a pool of its queue's family, a command buffer re-recorded every frame.
    const FRG::Devices::Queue*                  computeQueue_{nullptr};
    const FRG::Devices::Queue*                  graphicsQueue_{nullptr};
    std::optional<FRG::Commands::CommandPool>   computePool_;
    std::optional<FRG::Commands::CommandPool>   graphicsPool_;
    FRG::Commands::CommandBuffer                cloudsCb_;
    FRG::Commands::CommandBuffer                skyCb_;
    std::optional<FRG::Sync::TimelineSemaphore> timeline_;
//@@ step 9

    std::optional<FRG::Resources::Image>                 clouds_;
//@@ step 10
    std::optional<FRG::Resources::Image>                 sky_;
    std::optional<FRG::Resources::Sampler>               sampler_;
//@@ step 9
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              noise_;
//@@ step 10
    std::optional<FRG::Pipelines::Pipeline>              skyPipeline_;
//@@ step 7
};

} // namespace Apps
//@@ end
