//@@ step 7
// Bunny: a bunny of eleven spheres, cut into 198 meshlets, looking in at the right edge of the picture. A task shader
// tests every meshlet against the view and launches a mesh workgroup for each one it keeps; the mesh shader writes that
// meshlet's vertices and triangles, each triangle with a colour of its own, and lights the meshlet's cell of a map.
#pragma once

#include <Framework/App.hpp>
//@@ step 10
#include <MeshShading/MeshPipeline.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Image.hpp>
#include <Shaders/ShaderModule.hpp>

#include <glm/glm.hpp>
//@@ step 7

namespace Apps
{

class Bunny final : public FRG::Framework::App
{
public:
    Bunny();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 10

    /// What the task and the mesh shader read as their push constants: 68 bytes.
    struct View final
    {
        glm::mat4 viewProjection;   ///< the world to clip space
        uint32_t  meshletCount;     ///< 198: a task invocation past the last meshlet keeps nothing
    };
//@@ step 7

private:
    FRG::Core::Result<void> MakeDevice();
//@@ step 10
    FRG::Core::Result<void> LoadShaders();
    FRG::Core::Result<void> MakeDepth();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> MakeLaunch();
    FRG::Core::Result<void> MakeCamera();

    // Options.
    float pan_{0.f};      ///< the camera's aim moves this far along x
    float turn_{-15.f};   ///< degrees the camera goes round the bunny; 0 is side on

    std::optional<FRG::Shaders::ShaderCode> taskCode_;    ///< compiled before the device: its SPIR-V decides a feature
    std::optional<FRG::Shaders::ShaderCode> meshCode_;
    FRG::MeshShading::MeshPipelineStages    stages_{};
    FRG::MeshShading::GroupCount            launch_{};    ///< the task workgroups one draw launches
    std::optional<FRG::Resources::Image>    depth_;
    std::optional<FRG::Pipelines::Pipeline> pipeline_;
    View                                    view_{};
//@@ step 7
};

} // namespace Apps
//@@ end
