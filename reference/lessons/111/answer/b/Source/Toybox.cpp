//@@ step 11
#include "Toybox.hpp"

//@@ step 13
#include <Commands/IndirectCommands.hpp>
//@@ step 11
#include <Common/Colour.hpp>
//@@ step 12
#include <Common/CpuRandom.hpp>
//@@ step 11
#include <Common/Maths.hpp>
//@@ step 12
#include <Common/Shapes.hpp>
#include <Common/Vertices.hpp>
#include <Core/Log.hpp>
//@@ step 11
#include <Framework/Steps.hpp>
//@@ step 12
#include <Pipelines/Compute.hpp>
//@@ step 11
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 12
#include <Sync/Sync.hpp>
//@@ step 11

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kSky      = 0x10141Cu;   // the clear colour, stored as it is (the target is UNORM)
//@@ step 12
constexpr uint32_t kToys     = 256u;
constexpr uint32_t kGroup    = 64u;         // cull.comp's and batch.comp's local size
constexpr uint32_t kMaterials = 3u, kShapes = 4u;
constexpr uint32_t kCommands = kMaterials * kShapes;   // one for each pair: command m x 4 + s
//@@ step 13
constexpr uint32_t kStride   = sizeof(VkDrawIndexedIndirectCommand);   // 20 bytes, one command after another
//@@ step 11
constexpr uint32_t kSceneHeight = 448u;     // the scene's viewport: the rows above the bars
constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;
const glm::vec3    kEye{0.f, 9.f, 16.f};
const glm::vec3    kLookAt{0.f, 0.f, 1.f};
//@@ step 12

// The toys (given in the README): two by hand, then a 16 x 16 grid from the seed, 1.6 apart, with no toy in cells 146 and
// 199, where the two by hand stand. Toy 0 is a gilt ball across the left edge of the picture, its centre outside the
// left plane by half its radius; toy 1 a glaze spike at the front.
std::vector<Toybox::Toy> ToysFor(uint32_t seed)
{
    std::vector<Toybox::Toy> toys;
    toys.push_back({{-8.887f, 0.7f, 2.4f}, 0.7f, 2u, 0u, 1.f, 0u});
    toys.push_back({{-0.8f, 0.6f, 7.2f}, 0.6f, 1u, 3u, 1.f, 0u});
    Common::CpuRandom random(seed);
    for (uint32_t cell = 0u; cell < 256u; ++cell)
    {
        const float    x        = (static_cast<float>(cell % 16u) - 7.5f) * 1.6f + random.Range(-0.35f, 0.35f);
        const float    z        = (static_cast<float>(cell / 16u) - 7.5f) * 1.6f + random.Range(-0.35f, 0.35f);
        const float    radius   = random.Range(0.4f, 0.65f);
        const uint32_t material = random.Below(kMaterials);
        const uint32_t shape    = random.Below(kShapes);
        const float    tint     = random.Range(0.85f, 1.f);
        if (cell != 146u && cell != 199u)
            toys.push_back({{x, radius, z}, radius, material, shape, tint, 0u});
    }
    return toys;
}

// One plane of the camera's volume, from one of the volume's inequalities (Lesson 85): a row of the matrix added to
// row 3 or taken from it, or row 2 alone, scaled so that its normal has length 1. A point p is inside when
// dot(normal, p) + w >= 0.
glm::vec4 Plane(const glm::vec4& row)
{
    return row / glm::length(glm::vec3(row));
}
//@@ step 11
} // namespace

Toybox::Toybox() : App("Toybox", "256 toys culled, sorted by material and shape on the GPU, drawn in three batches")
{
//@@ step 12
    AddOption("seed", "Which toys: the grid's materials, shapes and sizes come from this", seed_);
//@@ step 11
}

Result<void> Toybox::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations()
                 .ComputeOperations()
                 .Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)
                 .Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);
             return CreateDevice(std::move(features));
         }},
        {"camera", [&] { return MakeCamera(); }},
//@@ step 12
        {"pool", [&] { return MakePool(); }},
        {"toys", [&] { return MakeToys(); }},
        {"set", [&] { return MakeSet(); }},
        {"compute", [&] { return MakeCompute(); }},
