//@@ step 9
// ThousandLights: a floor and four balls under 1,024 coloured point lights, seen at a slant, twice side by side. Every
// pixel spends the same few shadow rays both times: on the left each goes to a light chosen uniformly, on the right to
// the light a reservoir kept out of many candidates weighed by their unshadowed contribution: ReSTIR's first half.
#pragma once

//@@ step 11
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 9
#include <Framework/App.hpp>
//@@ step 11
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 10
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
//@@ step 11
#include <Resources/Image.hpp>
//@@ step 9

namespace Apps
{

class ThousandLights final : public FRG::Framework::App
{
public:
    ThousandLights();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 10

    static constexpr uint32_t kLights = 1024u;

    /// One point light, as the shader reads it: 32 bytes (std430 starts a vec3 on 16 bytes).
    struct Light final
    {
        float position[3];
        float brightness;     ///< the luminance of its intensity, 0.2126 r + 0.7152 g + 0.0722 b
        float intensity[3];   ///< the light it sends in every direction
        float padding;
    };
//@@ step 11

    /// The shader's push constants: 16 bytes.
    struct Push final
    {
        uint32_t frame;        ///< this frame's index, for its random numbers
        uint32_t seed;         ///< mixed into every pixel's random numbers
        uint32_t samples;      ///< shadow rays a pixel, in each half
        uint32_t candidates;   ///< lights a reservoir weighs, in the right half
    };
//@@ step 9

private:
//@@ step 10
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakeBuffers();
//@@ step 11
    FRG::Core::Result<void> MakePipeline();
//@@ step 9

    uint32_t samples_{4u};
    uint32_t candidates_{32u};
    uint32_t seed_{146u};
//@@ step 10

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, ball_, scene_;
//@@ step 11
    std::optional<FRG::Resources::Image>                  picture_;
//@@ step 10
    std::optional<FRG::Resources::Buffer>                 lights_;
//@@ step 11

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              shade_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 9
};

} // namespace Apps
