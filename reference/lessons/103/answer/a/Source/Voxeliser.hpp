//@@ step 7
// Voxeliser: three thin wires laid on a grid of 64 x 64 cells; every cell a wire touches is counted, wire by wire, with
// atomic adds into a storage image, by the rasterizer's conservative mode or, where the GPU lacks it, by an emulation.
#pragma once

#include <Framework/App.hpp>
//@@ step 9
#include <Common/Maths.hpp>
//@@ step 10
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <Resources/Buffer.hpp>
//@@ step 10
#include <Resources/Image.hpp>
//@@ step 7

namespace Apps
{

class Voxeliser final : public FRG::Framework::App
{
public:
    Voxeliser();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 9

    /// One wire as a triangle strip: its centre line widened to a ribbon 0.3 of a cell wide, the README's code.
    static std::vector<glm::vec2> MakeWire(const std::vector<glm::dvec2>& centre, bool rightFirst);
    /// The three wires' strips, in order: red, green, blue.
    static std::array<std::vector<glm::vec2>, 3> MakeWires();
//@@ step 7

    /// --conservative: the GPU's own mode when it has it, or the emulation always.
    enum class Mode
    {
        Auto,
        Emulate
    };

private:
//@@ step 9
    /// Where one wire is: its points in the vertex buffer, its triangles in the triangle buffer.
    struct WireRange
    {
        uint32_t firstPoint{0u};
        uint32_t pointCount{0u};
        uint32_t firstTriangle{0u};
        uint32_t triangleCount{0u};
    };

//@@ step 7
    FRG::Core::Result<void> MakeDevice();
//@@ step 9
    FRG::Core::Result<void> MakeWireBuffers();
//@@ step 10
    FRG::Core::Result<void> MakeCells();
    FRG::Core::Result<void> MakeCellsPipeline();
//@@ step 11
    FRG::Core::Result<void> MakeShowPipeline();
//@@ step 12
    FRG::Core::Result<void> MakeWirePipeline();
//@@ step 7

    Mode                                                 mode_{Mode::Auto};
    bool                                                 gpuConservative_{false};   ///< the GPU's own mode, or the emulation
//@@ step 9
    std::array<WireRange, 3>                             wires_{};
    std::optional<FRG::Resources::Buffer>                points_;      ///< every wire's strip, a vertex buffer
    std::optional<FRG::Resources::Buffer>                triangles_;   ///< every wire's triangles, three corners each
//@@ step 10
    std::optional<FRG::Resources::Image>                 cells_;       ///< 64 x 64 R32_UINT: a byte a wire, its count
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              cellsPipeline_;
//@@ step 11
    std::optional<FRG::Pipelines::Pipeline>              showPipeline_;
//@@ step 12
    std::optional<FRG::Pipelines::Pipeline>              wirePipeline_;
//@@ step 7
};

} // namespace Apps
//@@ end
