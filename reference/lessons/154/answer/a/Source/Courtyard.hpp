//@@ step 8
// Courtyard: one frame of a small courtyard, made by five passes. A raster pass draws the scene into a G-buffer (what
// each pixel sees: its colour, its point, its normal); a compute pass asks a ray query towards the sun at every pixel
// (hard shadows); another sends rays out from every pixel for the light the courtyard bounces (one bounce of global
// illumination, two rays a pixel, noisy); an a-trous filter takes the noise out; the last pass puts it together. The
// barriers between the passes are chosen by a small render graph from what each pass does with each image, and every
// pass is timed on the GPU. Beside the picture: four of the passes' images, and a strip of the times and the barriers.
#pragma once

//@@ step 9
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 10
#include <FrameGraph/RenderGraph.hpp>
//@@ step 8
#include <Framework/App.hpp>
//@@ step 10
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 14
#include <Profiling/Timestamps.hpp>
//@@ step 9
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <Common/Maths.hpp>
//@@ step 8

namespace Apps
{

class Courtyard final : public FRG::Framework::App
{
public:
    Courtyard();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 9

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
//@@ step 13

    /// One a-trous pass's push constants.
    struct FilterPass final
    {
        uint32_t iteration;   ///< 0, 1, 2 ...: which images it reads and writes
        uint32_t gap;         ///< 1 << iteration: how far apart its taps are
    };
//@@ step 14

    /// The strip's push constants: the frame before's times, and this frame's barriers. 48 bytes.
    struct Strip final
    {
        float    share[5];    ///< each pass's time over the frame's
        uint32_t kind[5];     ///< 0 no time yet, 1 a time, 2 no time
        uint32_t barriers;    ///< image barriers the graph recorded this frame
        uint32_t passes;      ///< filter passes: which image holds the result
    };
//@@ step 9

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
//@@ step 8

private:
//@@ step 10
    /// One image a pass uses, and how.
    struct Use final
    {
        Slot                   slot;
        FRG::FrameGraph::Usage usage;
    };

//@@ step 9
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakeImages();
    FRG::Core::Result<void> MakeSets();
//@@ step 10
    FRG::Core::Result<void> MakePipelines();
//@@ step 14
    FRG::Core::Result<void> MakeTimer();
    FRG::Core::Result<void> ReadTimes();
//@@ step 10
    void                    Pass(VkCommandBuffer cb, std::initializer_list<Use> uses);
//@@ step 8

    uint32_t samples_{2u};
    uint32_t passes_{4u};
    uint32_t view_{0u};   ///< the view's side: half the target's width
//@@ step 9

    std::optional<FRG::RayTracing::AccelerationStructure> patches_, scene_;
    std::optional<FRG::Resources::Buffer>                 vertices_, indices_, triangles_, block_;
    uint32_t                                              indexCount_{0u};
    std::array<std::optional<FRG::Resources::Image>, kSlots> images_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
//@@ step 13
    std::optional<FRG::Descriptors::DescriptorSetLayout> pairLayout_;
    std::array<VkDescriptorSet, 3>                       pairs_{};   ///< set 1: bounce to ping, ping to pong, pong to ping
//@@ step 10

    std::array<std::optional<FRG::FrameGraph::Usage>, kSlots> last_;   ///< each image's last use in this frame
    uint32_t                                                  barriers_{0u};
    std::optional<FRG::Pipelines::Pipeline>                   gbuffer_, compose_;
    FRG::Pipelines::DispatchSize                              viewGroups_{}, pictureGroups_{};
//@@ step 11
    std::optional<FRG::Pipelines::Pipeline>                   direct_;
//@@ step 12
    std::optional<FRG::Pipelines::Pipeline>                   bounce_;
//@@ step 13
    std::optional<FRG::Pipelines::Pipeline>                   filter_;
//@@ step 14

    std::optional<FRG::Profiling::GpuTimer> timer_;
    Strip                                   strip_{};
//@@ step 8
};

} // namespace Apps
//@@ end
