//@@ step 8
// Carousel: a floor and four balls under 1,024 coloured point lights, seen by a camera that circles the middle a little
// each frame, then stops. Every pixel keeps a reservoir from frame to frame: this frame's candidates are combined with
// what the same surface kept last frame, found by reprojection. Three panels: no reuse, temporal reuse, and how much
// history each pixel holds.
#pragma once

//@@ step 10
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 8
#include <Framework/App.hpp>
//@@ step 10
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
//@@ step 10
#include <Resources/Image.hpp>

#include <Common/Maths.hpp>
//@@ step 8

namespace Apps
{

class Carousel final : public FRG::Framework::App
{
public:
    Carousel();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 9

    static constexpr uint32_t kLights = 1024u;

    /// One point light, as the shader reads it: 32 bytes (std430 starts a vec3 on 16 bytes).
    struct Light final
    {
        float position[3];
        float brightness;     ///< the mean of its intensity's red, green and blue
        float intensity[3];   ///< the light it sends in every direction
        float padding;
    };
//@@ step 10

    /// The shader's uniform block, std140: 224 bytes.
    struct Camera final
    {
        glm::mat4 viewProjection;           ///< this frame's camera: world to clip
        glm::mat4 inverseViewProjection;    ///< clip to world, for the camera's rays
        glm::mat4 previousViewProjection;   ///< last frame's camera: world to clip
        glm::vec4 eye;                      ///< this frame's eye; w unused
        uint32_t  frame;                    ///< this frame's index: which part of the buffers is written
        uint32_t  seed;                     ///< mixed into every pixel's random numbers
        uint32_t  candidates;               ///< fresh candidates a pixel a frame
        uint32_t  hasHistory;               ///< 0 on the first frame: there is no last frame
    };
//@@ step 8

private:
//@@ step 9
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakeBuffers();
//@@ step 10
    FRG::Core::Result<void> MakePipeline();
//@@ step 8

    float    step_{3.0f};
    uint32_t turns_{6u};
    uint32_t candidates_{8u};
    uint32_t seed_{148u};
//@@ step 9

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, ball_, scene_;
//@@ step 10
    std::optional<FRG::Resources::Image>                  picture_;
//@@ step 9 until 10
    std::optional<FRG::Resources::Buffer>                 lights_;
//@@ step 10 until 12
    std::optional<FRG::Resources::Buffer>                 lights_, camera_;
//@@ step 12
    std::optional<FRG::Resources::Buffer>                 lights_, camera_, reservoirs_, depths_;
//@@ step 10

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              shade_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 13
    glm::mat4                                            previousViewProjection_{1.0f};   ///< kept for the next frame
//@@ step 8
};

} // namespace Apps
