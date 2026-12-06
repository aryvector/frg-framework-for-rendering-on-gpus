//@@ step 12
// Meadow: a path between two hedges of grass, running to the horizon, at four samples a pixel. The left hedge is a
// cut-out: a fragment whose alpha is below 0.5 is discarded. The right hedge is drawn with alpha to coverage: the alpha
// says how many samples the fragment keeps. One pipeline draws both; alpha to coverage is its dynamic state, switched
// off for the left hedge and on for the right. The grass is a mipmapped texture, so the far end of each hedge reads
// small levels, whose alpha is the mean of the blades and the gaps.
#pragma once

//@@ step 13
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 12
#include <Framework/App.hpp>
//@@ step 15
#include <Pipelines/DynamicState.hpp>
//@@ step 12
#include <Pipelines/Pipeline.hpp>
//@@ step 13
#include <Resources/Buffer.hpp>
//@@ step 12
#include <Resources/Image.hpp>
//@@ step 13
#include <Resources/Sampler.hpp>

#include <glm/glm.hpp>
//@@ step 12

namespace Apps
{

class Meadow final : public FRG::Framework::App
{
public:
    Meadow();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 13

    /// One corner of a hedge, as the vertex shader reads it: 20 bytes.
    struct Corner final
    {
        glm::vec3 position;   ///< in the world
        glm::vec2 uv;         ///< u one tile of the grass a unit along the path; v 0 at the top, 1 at the ground
    };
//@@ step 12

private:
    FRG::Core::Result<void> MakeSamples();
    FRG::Core::Result<void> MakeBackdrop();
//@@ step 13
    FRG::Core::Result<void> MakeGrass();
    FRG::Core::Result<void> MakeHedges();
//@@ step 13 until 15
    void DrawHedge(VkCommandBuffer cb, uint32_t first) const;
//@@ step 15
    FRG::Core::Result<void> DrawHedge(VkCommandBuffer cb, FRG::Pipelines::DynamicStateTracker& tracker, uint32_t first,
                                      bool cutout) const;

//@@ step 13
    // Options.
    uint32_t seed_{105u};   ///< how the blades stand and lean

//@@ step 12
    // The multisampled images, four samples a pixel: the colour, resolved into the target, and the depth.
    VkSampleCountFlagBits                samples_{VK_SAMPLE_COUNT_1_BIT};
    std::optional<FRG::Resources::Image> colour_;
    std::optional<FRG::Resources::Image> depth_;
//@@ step 13

    // The grass: a texture with its levels, its sampler, and the set that holds them.
    std::optional<FRG::Resources::Image>                 grass_;
    std::optional<FRG::Resources::Sampler>               sampler_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> layout_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};

    // The hedges: six corners each, the left one's first, and the camera.
    std::optional<FRG::Resources::Buffer> corners_;
    glm::mat4                             viewProjection_{1.f};
//@@ step 12

    std::optional<FRG::Pipelines::Pipeline> backdrop_;   ///< fullscreen.vert, backdrop.frag
//@@ step 13
    std::optional<FRG::Pipelines::Pipeline> hedges_;     ///< hedge.vert, hedge.frag
//@@ step 12
};

} // namespace Apps
//@@ end
