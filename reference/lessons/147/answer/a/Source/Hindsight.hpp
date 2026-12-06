//@@ step 8
// Hindsight: a camera slides past three balls on a checkered floor, and every pixel asks where its surface was last
// frame. Pass 1 draws the frame into render targets half the output's size: its colour, its depth, and its motion
// vector, worked out from this frame's camera and last frame's. Pass 2 follows each motion vector back into last frame's
// targets and classes the pixel: valid, disoccluded (last frame saw something nearer there) or off-screen. The output
// shows four panels: the frame, the motion vectors, the history reprojected, and the classes.
#pragma once

//@@ step 9
#include <Common/Maths.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 8
#include <Framework/App.hpp>
//@@ step 9
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
//@@ step 8

namespace Apps
{

class Hindsight final : public FRG::Framework::App
{
public:
    Hindsight();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 9

    /// The shaders' uniform block, std140: 224 bytes.
    struct Camera final
    {
        glm::mat4 viewProjection;           ///< this frame's camera: world to clip
        glm::mat4 inverseViewProjection;    ///< clip to world, for the camera's rays
        glm::mat4 previousViewProjection;   ///< last frame's camera: world to clip
        glm::vec4 eye;                      ///< this frame's eye; w unused
        uint32_t  hasHistory;               ///< 0 on the first frame: there is no last frame
        uint32_t  unused[3];
    };
//@@ step 8

private:
//@@ step 9
    FRG::Core::Result<void> MakeTargets();
    FRG::Core::Result<void> MakeCamera();
    FRG::Core::Result<void> MakePipelines();

//@@ step 8
    float step_{0.3f};   ///< how far the camera slides each frame
//@@ step 9

    VkExtent2D                                          extent_{};   ///< the targets' size: half the output's
    std::array<std::optional<FRG::Resources::Image>, 2> colour_;     ///< this frame's and last frame's
    std::array<std::optional<FRG::Resources::Image>, 2> depth_;      ///< this frame's and last frame's
    std::optional<FRG::Resources::Image>                motion_;
    std::optional<FRG::Resources::Image>                poster_;     ///< the four panels, the output's size

    std::optional<FRG::Resources::Buffer>                camera_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::array<VkDescriptorSet, 2>                       set_{};   ///< one for each frame's parity
    std::optional<FRG::Pipelines::Pipeline>              scene_;
    std::optional<FRG::Pipelines::Pipeline>              reproject_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 11

    glm::mat4 previousViewProjection_{1.0f};   ///< last frame's camera, kept for the next frame
//@@ step 8
};

} // namespace Apps
