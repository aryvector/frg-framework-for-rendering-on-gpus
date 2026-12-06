// Tiles: a corridor of painted tiles, textured late. The first pass draws no colour: it stores, for every pixel, what
// the texture will need, the texture coordinate, its two rates of change across the screen, and the tile's place in a
// table of textures. A second pass covers the screen once and samples each pixel's texture from what was stored, with
// the stored rates and anisotropic filtering.
#pragma once

#include <Descriptors/BindlessIndex.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Framework/App.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>

#include <glm/glm.hpp>

namespace Apps
{

class Tiles final : public FRG::Framework::App
{
public:
    Tiles();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// One corner of a tile, as scene.vert reads it: 24 bytes.
    struct TileVertex final
    {
        glm::vec3 position;
        glm::vec2 uv;      ///< 0 to 1 across the tile
        uint32_t  place;   ///< its texture's place in the table
    };
    static constexpr uint32_t kTableCapacity = 16u;   ///< the textures the table has room for

private:
    FRG::Core::Result<void> MakeDevice();
    FRG::Core::Result<void> MakeMaterials();
    FRG::Core::Result<uint32_t> AddTexture(uint32_t material);
    FRG::Core::Result<void> MakeScene();
    FRG::Core::Result<void> MakeGBuffer();
    FRG::Core::Result<void> MakeFirstPass();
    FRG::Core::Result<void> MakeResolve();
    void RecordFirstPass(VkCommandBuffer cb) const;

    uint32_t taps_{16u};   ///< --taps: the most samples the resolve takes along a pixel's long side; 1 is none

    // The materials: every texture in one table.
    std::vector<FRG::Resources::Image>                   textures_;
    std::optional<FRG::Resources::Sampler>               textureSampler_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> tableLayout_;   ///< 0: an array of every texture
    std::optional<FRG::Descriptors::DescriptorAllocator> tableSets_;     ///< a pool whose sets may be written while bound
    VkDescriptorSet                                      tableSet_{VK_NULL_HANDLE};
    FRG::Descriptors::BindlessIndexAllocator             slots_{kTableCapacity, 1u};   ///< which place in the table is free
    std::vector<uint32_t>                                materialSlots_;   ///< material k's place in the table

    // The corridor: every tile its own four corners.
    std::optional<FRG::Resources::Buffer> vertices_;
    std::optional<FRG::Resources::Buffer> indices_;
    uint32_t                              indexCount_{0u};
    glm::mat4                             viewProjection_{1.f};

    // The G-buffer: what the first pass stores, and the set the second pass reads it through.
    std::optional<FRG::Resources::Image>                 uvs_;      ///< R32G32_SFLOAT: the texture coordinate
    std::optional<FRG::Resources::Image>                 rates_;    ///< R16G16B16A16_SFLOAT: its rates, along x, then y
    std::optional<FRG::Resources::Image>                 places_;   ///< R32_UINT: the texture's place plus 1; 0 is sky
    std::optional<FRG::Resources::Sampler>               gbufferSampler_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> gbufferLayout_;   ///< 0 uvs, 1 rates, 2 places
    VkDescriptorSet                                      gbufferSet_{VK_NULL_HANDLE};

    std::optional<FRG::Pipelines::Pipeline> first_;
    std::optional<FRG::Pipelines::Pipeline> resolve_;
};

} // namespace Apps
