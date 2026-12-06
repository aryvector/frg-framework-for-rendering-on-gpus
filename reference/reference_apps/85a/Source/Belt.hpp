// Belt: an asteroid belt round a planet, culled to the camera on the GPU. A compute shader tests every rock's bounding
// sphere against the planes of the camera's volume and writes a draw command for each rock it keeps; one
// vkCmdDrawIndexedIndirectCount draws as many as it counted, and a bar along the bottom shows the count.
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

class Belt final : public FRG::Framework::App
{
public:
    Belt();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
    FRG::Core::Result<void> Cleanup() override;

    /// One rock (or the planet), as the shaders read it: 32 bytes.
    struct Rock final
    {
        glm::vec3 centre;
        float     radius;   ///< of its bounding sphere: every mesh of the pool fits a sphere of radius 1
        glm::vec3 colour;   ///< as stored
        uint32_t  shape;    ///< which mesh of the pool: 0 boulder, 1 block, 2 shard, 3 the planet
    };

    /// Where one mesh lies in the pool: 16 bytes, as the culling shader reads it.
    struct Shape final
    {
        uint32_t indexCount;
        uint32_t firstIndex;
        int32_t  vertexOffset;
        uint32_t unused;
    };

    /// The culling shader's push constants: the planes a rock is tested against, 80 bytes.
    struct Frustum final
    {
        std::array<glm::vec4, 5> planes;   ///< left, right, top, bottom, far: xyz a normal pointing in, w a distance
    };

private:
    FRG::Core::Result<void> MakePool();
    FRG::Core::Result<void> MakeRocks();
    FRG::Core::Result<void> MakeDepth();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakeScene();
    FRG::Core::Result<void> MakeCull();
    FRG::Core::Result<void> MakeTally();

    uint32_t seed_{85u};   ///< --seed: which belt

    glm::mat4            viewProjection_{1.f};
    Frustum              frustum_{};
    std::array<Shape, 4> shapes_{};
    bool                 culled_{false};   ///< a frame has run: the count can be read

    std::optional<FRG::Resources::Buffer> vertices_;
    std::optional<FRG::Resources::Buffer> indices_;
    std::optional<FRG::Resources::Buffer> rocks_;
    std::optional<FRG::Resources::Buffer> shapeTable_;
    std::optional<FRG::Resources::Buffer> commands_;
    std::optional<FRG::Resources::Buffer> count_;
    std::optional<FRG::Resources::Image>  depth_;

    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};

    std::optional<FRG::Pipelines::Pipeline> scene_;
    std::optional<FRG::Pipelines::Pipeline> cull_;
    FRG::Pipelines::DispatchSize            groups_{};
    std::optional<FRG::Pipelines::Pipeline> tally_;
};

} // namespace Apps
