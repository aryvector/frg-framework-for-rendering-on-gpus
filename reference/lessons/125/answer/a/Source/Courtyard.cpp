//@@ step 8
#include "Courtyard.hpp"

#include <Common/Colour.hpp>
//@@ step 9
#include <Common/Maths.hpp>
#include <Common/Vertices.hpp>
#include <Core/Log.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 10
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 9
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kNight       = 0x0B0E1Au;   // the clear colour, stored as it is (the target is UNORM)
//@@ step 10
constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;
//@@ step 9

// How scene.frag colours a draw (the push constants' kind).
constexpr uint32_t kSolid   = 0u;   // lit by the lamp, in shadow where a ray query finds something in the way
constexpr uint32_t kLattice = 1u;   // the same, with the trellis's holes cut out
constexpr uint32_t kLamp    = 2u;   // the lamp itself: its colour, unlit

// The masks: the shadow rays' cull mask is 0x01, so the lamp, 0x02, is never in their way.
constexpr uint8_t kCasts = 0x01u, kLampMask = 0x02u;

const glm::vec3 kLight{-1.4f, 2.8f, -0.9f};   // the lamp: scene.frag's kLight
//@@ step 10
const glm::vec3 kEye{0.4f, 3.4f, 6.6f};
const glm::vec3 kLookAt{0.1f, 0.7f, -0.4f};
//@@ step 9

enum class Shape { Cube, Square };

// One object of the yard (given in the README): its shape, its place (a scale, a turn of `stand` degrees about x,
// a turn of `turn` degrees about y, then a move), its colour and its kind.
struct Object final
{
    Shape     shape;
    glm::vec3 at;
    glm::vec3 size;
    float     stand;
    float     turn;
    uint32_t  colour;
    uint32_t  kind;
};

const std::array<Object, 10> kObjects{{
    {Shape::Square, {0.f, 0.f, 0.f}, {10.f, 1.f, 10.f}, 0.f, 0.f, 0x857F75u, kSolid},       // the paving
    {Shape::Square, {0.f, 2.f, -3.f}, {10.f, 1.f, 4.f}, 90.f, 0.f, 0x8C6F5Eu, kSolid},     // the wall
    {Shape::Cube, {-1.7f, 0.45f, -0.3f}, {0.9f, 0.9f, 0.9f}, 0.f, 25.f, 0xB3733Fu, kSolid},  // an orange crate
    {Shape::Cube, {-0.5f, 0.3f, 1.2f}, {0.6f, 0.6f, 0.6f}, 0.f, -20.f, 0x5A8CB3u, kSolid},  // a small blue crate
    {Shape::Cube, {1.2f, 0.25f, 1.6f}, {0.5f, 0.5f, 0.5f}, 0.f, 40.f, 0x9C4A4Au, kSolid},  // a red crate in front
    {Shape::Cube, {0.3f, 0.95f, -1.6f}, {0.5f, 1.9f, 0.5f}, 0.f, 10.f, 0xBFB8A8u, kSolid},  // the pillar
    {Shape::Square, {1.4f, 0.8f, -0.4f}, {1.4f, 1.f, 1.6f}, 90.f, -60.f, 0x6B9E4Au, kLattice},  // a trellis
    {Shape::Square, {1.83f, 0.8f, -0.65f}, {1.4f, 1.f, 1.6f}, 90.f, -60.f, 0x6B9E4Au, kLattice}, // and one behind it
    {Shape::Cube, {kLight.x, kLight.y, kLight.z}, {0.2f, 0.2f, 0.2f}, 0.f, 0.f, 0xFFEBB3u, kLamp},  // the lamp
    {Shape::Cube, {kLight.x, kLight.y + 0.22f, kLight.z}, {0.6f, 0.05f, 0.6f}, 0.f, 0.f, 0x45454Du, kSolid},  // its hood
}};

