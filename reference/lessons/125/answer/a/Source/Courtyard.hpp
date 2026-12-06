//@@ step 8
// Courtyard: a lamp at night over a paved yard, three crates, a pillar and two trellis screens. Rasterised; every
// fragment asks a ray query whether anything lies between it and the lamp. The yard's painted lines are drawn in the
// paving's plane, with depth bias.
#pragma once

#include <Framework/App.hpp>
//@@ step 9
#include <Common/Shapes.hpp>
//@@ step 10
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
//@@ step 10
#include <Resources/Image.hpp>

#include <glm/glm.hpp>
//@@ step 8

namespace Apps
{

class Courtyard final : public FRG::Framework::App
{
public:
    Courtyard();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 10

    /// What each draw pushes: 84 bytes, for both stages.
    struct Draw final
    {
        glm::mat4 model;    ///< the object's place: object space to the world
        glm::vec4 colour;   ///< its colour; alpha 1
        uint32_t  kind;     ///< kSolid, kLattice or kLamp: how scene.frag colours it
    };
//@@ step 9

private:
    FRG::Core::Result<void> MakeMeshes();
    FRG::Core::Result<void> BuildScene();
//@@ step 10
    FRG::Core::Result<void> MakeCamera();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipelines();
//@@ step 9

    /// One mesh where the builds and the draws read it.
    struct Mesh final
    {
        std::optional<FRG::Resources::Buffer> vertices;
        std::optional<FRG::Resources::Buffer> indices;
        uint32_t                              vertexCount{0u};
        uint32_t                              indexCount{0u};
        VkDeviceAddress                       vertexAddress{0u};   ///< where a build reads them
        VkDeviceAddress                       indexAddress{0u};
    };
    FRG::Core::Result<void> Upload(const FRG::Common::Mesh& mesh, const char* name, Mesh& out);
    FRG::RayTracing::BlasGeometry Describe(const Mesh& mesh, bool opaque) const;

    Mesh cube_;     ///< Common::MakeCube(1): the crates, the pillar, the lamp and its hood
    Mesh square_;   ///< Common::MakePlane(1): the paving, the wall, the trellises and the paint

    std::optional<FRG::RayTracing::AccelerationStructure> box_;      ///< the cube, opaque
    std::optional<FRG::RayTracing::AccelerationStructure> slab_;     ///< the square, opaque: the paving and the wall
    std::optional<FRG::RayTracing::AccelerationStructure> lattice_;  ///< the square, not opaque: the trellises
    std::optional<FRG::RayTracing::AccelerationStructure> scene_;    ///< the top level: every object but the paint
//@@ step 10

    std::optional<FRG::Resources::Buffer>                camera_;    ///< the view-projection, for the vertex stage
    std::optional<FRG::Resources::Image>                 depth_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              solid_;     ///< every object
    std::optional<FRG::Pipelines::Pipeline>              paint_;     ///< the painted lines: depth bias
//@@ step 8
};

} // namespace Apps
//@@ end
