//@@ step 9
#include "Belt.hpp"

//@@ step 13
#include <Commands/IndirectCommands.hpp>
//@@ step 9
#include <Common/Colour.hpp>
//@@ step 10
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Common/Vertices.hpp>
//@@ step 12
#include <Core/Log.hpp>
//@@ step 9
#include <Framework/Steps.hpp>
//@@ step 10
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 12
#include <Sync/Sync.hpp>
//@@ step 9

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kSpace  = 0x05070Du;   // the clear colour, stored as it is (the target is UNORM)
//@@ step 10
constexpr uint32_t kRocks  = 512u;        // the rocks; the planet is object 512, and always drawn
constexpr uint32_t kPlanet = kRocks;
//@@ step 12
constexpr uint32_t kGroup  = 64u;         // cull.comp's local size
constexpr uint32_t kStride = sizeof(VkDrawIndexedIndirectCommand);   // 20 bytes, one command after another
//@@ step 10
constexpr uint32_t kSceneHeight = 480u;   // the scene's viewport: the rows above the tally
constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;
constexpr float    kNear = 2.f, kFar = 48.f;
const glm::vec3    kEye{6.f, 3.f, 22.f};
const glm::vec3    kLookAt{-9.f, -1.5f, 2.f};

// The belt (given in the README): three rocks by hand, then the ring from the seed, and last the planet. Rock 0 drifts
// past the lens, nearer than the near plane; rock 1 lies across the near plane; rock 2 is a stray beyond the far plane.
std::vector<Belt::Rock> MakeBelt(uint32_t seed)
{
    constexpr std::array<uint32_t, 4> tints{0x9A8F80u, 0x7B746Du, 0xB09A7Eu, 0x66757Fu};
    std::vector<Belt::Rock> rocks;
    rocks.push_back({{4.79f, 3.076f, 21.048f}, 0.14f, Common::Colour::FromHex(0xC46A4Au).AsVec3(), 0u});
    rocks.push_back({{4.623f, 3.279f, 20.43f}, 0.22f, Common::Colour::FromHex(0x5F8FB0u).AsVec3(), 1u});
    rocks.push_back({{-46.002f, 13.64f, -12.518f}, 0.6f, Common::Colour::FromHex(0xE8E8E8u).AsVec3(), 2u});
    Common::CpuRandom random(seed);
    while (rocks.size() < kRocks)
    {
        const float    angle  = random.Range(0.f, 2.f * Common::kPi);
        const float    ring   = random.Range(13.f, 21.f);
        const float    y      = random.Range(-0.7f, 0.7f);
        const float    radius = random.Range(0.12f, 0.5f);
        const uint32_t shape  = random.Below(3u);
        const uint32_t tint   = tints[random.Below(4u)];
        rocks.push_back({{ring * std::cos(angle), y, ring * std::sin(angle)}, radius,
                         Common::Colour::FromHex(tint).AsVec3(), shape});
    }
    rocks.push_back({{0.f, 0.f, 0.f}, 7.f, Common::Colour::FromHex(0xD9A066u).AsVec3(), 3u});
    return rocks;
}
//@@ step 12

// One plane of the camera's volume, from one of the volume's inequalities (Lesson 24): a row of the matrix added to
// row 3 or taken from it, scaled so that its normal has length 1. A point p is inside when dot(normal, p) + w >= 0,
// and that sum is then how far inside it is.
glm::vec4 Plane(const glm::vec4& row)
{
    return row / glm::length(glm::vec3(row));
}
//@@ step 9
} // namespace

Belt::Belt() : App("Belt", "An asteroid belt culled to the camera by a compute shader, drawn by one indirect call")
{
//@@ step 10
    AddOption("seed", "Which belt: the rocks' places, sizes and shapes come from this", seed_);
//@@ step 9
}

Result<void> Belt::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
//@@ step 9 until 11
             features.GraphicsOperations();
//@@ step 11 until 12
             features.GraphicsOperations().Require(&VkPhysicalDeviceFeatures::depthClamp);