//@@ step 10
// The painted lines: thin squares on the paving, in its plane (y = 0): x, z, width along x, depth along z.
struct Line final
{
    float x, z, w, d;
};
const std::array<Line, 5> kLines{{
    {0.f, -2.2f, 6.f, 0.1f}, {0.f, 2.6f, 6.f, 0.1f}, {-3.f, 0.2f, 0.1f, 4.9f}, {3.f, 0.2f, 0.1f, 4.9f},
    {0.f, 0.2f, 0.1f, 4.9f},
}};
constexpr uint32_t kPaint = 0xE0DCCBu;

//@@ step 9
glm::mat4 Place(const Object& o)
{
    return glm::translate(glm::mat4(1.f), o.at) * glm::rotate(glm::mat4(1.f), glm::radians(o.turn), glm::vec3{0.f, 1.f, 0.f}) *
           glm::rotate(glm::mat4(1.f), glm::radians(o.stand), glm::vec3{1.f, 0.f, 0.f}) * glm::scale(glm::mat4(1.f), o.size);
}

//@@ step 8
} // namespace

Courtyard::Courtyard() : App("Courtyard", "A lamp at night over a yard: hard shadows by ray queries from the fragment shader")
{
}

Result<void> Courtyard::Setup()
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
//@@ step 9
        {"meshes", [&] { return MakeMeshes(); }},
        {"scene", [&] { return BuildScene(); }},
//@@ step 10
        {"camera", [&] { return MakeCamera(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 8
    });
}

//@@ step 9
Result<void> Courtyard::Upload(const Common::Mesh& mesh, const char* name, Mesh& out)
{
    // The builds read the buffers by their addresses; the draws read them as vertex and index buffers.
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    out.vertexCount = static_cast<uint32_t>(mesh.vertices.size());
    out.indexCount  = static_cast<uint32_t>(mesh.indices.size());
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(mesh.vertices),
                                          usage | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, std::string(name) + " vertices")
                        .MoveInto(out.vertices);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(mesh.indices),
                                          usage | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, std::string(name) + " indices")
                        .MoveInto(out.indices);
        !made)
        return made;
    if (auto address = out.vertices->DeviceAddress().MoveInto(out.vertexAddress); !address)
        return address;
    return out.indices->DeviceAddress().MoveInto(out.indexAddress);
}

Result<void> Courtyard::MakeMeshes()
{
    if (auto made = Upload(Common::MakeCube(1.f), "cube", cube_); !made)
        return made;
    return Upload(Common::MakePlane(1.f, 1u), "square", square_);
}

RayTracing::BlasGeometry Courtyard::Describe(const Mesh& mesh, bool opaque) const
{
    RayTracing::TriangleMeshDesc desc;
    desc.vertexAddress = mesh.vertexAddress;
    desc.vertexCount   = mesh.vertexCount;
    desc.vertexStride  = sizeof(Common::Vertex3D);
    desc.indexAddress  = mesh.indexAddress;
    desc.indexCount    = mesh.indexCount;
    desc.opaque        = opaque;
    return RayTracing::DescribeTriangles(desc);
}

Result<void> Courtyard::BuildScene()
{
    // Three bottom levels: the cube; the square, opaque; and the square again, not opaque, for the trellises.
    const RayTracing::BlasGeometry cube = Describe(cube_, true), slab = Describe(square_, true),
                                   lattice = Describe(square_, false);
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&cube, 1u), "box")
                         .MoveInto(box_);
        !built)
        return built;
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&slab, 1u), "slab")
                         .MoveInto(slab_);
        !built)
        return built;
    if (auto built =
            RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&lattice, 1u), "lattice")
                .MoveInto(lattice_);
        !built)
        return built;

    // One instance for each object, placed as it is drawn.
    std::vector<VkAccelerationStructureInstanceKHR> records;
    for (const Object& o : kObjects)
    {
        RayTracing::AsInstanceDesc desc;
        const glm::mat4 place = Place(o);
        std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());   // glm keeps a matrix column by column, as desc does
        desc.mask = o.kind == kLamp ? kLampMask : kCasts;
        desc.blas = o.kind == kLattice ? lattice_->Address() : o.shape == Shape::Cube ? box_->Address() : slab_->Address();
        const auto record = RayTracing::MakeInstance(desc);
        if (!record)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an object");
        records.push_back(*record);
    }
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(), records, "yard").MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << records.size() << " objects: a top level of " << scene_->Size() << " bytes" << End();
    return Ok();
}

