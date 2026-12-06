//@@ step 8
// Sunset: standing stones on a plain at sundown. A ray generation shader sends one ray a pixel; a miss shader paints
// the sky and the sun's disc where a ray meets nothing; a closest-hit shader colours the ground and the stones, and
// asks a shadow ray, with a miss shader of its own, whether the sun is seen.
#pragma once

#include <Framework/App.hpp>
//@@ step 11
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
//@@ step 11
#include <Resources/Image.hpp>
//@@ step 8

namespace Apps
{

class Sunset final : public FRG::Framework::App
{
public:
    Sunset();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 9

private:
    FRG::Core::Result<void> BuildScene();
//@@ step 11
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> MakeTable();
//@@ step 9

    std::optional<FRG::RayTracing::AccelerationStructure> ground_;   ///< a bottom level: the plain
    std::optional<FRG::RayTracing::AccelerationStructure> stone_;    ///< a bottom level: one stone
    std::optional<FRG::RayTracing::AccelerationStructure> scene_;    ///< the top level
//@@ step 11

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