//@@ step 12 until 13
             features.GraphicsOperations().ComputeOperations().Require(&VkPhysicalDeviceFeatures::depthClamp);
//@@ step 13
             features.GraphicsOperations()
                 .ComputeOperations()
                 .Require(&VkPhysicalDeviceFeatures::depthClamp)
                 .Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)
                 .Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance)
                 .Require(&VkPhysicalDeviceVulkan12Features::drawIndirectCount);
//@@ step 9
             return CreateDevice(std::move(features));
         }},
//@@ step 10
        {"pool", [&] { return MakePool(); }},
        {"rocks", [&] { return MakeRocks(); }},
        {"depth", [&] { return MakeDepth(); }},
        {"set", [&] { return MakeSet(); }},
        {"scene", [&] { return MakeScene(); }},
//@@ step 12
        {"cull", [&] { return MakeCull(); }},
//@@ step 14
        {"tally", [&] { return MakeTally(); }},
//@@ step 9
    });
}
//@@ step 10

Result<void> Belt::MakePool()
{
    // Four meshes, each inside a sphere of radius 1, one after another in one vertex buffer and one index buffer.
    const std::array<Common::Mesh, 4> meshes{Common::MakeSphere(1.f, 8u, 5u),          // 0: a boulder
                                             Common::MakeCube(2.f / std::sqrt(3.f)),   // 1: a block
                                             Common::MakeSphere(1.f, 4u, 2u),          // 2: a shard
                                             Common::MakeSphere(1.f, 48u, 24u)};       // 3: the planet
    std::vector<Common::Vertex3D> vertices;
    std::vector<uint32_t> indices;
    for (size_t k = 0; k < meshes.size(); ++k)
    {
        // Where mesh k starts: its first index, and what is added to each of its indices to find its vertices.
        shapes_[k] = {static_cast<uint32_t>(meshes[k].indices.size()), static_cast<uint32_t>(indices.size()),
                      static_cast<int32_t>(vertices.size()), 0u};
        vertices.insert(vertices.end(), meshes[k].vertices.begin(), meshes[k].vertices.end());
        indices.insert(indices.end(), meshes[k].indices.begin(), meshes[k].indices.end());
    }
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(vertices),
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "pool vertices")
                        .MoveInto(vertices_);
        !made)
        return made;
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(indices),
                                 VK_BUFFER_USAGE_INDEX_BUFFER_BIT, "pool indices")
        .MoveInto(indices_);
}

Result<void> Belt::MakeRocks()
{
    if (TargetWidth() != 512u || TargetHeight() != 512u)
        return Failed(ErrorCode::InvalidArgument, "the picture is 512 x 512: leave --width and --height alone");
    const std::vector<Rock> rocks = MakeBelt(seed_);
//@@ step 10 until 13
    for (uint32_t rock = 0; rock < kRocks; ++rock)
        shapeOf_.push_back(rocks[rock].shape);
//@@ step 10
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Rock>(rocks),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "rocks")
                        .MoveInto(rocks_);
        !made)
        return made;

    // The camera: its picture is the scene's viewport, 512 x 480, so that is its aspect.
    const float aspect = static_cast<float>(TargetWidth()) / static_cast<float>(kSceneHeight);
    viewProjection_ = Common::Perspective(glm::radians(50.f), aspect, kNear, kFar) * Common::LookAt(kEye, kLookAt);
//@@ step 12
    // Five planes of its volume, -w <= x <= w, -w <= y <= w and z <= w: each a row of the matrix added to row 3 or
    // taken from it. Not the sixth, 0 <= z, the near plane: with depth clamp on, nothing is clipped there.
    const glm::mat4 rows = glm::transpose(viewProjection_);
    frustum_.planes = {Plane(rows[3] + rows[0]), Plane(rows[3] - rows[0]), Plane(rows[3] + rows[1]),
                       Plane(rows[3] - rows[1]), Plane(rows[3] - rows[2])};
