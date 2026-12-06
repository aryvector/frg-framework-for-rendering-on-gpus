//@@ step 9
#include "Moons.hpp"

//@@ step 11
#include <Common/Maths.hpp>
//@@ step 10
#include <Common/Shapes.hpp>
#include <Common/Vertices.hpp>
#include <Core/Log.hpp>
//@@ step 9
#include <Framework/Steps.hpp>
//@@ step 11
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 10
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 9

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr VkClearColorValue kDusk{{0.07f, 0.08f, 0.13f, 1.f}};   // the sky behind the moons, stored as it is
//@@ step 11
constexpr VkFormat          kDepthFormat = VK_FORMAT_D32_SFLOAT;
//@@ step 10

// How a moon's shadow rays start (the push constants' start): scene.frag's kOffsetAlone and kShifted.
constexpr uint32_t kOffsetAlone = 0u, kShifted = 1u;

const glm::vec3 kSun = glm::normalize(glm::vec3{1.f, 0.35f, 0.3f});   // towards the sun: scene.frag's kSun
//@@ step 11
const glm::vec3 kEye{0.f, 1.5f, 9.f};
const glm::vec3 kLookAt{0.f, 0.f, 0.f};
//@@ step 10

// The two moons, each the same mesh moved: the left one's shadow rays from the offset origin alone, the right one's
// from Hanika's shift.
const std::array<std::pair<glm::vec3, uint32_t>, 2> kMoons{{{{-1.3f, 0.f, 0.f}, kOffsetAlone}, {{1.3f, 0.f, 0.f}, kShifted}}};
//@@ step 9
} // namespace

Moons::Moons() : App("Moons", "Two low-poly moons at dusk: the shadow terminator, and Hanika's shift that hides it")
{
//@@ step 14
    AddChoiceOption("seams", "Draw the right moon's triangle edges over it", ChoiceTable<bool>{{"lines", true}, {"none", false}},
                    seams_, "lines");
//@@ step 9
}

Result<void> Moons::Setup()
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
                 .Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress)
                 .Require(&VkPhysicalDeviceFeatures::geometryShader)      // gl_PrimitiveID in a fragment shader
                 .Require(&VkPhysicalDeviceFeatures::fillModeNonSolid);   // the seams, drawn as lines
             return CreateDevice(std::move(features));
         }},
//@@ step 10
        {"mesh", [&] { return MakeMesh(); }},
        {"scene", [&] { return BuildScene(); }},
//@@ step 11
        {"camera", [&] { return MakeCamera(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 9
    });
}

//@@ step 10
Result<void> Moons::MakeMesh()
{
    // The moon, 16 by 8, and its pebble, 32 by 16, in one list: the pebble's indices count on from the moon's vertices.
    Common::Mesh mesh = Common::MakeSphere(1.f, 16u, 8u);
    const Common::Mesh pebble = Common::MakeSphere(0.22f, 32u, 16u);
    const glm::vec3 at = glm::normalize(glm::vec3{0.55f, 0.25f, 0.8f}) + 0.25f * kSun;   // 0.03 off the moon, towards the sun
    const auto first = static_cast<uint32_t>(mesh.vertices.size());
    for (Common::Vertex3D v : pebble.vertices)
    {
        v.position += at;
        mesh.vertices.push_back(v);
    }
    for (uint32_t i : pebble.indices)
        mesh.indices.push_back(first + i);
    vertexCount_ = static_cast<uint32_t>(mesh.vertices.size());
    indexCount_  = static_cast<uint32_t>(mesh.indices.size());
    if (indexCount_ / 3u != 224u + 960u)
        return Failed(ErrorCode::InvalidArgument, "the mesh has " + std::to_string(indexCount_ / 3u) + " triangles, not 1184");

    // The build reads them by address, the draws as vertex and index buffers, scene.frag as storage buffers.
    const VkBufferUsageFlags usage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
                                     VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(mesh.vertices),
                                          usage | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "vertices")
                        .MoveInto(vertices_);
        !made)
        return made;
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(mesh.indices),
                                 usage | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, "indices")
        .MoveInto(indices_);
}

Result<void> Moons::BuildScene()
{
    auto vertexAddress = vertices_->DeviceAddress();
    if (!vertexAddress)
        return vertexAddress.GetError();
    auto indexAddress = indices_->DeviceAddress();
    if (!indexAddress)
        return indexAddress.GetError();
    RayTracing::TriangleMeshDesc desc;
    desc.vertexAddress = *vertexAddress;
    desc.vertexCount   = vertexCount_;
    desc.vertexStride  = sizeof(Common::Vertex3D);
    desc.indexAddress  = *indexAddress;
    desc.indexCount    = indexCount_;
    for (const std::string& problem : RayTracing::ValidateTriangles(desc))
        return Failed(ErrorCode::InvalidArgument, problem);
    const RayTracing::BlasGeometry geometry = RayTracing::DescribeTriangles(desc);
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&geometry, 1u), "moon")
                         .MoveInto(moon_);
        !built)
        return built;

    // Two instances of it, each moved to its moon's place: the rays meet the moons where they are drawn.
    std::vector<VkAccelerationStructureInstanceKHR> records;
    for (const auto& [place, start] : kMoons)
    {
        RayTracing::AsInstanceDesc instance;
        const glm::mat4 move = glm::translate(glm::mat4(1.f), place);
        std::copy_n(glm::value_ptr(move), 16, instance.transform.begin());   // glm keeps a matrix column by column, as desc does
        instance.blas = moon_->Address();
        const auto record = RayTracing::MakeInstance(instance);
        if (!record)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused a moon");
        records.push_back(*record);
    }
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(), records, "moons").MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << indexCount_ / 3u << " triangles a moon, two moons: a top level of " << scene_->Size()
              << " bytes" << End();
    return Ok();
}

