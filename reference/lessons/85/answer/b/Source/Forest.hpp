//@@ step 15
// Forest: 512 trees, culled to the camera on the GPU, with a map of the cull in the corner: every tree from above, in
// its own colours if the culling kept it, grey if it did not. Every surface picks its material by a slot number from
// one table, the seasons change the table, and depth is reversed: 1 at the near plane, 0 at the far one.
#pragma once

#include <Framework/App.hpp>
//@@ step 17
#include <Descriptors/BindlessIndex.hpp>
//@@ step 16
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 18
#include <Pipelines/Compute.hpp>
//@@ step 16
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <glm/glm.hpp>
//@@ step 15

namespace Apps
{

class Forest final : public FRG::Framework::App
{
public:
    Forest();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 18
    FRG::Core::Result<void> Cleanup() override;
//@@ step 16

    /// One tree, as the shaders read it: 32 bytes. Object 512 is the land: a tree of height and spread 1 at the origin.
    struct Tree final
    {
        glm::vec3 foot;
        float     height;
        float     spread;    ///< how wide for its height: the mesh's x and z are scaled by height * spread
        uint32_t  species;   ///< 0 pine, 1 birch, 2 maple
        uint32_t  unused[2];
    };
//@@ step 17

    /// One row of the table of materials: 32 bytes. A surface's colour runs from low to high.
    struct Material final
    {
        glm::vec4 low;
        glm::vec4 high;
    };

    /// What reads the table: the index into Draw::slots.
    enum Use : uint32_t { Bark, Pine, Birch, Maple, Ground, RockFace, Snow, Culled, UseCount };
//@@ step 16

//@@ step 16 until 17
    /// The land shaders' push constants: 64 bytes.
//@@ step 17 until 19
    /// The land shaders' push constants: 96 bytes.
//@@ step 19
    /// The land shaders' push constants: 112 bytes.
//@@ step 16
    struct Draw final
    {
        glm::mat4                      viewProjection;
//@@ step 17
        std::array<uint32_t, UseCount> slots;   ///< which row of the table each use reads now
//@@ step 19
        float                          dot;     ///< above 0: every tree a dot of this radius, in flat colours (the map)
        uint32_t                       grey;    ///< 1: every tree in the culled material
        uint32_t                       wedge;   ///< 1: what the camera's planes leave out is drawn darker
        uint32_t                       unused;
//@@ step 16
    };

private:
    FRG::Core::Result<void> MakePool();
    FRG::Core::Result<void> MakeTrees();
    FRG::Core::Result<void> MakeDepth();
//@@ step 17
    FRG::Core::Result<void> MakeMaterials();
//@@ step 16
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakeLand();
//@@ step 18
    FRG::Core::Result<void> MakeCull();
//@@ step 17
    FRG::Core::Result<uint32_t> AddMaterial(uint32_t low, uint32_t high);
    FRG::Core::Result<void> TurnSeason(uint32_t season);
//@@ step 16

    uint32_t seed_{85u};   ///< --seed: which forest

    glm::mat4 camera_{1.f};     ///< the camera among the trees: depth reversed
//@@ step 19
    glm::mat4 overhead_{1.f};   ///< the map's: straight down
//@@ step 16
    uint32_t  treeIndices_{0u}, landIndices_{0u}, landFirstIndex_{0u};
    int32_t   landVertexOffset_{0};
//@@ step 18
    bool      culled_{false};   ///< a frame has run: the count can be read
//@@ step 17

    FRG::Descriptors::BindlessIndexAllocator slots_;      ///< which rows of the table are free, in use, or waiting
    std::array<uint32_t, UseCount>           slotOf_{};   ///< each use's row now
    uint32_t                                 season_{0u}; ///< the season the table is ready for
//@@ step 16

    std::optional<FRG::Resources::Buffer> vertices_;
    std::optional<FRG::Resources::Buffer> indices_;
    std::optional<FRG::Resources::Buffer> trees_;
//@@ step 17
    std::optional<FRG::Resources::Buffer> materials_;
//@@ step 18
    std::optional<FRG::Resources::Buffer> frustum_;
    std::optional<FRG::Resources::Buffer> commands_;
    std::optional<FRG::Resources::Buffer> count_;
//@@ step 16
    std::optional<FRG::Resources::Image>  depth_;

    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};

    std::optional<FRG::Pipelines::Pipeline> land_;
//@@ step 18
    std::optional<FRG::Pipelines::Pipeline> cull_;
    FRG::Pipelines::DispatchSize            groups_{};
//@@ step 15
};

} // namespace Apps
//@@ end