//@@ step 10
    return Ok();
}

Result<void> Belt::MakeDepth()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(kDepthFormat)
        .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
        .SetDebugName("depth")
        .Build(Device(), Allocator())
        .MoveInto(depth_);
}

Result<void> Belt::MakeSet()
{
//@@ step 12
    // The commands the culling writes and the draw reads; their count, which the CPU reads at the end as well; and
    // where each mesh lies in the pool, for the culling to copy into a command.
    if (auto made = Resources::BufferBuilder()
                        .SetSize(kRocks * kStride)
                        .AddUsage(VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                        .SetDebugName("commands")
                        .Build(Device(), Allocator())
                        .MoveInto(commands_);
        !made)
        return made;
    const std::array<uint32_t, 1> zero{};
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(zero),
                                          VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                                              VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                          "count")
                        .MoveInto(count_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Shape>(shapes_),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "shapes")
                        .MoveInto(shapeTable_);
        !made)
        return made;

//@@ step 10
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
//@@ step 10 until 12
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_VERTEX_BIT)
//@@ step 12
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                    VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
//@@ step 12 until 14
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
//@@ step 14
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                    VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT)
//@@ step 10
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, rocks_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
//@@ step 12
        .WriteBuffer(1, shapeTable_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(2, commands_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, count_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
//@@ step 10
        .Update(Device(), set_);
    return Ok();
}

Result<void> Belt::MakeScene()
{
//@@ step 10 until 11
    // The pool's positions and normals; its texture coordinates are not used.
//@@ step 11
    // The pool's positions and normals; its texture coordinates are not used. Depth clamp: a rock nearer than the near
    // plane is drawn whole, at depth 0, where clipping would cut it away.
//@@ step 10
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/rock.vert"))
        .AddShader(ShaderPath("Shaders/rock.frag"))
        .AddVertexBinding(0u, sizeof(Common::Vertex3D))
        .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, position))
        .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, normal))
        .SetCullMode(Pipelines::CullMode::Back)
        .SetFrontFace(Pipelines::FrontFace::CounterClockwise)
//@@ step 11
        .SetDepthClamp(true)
//@@ step 10
        .SetColorFormat(TargetFormat())
        .SetDepthFormat(kDepthFormat)
        .SetDepthTest(true, VK_COMPARE_OP_LESS)
        .SetDepthWrite(true)
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4))
        .SetDebugName("rocks")
        .Build(Device())
        .MoveInto(scene_);
}
//@@ step 12

Result<void> Belt::MakeCull()
{
    // The device's limits, before anything is recorded: the dispatch's groups.
    groups_ = Pipelines::DispatchFor({kRocks, 1u, 1u}, {kGroup, 1u, 1u});
    const Pipelines::ComputeLimits computeLimits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    const auto dispatchProblems = Pipelines::ValidateDispatch(groups_, {kGroup, 1u, 1u}, computeLimits);
    if (!dispatchProblems.empty())
        return Failed(ErrorCode::NotSupported, dispatchProblems.front());
//@@ step 13
    // And the one draw of up to 512 commands, each naming its rock as its first instance: the GPU's limits, with each
    // feature only if this device was made with it.
    Commands::IndirectLimits limits = Commands::QueryIndirectLimits(Device().PhysicalHandle());
    limits.multiDrawIndirect =
        limits.multiDrawIndirect && Features().IsEnabled(&VkPhysicalDeviceFeatures::multiDrawIndirect);
    limits.drawIndirectFirstInstance =
        limits.drawIndirectFirstInstance && Features().IsEnabled(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);
    const auto drawProblems =
        Commands::ValidateIndirectDraw(commands_->Size(), commands_->Usage(), 0u, kRocks, kStride, kStride, limits);
    if (!drawProblems.empty())
        return Failed(ErrorCode::NotSupported, drawProblems.front());
    if (!limits.drawIndirectFirstInstance)
        return Failed(ErrorCode::NotSupported,
                      "each command's firstInstance is its rock: drawIndirectFirstInstance is needed");
//@@ step 12
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/cull.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Frustum))
        .SetDebugName("cull")
        .Build(Device())
        .MoveInto(cull_);
}
//@@ step 14

