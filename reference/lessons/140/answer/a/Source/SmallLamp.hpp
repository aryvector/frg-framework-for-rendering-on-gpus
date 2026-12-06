//@@ step 9
// SmallLamp: a Cornell box lit by one small lamp in its ceiling, path traced twice side by side with ray queries from a
// compute shader. On the left, brute force: a path finds the lamp only when a bounce happens to hit it. On the right,
// next event estimation: at every bounce a point is chosen on the lamp and a shadow ray asks whether it is seen. Both
// are averaged over the frames in a 32-bit float image, the first frames a preview of direct light only.
#pragma once

//@@ step 11
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 9
#include <Framework/App.hpp>
//@@ step 14
#include <PathTracing/Accumulation.hpp>
//@@ step 11
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 10
#include <RayTracing/AsBuild.hpp>
//@@ step 11
#include <Resources/Image.hpp>
//@@ step 9

namespace Apps
{

class SmallLamp final : public FRG::Framework::App
{
public:
    SmallLamp();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 11

    /// The shader's push constants: 24 bytes.
    struct Push final
    {
        uint32_t frame;     ///< this frame's index, for its random numbers
        uint32_t seed;      ///< mixed into every pixel's random numbers
        uint32_t samples;   ///< paths a pixel this frame
        uint32_t bounces;   ///< bounces a path at most this frame: 1 is direct light only
        float    weight;    ///< this frame's share of the average
        uint32_t reset;     ///< 1: the frame replaces the average
    };
//@@ step 9

private:
//@@ step 10
    FRG::Core::Result<void> BuildScene();
//@@ step 11
    FRG::Core::Result<void> MakeImages();
    FRG::Core::Result<void> MakePipeline();
//@@ step 9

    uint32_t samples_{2u};
    uint32_t bounces_{2u};
    uint32_t previewFrames_{4u};
    uint32_t seed_{140u};
//@@ step 10

    std::optional<FRG::RayTracing::AccelerationStructure> square_, ball_, scene_;
//@@ step 11 until 14
    std::optional<FRG::Resources::Image>                  picture_;
//@@ step 14
    std::optional<FRG::Resources::Image>                  picture_, average_;
    FRG::PathTracing::AccumulationState                   accumulated_{};
//@@ step 11

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              trace_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 9
};

} // namespace Apps
