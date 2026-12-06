//@@ step 15
#include "Skyline.hpp"

//@@ step 18
#include <Commands/IndirectCommands.hpp>
//@@ step 15
#include <Common/Colour.hpp>
//@@ step 17
#include <Common/CpuRandom.hpp>
//@@ step 19
#include <Common/Maths.hpp>
//@@ step 17
#include <Common/Shapes.hpp>
#include <Common/Vertices.hpp>
//@@ step 16
#include <Core/Log.hpp>
//@@ step 15
#include <Framework/Steps.hpp>
//@@ step 20
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 19
#include <Rasterizer/Clipping.hpp>
//@@ step 16
#include <Rasterizer/Multisample.hpp>
//@@ step 15

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 16
constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;
//@@ step 15
constexpr uint32_t kSky         = 0x1E2A44u;   // the clear colour, stored as it is (the target is UNORM)
//@@ step 17
constexpr uint32_t kBlocks      = 8u;          // 8 x 8 buildings
constexpr float    kPlot        = 12.f;        // a block's side, street included
//@@ step 18
constexpr uint32_t kStride      = sizeof(VkDrawIndexedIndirectCommand);   // 20 bytes
const glm::vec3    kEye{-40.f, 28.f, 128.f};
//@@ step 19
const glm::vec3    kLookAt{4.f, 22.f, 0.f};
//@@ step 17

enum Shape : uint32_t { kGround = 0u, kBox = 1u, kSetback = 2u, kSpire = 3u };

// A part of a mesh: @p from scaled and moved, its indices counted on from the vertices already there.
void Append(Common::Mesh& to, const Common::Mesh& from, glm::vec3 scale, glm::vec3 offset)
{
    const uint32_t base = static_cast<uint32_t>(to.vertices.size());
    for (Common::Vertex3D v : from.vertices)
    {
        v.position = v.position * scale + offset;
        to.vertices.push_back(v);
    }
    for (uint32_t i : from.indices)
        to.indices.push_back(base + i);
}

// The four meshes, each with its foot at y = 0, x and z from -0.5 to 0.5, and its top at y = 1.
std::array<Common::Mesh, 4> Meshes()
{
    const Common::Mesh cube = Common::MakeCube(1.f);
    std::array<Common::Mesh, 4> m;
    m[kGround] = Common::MakePlane(1.f);
    Append(m[kBox], cube, {1.f, 1.f, 1.f}, {0.f, 0.5f, 0.f});
    Append(m[kSetback], cube, {1.f, 0.6f, 1.f}, {0.f, 0.3f, 0.f});        // the lower 60 %, the whole foot
    Append(m[kSetback], cube, {0.6f, 0.4f, 0.6f}, {0.f, 0.8f, 0.f});      // the upper 40 %, set back
    Append(m[kSpire], cube, {1.f, 0.75f, 1.f}, {0.f, 0.375f, 0.f});       // the tower, three quarters
    // The spire: four triangles from the top's corners to the point, each with its own normal.
    const glm::vec3 apex{0.f, 1.f, 0.f};
    const glm::vec3 corner[4] = {{-0.5f, 0.75f, 0.5f}, {0.5f, 0.75f, 0.5f}, {0.5f, 0.75f, -0.5f},
                                 {-0.5f, 0.75f, -0.5f}};
    for (int k = 0; k < 4; ++k)
    {
        const glm::vec3 a = corner[k], b = corner[(k + 1) % 4];
        const glm::vec3 n = glm::normalize(glm::cross(b - a, apex - a));
        const uint32_t base = static_cast<uint32_t>(m[kSpire].vertices.size());
        m[kSpire].vertices.push_back({a, n, {0.f, 1.f}});
        m[kSpire].vertices.push_back({b, n, {1.f, 1.f}});
        m[kSpire].vertices.push_back({apex, n, {0.5f, 0.f}});
        for (uint32_t i : {0u, 1u, 2u})
            m[kSpire].indices.push_back(base + i);
    }
    return m;
}

// The walls' colours, as stored.
constexpr std::array<uint32_t, 6> kWalls{0x8C8F99u, 0xB8A58Au, 0x6F7F95u, 0xA0877Au, 0x5C6B7Eu, 0xC7C2B8u};
//@@ step 15
} // namespace

Skyline::Skyline() : App("Skyline", "A city at dusk: every building one command of one multi-draw")
{
//@@ step 17
    AddOption("seed", "Which city: the heights, widths and colours come from this", seed_);
//@@ step 15
}

Result<void> Skyline::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)
                 .Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);
             return CreateDevice(std::move(features));
         }},
