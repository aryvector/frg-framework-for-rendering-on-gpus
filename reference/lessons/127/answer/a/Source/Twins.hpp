//@@ step 8
// Twins: one scene drawn twice in the same frame. One view by a ray tracing pipeline: a ray generation shader, two
// miss shaders, two hit groups and a binding table. The other inline: one compute shader whose ray queries make the
// same decisions by branches. A third shader puts the two views side by side and compares them pixel by pixel; a GPU
// timer times both ways, and a strip under the views shows the last frame's times and whether its views were the same.
#pragma once

#include <Framework/App.hpp>
//@@ step 10
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 12
#include <Pipelines/Compute.hpp>
//@@ step 10
#include <Pipelines/Pipeline.hpp>
//@@ step 14
#include <Profiling/Timestamps.hpp>
//@@ step 9
#include <RayTracing/AsBuild.hpp>
//@@ step 10
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <glm/glm.hpp>
//@@ step 8

namespace Apps
{

class Twins final : public FRG::Framework::App
{
public:
    Twins();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 13

    /// The panel's push constants: 20 bytes, as panel.comp declares them.
    struct Panel final
    {
        float    pipelineShare{0.f};
        float    inlineShare{0.f};
        uint32_t pipelineKind{0u};   ///< 0 no time yet, 1 a time, 2 no time
        uint32_t inlineKind{0u};
        int32_t  lastDiffering{-1};  ///< -1 before there is a count
    };
//@@ step 9

private:
    FRG::Core::Result<void> BuildScene();
//@@ step 10
    FRG::Core::Result<void> MakeResources();
    FRG::Core::Result<void> MakeRayTracingPipeline();
//@@ step 11
    FRG::Core::Result<void> MakeTable();
//@@ step 12
    FRG::Core::Result<void> MakeComputePipelines();
//@@ step 14
    FRG::Core::Result<void> MakeTimer();
//@@ step 13
    FRG::Core::Result<void> ReadLastFrame();
//@@ step 10

    // Option.
    float sunAzimuth_{-75.f};

    glm::vec4 toSun_{0.f};   ///< the direction towards the sun, pushed to both ways
//@@ step 8 until 9

private:
//@@ step 8
    uint32_t view_{0u};   ///< the side of each view: half the target's width
//@@ step 9

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, ball_, scene_;
//@@ step 10
    std::optional<FRG::Resources::Image>                  pipelineView_;
//@@ step 12
    std::optional<FRG::Resources::Image>                  inlineView_;
//@@ step 13
    std::optional<FRG::Resources::Image>                  picture_;
    std::optional<FRG::Resources::Buffer>                 differing_;   ///< the panel's count, read by the CPU
//@@ step 10

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};

    std::optional<FRG::Pipelines::Pipeline> rayTracing_;
//@@ step 12
    std::optional<FRG::Pipelines::Pipeline> inline_;
    FRG::Pipelines::DispatchSize            inlineGroups_{};
//@@ step 13
    std::optional<FRG::Pipelines::Pipeline> panel_;
    FRG::Pipelines::DispatchSize            panelGroups_{};
//@@ step 11

    std::optional<FRG::Resources::Buffer> table_;   ///< the shader binding table
    VkStridedDeviceAddressRegionKHR       raygenRegion_{}, missRegion_{}, hitRegion_{}, callableRegion_{};
//@@ step 14

    std::optional<FRG::Profiling::GpuTimer> timer_;   ///< region 0 the frame, 1 the pipeline's trace, 2 the dispatch
//@@ step 13

    bool  pending_{false};   ///< a frame was submitted whose numbers are not read yet
    Panel shown_;            ///< what the strip shows: the last frame's
//@@ step 8
};

} // namespace Apps
//@@ end
