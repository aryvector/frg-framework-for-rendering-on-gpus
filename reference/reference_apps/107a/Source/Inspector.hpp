// Inspector: a field of shapes culled and turned into draw commands on the GPU, and a check of those commands, on the
// GPU and read back, drawn where a person can read it.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <glm/glm.hpp>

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

    /// The draws, as the shaders' block (std430): the header, eight commands, then the instance list and its room.
    template <uint32_t Room>
    struct Draws final
    {
        uint32_t              commandCount, listSize, objectCount, pad;
        VkDrawIndirectCommand cmd[8];
        uint32_t              instances[Room];
    };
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

private:
    FRG::Core::Result<void> MakeCheck();
    void RecordCheck(VkCommandBuffer cb, VkImage report, VkDescriptorSet set) const;
    void RecordReport(VkCommandBuffer cb, VkImage target, VkImage report, int32_t x) const;
    FRG::Core::Result<void> MakeObjects();
    FRG::Core::Result<void> MakeDraws();
    FRG::Core::Result<void> MakeGenerator();
    FRG::Core::Result<void> MakeLive();
    FRG::Core::Result<void> MakePool();
    FRG::Core::Result<void> MakeShapes();
    FRG::Core::Result<void> ReadBack();

    Mistake mistake_{Mistake::None};

    std::optional<FRG::Resources::Buffer>                card_;         // the test card: eight commands, known wrong
    std::optional<FRG::Resources::Image>                 cardReport_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> checkLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      cardSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              check_;

    std::optional<FRG::Resources::Buffer>                objects_;
    std::optional<FRG::Resources::Buffer>                draws_;        // what the generator writes each frame
    std::optional<FRG::Descriptors::DescriptorSetLayout> sceneLayout_;
    VkDescriptorSet                                      sceneSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              generator_;

    std::optional<FRG::Resources::Image>                 liveReport_;
    VkDescriptorSet                                      liveSet_{VK_NULL_HANDLE};

    std::optional<FRG::Resources::Buffer>                pool_;         // the five meshes' vertices, one after another
    std::optional<FRG::Pipelines::Pipeline>              shapes_;

    std::vector<std::string> problems_;   // what Lesson 93's check said of the draws the frame before left
};

} // namespace Apps
