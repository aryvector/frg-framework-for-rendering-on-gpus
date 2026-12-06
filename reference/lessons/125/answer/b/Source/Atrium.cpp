//@@ step 13
#include "Atrium.hpp"

#include <Common/Colour.hpp>
//@@ step 14
#include <Common/Maths.hpp>
#include <Common/Vertices.hpp>
#include <Core/Log.hpp>
//@@ step 13
#include <Framework/Steps.hpp>
//@@ step 15
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 14
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 13

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kHorizon     = 0xB8C8DCu;   // the clear colour: floor.frag's sky at the horizon
//@@ step 15
constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;
constexpr float    kFloor       = 30.f;        // the floor is kFloor across; floor.frag's tiles are 1 across

const glm::vec3 kEye{0.f, 1.5f, 5.2f};
const glm::vec3 kLookAt{0.f, 0.35f, -0.6f};
//@@ step 14

// The balls (given in the README): where each stands, its radius, and its colour, 0xRRGGBB.
struct Ball final
{
    float    x, z, radius;
    uint32_t colour;
};
const std::array<Ball, 5> kBalls{{
    {-1.5f, -0.8f, 0.6f, 0xD2402Eu},   // red
    {0.25f, 0.6f, 0.42f, 0xE8B23Au},   // gold
    {1.6f, -1.7f, 0.75f, 0x3A62D0u},   // blue
    {-0.45f, -2.9f, 0.4f, 0x48B45Au},  // green
    {2.1f, 1.1f, 0.3f, 0xECE8E0u},     // white
}};

glm::mat4 Place(const Ball& b)
{
    return glm::translate(glm::mat4(1.f), {b.x, b.radius, b.z}) * glm::scale(glm::mat4(1.f), glm::vec3{b.radius});
}
//@@ step 13
} // namespace

Atrium::Atrium() : App("Atrium", "Five balls on a polished floor: reflections by ray queries from the fragment shader")
{
}

Result<void> Atrium::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations()
                 .RequireExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME)
                 .Require(&VkPhysicalDeviceAccelerationStructureFeaturesKHR::accelerationStructure)
                 .Require(&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)
                 .Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress);
             return CreateDevice(std::move(features));
         }},
//@@ step 14
        {"meshes", [&] { return MakeMeshes(); }},
        {"scene", [&] { return BuildScene(); }},
//@@ step 15
        {"camera", [&] { return MakeCamera(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 13
    });
}

//@@ step 14
Result<void> Atrium::Upload(const Common::Mesh& mesh, const char* name, VkBufferUsageFlags usage, Mesh& out)
{
    out.vertexCount = static_cast<uint32_t>(mesh.vertices.size());
    out.indexCount  = static_cast<uint32_t>(mesh.indices.size());
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(mesh.vertices),
                                          usage | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, std::string(name) + " vertices")
                        .MoveInto(out.vertices);
        !made)
        return made;
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(mesh.indices),
                                 usage | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, std::string(name) + " indices")
        .MoveInto(out.indices);
}

Result<void> Atrium::MakeMeshes()
{
    // The ball is built into a bottom level as well as drawn; the floor is only drawn.
    const VkBufferUsageFlags build =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    if (auto made = Upload(Common::MakeSphere(1.f, 48u, 24u), "ball", build, ball_); !made)
        return made;
    return Upload(Common::MakePlane(1.f, 1u), "floor", 0u, floor_);
}

Result<void> Atrium::BuildScene()
{
    auto vertexAddress = ball_.vertices->DeviceAddress();
    if (!vertexAddress)
        return vertexAddress.GetError();
    auto indexAddress = ball_.indices->DeviceAddress();
    if (!indexAddress)
        return indexAddress.GetError();
    RayTracing::TriangleMeshDesc mesh;
    mesh.vertexAddress = *vertexAddress;
    mesh.vertexCount   = ball_.vertexCount;
    mesh.vertexStride  = sizeof(Common::Vertex3D);
    mesh.indexAddress  = *indexAddress;
    mesh.indexCount    = ball_.indexCount;
    const RayTracing::BlasGeometry sphere = RayTracing::DescribeTriangles(mesh);
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&sphere, 1u), "ball")
                         .MoveInto(sphere_);
        !built)
        return built;

    // One instance a ball. Its custom index is any 24 bits the app likes: here the ball's colour, 0xRRGGBB.
    std::vector<VkAccelerationStructureInstanceKHR> records;
    for (const Ball& b : kBalls)
    {
        RayTracing::AsInstanceDesc desc;
        const glm::mat4 place = Place(b);
        std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());   // glm keeps a matrix column by column, as desc does
        desc.customIndex = b.colour;
        desc.blas        = sphere_->Address();
        const auto record = RayTracing::MakeInstance(desc);
        if (!record)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused a ball");
        records.push_back(*record);
    }
    if (auto built =
            RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(), records, "balls").MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << records.size() << " balls: a top level of " << scene_->Size() << " bytes" << End();
    return Ok();
}

