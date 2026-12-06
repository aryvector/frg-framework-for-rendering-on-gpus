//@@ step 7
// Inspector: a field of shapes culled and turned into draw commands on the GPU, and a check of those commands, on the
// GPU and read back, drawn where a person can read it.
#pragma once

#include <Framework/App.hpp>
//@@ step 8
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
//@@ step 9

#include <glm/glm.hpp>
//@@ step 7

namespace Apps
{

class Inspector final : public FRG::Framework::App
{
public:
    Inspector();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// What --mistake asks the generator to get wrong.
    enum class Mistake : uint32_t { None, Count, Late };
//@@ step 8

    /// The draws, as the shaders' block (std430): the header, eight commands, then the instance list and its room.
    template <uint32_t Room>
    struct Draws final
    {
        uint32_t              commandCount, listSize, objectCount, pad;
        VkDrawIndirectCommand cmd[8];
        uint32_t              instances[Room];
    };
//@@ step 9
    /// One object, as the shaders' struct (std430): 16 bytes.
    struct Object final
    {
        glm::vec2 centre;   ///< in the field's pixels
        float     radius;   ///< of its bounds, a circle
        uint32_t  mesh;
    };
    /// What the generator is pushed: 20 bytes.
    struct Region final
    {
        glm::vec2 lo, hi;    ///< the window's corners, in the field's pixels
        uint32_t  mistake;
    };
//@@ step 7

private:
//@@ step 8
    FRG::Core::Result<void> MakeCheck();
    void RecordCheck(VkCommandBuffer cb, VkImage report, VkDescriptorSet set) const;
    void RecordReport(VkCommandBuffer cb, VkImage target, VkImage report, int32_t x) const;
//@@ step 9
    FRG::Core::Result<void> MakeObjects();
    FRG::Core::Result<void> MakeDraws();
    FRG::Core::Result<void> MakeGenerator();
//@@ step 10
    FRG::Core::Result<void> MakeLive();
//@@ step 11
    FRG::Core::Result<void> MakePool();
    FRG::Core::Result<void> MakeShapes();
//@@ step 12
    FRG::Core::Result<void> ReadBack();
//@@ step 8

//@@ step 7
    Mistake mistake_{Mistake::None};
//@@ step 8

    std::optional<FRG::Resources::Buffer>                card_;         // the test card: eight commands, known wrong
    std::optional<FRG::Resources::Image>                 cardReport_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> checkLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      cardSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              check_;
//@@ step 9

    std::optional<FRG::Resources::Buffer>                objects_;
    std::optional<FRG::Resources::Buffer>                draws_;        // what the generator writes each frame
    std::optional<FRG::Descriptors::DescriptorSetLayout> sceneLayout_;
    VkDescriptorSet                                      sceneSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              generator_;
//@@ step 10

    std::optional<FRG::Resources::Image>                 liveReport_;
    VkDescriptorSet                                      liveSet_{VK_NULL_HANDLE};
//@@ step 11

    std::optional<FRG::Resources::Buffer>                pool_;         // the five meshes' vertices, one after another
    std::optional<FRG::Pipelines::Pipeline>              shapes_;
//@@ step 12

    std::vector<std::string> problems_;   // what Lesson 93's check said of the draws the frame before left
//@@ step 7
};

} // namespace Apps
//@@ end
