//@@ step 8
#include "Village.hpp"

//@@ step 10
#include <Commands/IndirectCommands.hpp>
//@@ step 8
#include <Common/Colour.hpp>
//@@ step 9
#include <Common/Vertices.hpp>
//@@ step 12
#include <Core/Log.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 12
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Sync/Sync.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 10
constexpr uint32_t kPlots   = 144u;   // 12 x 12 plots: not a multiple of the group's 64
//@@ step 12
constexpr uint32_t kGroup   = 64u;    // the zoning shader's local size
//@@ step 10
constexpr uint32_t kKinds   = 3u;     // cottage, barn, tower: one command each
constexpr uint32_t kStride  = sizeof(VkDrawIndexedIndirectCommand);   // 20 bytes, one command after another
//@@ step 9
constexpr uint16_t kRestart = 0xFFFFu;                                // ends a strip: restart on, 16-bit indices
//@@ step 8
constexpr uint32_t kGrass   = 0x7BA05Bu;                              // stored as it is: the target is UNORM
//@@ step 9

// A vertex in plot units, (0, 0) the plot's top-left corner, y down; its colour as stored.
Common::Vertex2DColour V(float x, float y, uint32_t hex)
{
    return {{x, y}, Common::Colour::FromHex(hex).AsVec3()};
}

// One mesh of the pool: its vertices, and its indices counted from the mesh's own first vertex.
struct Mesh final
{
    std::vector<Common::Vertex2DColour> vertices;
    std::vector<uint16_t>               indices;
};

// Each face is flat: it takes the colour of its triangles' provoking vertex, in a strip vertex i of triangle i.
// Every mesh starts with its shadow on the grass, a strip of its own: what comes after is drawn over it.
std::array<Mesh, 3> Houses()
{
    constexpr uint32_t shadow = 0x5E8045u;
    constexpr uint32_t roofN = 0xD9644Au, roofS = 0xA8432Fu, chimney = 0x4A4A4Au;                       // the cottage
    constexpr uint32_t barnW = 0xB5835Au, barnE = 0x8A5A36u, silo = 0xD8D2C4u;                           // the barn
    constexpr uint32_t slateN = 0x8FA8C8u, slateE = 0x6C86A8u, slateS = 0x4E6585u, slateW = 0x5F7898u;  // the tower
    std::array<Mesh, 3> m;
    // The cottage: its shadow; a roof of two faces in one strip, ridge east to west; a chimney.
    m[0].vertices = {V(0.21f, 0.26f, shadow), V(0.91f, 0.26f, shadow), V(0.21f, 0.86f, shadow), V(0.91f, 0.86f, shadow),
                     V(0.15f, 0.2f, roofN), V(0.85f, 0.2f, roofN), V(0.15f, 0.5f, roofS), V(0.85f, 0.5f, roofS),
                     V(0.15f, 0.8f, roofS), V(0.85f, 0.8f, roofS),
                     V(0.6f, 0.28f, chimney), V(0.7f, 0.28f, chimney), V(0.6f, 0.4f, chimney), V(0.7f, 0.4f, chimney)};
    m[0].indices  = {0, 1, 2, 3, kRestart, 4, 5, 6, 7, 8, 9, kRestart, 10, 11, 12, 13};
    // The barn: its shadow; a long roof, ridge north to south; a silo at its north-east corner.
    m[1].vertices = {V(0.16f, 0.36f, shadow), V(0.96f, 0.36f, shadow), V(0.16f, 0.76f, shadow), V(0.96f, 0.76f, shadow),
                     V(0.1f, 0.3f, barnW), V(0.1f, 0.7f, barnW), V(0.5f, 0.3f, barnE), V(0.5f, 0.7f, barnE),
                     V(0.9f, 0.3f, barnE), V(0.9f, 0.7f, barnE),
                     V(0.72f, 0.08f, silo), V(0.88f, 0.08f, silo), V(0.72f, 0.24f, silo), V(0.88f, 0.24f, silo)};
    m[1].indices  = {0, 1, 2, 3, kRestart, 4, 5, 6, 7, 8, 9, kRestart, 10, 11, 12, 13};
    // The tower: its shadow; a pyramid seen from above. North, east and south in one strip (the apex carries the
    // south's colour), then the west face alone.
    m[2].vertices = {V(0.26f, 0.26f, shadow), V(0.86f, 0.26f, shadow), V(0.26f, 0.86f, shadow), V(0.86f, 0.86f, shadow),
                     V(0.2f, 0.2f, slateN), V(0.8f, 0.2f, slateE), V(0.5f, 0.5f, slateS), V(0.8f, 0.8f, slateS),
                     V(0.2f, 0.8f, slateS),
                     V(0.2f, 0.8f, slateW), V(0.2f, 0.2f, slateW), V(0.5f, 0.5f, slateW)};
    m[2].indices  = {0, 1, 2, 3, kRestart, 4, 5, 6, 7, 8, kRestart, 9, 10, 11};
    return m;
}
//@@ step 8
} // namespace

