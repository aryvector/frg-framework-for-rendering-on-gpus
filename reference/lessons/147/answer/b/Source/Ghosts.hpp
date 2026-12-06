//@@ step 14
// Ghosts: the same balls, floor and wall, lit by a soft sun and the sky, one random sample a pixel each frame, and a
// camera that slides past them. Three panels average the samples three ways: as Lesson 138's accumulation does, which
// starts over whenever the camera moves; reprojected through the motion vectors with no test, which keeps the history
// of whatever was in front, a ghost; and reprojected with the depth test, which throws that history away.
#pragma once

//@@ step 15
#include <Common/Maths.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 14
#include <Framework/App.hpp>
//@@ step 16
#include <PathTracing/Accumulation.hpp>
//@@ step 15
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
//@@ step 14

namespace Apps
{

class Ghosts final : public FRG::Framework::App
{
public:
    Ghosts();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 15

    /// The shader's uniform block, std140: 224 bytes.
    struct Camera final
    {
        glm::mat4 viewProjection;           ///< this frame's camera: world to clip
        glm::mat4 inverseViewProjection;    ///< clip to world, for the camera's rays
        glm::mat4 previousViewProjection;   ///< last frame's camera: world to clip
        glm::vec4 eye;                      ///< this frame's eye; w unused
        uint32_t  frame;                    ///< mixed into every pixel's random numbers
        uint32_t  seed;                     ///< likewise
        uint32_t  hasHistory;               ///< 0 on the first frame: there is no last frame
        float     stillWeight;              ///< the left panel's weight: Lesson 138's NextAccumulationFrame
    };
//@@ step 14

private:
//@@ step 15
    FRG::Core::Result<void> MakeImages();
    FRG::Core::Result<void> MakeCamera();
    FRG::Core::Result<void> MakePipeline();

//@@ step 14
    float    step_{0.05f};   ///< how far the camera slides each frame
    uint32_t seed_{147u};
//@@ step 15

    std::array<std::optional<FRG::Resources::Image>, 2> depth_;    ///< this frame's and last frame's, one panel's size
    std::array<std::optional<FRG::Resources::Image>, 2> average_;  ///< this frame's and last frame's, all three panels
    std::optional<FRG::Resources::Image>                picture_;

    std::optional<FRG::Resources::Buffer>                camera_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::array<VkDescriptorSet, 2>                       set_{};   ///< one for each frame's parity
    std::optional<FRG::Pipelines::Pipeline>              accumulate_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 16

    FRG::PathTracing::AccumulationState still_{};   ///< Lesson 138's accumulation, for the left panel
//@@ step 17
    glm::mat4 previousViewProjection_{1.0f};        ///< last frame's camera, kept for the next frame
//@@ step 14
};

} // namespace Apps