//@@ step 15
Result<void> Atrium::MakeCamera()
{
    const float aspect = static_cast<float>(TargetWidth()) / static_cast<float>(TargetHeight());
    const Camera camera{Common::Perspective(glm::radians(45.f), aspect, 0.1f, 60.f) * Common::LookAt(kEye, kLookAt),
                        glm::vec4(kEye, 1.f)};
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Camera>(&camera, 1u),
                                          VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, "camera")
                        .MoveInto(camera_);
        !made)
        return made;
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(kDepthFormat)
        .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
        .SetDebugName("depth")
        .Build(Device(), Allocator())
        .MoveInto(depth_);
}

Result<void> Atrium::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                                    VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteAccelerationStructure(0, scene_->Handle())
        .WriteBuffer(1, camera_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Atrium::MakePipelines()
{
    // The same vertex shader for both; each its own fragment shader.
    const auto pipeline = [&](const char* fragment, std::optional<Pipelines::Pipeline>& out) {
        return Pipelines::GraphicsPipelineBuilder()
            .AddShader(ShaderPath("Shaders/scene.vert"))
            .AddShader(ShaderPath(fragment))
            .AddVertexBinding(0u, sizeof(Common::Vertex3D))
            .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, position))
            .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, normal))
            .AddVertexAttribute(2u, 0u, VK_FORMAT_R32G32_SFLOAT, offsetof(Common::Vertex3D, uv))
            .SetCullMode(Pipelines::CullMode::None)
            .SetColorFormat(TargetFormat())
            .SetDepthFormat(kDepthFormat)
            .SetDepthTest(true, VK_COMPARE_OP_LESS)
            .SetDepthWrite(true)
            .AddDescriptorSetLayout(*setLayout_)
            .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Draw))
            .SetDebugName(fragment)
            .Build(Device())
            .MoveInto(out);
    };
    if (auto made = pipeline("Shaders/floor.frag", floorPipeline_); !made)
        return made;
    return pipeline("Shaders/ball.frag", ballPipeline_);
}

//@@ step 13
Result<void> Atrium::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    const VkImage target = frame.Target().Image();
//@@ step 13 until 15
    // For now the target is cleared to the sky's colour at the horizon, then left as the framework expects.
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue       horizon = Common::Colour::FromHex(kHorizon).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &horizon, 1u, &all);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 15
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue  = Common::Colour::FromHex(kHorizon).AsClearValue();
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
    frame.SetViewportAndScissor(cb);

    const VkShaderStageFlags stages = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    // The floor: the square scaled to kFloor across.
    floorPipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, floorPipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    const Draw ground{glm::scale(glm::mat4(1.f), {kFloor, 1.f, kFloor}), glm::vec4(1.f)};
    vkCmdPushConstants(cb, floorPipeline_->Layout(), stages, 0u, sizeof(Draw), &ground);
    floor_.vertices->BindAsVertexBuffer(cb);
    floor_.indices->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cb, floor_.indexCount, 1u, 0u, 0, 0u);
    // The balls, each placed as its instance is.
    ballPipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, ballPipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    ball_.vertices->BindAsVertexBuffer(cb);
    ball_.indices->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);
    for (const Ball& b : kBalls)
    {
        const Draw draw{Place(b), Common::Colour::FromHex(b.colour).AsVec4()};
        vkCmdPushConstants(cb, ballPipeline_->Layout(), stages, 0u, sizeof(Draw), &draw);
        vkCmdDrawIndexed(cb, ball_.indexCount, 1u, 0u, 0, 0u);
    }
    vkCmdEndRendering(cb);

    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 13
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
