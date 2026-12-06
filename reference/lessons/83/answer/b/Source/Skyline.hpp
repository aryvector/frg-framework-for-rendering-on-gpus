//@@ step 15
// Skyline: a city at dusk, every building (and the ground) one command of a single multi-draw indirect call, drawn
// with a depth test into four samples a pixel, resolved onto the target.
#pragma once

#include <Framework/App.hpp>
//@@ step 20
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 17
#include <Resources/Buffer.hpp>
//@@ step 16
#include <Resources/Image.hpp>
//@@ step 17

#include <glm/glm.hpp>
//@@ step 15

namespace Apps
{

class Skyline final : public FRG::Framework::App
{
public:
    Skyline();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 17

    /// One thing drawn, as the vertex shader reads it at set 0, binding 0 (std430): 32 bytes.
    struct Building final
    {
        glm::vec4 place;    ///< x and z of the middle of its foot, its width, its height
        glm::vec4 colour;   ///< its walls' colour, as stored; w is 1 for a building, 0 for the ground
    };
//@@ step 16

private:
    FRG::Core::Result<void> MakeImages();
//@@ step 17
    FRG::Core::Result<void> MakeCity();
//@@ step 18
    FRG::Core::Result<void> MakeCommands();
//@@ step 19
    FRG::Core::Result<void> MakeCamera();
//@@ step 20
    FRG::Core::Result<void> MakePipeline();
//@@ step 17

    uint32_t seed_{83u};
//@@ step 16

    VkSampleCountFlagBits                                samples_{VK_SAMPLE_COUNT_1_BIT};
    std::optional<FRG::Resources::Image>                 colour_;      // four samples a pixel, resolved onto the target
    std::optional<FRG::Resources::Image>                 depth_;       // four samples a pixel, D32_SFLOAT
//@@ step 17
    std::vector<Building>                                city_;        // the ground, then the buildings, row by row
    std::optional<FRG::Resources::Buffer>                vertices_;    // the four meshes, one after another
    std::optional<FRG::Resources::Buffer>                indices_;
    std::optional<FRG::Resources::Buffer>                buildings_;   // city_, for the vertex shader
//@@ step 18
    std::optional<FRG::Resources::Buffer>                commands_;    // one indexed indirect command each, near first
    uint32_t                                             drawCount_{0u};
//@@ step 19
    glm::mat4                                            viewProjection_{1.f};
    VkViewport                                           viewport_{};
//@@ step 20
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
//@@ step 15
};

} // namespace Apps
//@@ end
