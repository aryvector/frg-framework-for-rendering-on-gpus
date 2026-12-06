//@@ step 7
#include "Inspector.hpp"

#include <Common/Colour.hpp>
//@@ step 11
#include <Common/Vertices.hpp>
//@@ step 12
#include <Core/Log.hpp>
//@@ step 7
#include <Framework/Steps.hpp>
//@@ step 12
#include <GpuDriven/DrawGeneration.hpp>
//@@ step 8
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 7
#include <Resources/Image.hpp>
//@@ step 10
#include <Sync/Sync.hpp>
//@@ step 7

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kNight = 0x0B1622u, kWater = 0x16324Fu;
constexpr int32_t  kFieldLeft = 64;                       // the field, 384 x 384, is drawn from (64, 0) of the target
constexpr float    kWindowLo = 88.f, kWindowHi = 296.f;   // the window's corners, in the field's pixels, on both axes
//@@ step 12
constexpr uint32_t kLit = 0xFFC94Au, kUnlit = 0x1F2A38u;  // a tile for a problem read back, and one for none
//@@ step 9
constexpr uint32_t kObjects = 64u;    // an 8 x 8 grid
constexpr float    kRadius  = 21.f;   // a shape's corners, and its bounds
static_assert(sizeof(Inspector::Object) == 16u, "the shaders' Object is 16 bytes");
static_assert(sizeof(Inspector::Draws<64>) == 400u, "the shaders' block: 16 + 8 x 16 + 64 x 4 bytes");
static_assert(sizeof(Inspector::Region) == 20u, "the generator's push block is 20 bytes");
//@@ step 11
constexpr uint32_t kMeshes  = 5u;     // triangle, square, pentagon, hexagon, octagon: one command each
constexpr uint32_t kField   = 384u;
constexpr std::array<uint32_t, kMeshes> kSides{3u, 4u, 5u, 6u, 8u};
constexpr std::array<uint32_t, kMeshes> kColours{0xFF6B6Bu, 0xFFC94Au, 0xA3E635u, 0x4FA3FFu, 0xC792EAu};
//@@ step 9

// Object i of the grid: its centre in the field, its bounds, its mesh. The pentagons keep to the field's edge.
Inspector::Object ObjectAt(uint32_t i)
{
    const uint32_t column = i % 8u, row = i / 8u;
    constexpr std::array<uint32_t, 4> inner{0u, 1u, 3u, 4u};
    const bool edge = column == 0u || column == 7u || row == 0u || row == 7u;
    return {{24.f + 48.f * static_cast<float>(column), 24.f + 48.f * static_cast<float>(row)},
            kRadius, edge ? 2u : inner[(column + 2u * row) % 4u]};
}
//@@ step 12

// Lesson 85's test, on the CPU: the bounds, a circle, against the nearest point of the window.
bool Visible(const Inspector::Object& o)
{
    const glm::vec2 nearest = glm::clamp(o.centre, glm::vec2(kWindowLo), glm::vec2(kWindowHi));
    return glm::distance(o.centre, nearest) <= o.radius;
}

// Mesh m's place in the pool: a fan of kSides[m] triangles, three vertices each, after the meshes before it.
GpuDriven::MeshRange RangeOf(uint32_t m)
{
    GpuDriven::MeshRange range{0u, 3u * kSides[m]};
    for (uint32_t k = 0; k < m; ++k)
        range.firstVertex += 3u * kSides[k];
    return range;
}
//@@ step 8

// The test card: eight commands with one of each defect and the traps for a checker too eager, a list of 20 in room
// for 24, 64 objects. What the check must say of it is known.
constexpr Inspector::Draws<24> kCard{
    8u, 20u, 64u, 0u,
    {{6u, 4u, 0u, 0u}, {6u, 3u, 0u, 4u}, {6u, 5u, 0u, 15u}, {6u, 0u, 0u, 25u},
     {6u, 4u, 0u, 18u}, {6u, 0u, 0u, 10u}, {6u, 3u, 0u, 9u}, {6u, 2u, 0u, 5u}},
    {3u, 17u, 22u, 40u, 5u, 9u, 11u, 30u, 31u, 2u, 70u, 44u, 50u, 51u, 52u, 60u, 61u, 62u, 63u, 12u,
     0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu}};