//@@ step 16
        {"images", [&] { return MakeImages(); }},
//@@ step 17
        {"city", [&] { return MakeCity(); }},
//@@ step 18
        {"commands", [&] { return MakeCommands(); }},
//@@ step 19
        {"camera", [&] { return MakeCamera(); }},
//@@ step 20
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 15
    });
}
//@@ step 16

Result<void> Skyline::MakeImages()
{
    const std::array<VkFormat, 2> formats{TargetFormat(), kDepthFormat};
    if (auto chosen = Rasterizer::ChooseSampleCount(Device().PhysicalHandle(), formats, VK_SAMPLE_COUNT_4_BIT)
                          .MoveInto(samples_);
        !chosen)
        return chosen;
    if (samples_ != VK_SAMPLE_COUNT_4_BIT)
        return Failed(ErrorCode::NotSupported, "this GPU cannot draw the city with 4 samples a pixel");
    LogInfo() << LogCategory() << "drawing with " << static_cast<uint32_t>(samples_) << " samples a pixel" << End();
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(TargetFormat())
                        .SetSamples(samples_)
                        .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT)
                        .SetDebugName("colour")
                        .Build(Device(), Allocator())
                        .MoveInto(colour_);
        !made)
        return made;
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(kDepthFormat)
        .SetSamples(samples_)
        .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT)
        .SetDebugName("depth")
        .Build(Device(), Allocator())
        .MoveInto(depth_);
}
//@@ step 17

Result<void> Skyline::MakeCity()
{
    // The meshes, one after another in one vertex buffer and one index buffer.
    std::vector<Common::Vertex3D> vertices;
    std::vector<uint32_t> indices;
    for (const Common::Mesh& mesh : Meshes())
    {
        vertices.insert(vertices.end(), mesh.vertices.begin(), mesh.vertices.end());
        indices.insert(indices.end(), mesh.indices.begin(), mesh.indices.end());
    }
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(vertices),
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "vertices")
                        .MoveInto(vertices_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(indices),
                                          VK_BUFFER_USAGE_INDEX_BUFFER_BIT, "indices")
                        .MoveInto(indices_);
        !made)
        return made;
    // The ground, then the buildings, row by row from the back (z = -42) to the front (z = 42).
    city_.clear();
    city_.push_back({{0.f, 0.f, 600.f, 0.f}, {Common::Colour::FromHex(0x2B2F2Au).AsVec3(), 0.f}});
    Common::CpuRandom random(seed_);
    for (uint32_t row = 0; row < kBlocks; ++row)
        for (uint32_t column = 0; column < kBlocks; ++column)
        {
            const float x = (static_cast<float>(column) - 3.5f) * kPlot;
            const float z = (static_cast<float>(row) - 3.5f) * kPlot;
            const float width = random.Range(6.f, 9.f);
            const float centre = std::exp(-(x * x + z * z) / 900.f);   // 1 in the middle, small at the edges
            const float height = (8.f + 52.f * centre) * random.Range(0.6f, 1.2f);
            const uint32_t wall = kWalls[random.Below(static_cast<uint32_t>(kWalls.size()))];
            const glm::vec3 walls = Common::Colour::FromHex(wall).AsVec3();
            city_.push_back({{x, z, width, height}, {walls, 1.f}});
        }
    return Resources::HostBuffer(Device(), Allocator(), std::span<const Building>(city_),
                                 VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "buildings")
        .MoveInto(buildings_);
}
//@@ step 18

