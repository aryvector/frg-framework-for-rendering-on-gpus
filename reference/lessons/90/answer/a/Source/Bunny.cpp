//@@ step 7
#include "Bunny.hpp"

//@@ step 10
#include <Common/Maths.hpp>
#include <Core/Log.hpp>
//@@ step 7
#include <Framework/Steps.hpp>
//@@ step 10
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 7

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr VkClearColorValue kBackground{{0.055f, 0.065f, 0.095f, 1.f}};
//@@ step 10
constexpr uint32_t kMeshlets      = 198u;   // 11 spheres, each 6 x 3 blocks of 4 x 4 squares
constexpr uint32_t kTaskGroup     = 32u;    // the meshlets one task workgroup tests: the task shader's local size
//@@ step 10 until 12
constexpr uint32_t kMeshVertices  = 25u;    // the most the mesh shader writes: a meshlet's 5 x 5 vertices
constexpr uint32_t kMeshTriangles = 32u;    // and its 4 x 4 squares of two triangles
//@@ step 12
constexpr uint32_t kMeshVertices  = 29u;    // the most the mesh shader writes: 25 of a meshlet and 4 of its cell
constexpr uint32_t kMeshTriangles = 34u;    // 32 of a meshlet and 2 of its cell
//@@ step 10
constexpr VkFormat kDepthFormat   = VK_FORMAT_D32_SFLOAT;
//@@ step 7
} // namespace

Bunny::Bunny() : App("Bunny", "A bunny of spheres in meshlets: a task shader culls them, a mesh shader draws them")
{
//@@ step 10
    AddOption("pan", "How far the camera's aim moves along x", pan_);
    AddOption("turn", "Degrees the camera goes round the bunny; 0 is side on", turn_);
//@@ step 7
}

Result<void> Bunny::Setup()
{
    return RunSteps("Setup", {
//@@ step 10
        {"shaders", [&] { return LoadShaders(); }},
//@@ step 7
        {"device", [&] { return MakeDevice(); }},
//@@ step 10
        {"depth", [&] { return MakeDepth(); }},
        {"pipeline", [&] { return MakePipeline(); }},
        {"launch", [&] { return MakeLaunch(); }},
        {"camera", [&] { return MakeCamera(); }},
//@@ step 7
    });
}
//@@ step 10

// Both shaders compiled now, before there is a device: what their SPIR-V needs decides a feature of the device.
Result<void> Bunny::LoadShaders()
{
    if (auto loaded = Shaders::LoadShaderCode(ShaderPath("Shaders/bunny.task")).MoveInto(taskCode_); !loaded)
        return loaded;
    return Shaders::LoadShaderCode(ShaderPath("Shaders/bunny.mesh")).MoveInto(meshCode_);
}
//@@ step 7

Result<void> Bunny::MakeDevice()
{
    Devices::DeviceFeatureSet features;
    features.GraphicsOperations()
        .RequireExtension(VK_EXT_MESH_SHADER_EXTENSION_NAME)
        .Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader)
        .Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::taskShader);
//@@ step 10
    const bool maintenance4 =
        MeshShading::NeedsMaintenance4(taskCode_->spirv) || MeshShading::NeedsMaintenance4(meshCode_->spirv);
    if (maintenance4)
        features.Require(&VkPhysicalDeviceVulkan13Features::maintenance4);
    LogInfo() << LogCategory() << "maintenance4 " << (maintenance4 ? "on" : "off") << End();
//@@ step 7
    return CreateDevice(std::move(features));
}
//@@ step 10

Result<void> Bunny::MakeDepth()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(kDepthFormat)
        .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
        .SetDebugName("depth")
        .Build(Device(), Allocator())
        .MoveInto(depth_);
}

Result<void> Bunny::MakePipeline()
{
    stages_.task     = true;
    stages_.mesh     = true;
    stages_.fragment = true;
    const std::vector<std::string> problems = MeshShading::ValidateMeshStages(stages_);
    if (!problems.empty())
        return Failed(ErrorCode::InvalidArgument, problems.front());
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(*taskCode_)
        .AddShader(*meshCode_)
        .AddShader(ShaderPath("Shaders/bunny.frag"))
        .SetCullMode(Pipelines::CullMode::Back)
        .SetFrontFace(Pipelines::FrontFace::CounterClockwise)
        .AddColorAttachment(TargetFormat())
        .SetDepthFormat(kDepthFormat)
        .SetDepthTest(true, VK_COMPARE_OP_LESS)
        .SetDepthWrite(true)
        .AddPushConstantRange(MeshShading::PushConstantStages(stages_), 0u, sizeof(View))
        .Build(Device())
        .MoveInto(pipeline_);
}

// How many task workgroups the draw launches, and on which axes: within this GPU's limits, or not at all.
Result<void> Bunny::MakeLaunch()
{
    const MeshShading::MeshSupport support = MeshShading::QueryMeshSupport(Device().PhysicalHandle());
    if (support.limits.maxMeshOutputVertices < kMeshVertices || support.limits.maxMeshOutputPrimitives < kMeshTriangles)
        return Failed(ErrorCode::NotSupported, "this GPU's mesh shaders cannot write " + std::to_string(kMeshVertices) +
                                                   " vertices and " + std::to_string(kMeshTriangles) + " triangles");
    if (auto found = Functions().Require("vkCmdDrawMeshTasksEXT"); !found)
        return found;
    const uint32_t groups = (kMeshlets + kTaskGroup - 1u) / kTaskGroup;
    launch_ = MeshShading::SplitGroupCount(groups, support.limits, true);
    if (launch_.x == 0u)
        return Failed(ErrorCode::NotSupported, "this GPU cannot launch " + std::to_string(groups) + " task workgroups in one draw");
    LogInfo() << LogCategory() << kMeshlets << " meshlets, " << groups << " task workgroups of " << kTaskGroup
              << ": a launch of " << launch_.x << " x " << launch_.y << " x " << launch_.z << End();
    return Ok();
}

// The camera looks at a point left of the bunny, so the bunny's back is past the right edge of the picture.
Result<void> Bunny::MakeCamera()
{
    const float     turn = glm::radians(turn_);
    const glm::vec3 aim{-0.80f + pan_, 1.07f, 0.f};
    const glm::vec3 eye = aim + 3.f * glm::vec3{std::sin(turn), 0.05f, std::cos(turn)};
    const float     aspect = static_cast<float>(TargetWidth()) / static_cast<float>(TargetHeight());
    view_.viewProjection = Common::Perspective(glm::radians(40.f), aspect, 0.1f, 20.f) * Common::LookAt(eye, aim);
    view_.meshletCount   = kMeshlets;
    return Ok();
}
//@@ step 7

Result<void> Bunny::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    const VkImage target = frame.Target().Image();
//@@ step 7 until 10
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kBackground, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 10
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView        = frame.Target().View();
    colour.imageLayout      = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp           = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp          = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue.color = kBackground;
    VkRenderingAttachmentInfo depth{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    depth.imageView               = depth_->View();
    depth.imageLayout             = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depth.loadOp                  = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth.storeOp                 = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.clearValue.depthStencil = {1.f, 0u};
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    rendering.pDepthAttachment     = &depth;
    vkCmdBeginRendering(cb, &rendering);

    pipeline_->Bind(cb);
    frame.SetViewportAndScissor(cb);
    vkCmdPushConstants(cb, pipeline_->Layout(), MeshShading::PushConstantStages(stages_), 0u, sizeof(View), &view_);
    Functions().vkCmdDrawMeshTasksEXT(cb, launch_.x, launch_.y, launch_.z);
    vkCmdEndRendering(cb);

    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 7
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
