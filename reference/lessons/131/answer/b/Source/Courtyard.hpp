//@@ step 15
// Courtyard: stone balls on a cobbled floor in an even sky. The cobbles are a normal map; each pixel sends sixteen
// occlusion rays about its mapped normal and keeps the sum of the directions that got out: it points along the bent
// normal. A reduction adds up each tile of 32 x 32 pixels, and the picture draws every tile's mean bent normal as a
// needle.
#pragma once

#include <Framework/App.hpp>
//@@ step 19
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 16
#include <RayTracing/AsBuild.hpp>
//@@ step 17
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
//@@ step 19
#include <Resources/Buffer.hpp>
//@@ step 15

namespace Apps
{

class Courtyard final : public FRG::Framework::App
{
public:
    Courtyard();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 20

    static constexpr uint32_t kTile = 32u;   ///< a tile's side in pixels: one group of tiles.comp, 16 x 16 invocations
//@@ step 19 until 20

    /// The two shaders' push constants: 8 bytes.
//@@ step 20

    /// The three shaders' push constants: 12 bytes.
//@@ step 19
    struct Push final
    {
        uint32_t width;     ///< the picture's size
        uint32_t height;
//@@ step 20
        uint32_t needles;   ///< 1: draw each tile's needle; 0: the picture alone
//@@ step 19
    };
//@@ step 16

private:
    FRG::Core::Result<void> BuildScene();
//@@ step 17
    FRG::Core::Result<void> MakeNormalMap();
//@@ step 19
    FRG::Core::Result<void> MakeBuffers();
    FRG::Core::Result<void> MakeSets();
    FRG::Core::Result<void> MakePipelines();
//@@ step 20

    bool hideNeedles_{false};
//@@ step 16

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, ball_, scene_;
//@@ step 17
    std::optional<FRG::Resources::Image>                  cobbles_;   ///< the normal map
    std::optional<FRG::Resources::Sampler>                sampler_;
//@@ step 19
    std::optional<FRG::Resources::Buffer>                 pixels_;    ///< each pixel's bent sum and mapped normal
//@@ step 20
    std::optional<FRG::Resources::Buffer>                 tiles_;     ///< each tile's mean bent normal and openness
//@@ step 19
    std::optional<FRG::Resources::Image>                  picture_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
//@@ step 19 until 20
    std::optional<FRG::Pipelines::Pipeline>              ao_, paint_;
    FRG::Pipelines::DispatchSize                         pixelGroups_{};
//@@ step 20
    std::optional<FRG::Pipelines::Pipeline>              ao_, average_, paint_;
    FRG::Pipelines::DispatchSize                         pixelGroups_{}, tileGroups_{};
//@@ step 15
};

} // namespace Apps
//@@ end
