//@@ step 14
// Footprints: where a spatiotemporal filter takes each pixel's value from. A floor and two balls under a square lamp,
// one sample a pixel a frame averaged over 8 still frames, with the mean of the samples' brightness and of its square;
// then five a-trous passes guided by depth, normal and the noise each pixel reports, each pass worked from tiles in a
// workgroup's shared memory. Beside the colour the passes carry four sparks, so that the last pass shows each spark's
// footprint; rings drawn with 4 samples a pixel mark how far the filter reaches unguided. Three panels: the average over
// time, the filtered picture, and the footprints.
#pragma once

//@@ step 15
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 14
#include <Framework/App.hpp>
//@@ step 15
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <Common/Maths.hpp>
//@@ step 14

namespace Apps
{

class Footprints final : public FRG::Framework::App
{
public:
    Footprints();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 15

    static constexpr uint32_t kSparks = 4u;

    /// The shaders' uniform block, std140: 224 bytes.
    struct View final
    {
        glm::mat4 viewProjection;          ///< world to clip
        glm::mat4 inverseViewProjection;   ///< clip to world, for the camera's rays
        glm::vec4 eye;                     ///< w unused
        glm::vec4 sparks[kSparks];         ///< each spark's pixel in a panel, in x and y; z and w unused
        uint32_t  frame;                   ///< this frame's index
        uint32_t  seed;                    ///< mixed into every pixel's random numbers
        uint32_t  padding[2];
    };
//@@ step 16

    /// One filter pass's push constants: which iteration, and the gap between its taps.
    struct FilterPass final
    {
        uint32_t iteration;
        uint32_t gap;
    };
//@@ step 14

private:
//@@ step 15
    FRG::Core::Result<void> MakeImages();
    FRG::Core::Result<void> MakePipelines();

//@@ step 14
    uint32_t seed_{152u};
//@@ step 15

    std::optional<FRG::Resources::Buffer> view_;
//@@ step 15 until 16
    std::optional<FRG::Resources::Image>  picture_, mean_, moments_, depth_, normal_;
//@@ step 16 until 17
    std::optional<FRG::Resources::Image>  picture_, mean_, moments_, depth_, normal_, ping_, pong_;
//@@ step 17
    std::optional<FRG::Resources::Image>  picture_, mean_, moments_, depth_, normal_, ping_, pong_, sparkPing_, sparkPong_;
//@@ step 19
    VkSampleCountFlagBits                 samples_{VK_SAMPLE_COUNT_1_BIT};
    std::optional<FRG::Resources::Image>  ringSamples_, rings_;   // 4 samples a pixel, and resolved into 1
//@@ step 15

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
//@@ step 15 until 16
    std::optional<FRG::Pipelines::Pipeline>              scene_, compose_;
//@@ step 16 until 19
    std::optional<FRG::Pipelines::Pipeline>              scene_, filter_, compose_;
//@@ step 19
    std::optional<FRG::Pipelines::Pipeline>              scene_, filter_, ring_, compose_;
//@@ step 15
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 14
};

} // namespace Apps
