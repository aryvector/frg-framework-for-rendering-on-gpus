// Meadow: a field of 81 920 plots of grass in the wind. One task workgroup a plot decides whether the plot is in the
// view and how much detail it is worth at its distance; mesh workgroups then make every blade, 16 each, from nothing
// but the plot's number; the wind comes from a uniform buffer written every frame. A map in the corner shows each
// plot's level of detail.
#pragma once

#include <Descriptors/DescriptorSetLayout.hpp>
#include <Framework/App.hpp>
#include <MeshShading/MeshPipeline.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Shaders/ShaderModule.hpp>

#include <glm/glm.hpp>

namespace Apps
{

class Meadow final : public FRG::Framework::App
{
public:
    Meadow();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// The uniform block the task and the mesh shader read, laid out as std140 lays it out: 96 bytes.
    struct Scene final
    {
        glm::mat4 viewProjection;   ///< the world to clip space
        glm::vec4 eye;              ///< where the camera is; w is not used
        glm::vec2 windDirection;    ///< the way the wind blows over the ground (x, z), of length 1
        float     windStrength;     ///< 0: still air; 1: the default breeze
        float     time;             ///< seconds since frame 0
    };

private:
    FRG::Core::Result<void> MakeDevice();
    FRG::Core::Result<void> MakeScene();
    FRG::Core::Result<void> LoadShaders();
    FRG::Core::Result<void> MakeDepth();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> MakeLaunch();

    // Options.
    float strength_{1.f};     ///< the wind's strength
    float direction_{20.f};   ///< degrees: the way the wind blows; 0 is along +x, 90 towards the camera
    float step_{0.1f};        ///< seconds a frame

    Scene                                                scene_{};
    std::optional<FRG::Resources::Buffer>                sceneBuffer_;   ///< host-visible: written every frame
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};

    std::optional<FRG::Shaders::ShaderCode> taskCode_;
    std::optional<FRG::Shaders::ShaderCode> meshCode_;
    FRG::MeshShading::MeshPipelineStages    stages_{};
    FRG::MeshShading::GroupCount            launch_{};   ///< the task workgroups one draw launches, on two axes
    std::optional<FRG::Resources::Image>    depth_;
    std::optional<FRG::Pipelines::Pipeline> pipeline_;
};

} // namespace Apps
