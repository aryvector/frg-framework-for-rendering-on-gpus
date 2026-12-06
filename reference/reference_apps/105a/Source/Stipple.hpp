// Stipple: three panes of coloured glass over a checkered backdrop, drawn twice at four samples a pixel. Above, blended,
// sorted far to near. Below, stippled: each pane keeps some of every pixel's samples, chosen by a sample mask, and the
// depth test orders them, so they are drawn in any order. The four samples are resolved into the target.
#pragma once

#include <Framework/App.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Image.hpp>

#include <glm/glm.hpp>

namespace Apps
{

class Stipple final : public FRG::Framework::App
{
public:
    Stipple();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// What a pane's draw is pushed, as the shaders' push block reads it: 40 bytes.
    struct Pane final
    {
        glm::vec2 centre;   ///< in clip space
        glm::vec2 radius;   ///< in clip space: x and y, since a half is twice as wide as it is tall
        glm::vec4 colour;   ///< rgb, and the pane's alpha
        float     depth;    ///< 0 near, 1 far
        uint32_t  first;    ///< the sample the pane's mask starts from
    };

private:
    FRG::Core::Result<void> MakeSamples();
    FRG::Core::Result<void> MakeBackdrop();
    FRG::Core::Result<void> MakeBlended();
    FRG::Core::Result<void> MakeStippled();
    void DrawPanes(VkCommandBuffer cb, const FRG::Pipelines::Pipeline& pipeline, uint32_t top, bool farFirst) const;

    // The multisampled images, both four samples a pixel: the colour, resolved into the target, and the depth.
    VkSampleCountFlagBits                samples_{VK_SAMPLE_COUNT_1_BIT};
    std::optional<FRG::Resources::Image> colour_;
    std::optional<FRG::Resources::Image> depth_;

    std::optional<FRG::Pipelines::Pipeline> backdrop_;   ///< fullscreen.vert, backdrop.frag
    std::optional<FRG::Pipelines::Pipeline> blended_;    ///< pane.vert, blend.frag
    std::optional<FRG::Pipelines::Pipeline> stippled_;   ///< pane.vert, stipple.frag
};

} // namespace Apps
