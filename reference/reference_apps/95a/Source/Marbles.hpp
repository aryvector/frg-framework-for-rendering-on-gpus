// Marbles: a table of marbles drawn as a visibility buffer. A mesh shader draws every meshlet into a target of ids,
// one number a pixel: which triangle of which object. A second pass covers the screen once and rebuilds each pixel
// from its id: the triangle's corners, the pixel's place among them, the object's material from a table of every
// texture, the light. Last, it outlines the objects, from the ids alone.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/BindlessIndex.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <MeshShading/MeshPipeline.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
#include <Shaders/ShaderModule.hpp>

#include <glm/glm.hpp>

namespace Apps
{

class Marbles final : public FRG::Framework::App
{
public:
    Marbles();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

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
    static constexpr uint32_t kTableCapacity = 16u;   ///< the textures the table has room for

private:
    FRG::Core::Result<void> LoadShaders();
    FRG::Core::Result<void> MakeDevice();
    FRG::Core::Result<void> MakeIds();
    FRG::Core::Result<void> MakeMaterials();
    FRG::Core::Result<uint32_t> AddTexture(uint32_t material);
    FRG::Core::Result<void> MakeScene();
    FRG::Core::Result<void> MakeResolve();
    FRG::Core::Result<void> MakeFirstPass();
    void RecordFirstPass(VkCommandBuffer cb) const;

    std::optional<FRG::Shaders::ShaderCode> meshCode_;   ///< compiled before the device: its SPIR-V decides a feature

    // The ids, and the second pass that reads them.
    std::optional<FRG::Resources::Image>                 ids_;   ///< R32_UINT: which triangle of which object, plus 1
    std::optional<FRG::Resources::Sampler>               idSampler_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> idLayout_;   ///< 0: the ids
    VkDescriptorSet                                      idSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              resolve_;

    // The materials: every texture in one table.
    std::vector<FRG::Resources::Image>                   textures_;
    std::optional<FRG::Resources::Sampler>               textureSampler_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> tableLayout_;   ///< 0: an array of every texture
    std::optional<FRG::Descriptors::DescriptorAllocator> tableSets_;     ///< a pool whose sets may be written while bound
    VkDescriptorSet                                      tableSet_{VK_NULL_HANDLE};
    FRG::Descriptors::BindlessIndexAllocator             slots_{kTableCapacity, 1u};   ///< which place in the table is free
    std::vector<uint32_t>                                materialSlots_;   ///< material k's place in the table

    // The scene: two meshes in one pair of buffers, the objects made of them, and their meshlets.
    std::optional<FRG::Resources::Buffer>                vertices_;
    std::optional<FRG::Resources::Buffer>                indices_;
    std::optional<FRG::Resources::Buffer>                objects_;
    std::optional<FRG::Resources::Buffer>                meshlets_;
    uint32_t                                             meshletCount_{0u};
    glm::mat4                                            viewProjection_{1.f};
    std::optional<FRG::Descriptors::DescriptorSetLayout> sceneLayout_;   ///< 0 vertices, 1 indices, 2 objects, 3 meshlets
    VkDescriptorSet                                      sceneSet_{VK_NULL_HANDLE};

    // The first pass.
    std::optional<FRG::Resources::Image>    depth_;
    FRG::MeshShading::MeshPipelineStages    stages_{};
    std::optional<FRG::Pipelines::Pipeline> first_;
};

} // namespace Apps
