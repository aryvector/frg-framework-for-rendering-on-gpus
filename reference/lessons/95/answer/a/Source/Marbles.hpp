//@@ step 8
// Marbles: a table of marbles drawn as a visibility buffer. A mesh shader draws every meshlet into a target of ids,
// one number a pixel: which triangle of which object. A second pass covers the screen once and rebuilds each pixel
// from its id: the triangle's corners, the pixel's place among them, the object's material from a table of every
// texture, the light. Last, it outlines the objects, from the ids alone.
#pragma once

#include <Framework/App.hpp>
//@@ step 13
#include <Descriptors/BindlessIndex.hpp>
//@@ step 9
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 11
#include <MeshShading/MeshPipeline.hpp>
//@@ step 9
#include <Pipelines/Pipeline.hpp>
//@@ step 10
#include <Resources/Buffer.hpp>
//@@ step 9
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
//@@ step 11
#include <Shaders/ShaderModule.hpp>
//@@ step 10

#include <glm/glm.hpp>
//@@ step 8

namespace Apps
{

class Marbles final : public FRG::Framework::App
{
public:
    Marbles();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 10

    /// One thing in the scene, as the shaders' Object reads it (std430): 80 bytes.
    struct Object final
    {
        glm::mat4 model;      ///< its mesh's points to the world
        uint32_t  material;   ///< its texture's place in the table
        float     uvScale;    ///< how many times the texture repeats across the mesh
        uint32_t  pad[2];
    };
    /// Up to 32 triangles of one object, as the mesh shader's Meshlet reads it: 16 bytes.
    struct Meshlet final
    {
        uint32_t object;
        uint32_t firstTriangle;   ///< in the index buffer, counted in triangles
        uint32_t triangleCount;
        uint32_t pad;
    };
//@@ step 13
    static constexpr uint32_t kTableCapacity = 16u;   ///< the textures the table has room for
//@@ step 8

private:
//@@ step 11
    FRG::Core::Result<void> LoadShaders();
//@@ step 8
    FRG::Core::Result<void> MakeDevice();
//@@ step 9
    FRG::Core::Result<void> MakeIds();
//@@ step 13
    FRG::Core::Result<void> MakeMaterials();
    FRG::Core::Result<uint32_t> AddTexture(uint32_t material);
//@@ step 10
    FRG::Core::Result<void> MakeScene();
//@@ step 9
    FRG::Core::Result<void> MakeResolve();
//@@ step 11
    FRG::Core::Result<void> MakeFirstPass();
//@@ step 9
    void RecordFirstPass(VkCommandBuffer cb) const;
//@@ step 11

    std::optional<FRG::Shaders::ShaderCode> meshCode_;   ///< compiled before the device: its SPIR-V decides a feature
//@@ step 9

    // The ids, and the second pass that reads them.
    std::optional<FRG::Resources::Image>                 ids_;   ///< R32_UINT: which triangle of which object, plus 1
    std::optional<FRG::Resources::Sampler>               idSampler_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> idLayout_;   ///< 0: the ids
    VkDescriptorSet                                      idSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              resolve_;
//@@ step 13

    // The materials: every texture in one table.
    std::vector<FRG::Resources::Image>                   textures_;
    std::optional<FRG::Resources::Sampler>               textureSampler_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> tableLayout_;   ///< 0: an array of every texture
    std::optional<FRG::Descriptors::DescriptorAllocator> tableSets_;     ///< a pool whose sets may be written while bound
    VkDescriptorSet                                      tableSet_{VK_NULL_HANDLE};
    FRG::Descriptors::BindlessIndexAllocator             slots_{kTableCapacity, 1u};   ///< which place in the table is free
    std::vector<uint32_t>                                materialSlots_;   ///< material k's place in the table
//@@ step 10

    // The scene: two meshes in one pair of buffers, the objects made of them, and their meshlets.
    std::optional<FRG::Resources::Buffer>                vertices_;
    std::optional<FRG::Resources::Buffer>                indices_;
    std::optional<FRG::Resources::Buffer>                objects_;
    std::optional<FRG::Resources::Buffer>                meshlets_;
    uint32_t                                             meshletCount_{0u};
    glm::mat4                                            viewProjection_{1.f};
    std::optional<FRG::Descriptors::DescriptorSetLayout> sceneLayout_;   ///< 0 vertices, 1 indices, 2 objects, 3 meshlets
    VkDescriptorSet                                      sceneSet_{VK_NULL_HANDLE};
//@@ step 11

    // The first pass.
    std::optional<FRG::Resources::Image>    depth_;
    FRG::MeshShading::MeshPipelineStages    stages_{};
    std::optional<FRG::Pipelines::Pipeline> first_;
//@@ step 8
};

} // namespace Apps
//@@ end
