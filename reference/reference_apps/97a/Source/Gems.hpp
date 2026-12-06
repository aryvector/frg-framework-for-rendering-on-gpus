// Gems: one tray of faceted gems deferred two ways, side by side, at several samples a pixel. Left, a G-buffer: the
// first pass writes each sample's albedo and normal, 12 bytes. Right, a visibility buffer: the first pass writes which
// triangle, 4 bytes. Above, each lit from what it stored; below, what it stored, and a bar of its bytes a pixel.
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

class Gems final : public FRG::Framework::App
{
public:
    Gems();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// One triangle's surface, as the shaders' Facet reads it (std430): 32 bytes.
    struct Facet final
    {
        glm::vec4 normal;   ///< out of the gem, unit length, in the world; w unused
        glm::vec4 albedo;   ///< the gem's colour; a 1
    };
    /// What both second passes are pushed: 8 bytes.
    struct Counts final
    {
        uint32_t samples;          ///< samples a pixel
        uint32_t bytesPerSample;   ///< the bytes one sample of this pipeline's targets takes
    };

private:
    FRG::Core::Result<void> MakeGems();
    FRG::Core::Result<void> MakeTargets();
    FRG::Core::Result<void> MakeFacetSet();
    FRG::Core::Result<void> MakeFirstPasses();
    void RecordFirstPasses(VkCommandBuffer cb) const;
    FRG::Core::Result<FRG::Pipelines::Pipeline> MakeSecondPass(
        const char* fragment, const FRG::Descriptors::DescriptorSetLayout& layout) const;
    FRG::Core::Result<void> MakeLighting();
    FRG::Core::Result<void> MakeResolve();

    // Options.
    uint32_t wanted_{4u};   ///< samples a pixel asked for
    uint32_t seed_{97u};    ///< how the gems are turned

    // The gems: three corners a triangle, and one Facet a triangle.
    std::optional<FRG::Resources::Buffer> corners_;
    std::optional<FRG::Resources::Buffer> facets_;
    uint32_t                              triangles_{0u};
    glm::mat4                             viewProjection_{1.f};

    // The targets, all one size and one sample count.
    VkExtent2D                           extent_{};
    VkSampleCountFlagBits                samples_{VK_SAMPLE_COUNT_1_BIT};
    std::optional<FRG::Resources::Image> albedo_;   ///< the G-buffer's
    std::optional<FRG::Resources::Image> normal_;   ///< the G-buffer's
    std::optional<FRG::Resources::Image> ids_;      ///< the visibility buffer
    std::optional<FRG::Resources::Image> depth_;    ///< both first passes'
    Counts                               gCounts_{};
    Counts                               vCounts_{};

    // The first passes: the facets' set, and a pipeline for each.
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> facetLayout_;   ///< 0: the facets
    VkDescriptorSet                                      facetSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              gFirst_;        ///< gems.vert, gbuffer.frag
    std::optional<FRG::Pipelines::Pipeline>              vFirst_;        ///< gems.vert, vis.frag

    // The G-buffer's second pass.
    std::optional<FRG::Resources::Sampler>               sampler_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> lightLayout_;   ///< 0: albedo, 1: normal
    VkDescriptorSet                                      lightSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              gLight_;        ///< fullscreen.vert, lighting.frag

    // The visibility buffer's second pass.
    std::optional<FRG::Descriptors::DescriptorSetLayout> resolveLayout_;   ///< 0: ids, 1: the facets
    VkDescriptorSet                                      resolveSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              vResolve_;        ///< fullscreen.vert, resolve.frag
};

} // namespace Apps
