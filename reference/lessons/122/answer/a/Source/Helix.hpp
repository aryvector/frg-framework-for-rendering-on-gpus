//@@ step 8
// Helix: a strand of DNA, every bead an exact sphere. The bottom level holds only a box around each bead; an
// intersection shader solves the ray-sphere quadratic inside the box, and a closest-hit shader lights the point it
// reports with Blinn-Phong.
#pragma once

#include <Framework/App.hpp>
//@@ step 12
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
//@@ step 12
#include <Resources/Image.hpp>
//@@ step 8

namespace Apps
{

class Helix final : public FRG::Framework::App
{
public:
    Helix();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 9

private:
    FRG::Core::Result<void> BuildScene();
//@@ step 12
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> MakeTable();
//@@ step 9

    std::optional<FRG::Resources::Buffer>                 beads_;    ///< the beads: centre, radius, colour; read by the shaders
    std::optional<FRG::RayTracing::AccelerationStructure> boxes_;    ///< a bottom level: a box around each bead
    std::optional<FRG::RayTracing::AccelerationStructure> scene_;    ///< the top level: the helix, placed
//@@ step 12

    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;

    std::optional<FRG::Resources::Buffer> table_;   ///< the shader binding table
    VkStridedDeviceAddressRegionKHR       raygenRegion_{}, missRegion_{}, hitRegion_{}, callableRegion_{};
//@@ step 8
};

} // namespace Apps
//@@ end
