//@@ step 8
// BounceRoom: a room with a red wall, a green wall and a white box, lit by one square lamp in the ceiling. The light
// that reaches the ceiling has bounced once: each pixel finds it with one bounce a frame, and keeps the point the
// bounce found in a reservoir, reused from last frame and from its neighbours. Three panels: the lamp alone, one
// bounce with no reuse, and one bounce with ReSTIR's reuse.
#pragma once

//@@ step 10
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 8
#include <Framework/App.hpp>
//@@ step 10
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
//@@ step 10
#include <Resources/Image.hpp>
//@@ step 8

namespace Apps
{

class BounceRoom final : public FRG::Framework::App
{
public:
    BounceRoom();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 10

    /// The push constants, as room.comp declares them: 20 bytes.
    struct Push final
    {
        uint32_t pass;         ///< 0: the fresh bounce and last frame's; 1: the neighbours
        uint32_t frame;        ///< this frame's index
        uint32_t seed;         ///< mixed into every pixel's random numbers
        uint32_t candidates;   ///< points on the lamp a pixel offers its direct-light reservoir
        uint32_t neighbours;   ///< neighbours a pixel takes in, pass 1
    };
//@@ step 8

private:
//@@ step 9
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakeBuffers();
//@@ step 10
    FRG::Core::Result<void> MakePipeline();
//@@ step 8

    uint32_t seed_{150u};
    uint32_t candidates_{8u};
    uint32_t neighbours_{3u};
//@@ step 9

    std::optional<FRG::RayTracing::AccelerationStructure> square_, cube_, scene_;
//@@ step 10
    std::optional<FRG::Resources::Image>                  picture_;
//@@ step 9
    std::optional<FRG::Resources::Buffer>                 reservoirs_, surfaces_;
//@@ step 10

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              shade_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 8
};

} // namespace Apps
