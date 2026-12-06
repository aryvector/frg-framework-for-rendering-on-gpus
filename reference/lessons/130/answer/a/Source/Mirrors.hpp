//@@ step 8
// Mirrors: four mirror balls, chrome, gold, copper and black glass, over a polished checkerboard, drawn by a ray
// tracing pipeline. Every surface sends a second ray in the mirror direction and shows what it meets, as much of it as
// Schlick's Fresnel says; a mirror ball seen in another sends its own, so the balls show each other, again and again,
// up to --bounces.
#pragma once

#include <Framework/App.hpp>
//@@ step 10
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <RayTracing/AsBuild.hpp>
//@@ step 10
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
//@@ step 8

namespace Apps
{

class Mirrors final : public FRG::Framework::App
{
public:
    Mirrors();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

private:
    FRG::Core::Result<void> CheckBounces();
//@@ step 9
    FRG::Core::Result<void> BuildScene();
//@@ step 10
    FRG::Core::Result<void> MakeResources();
    FRG::Core::Result<void> MakePipeline();
//@@ step 11
    FRG::Core::Result<void> MakeTable();
//@@ step 8

    // Option.
    uint32_t bounces_{4u};   ///< how many mirror rays a camera ray may lead to, one after another
//@@ step 9

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, ball_, scene_;
//@@ step 10
    std::optional<FRG::Resources::Image>                  picture_;   ///< the trace writes it; it is blitted onto the target

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
//@@ step 11

    std::optional<FRG::Resources::Buffer> table_;   ///< the shader binding table
    VkStridedDeviceAddressRegionKHR       raygenRegion_{}, missRegion_{}, hitRegion_{}, callableRegion_{};
//@@ step 8
};

} // namespace Apps
//@@ end
