//@@ step 9
// Moons: two low-poly moons at dusk, each with a pebble just off its lit side. Rasterised, and shaded with the smooth
// vertex normals, so 224 flat triangles look round; every fragment that faces the sun asks a ray query whether
// anything is in the way. The left moon starts its shadow rays from Lesson 129's offset origin alone, and its
// terminator shows the facets; the right moon starts them from Hanika's shift, and its terminator is smooth. The
// right moon's seams, its triangles' edges, are drawn over it, in the triangles' own planes, with depth bias.
#pragma once

#include <Framework/App.hpp>
//@@ step 11
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 10
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
//@@ step 11
#include <Resources/Image.hpp>

#include <glm/glm.hpp>
//@@ step 9

namespace Apps
{

class Moons final : public FRG::Framework::App
{
public:
    Moons();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 11

    /// What each draw pushes: 20 bytes, for both stages.
    struct Draw final
    {
        glm::vec4 place;   ///< where this moon's mesh is moved to; w unused
        uint32_t  start;   ///< how its shadow rays start: kOffsetAlone or kShifted
    };
//@@ step 10

private:
    FRG::Core::Result<void> MakeMesh();
    FRG::Core::Result<void> BuildScene();
//@@ step 11
    FRG::Core::Result<void> MakeCamera();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipelines();
//@@ step 14

    bool seams_{true};   ///< --seams: lines (true) or none
//@@ step 10

    std::optional<FRG::Resources::Buffer> vertices_;   ///< the moon and its pebble, Common::Vertex3D each
    std::optional<FRG::Resources::Buffer> indices_;
    uint32_t                              vertexCount_{0u};
    uint32_t                              indexCount_{0u};

    std::optional<FRG::RayTracing::AccelerationStructure> moon_;    ///< the bottom level: the moon and its pebble
    std::optional<FRG::RayTracing::AccelerationStructure> scene_;   ///< the top level: two of them
//@@ step 11

    std::optional<FRG::Resources::Buffer>                camera_;   ///< the view-projection, for the vertex stage
    std::optional<FRG::Resources::Image>                 depth_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              solid_;    ///< the moons, shaded and shadowed
//@@ step 14
    std::optional<FRG::Pipelines::Pipeline>              seam_;     ///< the right moon's edges: lines, depth bias
//@@ step 9
};

} // namespace Apps
//@@ end