static_assert(sizeof(kCard) == 240u, "the card: 16 + 8 x 16 + 24 x 4 bytes");
//@@ step 7

VkClearRect Rect(int32_t x, int32_t y, uint32_t w, uint32_t h) { return {{{x, y}, {w, h}}, 0u, 1u}; }
} // namespace

Inspector::Inspector() : App("Inspector", "Draw commands made on the GPU, and a check of them drawn beside what they drew")
{
    AddChoiceOption("mistake", "A mistake the generator makes: count (command 1 one instance too many) or late "
                               "(every range one count late)",
                    ChoiceTable<Mistake>{{"none", Mistake::None}, {"count", Mistake::Count}, {"late", Mistake::Late}},
                    mistake_, "none");
}

Result<void> Inspector::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations()
                 .Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)
                 .Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);
             return CreateDevice(std::move(features));
         }},
//@@ step 8
        {"check", [&] { return MakeCheck(); }},
//@@ step 9
        {"objects", [&] { return MakeObjects(); }},
        {"draws", [&] { return MakeDraws(); }},
        {"generator", [&] { return MakeGenerator(); }},
//@@ step 10
        {"live", [&] { return MakeLive(); }},
//@@ step 11
        {"pool", [&] { return MakePool(); }},
        {"shapes", [&] { return MakeShapes(); }},
//@@ step 7
    });
}
//@@ step 8

Result<void> Inspector::MakeCheck()
{
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::as_bytes(std::span(&kCard, 1u)),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "card")
                        .MoveInto(card_);
        !made)
        return made;
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(8u, 4u)
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("card report")
                        .Build(Device(), Allocator())
                        .MoveInto(cardReport_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(checkLayout_);
        !made)
        return made;
    // Three sets by the end: the card's, the scene's (Step 9) and the live report's (Step 10).
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(3)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*checkLayout_).MoveInto(cardSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, cardReport_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(1, card_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), cardSet_);
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/check.comp"))
        .AddDescriptorSetLayout(*checkLayout_)
        .SetDebugName("check")
        .Build(Device())
        .MoveInto(check_);
}

// One run of the check, the pipeline already bound: the report made writable, one group over it, then readable by
// the blit that shows it.
void Inspector::RecordCheck(VkCommandBuffer cb, VkImage report, VkDescriptorSet set) const
{
    Resources::TransitionImage(cb, report, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_GENERAL);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, check_->Layout(), 0, 1, &set, 0, nullptr);
    vkCmdDispatch(cb, 1u, 1u, 1u);
    Resources::TransitionImage(cb, report, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
}

// A report on the target, each of its 8 x 4 pixels a tile of 24, from (x, 400).
void Inspector::RecordReport(VkCommandBuffer cb, VkImage target, VkImage report, int32_t x) const
{
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {8, 4, 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[0]  = {x, 400, 0};
    blit.dstOffsets[1]  = {x + 192, 496, 1};
    vkCmdBlitImage(cb, report, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   1u, &blit, VK_FILTER_NEAREST);
}
//@@ step 9

Result<void> Inspector::MakeObjects()
{
    std::array<Object, kObjects> objects;
    for (uint32_t i = 0; i < kObjects; ++i)
        objects[i] = ObjectAt(i);
    return Resources::HostBuffer(Device(), Allocator(), std::span<const Object>(objects),
                                 VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "objects")
        .MoveInto(objects_);
}

Result<void> Inspector::MakeDraws()
{
    // No command yet, and a list that names no object: a slot the generator never writes stays 0xFFFFFFFF.
    Draws<64> none{};
    std::fill(std::begin(none.instances), std::end(none.instances), 0xFFFFFFFFu);
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::as_bytes(std::span(&none, 1u)),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT,
                                          "draws")
                        .MoveInto(draws_);
        !made)
        return made;
    const VkShaderStageFlags stages = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, stages)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, stages)
                        .Build(Device())
                        .MoveInto(sceneLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*sceneLayout_).MoveInto(sceneSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, objects_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1, draws_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), sceneSet_);
    return Ok();
}

