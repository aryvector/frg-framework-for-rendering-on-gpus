//@@ step 12
// Relay: one buffer, the baton, handed from the compute side to the graphics side and back, six laps a frame: the
// compute side writes a curve into it, the graphics side draws it.
#pragma once

#include <Framework/App.hpp>
//@@ step 14
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 13
#include <Resources/Buffer.hpp>
//@@ step 14
#include <Resources/Image.hpp>
//@@ step 15
#include <Sync/Events.hpp>
//@@ step 12

namespace Apps
{

class Relay final : public FRG::Framework::App
{
public:
    Relay();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

private:
//@@ step 13
    FRG::Core::Result<void> MakeSides();
    FRG::Core::Result<void> MakeBaton();
//@@ step 14
    FRG::Core::Result<void> MakeCanvas();
    FRG::Core::Result<void> MakePipelines();
//@@ step 15
    FRG::Core::Result<void> MakeEvent();
    FRG::Core::Result<void> RecordLaps();
    void RecordComputeLeg(VkCommandBuffer cb, uint32_t lap) const;
//@@ step 16
    void RecordGraphicsLeg(VkCommandBuffer cb, uint32_t lap) const;
//@@ step 17
    FRG::Core::Result<void> SubmitLaps(uint64_t k);
//@@ step 12
    FRG::Core::Result<void> SubmitTarget(FRG::Framework::Frame& frame);
//@@ step 13

    // The two sides: each its queue, a pool of its queue's family, and one command buffer a lap, recorded once.
    const FRG::Devices::Queue*                  computeQueue_{nullptr};
    const FRG::Devices::Queue*                  graphicsQueue_{nullptr};
    std::optional<FRG::Commands::CommandPool>   computePool_;
    std::optional<FRG::Commands::CommandPool>   graphicsPool_;
    std::vector<VkCommandBuffer>                computeLegs_;
    std::vector<VkCommandBuffer>                graphicsLegs_;
    std::optional<FRG::Sync::TimelineSemaphore> timeline_;

    std::optional<FRG::Resources::Buffer>                baton_;
//@@ step 14
    std::optional<FRG::Resources::Image>                 canvas_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              trace_;    // relay.comp with TRACE
    std::optional<FRG::Pipelines::Pipeline>              echo_;     // relay.comp with ECHO
    std::optional<FRG::Pipelines::Pipeline>              tint_;     // relay.comp with TINT
    std::optional<FRG::Pipelines::Pipeline>              trail_;    // trail.vert, trail.frag
//@@ step 15
    std::optional<FRG::Sync::Event>                      traced_;   // set when the trail's positions are written
//@@ step 12
};

} // namespace Apps
//@@ end
