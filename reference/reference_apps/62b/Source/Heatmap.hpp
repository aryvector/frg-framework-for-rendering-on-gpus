// Heatmap: how full each tile of a field is, counted a subgroup at a time, drawn as diamonds with 4 samples a pixel.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <glm/glm.hpp>

namespace Apps
{

class Heatmap final : public FRG::Framework::App
{
public:
    Heatmap();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// What the fragment shader reads as push constants: the ramp's five stops, in linear light.
    struct Ramp final
    {
        glm::vec4 stops[5];
    };

private:
    FRG::Core::Result<void> MakeImages();
    FRG::Core::Result<void> MakeCounts();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakeCounting();
    FRG::Core::Result<void> MakeDrawing();

    uint32_t seed_{62u};

    VkFormat                                             format_{VK_FORMAT_UNDEFINED};   // the target's, as _SRGB
    VkSampleCountFlagBits                                samples_{VK_SAMPLE_COUNT_1_BIT};
    Ramp                                                 ramp_{};
    std::optional<FRG::Resources::Image>                 samplesImage_;   // 4 samples a pixel, drawn into
    std::optional<FRG::Resources::Image>                 resolved_;       // 1 sample a pixel, copied to the target
    std::optional<FRG::Resources::Buffer>                counts_;         // one count a tile
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              count_;          // the compute pipeline
    std::optional<FRG::Pipelines::Pipeline>              draw_;           // the graphics pipeline
};

} // namespace Apps
