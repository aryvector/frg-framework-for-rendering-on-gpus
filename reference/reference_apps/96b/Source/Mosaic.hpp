// Mosaic: a floor of stone tesserae, drawn as a visibility buffer and textured in the second pass from one atlas of
// sixteen stones, compressed to BC1. The first pass writes which triangle covers each pixel; the second rebuilds the
// pixel's place in the triangle, its texture coordinate and that coordinate's two rates from the triangle alone, and
// samples the stone's part of the atlas with them.
#pragma once

#include <Descriptors/DescriptorSetLayout.hpp>
#include <Framework/App.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>

#include <glm/glm.hpp>

namespace Apps
{

class Mosaic final : public FRG::Framework::App
{
public:
    Mosaic();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// One corner of a tessera, as the first pass's vertex input and the second pass's Corners read it: 16 bytes.
    struct Corner final
    {
        glm::vec3 position;
        uint32_t  stone;   ///< the tessera's stone, 0 to 15: its part of the atlas
    };

private:
    FRG::Core::Result<void> MakeDevice();
    FRG::Core::Result<void> MakeAtlas();
    FRG::Core::Result<void> MakeScene();
    FRG::Core::Result<void> MakeIds();
    FRG::Core::Result<void> MakeFirstPass();
    FRG::Core::Result<void> MakeResolve();
    void RecordFirstPass(VkCommandBuffer cb) const;

    // The atlas: sixteen stones in one BC1 image, four by four, and its levels.
    std::optional<FRG::Resources::Image>   atlas_;
    std::optional<FRG::Resources::Sampler> atlasSampler_;

    // The floor: every tessera its own four corners, and the camera.
    std::optional<FRG::Resources::Buffer> corners_;
    std::optional<FRG::Resources::Buffer> indices_;
    uint32_t                              indexCount_{0u};
    glm::mat4                             viewProjection_{1.f};

    // The ids, and the sets the second pass reads.
    std::optional<FRG::Resources::Image>                 ids_;   ///< R32_UINT: the triangle, plus 1; 0 is the grout
    std::optional<FRG::Resources::Sampler>               idSampler_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> imageLayout_;   ///< 0 the ids, 1 the atlas
    std::optional<FRG::Descriptors::DescriptorSetLayout> sceneLayout_;   ///< 0 the corners, 1 the indices
    VkDescriptorSet                                      imageSet_{VK_NULL_HANDLE};
    VkDescriptorSet                                      sceneSet_{VK_NULL_HANDLE};

    std::optional<FRG::Pipelines::Pipeline> first_;
    std::optional<FRG::Pipelines::Pipeline> resolve_;
};

} // namespace Apps
