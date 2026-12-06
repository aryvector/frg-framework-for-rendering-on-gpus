//@@ step 8
// Pebbles: stones on a floor, lit only by an even sky. A compute shader asks ray queries what each pixel sees and how
// much of the sky above it is open; the answer, a count of rays, goes into one layer of an ambient-occlusion buffer
// of four layers, a layer a frame. A reduction averages the buffer, and a last shader draws the clay picture and a bar.
#pragma once

#include <Framework/App.hpp>
//@@ step 12
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <RayTracing/AsBuild.hpp>
//@@ step 10
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
//@@ step 8

namespace Apps
{

class Pebbles final : public FRG::Framework::App
{
public:
    Pebbles();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 10

    static constexpr uint32_t kLayers = 4u;   ///< the ambient-occlusion buffer's layers: the last four frames
//@@ step 12

    /// The three shaders' push constants: 8 bytes.
    struct Push final
    {
        uint32_t frame;    ///< this frame's number: it turns the directions, and picks the layer written
        uint32_t layers;   ///< how many layers hold a frame's answer so far, 1 to kLayers
    };
//@@ step 9

private:
    FRG::Core::Result<void> BuildScene();
//@@ step 10
    FRG::Core::Result<void> MakeImages();
//@@ step 12
    FRG::Core::Result<void> MakeSets();
    FRG::Core::Result<void> MakePipelines();
//@@ step 9

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, stone_, scene_;
//@@ step 10

    FRG::Resources::ImageDesc                                     occlusionDesc_;
    std::optional<FRG::Resources::Image>                          occlusion_;   ///< R32_UINT, kLayers layers
    std::array<std::optional<FRG::Resources::ImageView>, kLayers> layer_;       ///< a 2D view of each layer
    std::optional<FRG::Resources::Image>                          picture_;
    std::optional<FRG::Resources::Buffer>                         total_;       ///< the reduction's result
//@@ step 12

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::array<VkDescriptorSet, kLayers>                 set_{};   ///< one a layer: their binding 0 differs
    std::optional<FRG::Pipelines::Pipeline>              trace_, clay_;
    FRG::Pipelines::DispatchSize                         pixelGroups_{};
//@@ step 14
    std::optional<FRG::Pipelines::Pipeline>              average_;
    FRG::Pipelines::DispatchSize                         averageGroups_{};
//@@ step 8
};

} // namespace Apps
//@@ end