//@@ step 13
        {"draws", [&] { return CheckDraws(); }},
//@@ step 11
        {"pipelines", [&] { return MakePipelines(); }},
    });
}

Result<void> Toybox::MakeCamera()
{
    if (TargetWidth() != 512u || TargetHeight() != 512u)
        return Failed(ErrorCode::InvalidArgument, "the picture is 512 x 512: leave --width and --height alone");
    // The camera: its picture is the scene's viewport, 512 x 448, so that is its aspect.
    const float aspect = static_cast<float>(TargetWidth()) / static_cast<float>(kSceneHeight);
    viewProjection_ = Common::Perspective(glm::radians(50.f), aspect, 1.f, 60.f) * Common::LookAt(kEye, kLookAt);
//@@ step 12
    // The six planes of its volume, -w <= x <= w, -w <= y <= w and 0 <= z <= w: each a row of the matrix added to row
    // 3 or taken from it, and row 2 alone for the near plane.
    const glm::mat4 rows = glm::transpose(viewProjection_);
    frustum_.planes = {Plane(rows[3] + rows[0]), Plane(rows[3] - rows[0]), Plane(rows[3] + rows[1]),
                       Plane(rows[3] - rows[1]), Plane(rows[2]),           Plane(rows[3] - rows[2])};
//@@ step 11

    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(kDepthFormat)
        .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
        .SetDebugName("depth")
        .Build(Device(), Allocator())
        .MoveInto(depth_);
}

//@@ step 12
Result<void> Toybox::MakePool()
{
    // Four shapes, each inside a sphere of radius 1, one after another in one vertex buffer and one index buffer.
    const std::array<Common::Mesh, kShapes> meshes{Common::MakeSphere(1.f, 16u, 8u),           // 0: a ball
                                                   Common::MakeCube(2.f / std::sqrt(3.f)),     // 1: a crate
                                                   Common::MakeSphere(1.f, 6u, 3u),            // 2: a gem
                                                   Common::MakeSphere(1.f, 4u, 2u)};           // 3: a spike
    std::vector<Common::Vertex3D> vertices;
    std::vector<uint32_t> indices;
    for (size_t k = 0; k < meshes.size(); ++k)
    {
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

Result<void> Toybox::MakeToys()
{
    const std::vector<Toy> toys = ToysFor(seed_);
    return Resources::HostBuffer(Device(), Allocator(), std::span<const Toy>(toys), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                 "toys")
        .MoveInto(toys_);
}

Result<void> Toybox::MakeSet()
{
    // Where each shape lies in the pool; each toy's flag, kept or culled; the kept toys sorted; and the twelve
    // commands, which the CPU reads at the end as well.
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Shape>(shapes_),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "shapes")
                        .MoveInto(shapeTable_);
        !made)
        return made;
    if (auto made = Resources::BufferBuilder()
                        .SetSize(kToys * sizeof(uint32_t))
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                        .SetDebugName("visible")
                        .Build(Device(), Allocator())
                        .MoveInto(visible_);
        !made)
        return made;
    if (auto made = Resources::BufferBuilder()
                        .SetSize(kToys * sizeof(uint32_t))
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                        .SetDebugName("sorted")
                        .Build(Device(), Allocator())
                        .MoveInto(sorted_);
        !made)
        return made;
    const std::array<VkDrawIndexedIndirectCommand, kCommands> none{};
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const VkDrawIndexedIndirectCommand>(none),
                                          VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                          "commands")
                        .MoveInto(commands_);
        !made)
        return made;

    const VkShaderStageFlags both = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, both)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, both)
                        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, both)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 5)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, toys_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1, shapeTable_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(2, visible_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, sorted_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(4, commands_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Toybox::MakeCompute()
{
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/cull.comp"))
                        .AddDescriptorSetLayout(*setLayout_)
                        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Frustum))
                        .SetDebugName("cull")
                        .Build(Device())
                        .MoveInto(cull_);
        !made)
        return made;
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/batch.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .SetDebugName("batch")
        .Build(Device())
        .MoveInto(batch_);
}

