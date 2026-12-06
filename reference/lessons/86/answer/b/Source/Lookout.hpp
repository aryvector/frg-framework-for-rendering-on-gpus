//@@ step 14
// Lookout: App A's city, asked of the rasteriser instead of a pyramid. Each building is drawn twice inside occlusion
// queries, once against the wall's depth and once against nothing: the two counts say how much of it is seen. The CPU
// reads them a frame later and colours the building by that share, a heat map; the GPU copies the first count into a
// predicate, and conditional rendering skips the buildings of which nothing is seen.
#pragma once

#include <Framework/App.hpp>
//@@ step 18
#include <Commands/ConditionalRendering.hpp>
//@@ step 15
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 16
#include <Profiling/Queries.hpp>
//@@ step 15
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <glm/glm.hpp>
//@@ step 14

namespace Apps
{

class Lookout final : public FRG::Framework::App
{
public:
    Lookout();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 15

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
//@@ step 15 until 18
        uint32_t  mode;   ///< 0: the box, lit
//@@ step 18
        uint32_t  mode;   ///< 0: the box, lit; 1: stripes
//@@ step 15
    };
//@@ step 16

    /// The colour of a building of which the share @p fraction is seen, as stored: from violet through orange to
    /// pale yellow.
    static glm::vec3 Heat(float fraction);
//@@ step 15

private:
    FRG::Core::Result<void> MakeCity();
    FRG::Core::Result<void> MakeScene();
//@@ step 16
    FRG::Core::Result<void> MakeQueries();
//@@ step 17
    FRG::Core::Result<void> MakeTiles();
//@@ step 18
    FRG::Core::Result<void> MakePredicates();
//@@ step 16
    FRG::Core::Result<void> ReadQueries(uint64_t frame);
//@@ step 15

    // Options.
    float    wall_{5.f};         ///< the wall's height
//@@ step 16
    uint32_t threshold_{1u};     ///< a building with fewer samples seen than this counts as hidden
//@@ step 15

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
//@@ step 18
    std::optional<FRG::Pipelines::Pipeline>              stripes_;   ///< no depth test: through the wall
//@@ step 16

    std::optional<FRG::Profiling::QueryPool> queries_;   ///< two a building: its samples seen, and all its samples
    std::optional<FRG::Pipelines::Pipeline>  probe_;     ///< depth test, nothing written: counts what the wall leaves
    std::optional<FRG::Pipelines::Pipeline>  count_;     ///< no test, nothing written: counts everything
//@@ step 17

    std::optional<FRG::Pipelines::Pipeline> tiles_;
//@@ step 18

    std::optional<FRG::Resources::Buffer>              predicates_;    ///< 32 bits a building
    std::optional<FRG::Commands::ConditionalRendering> conditional_;
//@@ step 14
};

} // namespace Apps
//@@ end
