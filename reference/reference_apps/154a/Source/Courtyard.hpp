// Courtyard: one frame of a small courtyard, made by five passes. A raster pass draws the scene into a G-buffer (what
// each pixel sees: its colour, its point, its normal); a compute pass asks a ray query towards the sun at every pixel
// (hard shadows); another sends rays out from every pixel for the light the courtyard bounces (one bounce of global
// illumination, two rays a pixel, noisy); an a-trous filter takes the noise out; the last pass puts it together. The
// barriers between the passes are chosen by a small render graph from what each pass does with each image, and every
// pass is timed on the GPU. Beside the picture: four of the passes' images, and a strip of the times and the barriers.
#pragma once

#include <Descriptors/DescriptorSetLayout.hpp>
#include <FrameGraph/RenderGraph.hpp>
#include <Framework/App.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Profiling/Timestamps.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <Common/Maths.hpp>

namespace Apps
{

class Courtyard final : public FRG::Framework::App
{
public:
    Courtyard();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// Every pass's uniform block, std140: 112 bytes.
    struct Scene final
    {
        glm::mat4 viewProjection;   ///< world to clip
        glm::vec4 eye;              ///< the camera's eye; w unused
        glm::vec4 toSun;            ///< the way to the sun, length 1; w unused
        uint32_t  frame;            ///< this frame's index
        uint32_t  samples;          ///< bounce rays a pixel
        uint32_t  view;             ///< the view's side, in pixels
        uint32_t  padding;
    };

    /// One a-trous pass's push constants.
    struct FilterPass final
    {
        uint32_t iteration;   ///< 0, 1, 2 ...: which images it reads and writes
        uint32_t gap;         ///< 1 << iteration: how far apart its taps are
    };

    /// The strip's push constants: the frame before's times, and this frame's barriers. 48 bytes.
    struct Strip final
    {
        float    share[5];    ///< each pass's time over the frame's
        uint32_t kind[5];     ///< 0 no time yet, 1 a time, 2 no time
        uint32_t barriers;    ///< image barriers the graph recorded this frame
        uint32_t passes;      ///< filter passes: which image holds the result
    };

    /// The images the passes share, as the graph names them.
    enum Slot : uint32_t
    {
        Albedo,
        Position,
        Normal,
        Depth,
        Direct,
        Bounce,
        Ping,
        Pong,
        Picture,
        kSlots,
    };

private:
    /// One image a pass uses, and how.
    struct Use final
    {
        Slot                   slot;
        FRG::FrameGraph::Usage usage;
    };

    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakeImages();
    FRG::Core::Result<void> MakeSets();
    FRG::Core::Result<void> MakePipelines();
    FRG::Core::Result<void> MakeTimer();
    FRG::Core::Result<void> ReadTimes();
    void                    Pass(VkCommandBuffer cb, std::initializer_list<Use> uses);

    uint32_t samples_{2u};
    uint32_t passes_{4u};
    uint32_t view_{0u};   ///< the view's side: half the target's width

    std::optional<FRG::RayTracing::AccelerationStructure> patches_, scene_;
    std::optional<FRG::Resources::Buffer>                 vertices_, indices_, triangles_, block_;
    uint32_t                                              indexCount_{0u};
    std::array<std::optional<FRG::Resources::Image>, kSlots> images_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Descriptors::DescriptorSetLayout> pairLayout_;
    std::array<VkDescriptorSet, 3>                       pairs_{};   ///< set 1: bounce to ping, ping to pong, pong to ping

    std::array<std::optional<FRG::FrameGraph::Usage>, kSlots> last_;   ///< each image's last use in this frame
    uint32_t                                                  barriers_{0u};
    std::optional<FRG::Pipelines::Pipeline>                   gbuffer_, compose_;
    FRG::Pipelines::DispatchSize                              viewGroups_{}, pictureGroups_{};
    std::optional<FRG::Pipelines::Pipeline>                   direct_;
    std::optional<FRG::Pipelines::Pipeline>                   bounce_;
    std::optional<FRG::Pipelines::Pipeline>                   filter_;

    std::optional<FRG::Profiling::GpuTimer> timer_;
    Strip                                   strip_{};
};

} // namespace Apps