//@@ step 13
Result<void> Toybox::CheckDraws()
{
    // The GPU's limits, with each feature only if this device was made with it.
    Commands::IndirectLimits limits = Commands::QueryIndirectLimits(Device().PhysicalHandle());
    limits.multiDrawIndirect =
        limits.multiDrawIndirect && Features().IsEnabled(&VkPhysicalDeviceFeatures::multiDrawIndirect);
    limits.drawIndirectFirstInstance =
        limits.drawIndirectFirstInstance && Features().IsEnabled(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);
//@@ step 13 until 14
    // The one draw: all twelve commands from offset 0, 20 bytes apart.
    const auto problems =
        Commands::ValidateIndirectDraw(commands_->Size(), commands_->Usage(), 0u, kCommands, kStride, kStride, limits);
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
//@@ step 14
    // Each material's draw: four commands from offset m x 80, 20 bytes apart.
    for (uint32_t m = 0u; m < kMaterials; ++m)
    {
        const auto problems = Commands::ValidateIndirectDraw(commands_->Size(), commands_->Usage(), m * kShapes * kStride,
                                                             kShapes, kStride, kStride, limits);
        if (!problems.empty())
            return Failed(ErrorCode::NotSupported, problems.front());
    }
//@@ step 13
    if (!limits.drawIndirectFirstInstance)
        return Failed(ErrorCode::NotSupported,
                      "each command's firstInstance is its run's first slot: drawIndirectFirstInstance is needed");
    return Ok();
}

//@@ step 11
Result<void> Toybox::MakePipelines()
{
    // The floor: one quad at y = 0, under every toy.
    if (auto made = Pipelines::GraphicsPipelineBuilder()
                        .AddShader(ShaderPath("Shaders/ground.vert"))
                        .AddShader(ShaderPath("Shaders/colour.frag"))
                        .SetCullMode(Pipelines::CullMode::None)
                        .SetColorFormat(TargetFormat())
                        .SetDepthFormat(kDepthFormat)
                        .SetDepthTest(true, VK_COMPARE_OP_LESS)
                        .SetDepthWrite(true)
                        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4))
                        .SetDebugName("ground")
                        .Build(Device())
                        .MoveInto(ground_);
        !made)
        return made;
//@@ step 13 until 14
    // One pipeline for now, clay's, for every toy.
    constexpr std::array<const char*, 1> shaders{"Shaders/clay.frag"};
//@@ step 14
    // One pipeline for each material: the same vertex shader, the material's own fragment shader.
    constexpr std::array<const char*, kMaterials> shaders{"Shaders/clay.frag", "Shaders/glaze.frag",
                                                          "Shaders/gilt.frag"};
//@@ step 13
    for (uint32_t m = 0u; m < shaders.size(); ++m)
    {
        if (auto made = Pipelines::GraphicsPipelineBuilder()
                            .AddShader(ShaderPath("Shaders/toy.vert"))
                            .AddShader(ShaderPath(shaders[m]))
                            .AddVertexBinding(0u, sizeof(Common::Vertex3D))
                            .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT,
                                                offsetof(Common::Vertex3D, position))
                            .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, normal))
                            .SetCullMode(Pipelines::CullMode::Back)
                            .SetFrontFace(Pipelines::FrontFace::CounterClockwise)
                            .SetColorFormat(TargetFormat())
                            .SetDepthFormat(kDepthFormat)
                            .SetDepthTest(true, VK_COMPARE_OP_LESS)
                            .SetDepthWrite(true)
                            .AddDescriptorSetLayout(*setLayout_)
                            .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4))
                            .SetDebugName(shaders[m])
                            .Build(Device())
                            .MoveInto(materials_[m]);
            !made)
            return made;
    }
//@@ step 12
    // The bars: each command's count, read from the commands.
    if (auto made = Pipelines::GraphicsPipelineBuilder()
                        .AddShader(ShaderPath("Shaders/bars.vert"))
                        .AddShader(ShaderPath("Shaders/colour.frag"))
                        .SetCullMode(Pipelines::CullMode::None)
                        .SetColorFormat(TargetFormat())
                        .SetDepthFormat(kDepthFormat)
                        .SetDepthTest(false)
                        .SetDepthWrite(false)
                        .AddDescriptorSetLayout(*setLayout_)
                        .SetDebugName("bars")
                        .Build(Device())
                        .MoveInto(bars_);
        !made)
        return made;
