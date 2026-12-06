//@@ step 13
#include "Meadow.hpp"

//@@ step 14
#include <Common/Maths.hpp>
//@@ step 17
#include <Core/Log.hpp>
//@@ step 13
#include <Framework/Steps.hpp>
//@@ step 17
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 13

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr VkClearColorValue kSky{{0.62f, 0.78f, 0.92f, 1.f}};
//@@ step 14
const glm::vec3 kEye{0.f, 1.5f, 1.f};      // at the middle of the field's south edge, a step back, head high
const glm::vec3 kAim{0.f, 0.6f, -10.f};    // looking north, a little down
//@@ step 17
constexpr uint32_t kPlots         = 320u * 256u;   // 81 920 plots: one task workgroup each
constexpr uint32_t kMeshVertices  = 120u;   // the most the mesh shader writes: 16 blades of 7, 4 of ground, 4 of a cell
constexpr uint32_t kMeshTriangles = 84u;    // 16 blades of 5, 2 of ground, 2 of a cell
constexpr uint32_t kAxisPromised  = 65535u; // task workgroups on one axis of a launch: what Vulkan promises every GPU
constexpr VkFormat kDepthFormat   = VK_FORMAT_D32_SFLOAT;
//@@ step 13
} // namespace

Meadow::Meadow()
    : App("Meadow", "A meadow in the wind: a task shader chooses each plot's detail, a mesh shader makes every blade")
{
//@@ step 14
    AddOption("strength", "The wind's strength: 0 is still air", strength_);
    AddOption("direction", "Degrees: the way the wind blows over the ground; 0 is along +x", direction_);
    AddOption("step", "Seconds a frame", step_);
//@@ step 13
}

Result<void> Meadow::Setup()
{
    return RunSteps("Setup", {
//@@ step 17
        {"shaders", [&] { return LoadShaders(); }},
//@@ step 13
        {"device", [&] { return MakeDevice(); }},
//@@ step 14
        {"scene", [&] { return MakeScene(); }},
//@@ step 17
        {"depth", [&] { return MakeDepth(); }},
        {"pipeline", [&] { return MakePipeline(); }},
        {"launch", [&] { return MakeLaunch(); }},
//@@ step 13
    });
}
//@@ step 17

Result<void> Meadow::LoadShaders()
{
    if (auto loaded = Shaders::LoadShaderCode(ShaderPath("Shaders/meadow.task")).MoveInto(taskCode_); !loaded)
        return loaded;
    return Shaders::LoadShaderCode(ShaderPath("Shaders/meadow.mesh")).MoveInto(meshCode_);
}
//@@ step 13

Result<void> Meadow::MakeDevice()
{
    Devices::DeviceFeatureSet features;
    features.GraphicsOperations()
        .RequireExtension(VK_EXT_MESH_SHADER_EXTENSION_NAME)
        .Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader)
        .Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::taskShader);
//@@ step 17
    if (MeshShading::NeedsMaintenance4(taskCode_->spirv) || MeshShading::NeedsMaintenance4(meshCode_->spirv))
        features.Require(&VkPhysicalDeviceVulkan13Features::maintenance4);
//@@ step 13
    return CreateDevice(std::move(features));
}
//@@ step 14

// What every frame's shaders read: one uniform buffer, and the set that names it.
Result<void> Meadow::MakeScene()
{
    const float aspect = static_cast<float>(TargetWidth()) / static_cast<float>(TargetHeight());
    const float wind   = glm::radians(direction_);
    scene_.viewProjection = Common::Perspective(glm::radians(50.f), aspect, 0.05f, 300.f) * Common::LookAt(kEye, kAim);
    scene_.eye            = glm::vec4{kEye, 1.f};
    scene_.windDirection  = {std::cos(wind), std::sin(wind)};
    scene_.windStrength   = strength_;
    scene_.time           = 0.f;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Scene>(&scene_, 1u),
                                          VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, "scene")
                        .MoveInto(sceneBuffer_);
        !made)
        return made;
    const VkShaderStageFlags readers = VK_SHADER_STAGE_TASK_BIT_EXT | VK_SHADER_STAGE_MESH_BIT_EXT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, readers)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, sceneBuffer_->Handle(), 0, sizeof(Scene), VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)
        .Update(Device(), set_);
    return Ok();
}
//@@ step 17

Result<void> Meadow::MakeDepth()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(kDepthFormat)
        .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
        .SetDebugName("depth")
        .Build(Device(), Allocator())
        .MoveInto(depth_);
}

Result<void> Meadow::MakePipeline()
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
        .AddShader(ShaderPath("Shaders/meadow.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .AddColorAttachment(TargetFormat())
        .SetDepthFormat(kDepthFormat)
        .SetDepthTest(true, VK_COMPARE_OP_LESS)
        .SetDepthWrite(true)
        .AddDescriptorSetLayout(*setLayout_)
        .Build(Device())
        .MoveInto(pipeline_);
}

// One task workgroup a plot is more than one axis of a launch holds: the launch takes rows. The x axis is trusted only
// as far as Vulkan promises, because a GPU's own figure can be wrong (Lesson 90, Step 17).
Result<void> Meadow::MakeLaunch()
{
    const MeshShading::MeshSupport support = MeshShading::QueryMeshSupport(Device().PhysicalHandle());
    if (support.limits.maxMeshOutputVertices < kMeshVertices || support.limits.maxMeshOutputPrimitives < kMeshTriangles)
        return Failed(ErrorCode::NotSupported, "this GPU's mesh shaders cannot write " + std::to_string(kMeshVertices) +
                                                   " vertices and " + std::to_string(kMeshTriangles) + " triangles");
    if (auto found = Functions().Require("vkCmdDrawMeshTasksEXT"); !found)
        return found;
    MeshShading::MeshLimits limits = support.limits;
    limits.maxTaskWorkGroupCount[0] = std::min(limits.maxTaskWorkGroupCount[0], kAxisPromised);
    launch_ = MeshShading::SplitGroupCount(kPlots, limits, true);
    if (launch_.x == 0u)
        return Failed(ErrorCode::NotSupported, "this GPU cannot launch " + std::to_string(kPlots) + " task workgroups in one draw");
    LogInfo() << LogCategory() << kPlots << " plots, one task workgroup each: a launch of " << launch_.x << " x "
              << launch_.y << " x " << launch_.z << "; an axis holds " << support.limits.maxTaskWorkGroupCount[0] << End();
    return Ok();
}
//@@ step 13

Result<void> Meadow::ExecuteIteration(Frame& frame)
{
//@@ step 14
    // The wind moves on: this frame's time goes into the buffer before anything is recorded. The framework has waited
    // for the frame before this one, so no shader is reading the buffer now.
    scene_.time = static_cast<float>(frame.Index()) * step_;
    if (auto written = sceneBuffer_->Write(std::as_bytes(std::span<const Scene>(&scene_, 1u))); !written)
        return written;
    if (auto flushed = sceneBuffer_->Flush(); !flushed)
        return flushed;

//@@ step 13
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    const VkImage target = frame.Target().Image();
//@@ step 13 until 17
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kSky, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 17
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView        = frame.Target().View();
    colour.imageLayout      = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp           = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp          = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue.color = kSky;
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
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    Functions().vkCmdDrawMeshTasksEXT(cb, launch_.x, launch_.y, launch_.z);
    vkCmdEndRendering(cb);

    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 13
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
