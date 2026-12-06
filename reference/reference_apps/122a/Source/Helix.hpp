// Helix: a strand of DNA, every bead an exact sphere. The bottom level holds only a box around each bead; an
// intersection shader solves the ray-sphere quadratic inside the box, and a closest-hit shader lights the point it
// reports with Blinn-Phong.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class Helix final : public FRG::Framework::App
{
public:
    Helix();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

private:
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> MakeTable();

    std::optional<FRG::Resources::Buffer>                 beads_;    ///< the beads: centre, radius, colour; read by the shaders
    std::optional<FRG::RayTracing::AccelerationStructure> boxes_;    ///< a bottom level: a box around each bead
    std::optional<FRG::RayTracing::AccelerationStructure> scene_;    ///< the top level: the helix, placed

    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;

    std::optional<FRG::Resources::Buffer> table_;   ///< the shader binding table
    VkStridedDeviceAddressRegionKHR       raygenRegion_{}, missRegion_{}, hitRegion_{}, callableRegion_{};
};

} // namespace Apps
