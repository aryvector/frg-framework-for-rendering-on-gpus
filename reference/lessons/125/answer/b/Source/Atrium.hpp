//@@ step 13
// Atrium: five glossy balls on a floor of polished black and white tiles. Rasterised; the floor's fragment shader asks a
// ray query what the floor mirrors, and mixes it in by Schlick's Fresnel term; the tiles' bevelled edges come from a
// normal map in tangent space.
#pragma once

#include <Framework/App.hpp>
//@@ step 14
#include <Common/Shapes.hpp>
//@@ step 15
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 14
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
//@@ step 15
#include <Resources/Image.hpp>

#include <glm/glm.hpp>
//@@ step 13

namespace Apps
{

class Atrium final : public FRG::Framework::App
{
public:
    Atrium();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 15

    /// The camera, as the shaders read it: 80 bytes, a uniform buffer.
    struct Camera final
    {
        glm::mat4 viewProjection;
        glm::vec4 eye;   ///< where the eye is; w unused
    };

    /// What each draw pushes: 80 bytes, for both stages.
    struct Draw final
    {
        glm::mat4 model;    ///< the object's place: object space to the world
        glm::vec4 colour;   ///< a ball's colour; alpha 1
    };
//@@ step 14

private:
    /// One mesh where the builds and the draws read it.
    struct Mesh final
    {
        std::optional<FRG::Resources::Buffer> vertices;
        std::optional<FRG::Resources::Buffer> indices;
        uint32_t                              vertexCount{0u};
        uint32_t                              indexCount{0u};
    };
    FRG::Core::Result<void> Upload(const FRG::Common::Mesh& mesh, const char* name, VkBufferUsageFlags usage, Mesh& out);
    FRG::Core::Result<void> MakeMeshes();
    FRG::Core::Result<void> BuildScene();
//@@ step 15
    FRG::Core::Result<void> MakeCamera();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipelines();
//@@ step 14

    Mesh ball_;    ///< Common::MakeSphere(1, 48, 24): every ball
    Mesh floor_;   ///< Common::MakePlane(1): the floor, drawn only

    std::optional<FRG::RayTracing::AccelerationStructure> sphere_;   ///< the bottom level: one ball
    std::optional<FRG::RayTracing::AccelerationStructure> scene_;    ///< the top level: the five balls
//@@ step 15

    std::optional<FRG::Resources::Buffer>                camera_;
    std::optional<FRG::Resources::Image>                 depth_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              floorPipeline_;   ///< floor.frag
    std::optional<FRG::Pipelines::Pipeline>              ballPipeline_;    ///< ball.frag
//@@ step 13
};

} // namespace Apps
//@@ end
