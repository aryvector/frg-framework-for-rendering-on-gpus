// Neighbours: a floor and three blocks under 64 coloured lamps, seen from straight above. Every pixel makes a reservoir
// of its own, then combines it with 16 neighbours' reservoirs: the neighbours chosen by random numbers in one panel and
// by a scrambled Sobol set in the next. A poster shows where the neighbours fall, and how many were taken, counted a
// subgroup at a time.
#pragma once

#include <Descriptors/DescriptorSetLayout.hpp>
#include <Framework/App.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class Neighbours final : public FRG::Framework::App
{
public:
    Neighbours();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    static constexpr uint32_t kLamps = 64u;

    /// One point lamp, as the shader reads it: 32 bytes (std430 starts a vec3 on 16 bytes).
    struct Lamp final
    {
        float position[3];
        float brightness;     ///< the mean of its intensity's red, green and blue
        float intensity[3];   ///< the light it sends in every direction
        float padding;
    };

    /// The shader's push constants: 16 bytes.
    struct Push final
    {
        uint32_t pass;         ///< 0 the fresh reservoirs, 1 the reuse and its counts, 2 the poster
        uint32_t frame;        ///< this frame's index, for its random numbers
        uint32_t seed;         ///< mixed into every pixel's random numbers
        uint32_t candidates;   ///< fresh candidates a pixel
    };

private:
    FRG::Core::Result<void> AskSubgroups();
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakeBuffers();
    FRG::Core::Result<void> MakePipeline();

    uint32_t candidates_{8u};
    uint32_t seed_{148u};

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, block_, scene_;
    std::optional<FRG::Resources::Image>                  picture_;
    std::optional<FRG::Resources::Buffer>                 lamps_, reservoirs_, heights_, counts_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              shade_;
    FRG::Pipelines::DispatchSize                         groups_{};
};

} // namespace Apps
