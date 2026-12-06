//@@ step 13
// Painter: five brush strokes, made in one buffer in one frame. A copy puts the strokes' descriptions into the buffer,
// a compute shader turns each into a ribbon of vertices in the same buffer, and a draw reads those vertices as its
// vertex input, painting the strokes one after another onto a cleared canvas. Between the three, two buffer barriers.
#pragma once

#include <Framework/App.hpp>
//@@ step 15
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 14
#include <Resources/Buffer.hpp>

#include <glm/glm.hpp>
//@@ step 13

namespace Apps
{

class Painter final : public FRG::Framework::App
{
public:
    Painter();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 14

    /// One stroke as the compute shader reads it, laid out as its std430 struct: 48 bytes.
    struct Stroke final
    {
        glm::vec2 from;     ///< where the stroke starts, 0 to 1 across and down the canvas
        glm::vec2 to;       ///< where it ends
        glm::vec4 colour;   ///< the paint, as stored numbers
        float     bend;     ///< how far its middle is pushed sideways, in the same units
        float     width;    ///< its half width at the middle
        float     unused[2];
    };

    /// One vertex as the compute shader writes it and the vertex shader reads it: 32 bytes.
    struct Vertex final
    {
        glm::vec2 position;   ///< clip space
        glm::vec2 brush;      ///< along the stroke 0 to 1, across it -1 to 1
        glm::vec4 colour;
    };

private:
    FRG::Core::Result<void> MakeBuffers();
//@@ step 15
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipelines();
//@@ step 14

    // Options.
    uint32_t sections_{48u};
    bool     reverse_{false};

    std::optional<FRG::Resources::Buffer>                strokes_;   ///< host-visible: the copy's source
    std::optional<FRG::Resources::Buffer>                paint_;     ///< the one buffer: strokes, then vertices
//@@ step 15
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              ribbons_;
//@@ step 16
    std::optional<FRG::Pipelines::Pipeline>              brush_;
//@@ step 13
};

} // namespace Apps
//@@ end