Result<void> Belt::MakeTally()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/tally.vert"))
        .AddShader(ShaderPath("Shaders/tally.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .SetDepthFormat(kDepthFormat)
        .SetDepthTest(false)
        .SetDepthWrite(false)
        .AddDescriptorSetLayout(*setLayout_)
        .SetDebugName("tally")
        .Build(Device())
        .MoveInto(tally_);
}
//@@ step 9

Result<void> Belt::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 12

    // The culling. The count from 0, since the shader only adds; then one invocation a rock.
    vkCmdFillBuffer(cb, count_->Handle(), 0u, sizeof(uint32_t), 0u);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    cull_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cull_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, cull_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Frustum), &frustum_);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
//@@ step 13 until 14
    // The draw reads the commands and the count as its parameters.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT, VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT);
//@@ step 14
    // The draw reads the commands and the count as its parameters; the tally's vertex shader reads the count.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
                              VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
//@@ step 12
    // And the CPU reads the count, at the end.
    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 9

    const VkImage target = frame.Target().Image();
//@@ step 9 until 10
    // Empty space, and nothing in it yet.
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue space = Common::Colour::FromHex(kSpace).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &space, 1u, &all);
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
    colour.clearValue  = Common::Colour::FromHex(kSpace).AsClearValue();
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

    // The scene's viewport: the 480 rows above the tally.
    const VkViewport viewport{0.f, 0.f, static_cast<float>(TargetWidth()), static_cast<float>(kSceneHeight), 0.f, 1.f};
    const VkRect2D   scissor{{0, 0}, {TargetWidth(), kSceneHeight}};
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &scissor);
    scene_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, scene_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, scene_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4), &viewProjection_);
    vertices_->BindAsVertexBuffer(cb);
    indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);
//@@ step 10 until 13
    // The planet, then every rock: 513 draws, each with its mesh's place in the pool, and its object as the first
    // instance.
    const Shape& planet = shapes_[3];
    vkCmdDrawIndexed(cb, planet.indexCount, 1u, planet.firstIndex, planet.vertexOffset, kPlanet);
    for (uint32_t rock = 0; rock < kRocks; ++rock)
    {
        const Shape& shape = shapes_[shapeOf_[rock]];
        vkCmdDrawIndexed(cb, shape.indexCount, 1u, shape.firstIndex, shape.vertexOffset, rock);
    }
//@@ step 13
    // The planet, by the CPU's own draw; then every rock the culling kept, by one call.
    const Shape& planet = shapes_[3];
    vkCmdDrawIndexed(cb, planet.indexCount, 1u, planet.firstIndex, planet.vertexOffset, kPlanet);
    vkCmdDrawIndexedIndirectCount(cb, commands_->Handle(), 0u, count_->Handle(), 0u, kRocks, kStride);
//@@ step 14

    // The tally, over the bottom rows of the whole target.
    frame.SetViewportAndScissor(cb);
    tally_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, tally_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDraw(cb, 6u, 2u, 0u, 0u);
//@@ step 10
    vkCmdEndRendering(cb);

    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 9
    vkEndCommandBuffer(cb);
//@@ step 12
    culled_ = true;
//@@ step 9
    return frame.Submit(cb);
}
//@@ step 12

Result<void> Belt::Cleanup()
{
    // The last frame has run and the device is idle: read what the culling counted.
    if (!culled_ || !count_)
        return Ok();
    if (auto ready = count_->Invalidate(); !ready)
        return ready;
    uint32_t kept = 0u;
    std::memcpy(&kept, count_->MappedData(), sizeof kept);
    LogInfo() << LogCategory() << "the culling kept " << kept << " of " << kRocks << " rocks" << End();
    return Ok();
}
//@@ step 9

} // namespace Apps
//@@ end
