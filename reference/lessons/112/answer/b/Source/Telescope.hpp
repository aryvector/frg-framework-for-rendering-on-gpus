//@@ step 12
// Telescope: stars kept by a telescope's view and drawn by commands made on the GPU, and an audit of what those draws
// did, from a pipeline statistics query, against what the CPU says they should do.
#pragma once

#include <Framework/App.hpp>
//@@ step 13
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 15
#include <Profiling/Queries.hpp>
//@@ step 13
#include <Resources/Buffer.hpp>

#include <glm/glm.hpp>
//@@ step 12

namespace Apps
{

class Telescope final : public FRG::Framework::App
{
public:
    Telescope();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 13

    static constexpr uint32_t kStars  = 192u;   // a 16 x 12 grid of the sky
    static constexpr uint32_t kMeshes = 4u;     // stars of 4, 5, 6 and 8 points: one command each

    /// One star, as the shaders' struct (std430): 16 bytes.
    struct Star final
    {
        glm::vec2 centre;   ///< in the sky's pixels
        float     radius;
        uint32_t  mesh;
    };
    /// The draws, as the shaders' block (std430): the list's size and padding, four commands, the instance list.
    struct Draws final
    {
        uint32_t              listSize, pad0, pad1, pad2;
        VkDrawIndirectCommand commands[kMeshes];
        uint32_t              instances[kStars];
    };
    /// What the generator and the sky are pushed: the telescope's view, and whether to plant the fault. 16 bytes.
    struct View final
    {
        glm::vec2 centre;
        float     radius;
        uint32_t  plant;
    };
//@@ step 12

private:
//@@ step 13
    FRG::Core::Result<void> MakeStars();
    FRG::Core::Result<void> MakeGenerator();
//@@ step 14
    FRG::Core::Result<void> MakePictures();
//@@ step 15
    FRG::Core::Result<void> MakeQueries();
    FRG::Core::Result<void> ReadStatistics();
//@@ step 16
    void RecordPanel(VkCommandBuffer cb) const;
//@@ step 13

    std::vector<Star>                    stars_;
//@@ step 16
    std::array<uint64_t, 3>              expected_{};    // the three statistics the CPU says the sky's draws should give
//@@ step 15
    std::optional<std::vector<uint64_t>> measured_[2];   // the sky's, the planted pass's: the frame before's
    std::string                          said_;
//@@ step 13

    std::optional<FRG::Resources::Buffer>                starBuffer_;
    std::optional<FRG::Resources::Buffer>                draws_[2];   // the sky's draws, the planted pass's
//@@ step 14
    std::optional<FRG::Resources::Buffer>                pool_;       // the four meshes' vertices
//@@ step 13
    std::optional<FRG::Descriptors::DescriptorSetLayout> layout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      drawSets_[2]{};   // binding 1: the sky's draws, the planted pass's
    std::optional<FRG::Pipelines::Pipeline>              generator_;
//@@ step 14
    std::optional<FRG::Pipelines::Pipeline>              sky_;
    std::optional<FRG::Pipelines::Pipeline>              starsPipeline_;
//@@ step 15
    std::optional<FRG::Profiling::QueryPool>             queries_;
//@@ step 12
};

} // namespace Apps
//@@ end
