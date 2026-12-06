// SmallLamp: a Cornell box lit by one small lamp in its ceiling, path traced twice side by side with ray queries from a
// compute shader. On the left, brute force: a path finds the lamp only when a bounce happens to hit it. On the right,
// next event estimation: at every bounce a point is chosen on the lamp and a shadow ray asks whether it is seen. Both
// are averaged over the frames in a 32-bit float image, the first frames a preview of direct light only.
#pragma once

#include <Descriptors/DescriptorSetLayout.hpp>
#include <Framework/App.hpp>
#include <PathTracing/Accumulation.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class SmallLamp final : public FRG::Framework::App
{
public:
    SmallLamp();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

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

private:
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakeImages();
    FRG::Core::Result<void> MakePipeline();

    uint32_t samples_{2u};
    uint32_t bounces_{2u};
    uint32_t previewFrames_{4u};
    uint32_t seed_{140u};

    std::optional<FRG::RayTracing::AccelerationStructure> square_, ball_, scene_;
    std::optional<FRG::Resources::Image>                  picture_, average_;
    FRG::PathTracing::AccumulationState                   accumulated_{};

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              trace_;
    FRG::Pipelines::DispatchSize                         groups_{};
};

} // namespace Apps
