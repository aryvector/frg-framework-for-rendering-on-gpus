//@@ step 7
// Embers: a slow vortex of see-through embers round a stone pillar, put over each other far to near. Each frame one
// compute shader moves every ember, makes its depth into a sort key, and sorts the 256 keys with Lesson 64's wave sort;
// the embers are then drawn in the sorted order, each over what is behind it, and a strip along the bottom shows the
// sorted keys.
#pragma once

#include <Framework/App.hpp>
//@@ step 9
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 8
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <glm/glm.hpp>
//@@ step 7

namespace Apps
{

class Embers final : public FRG::Framework::App
{
public:
    Embers();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 9

    /// One ember, as the sort shader reads it: 32 bytes. It turns about the y axis, `spin` radians a frame.
    struct Ember final
    {
        float     radius;   ///< from the y axis
        float     angle;    ///< at frame 0, from +x towards +z
        float     height;
        float     spin;
        glm::vec3 colour;   ///< as stored, straight (not multiplied by alpha)
        float     size;     ///< the disc's radius
    };

    /// The sort shader's push constants: 32 bytes.
    struct SortPush final
    {
        glm::vec4 depthRow;   ///< row 2 of the view matrix: -dot(depthRow, (p, 1)) is p's distance in front of the eye
        uint32_t  frame;
        uint32_t  unused[3];
    };
//@@ step 8

    /// The drawing shaders' push constants: 128 bytes.
    struct DrawPush final
    {
        glm::mat4 view;
        glm::mat4 projection;
    };
//@@ step 7

private:
//@@ step 8
    FRG::Core::Result<void> MakeScene();
//@@ step 9
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakeSort();
//@@ step 8
    FRG::Core::Result<void> MakePipelines();

//@@ step 9
    uint32_t seed_{111u};   ///< --seed: which vortex

    SortPush sortPush_{};
//@@ step 8
    DrawPush drawPush_{};
    uint32_t stoneIndices_{0u};

    std::optional<FRG::Resources::Buffer> stoneVertices_;
    std::optional<FRG::Resources::Buffer> stoneIndexBuffer_;
//@@ step 9
    std::optional<FRG::Resources::Buffer> embers_;
    std::optional<FRG::Resources::Buffer> now_;
    std::optional<FRG::Resources::Buffer> sorted_;
//@@ step 8
    std::optional<FRG::Resources::Image>  depth_;
//@@ step 9

    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};

    std::optional<FRG::Pipelines::Pipeline> sort_;
//@@ step 8
    std::optional<FRG::Pipelines::Pipeline> stone_;
//@@ step 10
    std::optional<FRG::Pipelines::Pipeline> sparks_;
//@@ step 9
    std::optional<FRG::Pipelines::Pipeline> strip_;
//@@ step 7
};

} // namespace Apps
//@@ end
