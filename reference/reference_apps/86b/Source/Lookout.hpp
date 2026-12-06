// Lookout: App A's city, asked of the rasteriser instead of a pyramid. Each building is drawn twice inside occlusion
// queries, once against the wall's depth and once against nothing: the two counts say how much of it is seen. The CPU
// reads them a frame later and colours the building by that share, a heat map; the GPU copies the first count into a
// predicate, and conditional rendering skips the buildings of which nothing is seen.
#pragma once

#include <Framework/App.hpp>
#include <Commands/ConditionalRendering.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Profiling/Queries.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <glm/glm.hpp>

namespace Apps
{

class Lookout final : public FRG::Framework::App
{
public:
    Lookout();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// One box of the scene, as the shaders read it: 48 bytes.
    struct Box final
    {
        glm::vec4 centre;     ///< xyz
        glm::vec4 halfSize;   ///< xyz: half its width, height and depth
        glm::vec4 colour;     ///< rgb as stored
    };

    /// The scene shaders' push constants: 68 bytes.
    struct Draw final
    {
        glm::mat4 viewProjection;
        uint32_t  mode;   ///< 0: the box, lit; 1: stripes
    };

    /// The colour of a building of which the share @p fraction is seen, as stored: from violet through orange to
    /// pale yellow.
    static glm::vec3 Heat(float fraction);

private:
    FRG::Core::Result<void> MakeCity();
    FRG::Core::Result<void> MakeScene();
    FRG::Core::Result<void> MakeQueries();
    FRG::Core::Result<void> MakeTiles();
    FRG::Core::Result<void> MakePredicates();
    FRG::Core::Result<void> ReadQueries(uint64_t frame);

    // Options.
    float    wall_{5.f};         ///< the wall's height
    uint32_t threshold_{1u};     ///< a building with fewer samples seen than this counts as hidden

    glm::mat4        viewProjection_{1.f};
    uint32_t         indexCount_{0u};
    std::vector<Box> boxes_;     ///< the CPU's copy of the boxes: the buildings' colours are worked out here

    std::optional<FRG::Resources::Buffer> vertices_;
    std::optional<FRG::Resources::Buffer> indices_;
    std::optional<FRG::Resources::Buffer> boxBuffer_;
    std::optional<FRG::Resources::Image>  depth_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              scene_;     ///< depth test and write: what is drawn
    std::optional<FRG::Pipelines::Pipeline>              stripes_;   ///< no depth test: through the wall

    std::optional<FRG::Profiling::QueryPool> queries_;   ///< two a building: its samples seen, and all its samples
    std::optional<FRG::Pipelines::Pipeline>  probe_;     ///< depth test, nothing written: counts what the wall leaves
    std::optional<FRG::Pipelines::Pipeline>  count_;     ///< no test, nothing written: counts everything

    std::optional<FRG::Pipelines::Pipeline> tiles_;

    std::optional<FRG::Resources::Buffer>              predicates_;    ///< 32 bits a building
    std::optional<FRG::Commands::ConditionalRendering> conditional_;
};

} // namespace Apps
