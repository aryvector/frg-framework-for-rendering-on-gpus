//@@ step 8
// Rampart: a city behind a wall. The wall is drawn first; a compute shader builds a pyramid of its depth, each level
// the farthest of four texels of the one below; a second tests every building's rectangle against the pyramid; the
// buildings it keeps are drawn, and the ones it culls are drawn as red stripes through the wall.
#pragma once

#include <Framework/App.hpp>
//@@ step 9
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 12
#include <Pipelines/Compute.hpp>
//@@ step 9
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
//@@ step 10
#include <Resources/ImageView.hpp>
#include <Resources/Sampler.hpp>
//@@ step 9

#include <glm/glm.hpp>
//@@ step 8

namespace Apps
{

class Rampart final : public FRG::Framework::App
{
public:
    Rampart();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 12
    FRG::Core::Result<void> Cleanup() override;
//@@ step 9

    /// One box of the scene, as the shaders read it: 48 bytes.
    struct Box final
    {
        glm::vec4 centre;     ///< xyz
        glm::vec4 halfSize;   ///< xyz: half its width, height and depth
        glm::vec4 colour;     ///< rgb as stored; a is 1 for a building, 0 for the wall and the ground
    };

    /// The scene shaders' push constants: 68 bytes.
    struct Draw final
    {
        glm::mat4 viewProjection;
//@@ step 9 until 13
        uint32_t  mode;   ///< 0: every box asked for
//@@ step 13
        uint32_t  mode;   ///< 0: every box asked for; 1: only the kept buildings; 2: only the culled ones, as stripes
//@@ step 9
    };
//@@ step 11

    /// The panel shader's push constant.
    struct Panel final
    {
        float firstLevel;   ///< the level the first of the three panels shows; the others, two and four above
    };
//@@ step 9

private:
    FRG::Core::Result<void> MakeCity();
    FRG::Core::Result<void> MakeDepth();
    FRG::Core::Result<void> MakeCitySet();
    FRG::Core::Result<void> MakeScenePipelines();
//@@ step 10
    FRG::Core::Result<void> MakePyramid();
//@@ step 11
    FRG::Core::Result<void> MakePanel();
//@@ step 12
    FRG::Core::Result<void> MakeCullPass();
//@@ step 9

    // Options.
    float    wall_{5.f};          ///< the wall's height
//@@ step 11
    uint32_t firstLevel_{2u};     ///< the level the first panel shows
//@@ step 9

    glm::mat4 viewProjection_{1.f};
    uint32_t  indexCount_{0u};
//@@ step 12
    bool      tested_{false};     ///< a frame has run: the verdicts can be read
//@@ step 9

    std::optional<FRG::Resources::Buffer> vertices_;
    std::optional<FRG::Resources::Buffer> indices_;
    std::optional<FRG::Resources::Buffer> boxes_;
//@@ step 12
    std::optional<FRG::Resources::Buffer> verdicts_;
//@@ step 9

    std::optional<FRG::Resources::Image>   depth_;
//@@ step 10
    std::optional<FRG::Resources::Image>   pyramid_;
    std::vector<FRG::Resources::ImageView> levelViews_;   ///< one view a level of the pyramid
    std::optional<FRG::Resources::Sampler> sampler_;
//@@ step 9

    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> cityLayout_;
    VkDescriptorSet                                      citySet_{VK_NULL_HANDLE};
//@@ step 10
    std::optional<FRG::Descriptors::DescriptorSetLayout> pyramidLayout_;
    VkDescriptorSet                                      fromDepth_{VK_NULL_HANDLE};    ///< the depth buffer to levels 0 to 3
    VkDescriptorSet                                      fromLevel3_{VK_NULL_HANDLE};   ///< level 3 to levels 4 to 7
//@@ step 9

    std::optional<FRG::Pipelines::Pipeline> scene_;
//@@ step 13
    std::optional<FRG::Pipelines::Pipeline> stripes_;
//@@ step 10
    std::optional<FRG::Pipelines::Pipeline> pyramidPass_;
//@@ step 11
    std::optional<FRG::Pipelines::Pipeline> panel_;
//@@ step 12
    std::optional<FRG::Pipelines::Pipeline> cullPass_;
    FRG::Pipelines::DispatchSize            cullGroups_{};
//@@ step 8
};

} // namespace Apps
//@@ end