Result<void> Inspector::MakeGenerator()
{
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/generate.comp"))
        .AddDescriptorSetLayout(*sceneLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Region))
        .SetDebugName("generator")
        .Build(Device())
        .MoveInto(generator_);
}
//@@ step 10

Result<void> Inspector::MakeLive()
{
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(8u, 4u)
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("live report")
                        .Build(Device(), Allocator())
                        .MoveInto(liveReport_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*checkLayout_).MoveInto(liveSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, liveReport_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(1, draws_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), liveSet_);
    return Ok();
}
//@@ step 11

Result<void> Inspector::MakePool()
{
    // Each mesh a fan about (0, 0), its corners on the unit circle, the first straight up (y is down).
    std::vector<Common::Vertex2DColour> pool;
    for (uint32_t m = 0; m < kMeshes; ++m)
    {
        const glm::vec3 colour = Common::Colour::FromHex(kColours[m]).AsVec3();
        const auto corner = [&](uint32_t k) {
            const float a = 6.2831853f * static_cast<float>(k) / static_cast<float>(kSides[m]);
            return glm::vec2(std::sin(a), -std::cos(a));
        };
        for (uint32_t k = 0; k < kSides[m]; ++k)
        {
            pool.push_back({{0.f, 0.f}, colour});
            pool.push_back({corner(k), colour});
            pool.push_back({corner(k + 1u), colour});
        }
    }
    return Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex2DColour>(pool),
                                 VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "pool")
        .MoveInto(pool_);
}

Result<void> Inspector::MakeShapes()
{
    const Common::VertexLayout layout = Common::Vertex2DColour::Layout();
    Pipelines::GraphicsPipelineBuilder builder;
    builder.AddShader(ShaderPath("Shaders/shape.vert"))
        .AddShader(ShaderPath("Shaders/shape.frag"))
        .AddVertexBinding(0u, layout.stride);
    for (const auto& a : layout.attributes)
        builder.AddVertexAttribute(a.location, 0u, a.format, a.offset);
    return builder.SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .AddDescriptorSetLayout(*sceneLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(float))
        .Build(Device())
        .MoveInto(shapes_);
}
//@@ step 12

// The draws the frame before left, read back and given to Lesson 93's check: what is wrong with them, in words.
Result<void> Inspector::ReadBack()
{
    if (auto read = draws_->Invalidate(); !read)
        return read;
    Draws<64> left;
    std::memcpy(&left, draws_->MappedData(), sizeof(left));
    GpuDriven::GeneratedDraws draws;
    draws.commands.assign(left.cmd, left.cmd + std::min(left.commandCount, 8u));
    draws.instances.assign(left.instances, left.instances + std::min(left.listSize, 64u));
    std::vector<uint32_t> visible, meshOfObject;
    for (uint32_t i = 0; i < kObjects; ++i)
    {
        const Object o = ObjectAt(i);
        meshOfObject.push_back(o.mesh);
        if (Visible(o))
            visible.push_back(i);
    }
    std::vector<GpuDriven::MeshRange> meshes;
    for (uint32_t m = 0; m < kMeshes; ++m)
        meshes.push_back(RangeOf(m));
    std::vector<std::string> problems = GpuDriven::ValidateGeneratedDraws(draws, visible, meshOfObject, meshes);
    if (problems != problems_)   // said when it changes, not every frame
    {
        LogInfo() << LogCategory() << "the draws read back: " << problems.size() << " problems" << End();
        for (const std::string& p : problems)
            LogInfo() << LogCategory() << "  " << p << End();
    }
    problems_ = std::move(problems);
    return Ok();
}
//@@ step 7

