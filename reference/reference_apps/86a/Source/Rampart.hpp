// Rampart: a city behind a wall. The wall is drawn first; a compute shader builds a pyramid of its depth, each level
// the farthest of four texels of the one below; a second tests every building's rectangle against the pyramid; the
// buildings it keeps are drawn, and the ones it culls are drawn as red stripes through the wall.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
#include <Resources/Sampler.hpp>

#include <glm/glm.hpp>

namespace Apps
{

class Rampart final : public FRG::Framework::App
{
public:
    Rampart();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
    FRG::Core::Result<void> Cleanup() override;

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
        uint32_t  mode;   ///< 0: every box asked for; 1: only the kept buildings; 2: only the culled ones, as stripes
    };

    /// The panel shader's push constant.
    struct Panel final
    {
        float firstLevel;   ///< the level the first of the three panels shows; the others, two and four above
    };

private:
    FRG::Core::Result<void> MakeCity();
    FRG::Core::Result<void> MakeDepth();
    FRG::Core::Result<void> MakeCitySet();
    FRG::Core::Result<void> MakeScenePipelines();
    FRG::Core::Result<void> MakePyramid();
    FRG::Core::Result<void> MakePanel();
    FRG::Core::Result<void> MakeCullPass();

    // Options.
    float    wall_{5.f};          ///< the wall's height
    uint32_t firstLevel_{2u};     ///< the level the first panel shows

    glm::mat4 viewProjection_{1.f};
    uint32_t  indexCount_{0u};
    bool      tested_{false};     ///< a frame has run: the verdicts can be read

    std::optional<FRG::Resources::Buffer> vertices_;
    std::optional<FRG::Resources::Buffer> indices_;
    std::optional<FRG::Resources::Buffer> boxes_;
    std::optional<FRG::Resources::Buffer> verdicts_;

    std::optional<FRG::Resources::Image>   depth_;
    std::optional<FRG::Resources::Image>   pyramid_;
    std::vector<FRG::Resources::ImageView> levelViews_;   ///< one view a level of the pyramid
    std::optional<FRG::Resources::Sampler> sampler_;

    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> cityLayout_;
    VkDescriptorSet                                      citySet_{VK_NULL_HANDLE};
    std::optional<FRG::Descriptors::DescriptorSetLayout> pyramidLayout_;
    VkDescriptorSet                                      fromDepth_{VK_NULL_HANDLE};    ///< the depth buffer to levels 0 to 3
    VkDescriptorSet                                      fromLevel3_{VK_NULL_HANDLE};   ///< level 3 to levels 4 to 7

    std::optional<FRG::Pipelines::Pipeline> scene_;
    std::optional<FRG::Pipelines::Pipeline> stripes_;
    std::optional<FRG::Pipelines::Pipeline> pyramidPass_;
    std::optional<FRG::Pipelines::Pipeline> panel_;
    std::optional<FRG::Pipelines::Pipeline> cullPass_;
    FRG::Pipelines::DispatchSize            cullGroups_{};
};

} // namespace Apps
