//@@ step 14
// Ball: a golf ball on a mown green. The ball is a sphere of few triangles; its closest-hit shader fetches the three
// corners of the triangle hit and blends their normals by the hit's barycentric weights, so the ball looks round, then
// tilts that normal by the dimples, a normal map worked out in tangent space. The green asks a shadow ray whether the
// sun is seen, and the ball's shadow falls on it.
#pragma once

#include <Framework/App.hpp>
//@@ step 18
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 15
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
//@@ step 18
#include <Resources/Image.hpp>
//@@ step 14

namespace Apps
{

class Ball final : public FRG::Framework::App
{
public:
    Ball();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 15

private:
    FRG::Core::Result<void> BuildScene();
//@@ step 18
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> MakeTable();
//@@ step 15

    std::optional<FRG::Resources::Buffer>                 ballVertices_;   ///< the ball's vertices: the build's and the shader's
    std::optional<FRG::Resources::Buffer>                 ballIndices_;    ///< the ball's indices: the same
    std::optional<FRG::RayTracing::AccelerationStructure> ball_;           ///< a bottom level: the ball
    std::optional<FRG::RayTracing::AccelerationStructure> green_;          ///< a bottom level: the green
    std::optional<FRG::RayTracing::AccelerationStructure> scene_;          ///< the top level
//@@ step 18

    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;

    std::optional<FRG::Resources::Buffer> table_;   ///< the shader binding table
    VkStridedDeviceAddressRegionKHR       raygenRegion_{}, missRegion_{}, hitRegion_{}, callableRegion_{};
//@@ step 14
};

} // namespace Apps
//@@ end
