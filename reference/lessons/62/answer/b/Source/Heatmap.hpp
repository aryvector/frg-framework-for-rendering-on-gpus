//@@ step 16
// Heatmap: how full each tile of a field is, counted a subgroup at a time, drawn as diamonds with 4 samples a pixel.
#pragma once

#include <Framework/App.hpp>
//@@ step 18
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 19
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 18
#include <Resources/Buffer.hpp>
//@@ step 17
#include <Resources/Image.hpp>
//@@ step 18

#include <glm/glm.hpp>
//@@ step 16

namespace Apps
{

class Heatmap final : public FRG::Framework::App
{
public:
    Heatmap();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 18

    /// What the fragment shader reads as push constants: the ramp's five stops, in linear light.
    struct Ramp final
    {
        glm::vec4 stops[5];
    };
//@@ step 17

private:
    FRG::Core::Result<void> MakeImages();
//@@ step 18
    FRG::Core::Result<void> MakeCounts();
    FRG::Core::Result<void> MakeSet();
//@@ step 19
    FRG::Core::Result<void> MakeCounting();
//@@ step 21
    FRG::Core::Result<void> MakeDrawing();
//@@ step 19

    uint32_t seed_{62u};
//@@ step 17

    VkFormat                                             format_{VK_FORMAT_UNDEFINED};   // the target's, as _SRGB
    VkSampleCountFlagBits                                samples_{VK_SAMPLE_COUNT_1_BIT};
//@@ step 18
    Ramp                                                 ramp_{};
//@@ step 17
    std::optional<FRG::Resources::Image>                 samplesImage_;   // 4 samples a pixel, drawn into
    std::optional<FRG::Resources::Image>                 resolved_;       // 1 sample a pixel, copied to the target
//@@ step 18
    std::optional<FRG::Resources::Buffer>                counts_;         // one count a tile
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
//@@ step 19
    std::optional<FRG::Pipelines::Pipeline>              count_;          // the compute pipeline
//@@ step 21
    std::optional<FRG::Pipelines::Pipeline>              draw_;           // the graphics pipeline
//@@ step 16
};

} // namespace Apps
//@@ end