//@@ step 11
    return Ok();
}

Result<void> Toybox::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 12

    // The culling: one invocation a toy, its flag.
    const Pipelines::DispatchSize groups = Pipelines::DispatchFor({kToys, 1u, 1u}, {kGroup, 1u, 1u});
    cull_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cull_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, cull_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Frustum), &frustum_);
    vkCmdDispatch(cb, groups.x, groups.y, groups.z);
    // The batching reads every toy's flag.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
    // The batching: the twelve commands, and each kept toy's slot in the sorted list.
    batch_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, batch_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDispatch(cb, groups.x, groups.y, groups.z);
    // The draws read the commands as their parameters; the vertex shaders read the sorted list and the counts.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
                              VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
    // And the CPU reads the commands, at the end.
    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 11

    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue  = Common::Colour::FromHex(kSky).AsClearValue();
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

    // The scene's viewport: the 448 rows above the bars.
    const VkViewport viewport{0.f, 0.f, static_cast<float>(TargetWidth()), static_cast<float>(kSceneHeight), 0.f, 1.f};
    const VkRect2D   scissor{{0, 0}, {TargetWidth(), kSceneHeight}};
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &scissor);
    ground_->Bind(cb);
    vkCmdPushConstants(cb, ground_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4), &viewProjection_);
    vkCmdDraw(cb, 6u, 1u, 0u, 0u);
//@@ step 13
    vertices_->BindAsVertexBuffer(cb);
    indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);
//@@ step 13 until 14
    // For now one batch: clay's pipeline bound once, then one multi-draw of all twelve commands.
    materials_[0]->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, materials_[0]->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, materials_[0]->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4),
                       &viewProjection_);
    vkCmdDrawIndexedIndirect(cb, commands_->Handle(), 0u, kCommands, kStride);
//@@ step 14
    // Three batches: each material's pipeline bound once, then one multi-draw of its four commands.
    for (uint32_t m = 0u; m < kMaterials; ++m)
    {
        materials_[m]->Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, materials_[m]->Layout(), 0, 1, &set_, 0,
                                nullptr);
        vkCmdPushConstants(cb, materials_[m]->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4),
                           &viewProjection_);
        vkCmdDrawIndexedIndirect(cb, commands_->Handle(), m * kShapes * kStride, kShapes, kStride);
    }
//@@ step 12

    // The bars, through the whole target's viewport.
    frame.SetViewportAndScissor(cb);
    bars_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, bars_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDraw(cb, 6u, kCommands, 0u, 0u);
//@@ step 11
    vkCmdEndRendering(cb);

    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
    vkEndCommandBuffer(cb);
//@@ step 12
    batched_ = true;
//@@ step 11
    return frame.Submit(cb);
}
//@@ step 12

Result<void> Toybox::Cleanup()
{
    // The last frame has run and the device is idle: read what the batching wrote.
    if (!batched_ || !commands_)
        return Ok();
    if (auto ready = commands_->Invalidate(); !ready)
        return ready;
    std::array<VkDrawIndexedIndirectCommand, kCommands> commands{};
    std::memcpy(commands.data(), commands_->MappedData(), sizeof commands);
    // The kept toys, then each batch's four counts, one for each shape.
    uint32_t kept = 0u;
    for (const VkDrawIndexedIndirectCommand& c : commands)
        kept += c.instanceCount;
    constexpr std::array<const char*, kMaterials> names{"clay", "glaze", "gilt"};
    std::string counts;
    for (uint32_t m = 0u; m < kMaterials; ++m)
    {
        counts += (m ? ", " : "") + std::string(names[m]);
        for (uint32_t s = 0u; s < kShapes; ++s)
            counts += " " + std::to_string(commands[m * kShapes + s].instanceCount);
    }
    LogInfo() << LogCategory() << "kept " << kept << " of " << kToys << " toys; the commands' counts: " << counts
              << End();
    return Ok();
}
//@@ step 11

} // namespace Apps
//@@ end