Result<void> Inspector::ExecuteIteration(Frame& frame)
{
//@@ step 12
    if (frame.Index() > 0u)
        if (auto read = ReadBack(); !read)
            return read;

//@@ step 7
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 9

    // The generator: cull, count, prefix sum, place.
    const Region region{{kWindowLo, kWindowLo}, {kWindowHi, kWindowHi}, static_cast<uint32_t>(mistake_)};
    generator_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, generator_->Layout(), 0, 1, &sceneSet_, 0, nullptr);
    vkCmdPushConstants(cb, generator_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(region), &region);
    vkCmdDispatch(cb, 1u, 1u, 1u);
//@@ step 10 until 11
    // What it wrote is read by the check.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
//@@ step 11
    // What it wrote is read by the check, as commands by the draw, and by the draw's vertex shader.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT |
                                  VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT);
//@@ step 12
    // And by the CPU, a frame on: the first link of a read-back's chain.
    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 8

//@@ step 8 until 10
    // The check, over the test card.
//@@ step 10
    // The check, twice: over the test card, whose report is known, and over what the generator just wrote.
//@@ step 8
    check_->Bind(cb);
    RecordCheck(cb, cardReport_->Handle(), cardSet_);
//@@ step 10
    RecordCheck(cb, liveReport_->Handle(), liveSet_);
//@@ step 7

    // The field: night, and the window's water.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue  = Common::Colour::FromHex(kNight).AsClearValue();
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
    VkClearAttachment paint{VK_IMAGE_ASPECT_COLOR_BIT, 0u, Common::Colour::FromHex(kWater).AsClearValue()};
    const uint32_t side = static_cast<uint32_t>(kWindowHi - kWindowLo);
    const VkClearRect window = Rect(kFieldLeft + static_cast<int32_t>(kWindowLo), static_cast<int32_t>(kWindowLo), side, side);
    vkCmdClearAttachments(cb, 1u, &paint, 1u, &window);
//@@ step 12

    // A tile down the left edge for each problem read back: lit, or not.
    for (uint32_t k = 0; k < 8u; ++k)
    {
        paint.clearValue = Common::Colour::FromHex(k < problems_.size() ? kLit : kUnlit).AsClearValue();
        const VkClearRect tile = Rect(20, 72 + 32 * static_cast<int32_t>(k), 24u, 24u);
        vkCmdClearAttachments(cb, 1u, &paint, 1u, &tile);
    }
//@@ step 11

    // The shapes: every command of the buffer in one call, in the field's own viewport.
    const VkViewport viewport{static_cast<float>(kFieldLeft), 0.f, static_cast<float>(kField), static_cast<float>(kField),
                              0.f, 1.f};
    const VkRect2D scissor{{kFieldLeft, 0}, {kField, kField}};
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &scissor);
    const float turn = 0.05f * static_cast<float>(frame.Index());
    shapes_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, shapes_->Layout(), 0, 1, &sceneSet_, 0, nullptr);
    vkCmdPushConstants(cb, shapes_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(turn), &turn);
    pool_->BindAsVertexBuffer(cb);
    vkCmdDrawIndirect(cb, draws_->Handle(), offsetof(Draws<64>, cmd), kMeshes, sizeof(VkDrawIndirectCommand));
//@@ step 7
    vkCmdEndRendering(cb);

//@@ step 7 until 8
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 8 until 10
    // The card's report under the field, on the left.
//@@ step 10
    // The two reports under the field: the card's on the left, the live one on the right.
//@@ step 8
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    RecordReport(cb, target, cardReport_->Handle(), 40);
//@@ step 10
    RecordReport(cb, target, liveReport_->Handle(), 280);
//@@ step 8
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 7
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
