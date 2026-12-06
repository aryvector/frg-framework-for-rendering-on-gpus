// Terrain: hills, lakes and snow under a broken layer of cloud. Nothing in the scene is a triangle: the ground is a
// height field that an intersection shader marches through, tile by tile, each tile a box; the clouds are one thin box
// whose intersection shader finds a plane and whose any-hit shader cuts the gaps between the clouds. The ground asks a
// shadow ray whether the sun is seen, past the hills and through the gaps.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class Terrain final : public FRG::Framework::App
{
public:
    Terrain();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

private:
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> MakeTable();

    std::optional<FRG::Resources::Buffer>                 tiles_;    ///< the ground's boxes: the build's and the shader's
    std::optional<FRG::RayTracing::AccelerationStructure> land_;     ///< a bottom level: the tiles and the cloud layer
    std::optional<FRG::RayTracing::AccelerationStructure> scene_;    ///< the top level

    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;

    std::optional<FRG::Resources::Buffer> table_;   ///< the shader binding table
    VkStridedDeviceAddressRegionKHR       raygenRegion_{}, missRegion_{}, hitRegion_{}, callableRegion_{};
};

} // namespace Apps