//@@ step 11
Result<void> Moons::MakeCamera()
{
    // Orthographic, so that both moons are seen from the same direction: the same sun, the same view, one way apart.
    const float     aspect = static_cast<float>(TargetWidth()) / static_cast<float>(TargetHeight());
    const glm::mat4 viewProjection =
        Common::Orthographic(-1.4f * aspect, 1.4f * aspect, -1.4f, 1.4f, 1.f, 20.f) * Common::LookAt(kEye, kLookAt);
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const glm::mat4>(&viewProjection, 1u),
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

Result<void> Moons::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteAccelerationStructure(0, scene_->Handle())
        .WriteBuffer(1, camera_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)
        .WriteBuffer(2, vertices_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, indices_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Moons::MakePipelines()
{
//@@ step 11 until 14
    // The moons, filled and shaded.
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/scene.vert"))
        .AddShader(ShaderPath("Shaders/scene.frag"))
        .AddVertexBinding(0u, sizeof(Common::Vertex3D))
        .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, position))
        .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, normal))
        .SetCullMode(Pipelines::CullMode::Back)
        .SetColorFormat(TargetFormat())
        .SetDepthFormat(kDepthFormat)
        .SetDepthTest(true, VK_COMPARE_OP_LESS)
        .SetDepthWrite(true)
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Draw))
        .SetDebugName("solid")
        .Build(Device())
        .MoveInto(solid_);
//@@ step 14
    // Two pipelines of the same vertex shader: the moons filled and shaded; then the right moon's edges as lines,
    // pulled towards the eye by a depth bias so that they win the depth test against the triangles they lie on.
    for (const bool seam : {false, true})
    {
        Pipelines::GraphicsPipelineBuilder builder;
        builder.AddShader(ShaderPath("Shaders/scene.vert"))
            .AddShader(ShaderPath(seam ? "Shaders/seam.frag" : "Shaders/scene.frag"))
            .AddVertexBinding(0u, sizeof(Common::Vertex3D))
            .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, position))
            .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, normal))
            .SetCullMode(Pipelines::CullMode::Back)
            .SetColorFormat(TargetFormat())
            .SetDepthFormat(kDepthFormat)
            .SetDepthTest(true, VK_COMPARE_OP_LESS)
            .SetDepthWrite(!seam)
            .AddDescriptorSetLayout(*setLayout_)
            .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Draw))
            .SetDebugName(seam ? "seam" : "solid");
        if (seam)
            builder.SetPolygonMode(Pipelines::PolygonMode::Line).SetDepthBias(-1.f, -1.f);
        if (auto made = builder.Build(Device()).MoveInto(seam ? seam_ : solid_); !made)
            return made;
    }
    return Ok();
//@@ step 11
}

//@@ step 9
Result<void> Moons::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    const VkImage target = frame.Target().Image();
//@@ step 9 until 11
    // For now the target is cleared to the dusk, then left as the framework expects.
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kDusk, 1u, &all);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 11
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView        = frame.Target().View();
    colour.imageLayout      = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp           = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp          = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue.color = kDusk;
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
    vertices_->BindAsVertexBuffer(cb);
    indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);
    // Both moons, each with its pebble, shaded and shadowed.
    solid_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, solid_->Layout(), 0, 1, &set_, 0, nullptr);
    for (const auto& [place, start] : kMoons)
    {
        const Draw push{glm::vec4(place, 0.f), start};
        vkCmdPushConstants(cb, solid_->Layout(), stages, 0u, sizeof(Draw), &push);
        vkCmdDrawIndexed(cb, indexCount_, 1u, 0u, 0, 0u);
    }
//@@ step 14
    // The right moon's seams: its own 224 triangles, the first in the index buffer, as lines over them.
    if (seams_)
    {
        seam_->Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, seam_->Layout(), 0, 1, &set_, 0, nullptr);
        const Draw push{glm::vec4(kMoons[1].first, 0.f), kMoons[1].second};
        vkCmdPushConstants(cb, seam_->Layout(), stages, 0u, sizeof(Draw), &push);
        vkCmdDrawIndexed(cb, 224u * 3u, 1u, 0u, 0, 0u);
    }
//@@ step 11
    vkCmdEndRendering(cb);

    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 9
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
