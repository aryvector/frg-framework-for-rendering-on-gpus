//@@ step 13
// Mosaic: a floor of stone tesserae, drawn as a visibility buffer and textured in the second pass from one atlas of
// sixteen stones, compressed to BC1. The first pass writes which triangle covers each pixel; the second rebuilds the
// pixel's place in the triangle, its texture coordinate and that coordinate's two rates from the triangle alone, and
// samples the stone's part of the atlas with them.
#pragma once

#include <Descriptors/DescriptorSetLayout.hpp>
#include <Framework/App.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 14
#include <Resources/Buffer.hpp>
//@@ step 13
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
//@@ step 14

#include <glm/glm.hpp>
//@@ step 13

namespace Apps
{

class Mosaic final : public FRG::Framework::App
{
public:
    Mosaic();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 14

    /// One corner of a tessera, as the first pass's vertex input and the second pass's Corners read it: 16 bytes.
    struct Corner final
    {
        glm::vec3 position;
        uint32_t  stone;   ///< the tessera's stone, 0 to 15: its part of the atlas
    };
//@@ step 13

private:
    FRG::Core::Result<void> MakeDevice();
//@@ step 16
    FRG::Core::Result<void> MakeAtlas();
//@@ step 14
    FRG::Core::Result<void> MakeScene();
//@@ step 13
    FRG::Core::Result<void> MakeIds();
//@@ step 14
    FRG::Core::Result<void> MakeFirstPass();
//@@ step 13
    FRG::Core::Result<void> MakeResolve();
    void RecordFirstPass(VkCommandBuffer cb) const;
//@@ step 16

    // The atlas: sixteen stones in one BC1 image, four by four, and its levels.
    std::optional<FRG::Resources::Image>   atlas_;
    std::optional<FRG::Resources::Sampler> atlasSampler_;
//@@ step 14

    // The floor: every tessera its own four corners, and the camera.
    std::optional<FRG::Resources::Buffer> corners_;
    std::optional<FRG::Resources::Buffer> indices_;
    uint32_t                              indexCount_{0u};
    glm::mat4                             viewProjection_{1.f};
//@@ step 13

    // The ids, and the sets the second pass reads.
    std::optional<FRG::Resources::Image>                 ids_;   ///< R32_UINT: the triangle, plus 1; 0 is the grout
    std::optional<FRG::Resources::Sampler>               idSampler_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
//@@ step 13 until 16
    std::optional<FRG::Descriptors::DescriptorSetLayout> imageLayout_;   ///< 0 the ids
//@@ step 16
    std::optional<FRG::Descriptors::DescriptorSetLayout> imageLayout_;   ///< 0 the ids, 1 the atlas
//@@ step 15
    std::optional<FRG::Descriptors::DescriptorSetLayout> sceneLayout_;   ///< 0 the corners, 1 the indices
//@@ step 13
    VkDescriptorSet                                      imageSet_{VK_NULL_HANDLE};
//@@ step 15
    VkDescriptorSet                                      sceneSet_{VK_NULL_HANDLE};
//@@ step 13

//@@ step 14
    std::optional<FRG::Pipelines::Pipeline> first_;
//@@ step 13
    std::optional<FRG::Pipelines::Pipeline> resolve_;
};

} // namespace Apps
//@@ end
