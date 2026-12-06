// GlassBall: a glass ball above a tiled floor, lit by a ball of light, path traced in a compute shader. The ball
// bends the light into a bright caustic in its own shadow. At the glass a path reflects or refracts, chosen with
// Schlick's Fresnel; at the floor the light is found two ways, a point on the light and a direction from the floor,
// weighed by the balance heuristic.
#pragma once

#include <Descriptors/DescriptorSetLayout.hpp>
#include <Framework/App.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class GlassBall final : public FRG::Framework::App
{
public:
    GlassBall();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// The shader's push constants: 8 bytes.
    struct Push final
    {
        uint32_t samples;   ///< paths a pixel
        uint32_t seed;      ///< mixed into every pixel's random numbers
    };

private:
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakePipeline();

    uint32_t samples_{1024u};
    uint32_t seed_{143u};

    std::optional<FRG::Resources::Image> picture_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              glass_;
    FRG::Pipelines::DispatchSize                         groups_{};
};

} // namespace Apps
