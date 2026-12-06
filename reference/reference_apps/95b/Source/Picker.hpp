// Picker: a wall of twelve toys, dice and mirror balls, and one picked pixel. The first pass draws every toy with one
// indirect call into a target of ids: which triangle of which toy. The second pass colours every pixel from its id.
// After each frame the ids are read back, and the id under the picked pixel is what the next frame shows: its
// triangle in white, its toy tinted and rimmed with gold, its number in a row of tiles.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>

#include <glm/glm.hpp>

namespace Apps
{

class Picker final : public FRG::Framework::App
{
public:
    Picker();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

private:
    FRG::Core::Result<void> MakeDevice();
    FRG::Core::Result<void> MakeIds();
    FRG::Core::Result<void> MakeShow();
    FRG::Core::Result<void> MakeToys();
    FRG::Core::Result<void> MakeCommands();
    FRG::Core::Result<void> MakeFirstPass();
    void RecordFirstPass(VkCommandBuffer cb) const;
    FRG::Core::Result<void> Pick(uint64_t frame);

    // Options.
    uint32_t pickX_{306u};   ///< the picked pixel
    uint32_t pickY_{258u};

    // The ids, and the second pass that reads them.
    std::optional<FRG::Resources::Image>                 ids_;   ///< R32_UINT: which triangle of which toy, plus 1
    std::optional<FRG::Resources::Sampler>               idSampler_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> idLayout_;   ///< 0: the ids
    VkDescriptorSet                                      idSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              show_;
    uint32_t                                             picked_{0u};   ///< the id read back after the last frame; 0: nothing

    // The toys: where each stands, one pool of two meshes, one command a toy.
    std::optional<FRG::Resources::Buffer>                models_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> toyLayout_;   ///< 0: the toys' matrices
    VkDescriptorSet                                      toySet_{VK_NULL_HANDLE};
    glm::mat4                                            viewProjection_{1.f};
    std::optional<FRG::Resources::Buffer>                vertices_;
    std::optional<FRG::Resources::Buffer>                indices_;
    std::optional<FRG::Resources::Buffer>                commands_;
    uint32_t                                             drawCount_{0u};

    // The first pass.
    std::optional<FRG::Pipelines::Pipeline> first_;
};

} // namespace Apps
