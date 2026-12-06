//@@ step 15
// ReferenceCheck: the light that bounced once in a room with a glass ball, found two ways: by ReSTIR for indirect light,
// reused from last frame and from neighbours, and by a reference, many plain bounces a pixel averaged over every frame.
// A third panel shows where the two differ, and five tiles what Lesson 149's ValidateReservoirs found in the reservoirs.
#pragma once

//@@ step 16
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 15
#include <Framework/App.hpp>
//@@ step 16
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
//@@ step 15

namespace Apps
{

class ReferenceCheck final : public FRG::Framework::App
{
public:
    ReferenceCheck();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 16

    /// The push constants, as check.comp declares them: 44 bytes.
    struct Push final
    {
        uint32_t pass;         ///< 0: the bounce, last frame's, and the reference; 1: the neighbours and the panels
        uint32_t frame;        ///< this frame's index
        uint32_t seed;         ///< mixed into every pixel's random numbers
        uint32_t neighbours;   ///< neighbours each pixel takes in, pass 1
        uint32_t samples;      ///< the reference's bounces a pixel a frame
        uint32_t checked;      ///< 0 until a frame's reservoirs have been checked
        uint32_t problems[5];  ///< Lesson 149's five rules: how many reservoirs broke each
    };

    static constexpr uint32_t kSurfaces = 5u;   ///< a sample point lies on one of the five sides of the room
//@@ step 20
    static constexpr uint32_t kCap      = 20u;  ///< a stored reservoir counts at most 20 candidates
//@@ step 16

//@@ step 15
private:
//@@ step 16
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakeBuffers();
    FRG::Core::Result<void> MakePipeline();
//@@ step 20
    FRG::Core::Result<void> CheckReservoirs(uint64_t frame, Push& push);
//@@ step 15

    uint32_t seed_{150u};
    uint32_t neighbours_{3u};
    uint32_t samples_{8u};
//@@ step 16

    std::optional<FRG::RayTracing::AccelerationStructure> square_, scene_;
    std::optional<FRG::Resources::Image>                  picture_;
    std::optional<FRG::Resources::Buffer>                 headers_, samplePoints_, surfaces_, sums_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              shade_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 15
};

} // namespace Apps
