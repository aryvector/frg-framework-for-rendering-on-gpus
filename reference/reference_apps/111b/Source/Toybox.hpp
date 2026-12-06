// Toybox: a floor of 256 toys in three materials and four shapes, drawn in three batches. Each frame one compute shader
// culls the toys to the camera, and a second sorts the kept ones by material, then shape, and writes one draw command
// for each pair; each material is then one pipeline bound and one multi-draw of its four commands. Bars along the
// bottom show each command's count.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <glm/glm.hpp>

namespace Apps
{

class Toybox final : public FRG::Framework::App
{
public:
    Toybox();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
    FRG::Core::Result<void> Cleanup() override;

    /// One toy, as the shaders read it: 32 bytes.
    struct Toy final
    {
        glm::vec3 centre;
        float     radius;     ///< of its bounding sphere: every shape of the pool fits a sphere of radius 1
        uint32_t  material;   ///< 0 clay, 1 glaze, 2 gilt
        uint32_t  shape;      ///< 0 ball, 1 crate, 2 gem, 3 spike
        float     tint;       ///< 0.85 to 1: how light its material's colour is
        uint32_t  unused;
    };

    /// Where one shape lies in the pool: 16 bytes, as the batching shader reads it.
    struct Shape final
    {
        uint32_t indexCount;
        uint32_t firstIndex;
        int32_t  vertexOffset;
        uint32_t unused;
    };

    /// The culling shader's push constants: the six planes of the camera's volume, 96 bytes.
    struct Frustum final
    {
        std::array<glm::vec4, 6> planes;   ///< xyz a normal pointing in, w a distance
    };

private:
    FRG::Core::Result<void> MakeCamera();
    FRG::Core::Result<void> MakePool();
    FRG::Core::Result<void> MakeToys();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakeCompute();
    FRG::Core::Result<void> CheckDraws();
    FRG::Core::Result<void> MakePipelines();

    uint32_t seed_{111u};   ///< --seed: which toys

    glm::mat4            viewProjection_{1.f};
    Frustum              frustum_{};
    std::array<Shape, 4> shapes_{};
    bool                 batched_{false};   ///< a frame has run: the commands can be read

    std::optional<FRG::Resources::Buffer> vertices_;
    std::optional<FRG::Resources::Buffer> indices_;
    std::optional<FRG::Resources::Buffer> toys_;
    std::optional<FRG::Resources::Buffer> shapeTable_;
    std::optional<FRG::Resources::Buffer> visible_;
    std::optional<FRG::Resources::Buffer> sorted_;
    std::optional<FRG::Resources::Buffer> commands_;
    std::optional<FRG::Resources::Image>  depth_;

    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};

    std::optional<FRG::Pipelines::Pipeline> cull_;
    std::optional<FRG::Pipelines::Pipeline> batch_;
    std::optional<FRG::Pipelines::Pipeline> ground_;
    std::array<std::optional<FRG::Pipelines::Pipeline>, 3> materials_;
    std::optional<FRG::Pipelines::Pipeline> bars_;
};

} // namespace Apps