//@@ step 10
Result<void> Courtyard::MakeCamera()
{
    const float     aspect = static_cast<float>(TargetWidth()) / static_cast<float>(TargetHeight());
    const glm::mat4 viewProjection =
        Common::Perspective(glm::radians(45.f), aspect, 0.1f, 30.f) * Common::LookAt(kEye, kLookAt);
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

Result<void> Courtyard::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT)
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

Result<void> Courtyard::MakePipelines()
{
//@@ step 10 until 12
    // Two pipelines of the same two shaders: one for the objects, one for the paint (for now the same).
//@@ step 12
    // Two pipelines of the same two shaders: one for the objects, one for the paint, which differs by its depth bias.
//@@ step 10
    for (const bool paint : {false, true})
    {
        Pipelines::GraphicsPipelineBuilder builder;
        builder.AddShader(ShaderPath("Shaders/scene.vert"))
            .AddShader(ShaderPath("Shaders/scene.frag"))
            .AddVertexBinding(0u, sizeof(Common::Vertex3D))
            .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, position))
            .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, normal))
            .SetCullMode(Pipelines::CullMode::None)
            .SetColorFormat(TargetFormat())
            .SetDepthFormat(kDepthFormat)
            .SetDepthTest(true, VK_COMPARE_OP_LESS)
            .SetDepthWrite(true)
            .AddDescriptorSetLayout(*setLayout_)
            .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Draw))
            .SetDebugName(paint ? "paint" : "solid");
//@@ step 12
        if (paint)
            builder.SetDepthBias(-1.f, -1.f);   // towards the eye, by the slope as well: the paint wins over the paving
//@@ step 10
        if (auto made = builder.Build(Device()).MoveInto(paint ? paint_ : solid_); !made)
            return made;
    }
    return Ok();
}

//@@ step 8
Result<void> Courtyard::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    const VkImage target = frame.Target().Image();
//@@ step 8 until 10
    // For now the target is cleared to the night's colour, then left as the framework expects.
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue       night = Common::Colour::FromHex(kNight).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &night, 1u, &all);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 10
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue  = Common::Colour::FromHex(kNight).AsClearValue();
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
    const auto draw = [&](const Pipelines::Pipeline& pipeline, const Mesh& mesh, const Draw& push) {
        vkCmdPushConstants(cb, pipeline.Layout(), stages, 0u, sizeof(Draw), &push);
        mesh.vertices->BindAsVertexBuffer(cb);
        mesh.indices->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cb, mesh.indexCount, 1u, 0u, 0, 0u);
    };
    // The objects, then the paint over the paving.
    solid_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, solid_->Layout(), 0, 1, &set_, 0, nullptr);
    for (const Object& o : kObjects)
        draw(*solid_, o.shape == Shape::Cube ? cube_ : square_, {Place(o), Common::Colour::FromHex(o.colour).AsVec4(), o.kind});
    paint_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, paint_->Layout(), 0, 1, &set_, 0, nullptr);
    for (const Line& l : kLines)
        draw(*paint_, square_,
             {glm::translate(glm::mat4(1.f), {l.x, 0.f, l.z}) * glm::scale(glm::mat4(1.f), {l.w, 1.f, l.d}), Common::Colour::FromHex(kPaint).AsVec4(), kSolid});
    vkCmdEndRendering(cb);

    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 8
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
