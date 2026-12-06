//@@ step 14
// Lens: a ring of pillars on a chequered floor, seen from its middle through two lenses side by side. The ray
// generation shader is the camera: on the left a pinhole, which keeps straight lines straight and sees a narrow view;
// on the right a fisheye, which sees more than half of everything around and bends every line but the ones through
// its centre. The camera itself, where it stands, where it looks and how wide each lens sees, is a uniform block.
#pragma once

#include <Framework/App.hpp>
//@@ step 16
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 15
#include <RayTracing/AsBuild.hpp>
//@@ step 14
#include <Resources/Buffer.hpp>
//@@ step 16
#include <Resources/Image.hpp>
//@@ step 14

#include <glm/glm.hpp>

namespace Apps
{

class Lens final : public FRG::Framework::App
{
public:
    Lens();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// The shader's uniform block, laid out as std140 lays it out: each vec3 starts on 16 bytes, and the float after it
    /// fills its last 4. 64 bytes.
    struct CameraBlock final
    {
        glm::vec3 eye;            ///< where the camera stands
        float     pinholeTan;     ///< the pinhole: the tangent of half its angle of view, across
        glm::vec3 forward;        ///< where it looks: the centre of both views
        float     fisheyeHalf;    ///< the fisheye: half its angle of view, in radians, centre to rim
        glm::vec3 right;
        float     unused0;
        glm::vec3 up;
        float     unused1;
    };

private:
    FRG::Core::Result<void> MakeCamera();
//@@ step 15
    FRG::Core::Result<void> BuildScene();
//@@ step 16
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> MakeTable();
//@@ step 14

    // Options.
    float pinholeFov_{70.f};
    float fisheyeFov_{200.f};
    float yaw_{0.f};

    std::optional<FRG::Resources::Buffer> camera_;   ///< the uniform block
//@@ step 15

    std::optional<FRG::RayTracing::AccelerationStructure> floor_;    ///< a bottom level: the floor
    std::optional<FRG::RayTracing::AccelerationStructure> pillar_;   ///< a bottom level: one pillar
    std::optional<FRG::RayTracing::AccelerationStructure> scene_;    ///< the top level
//@@ step 16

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