Result<void> Skyline::MakeCommands()
{
    // Where each mesh is in the pool.
    const auto meshes = Meshes();
    std::array<uint32_t, 4> firstIndex{}, indexCount{};
    std::array<int32_t, 4> vertexOffset{};
    uint32_t index = 0u;
    int32_t vertex = 0;
    for (size_t s = 0; s < meshes.size(); ++s)
    {
        firstIndex[s]   = index;
        indexCount[s]   = static_cast<uint32_t>(meshes[s].indices.size());
        vertexOffset[s] = vertex;
        index += indexCount[s];
        vertex += static_cast<int32_t>(meshes[s].vertices.size());
    }
    // The buildings, nearest the eye first: then the depth test throws away what is hidden before it is shaded.
    std::vector<uint32_t> order(city_.size() - 1u);
    std::iota(order.begin(), order.end(), 1u);
    const auto distance = [&](uint32_t b) {
        return glm::length(glm::vec3(city_[b].place.x, 0.f, city_[b].place.y) - kEye);
    };
    std::stable_sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) { return distance(a) < distance(b); });
    // The ground first; then one command a building: its shape from its height, firstInstance its place in city_.
    std::vector<VkDrawIndexedIndirectCommand> commands;
    commands.push_back({indexCount[kGround], 1u, firstIndex[kGround], vertexOffset[kGround], 0u});
    for (uint32_t b : order)
    {
        const float height = city_[b].place.w;
        const Shape shape = height > 40.f ? kSpire : (height > 25.f ? kSetback : kBox);
        commands.push_back({indexCount[shape], 1u, firstIndex[shape], vertexOffset[shape], b});
    }
    drawCount_ = static_cast<uint32_t>(commands.size());
    // The one call checked as it will be recorded: every command from offset 0, 20 bytes apart. The GPU's limits, with
    // each feature only if this device was made with it.
    Commands::IndirectLimits limits = Commands::QueryIndirectLimits(Device().PhysicalHandle());
    limits.multiDrawIndirect =
        limits.multiDrawIndirect && Features().IsEnabled(&VkPhysicalDeviceFeatures::multiDrawIndirect);
    limits.drawIndirectFirstInstance =
        limits.drawIndirectFirstInstance && Features().IsEnabled(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);
    const VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
    const auto problems =
        Commands::ValidateIndirectDraw(drawCount_ * kStride, usage, 0u, drawCount_, kStride, kStride, limits);
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << drawCount_ << " draws in one call, " << drawCount_ * kStride << " bytes of commands"
              << End();
    return Resources::HostBuffer(Device(), Allocator(), std::span<const VkDrawIndexedIndirectCommand>(commands), usage,
                                 "commands")
        .MoveInto(commands_);
}
//@@ step 19

Result<void> Skyline::MakeCamera()
{
    // glm's projection: y up, depth 0 at the near plane and 1 at the far one. The viewport turns y over (Lesson 24).
    const float aspect = static_cast<float>(TargetWidth()) / static_cast<float>(TargetHeight());
    const glm::mat4 projection = glm::perspectiveRH_ZO(glm::radians(40.f), aspect, 1.f, 400.f);
    viewProjection_ = projection * Common::LookAt(kEye, kLookAt);
    viewport_ = Rasterizer::FlippedViewport(static_cast<float>(TargetWidth()), static_cast<float>(TargetHeight()));
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(Device().PhysicalHandle(), &properties);
    const auto problems = Rasterizer::ViewportProblems(viewport_, properties.limits);
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    return Ok();
}
//@@ step 20

Result<void> Skyline::MakePipeline()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_VERTEX_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, buildings_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);

    const Common::VertexLayout layout = Common::Vertex3D::Layout();
    Pipelines::GraphicsPipelineBuilder builder;
    builder.AddShader(ShaderPath("Shaders/city.vert"))
        .AddShader(ShaderPath("Shaders/city.frag"))
        .AddVertexBinding(0u, layout.stride);
    for (const auto& a : layout.attributes)
        builder.AddVertexAttribute(a.location, 0u, a.format, a.offset);
    return builder.SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .SetDepthFormat(kDepthFormat)
        .SetDepthTest(true, VK_COMPARE_OP_LESS)
        .SetDepthWrite(true)
        .SetSampleCount(samples_)
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4))
        .Build(Device())
        .MoveInto(pipeline_);
}
//@@ step 15

Result<void> Skyline::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    const VkImage target = frame.Target().Image();
//@@ step 16
    Resources::TransitionImage(cb, colour_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
//@@ step 15
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
//@@ step 15 until 16
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue  = Common::Colour::FromHex(kSky).AsClearValue();
//@@ step 16
    const VkRenderingAttachmentInfo colour = Rasterizer::MakeResolvingColorAttachment(
        colour_->View(), frame.Target().View(), Common::Colour::FromHex(kSky).AsClearColor());
    VkRenderingAttachmentInfo depth{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    depth.imageView               = depth_->View();
    depth.imageLayout             = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depth.loadOp                  = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth.storeOp                 = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.clearValue.depthStencil = {1.f, 0u};
//@@ step 15
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
//@@ step 16
    rendering.pDepthAttachment     = &depth;
//@@ step 15
    vkCmdBeginRendering(cb, &rendering);
//@@ step 20

    pipeline_->Bind(cb);
    vkCmdSetViewport(cb, 0u, 1u, &viewport_);
    const VkRect2D scissor = frame.Target().Area();
    vkCmdSetScissor(cb, 0u, 1u, &scissor);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4), &viewProjection_);
    vertices_->BindAsVertexBuffer(cb);
    indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexedIndirect(cb, commands_->Handle(), 0u, drawCount_, kStride);
//@@ step 15
    vkCmdEndRendering(cb);

    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
