//@@ step 15
// Picker: a wall of twelve toys, dice and mirror balls, and one picked pixel. The first pass draws every toy with one
// indirect call into a target of ids: which triangle of which toy. The second pass colours every pixel from its id.
// After each frame the ids are read back, and the id under the picked pixel is what the next frame shows: its
// triangle in white, its toy tinted and rimmed with gold, its number in a row of tiles.
#pragma once

#include <Framework/App.hpp>
//@@ step 16
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 17
#include <Resources/Buffer.hpp>
//@@ step 16
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
//@@ step 17

#include <glm/glm.hpp>
//@@ step 15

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
//@@ step 16
    FRG::Core::Result<void> MakeIds();
    FRG::Core::Result<void> MakeShow();
//@@ step 17
    FRG::Core::Result<void> MakeToys();
    FRG::Core::Result<void> MakeCommands();
//@@ step 18
    FRG::Core::Result<void> MakeFirstPass();
//@@ step 16
    void RecordFirstPass(VkCommandBuffer cb) const;
//@@ step 19
    FRG::Core::Result<void> Pick(uint64_t frame);

    // Options.
    uint32_t pickX_{306u};   ///< the picked pixel
    uint32_t pickY_{258u};
//@@ step 16

    // The ids, and the second pass that reads them.
    std::optional<FRG::Resources::Image>                 ids_;   ///< R32_UINT: which triangle of which toy, plus 1
    std::optional<FRG::Resources::Sampler>               idSampler_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> idLayout_;   ///< 0: the ids
    VkDescriptorSet                                      idSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              show_;
//@@ step 19
    uint32_t                                             picked_{0u};   ///< the id read back after the last frame; 0: nothing
//@@ step 17

    // The toys: where each stands, one pool of two meshes, one command a toy.
    std::optional<FRG::Resources::Buffer>                models_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> toyLayout_;   ///< 0: the toys' matrices
    VkDescriptorSet                                      toySet_{VK_NULL_HANDLE};
    glm::mat4                                            viewProjection_{1.f};
    std::optional<FRG::Resources::Buffer>                vertices_;
    std::optional<FRG::Resources::Buffer>                indices_;
    std::optional<FRG::Resources::Buffer>                commands_;
    uint32_t                                             drawCount_{0u};
//@@ step 18

    // The first pass.
    std::optional<FRG::Pipelines::Pipeline> first_;
//@@ step 15
};

} // namespace Apps
//@@ end