Village::Village() : App("Village", "A field of houses: zoned by a compute pass, drawn by one indirect draw per kind")
{
//@@ step 12
    AddOption("seed", "Which village: the zoning hashes each plot with this", seed_);
//@@ step 8
}

Result<void> Village::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations().Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);
             return CreateDevice(std::move(features));
         }},
//@@ step 9
        {"meshes", [&] { return MakeMeshes(); }},
//@@ step 10
        {"commands", [&] { return MakeCommands(); }},
        {"set", [&] { return MakeSet(); }},
//@@ step 12
        {"zoning", [&] { return MakeZoning(); }},
//@@ step 13
        {"houses", [&] { return MakeHouses(); }},
//@@ step 14
        {"census", [&] { return MakeCensus(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Village::MakeMeshes()
{
    std::vector<Common::Vertex2DColour> vertices;
    std::vector<uint16_t> indices;
    for (const Mesh& mesh : Houses())
    {
        vertices.insert(vertices.end(), mesh.vertices.begin(), mesh.vertices.end());
        indices.insert(indices.end(), mesh.indices.begin(), mesh.indices.end());
    }
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex2DColour>(vertices),
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "vertices")
                        .MoveInto(vertices_);
        !made)
        return made;
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint16_t>(indices),
                                 VK_BUFFER_USAGE_INDEX_BUFFER_BIT, "indices")
        .MoveInto(indices_);
}
//@@ step 10

Result<void> Village::MakeCommands()
{
    // One command a kind: its mesh's indices and vertices in the pool, no instances yet (the zoning pass counts them),
    // and its own run of the plot list from firstInstance.
    std::vector<VkDrawIndexedIndirectCommand> commands;
    uint32_t firstIndex = 0u;
    int32_t vertexOffset = 0;
    uint32_t kind = 0u;
    for (const Mesh& mesh : Houses())
    {
        commands.push_back({static_cast<uint32_t>(mesh.indices.size()), 0u, firstIndex, vertexOffset, kind * kPlots});
        firstIndex += static_cast<uint32_t>(mesh.indices.size());
        vertexOffset += static_cast<int32_t>(mesh.vertices.size());
        ++kind;
    }
    // Each call checked as it will be recorded, before anything is: one command at offset kind x 20. The GPU's limits,
    // with each feature only if this device was made with it.
    Commands::IndirectLimits limits = Commands::QueryIndirectLimits(Device().PhysicalHandle());
    limits.multiDrawIndirect =
        limits.multiDrawIndirect && Features().IsEnabled(&VkPhysicalDeviceFeatures::multiDrawIndirect);
    limits.drawIndirectFirstInstance =
        limits.drawIndirectFirstInstance && Features().IsEnabled(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    for (uint32_t k = 0; k < kKinds; ++k)
    {
        const auto problems =
            Commands::ValidateIndirectDraw(kKinds * kStride, usage, k * kStride, 1u, kStride, kStride, limits);
        if (!problems.empty())
            return Failed(ErrorCode::NotSupported, problems.front());
    }
    std::vector<VkDrawIndirectCommand> firsts;   // FirstInstanceViolations reads only firstInstance
    for (const auto& c : commands)
        firsts.push_back({c.indexCount, c.instanceCount, 0u, c.firstInstance});
    if (const auto bad = Commands::FirstInstanceViolations(firsts, limits); !bad.empty())
        return Failed(ErrorCode::NotSupported,
                      "command " + std::to_string(bad.front()) + ": a firstInstance this GPU does not allow");
    if (auto made = Resources::HostBuffer(Device(), Allocator(),
                                          std::span<const VkDrawIndexedIndirectCommand>(commands), usage, "commands")
                        .MoveInto(commands_);
        !made)
        return made;
    return Resources::BufferBuilder()
        .SetSize(kKinds * kPlots * sizeof(uint32_t))
        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
        .SetDebugName("plots")
        .Build(Device(), Allocator())
        .MoveInto(plots_);
}

Result<void> Village::MakeSet()
{
    const VkShaderStageFlags stages = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, stages)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, stages)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, commands_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1, plots_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}
