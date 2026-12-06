// Denoised: a floor and three balls under a square lamp and a blue sky, path traced with one sample a pixel a frame by
// a camera that circles them. Each pixel's samples are averaged over the frames it has seen the same surface, found
// again by reprojection, with the mean of their squares beside them; then the a-trous filter, guided by depth and normal
// as Lesson 151's, and again guided by the noise each pixel reports too. Five panels: one frame, the average over time,
// the two filtered pictures, and how many frames each pixel's history holds.
#pragma once

#include <Descriptors/DescriptorSetLayout.hpp>
#include <Framework/App.hpp>
#include <PathTracing/Denoiser.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <Common/Maths.hpp>

namespace Apps
{

class Denoised final : public FRG::Framework::App
{
public:
    Denoised();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// The shaders' uniform block, std140: 224 bytes.
    struct Camera final
    {
        glm::mat4 viewProjection;           ///< this frame's camera: world to clip
        glm::mat4 inverseViewProjection;    ///< clip to world, for the camera's rays
        glm::mat4 previousViewProjection;   ///< last frame's camera: world to clip
        glm::vec4 eye;                      ///< this frame's eye; w unused
        uint32_t  frame;                    ///< this frame's index
        uint32_t  seed;                     ///< mixed into every pixel's random numbers
        uint32_t  hasHistory;               ///< 0 on the first frame: there is no last frame
        uint32_t  padding;
    };

    /// One filter pass's push constants: which iteration, the gap between its taps, and which filter.
    struct FilterPass final
    {
        uint32_t iteration;
        uint32_t gap;
        uint32_t byNoise;   ///< 0: Lesson 151's, by depth and normal; 1: by the noise too
    };

private:
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakeImages();
    FRG::Core::Result<void> MakePipelines();

    float    step_{2.0f};
    uint32_t seed_{152u};

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, ball_, scene_;
    std::optional<FRG::Resources::Buffer>                 camera_;
    std::optional<FRG::Resources::Image>                  picture_;

    // The denoiser's images, as Lesson 151's plan counts them, two of each kind a frame keeps (this frame's, last
    // frame's), and two ping-pong pairs the filter's passes take turns with, one for each filter.
    FRG::PathTracing::DenoiserPlan                        plan_{};
    std::array<std::optional<FRG::Resources::Image>, 2>  history_, moments_, length_, depth_, normal_;
    std::optional<FRG::Resources::Image>                  plainPing_, plainPong_, ping_, pong_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::array<VkDescriptorSet, 2>                        set_{VK_NULL_HANDLE, VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              trace_, filter_, show_;
    FRG::Pipelines::DispatchSize                         groups_{};
    glm::mat4                                            previousViewProjection_{1.0f};   ///< kept for the next frame
};

} // namespace Apps