//@@ step 12

Result<void> Village::MakeZoning()
{
    groups_ = Pipelines::DispatchFor({kPlots, 1u, 1u}, {kGroup, 1u, 1u});
    const Pipelines::ComputeLimits computeLimits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    const auto problems = Pipelines::ValidateDispatch(groups_, {kGroup, 1u, 1u}, computeLimits);
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << "the zoning: " << groups_.x << " groups of " << kGroup << " for " << kPlots
              << " plots" << End();
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/zoning.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(uint32_t))
        .Build(Device())
        .MoveInto(zoning_);
}
//@@ step 13

Result<void> Village::MakeHouses()
{
    const Common::VertexLayout layout = Common::Vertex2DColour::Layout();
    Pipelines::GraphicsPipelineBuilder builder;
    builder.AddShader(ShaderPath("Shaders/house.vert"))
        .AddShader(ShaderPath("Shaders/house.frag"))
        .AddVertexBinding(0u, layout.stride);
    for (const auto& a : layout.attributes)
        builder.AddVertexAttribute(a.location, 0u, a.format, a.offset);
    return builder.SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP)
        .SetPrimitiveRestart(true)
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .AddDescriptorSetLayout(*setLayout_)
        .Build(Device())
        .MoveInto(houses_);
}
//@@ step 14

Result<void> Village::MakeCensus()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/census.vert"))
        .AddShader(ShaderPath("Shaders/house.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .AddDescriptorSetLayout(*setLayout_)
        .Build(Device())
        .MoveInto(census_);
}
//@@ step 8

Result<void> Village::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 12

    // The zoning: every command's instanceCount from 0, then one invocation a plot adds its house to its kind's count.
    const VkBuffer commands = commands_->Handle();
    for (uint32_t k = 0; k < kKinds; ++k)
        vkCmdFillBuffer(cb, commands, k * kStride + offsetof(VkDrawIndexedIndirectCommand, instanceCount),
                        sizeof(uint32_t), 0u);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    zoning_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, zoning_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, zoning_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(uint32_t), &seed_);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    // The draws read the counts as commands, and the plot lists (and the counts again, for the census) in a vertex
    // shader.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
                              VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
//@@ step 8

//@@ step 8 until 13
    // The field: grass.
//@@ step 13 until 14
    // The field: grass, then each kind of house from its own command.
//@@ step 14
    // The field: grass, then each kind of house from its own command, then the census.
//@@ step 8
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue  = Common::Colour::FromHex(kGrass).AsClearValue();
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
//@@ step 13
    frame.SetViewportAndScissor(cb);

    houses_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, houses_->Layout(), 0, 1, &set_, 0, nullptr);
    vertices_->BindAsVertexBuffer(cb);
    indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT16);
    for (uint32_t k = 0; k < kKinds; ++k)
        vkCmdDrawIndexedIndirect(cb, commands, k * kStride, 1u, kStride);
//@@ step 14

    census_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, census_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDraw(cb, 6u, kKinds, 0u, 0u);
//@@ step 8
    vkCmdEndRendering(cb);

    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
