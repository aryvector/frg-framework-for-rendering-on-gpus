//@@ step 13
#include "Painter.hpp"

#include <Common/Colour.hpp>
//@@ step 14
#include <Core/Log.hpp>
//@@ step 13
#include <Framework/Steps.hpp>
//@@ step 15
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 13
#include <Resources/Image.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 14
static_assert(sizeof(Painter::Stroke) == 48u, "Stroke must be the shader's 48-byte std430 struct");
static_assert(sizeof(Painter::Vertex) == 32u, "Vertex must be the shader's 32-byte std430 struct");

constexpr uint32_t kStrokes     = 5u;
constexpr uint32_t kMaxSections = 256u;   // --sections at most: the vertex region holds this many a stroke
//@@ step 15
constexpr uint32_t kGroup       = 64u;    // ribbons.comp's local size along x
//@@ step 14
// The paint buffer: the strokes at its start, the vertices from 1024, a multiple of 256, the largest
// minStorageBufferOffsetAlignment Vulkan allows, so the second binding's offset is aligned on any GPU.
constexpr VkDeviceSize kStrokeBytes  = kStrokes * sizeof(Painter::Stroke);
constexpr VkDeviceSize kVertexOffset = 1024u;
constexpr VkDeviceSize kVertexBytes  = kStrokes * kMaxSections * 2u * sizeof(Painter::Vertex);
//@@ step 13
constexpr uint32_t     kCanvas       = 0xF2E8D5u;   // the canvas, stored as it is
//@@ step 14

// The five strokes, painted in this order: each over the ones before.
constexpr std::array<uint32_t, kStrokes> kPaint{0x2A4BA0u, 0xB22234u, 0xD99A2Bu, 0x2E8B6Eu, 0x23211Fu};
constexpr std::array<std::array<float, 6>, kStrokes> kShapes{{
    // from x, from y, to x, to y, bend, half width
    {0.08f, 0.30f, 0.92f, 0.22f, 0.08f, 0.045f},
    {0.15f, 0.80f, 0.85f, 0.55f, -0.10f, 0.050f},
    {0.20f, 0.10f, 0.55f, 0.90f, 0.12f, 0.040f},
    {0.62f, 0.12f, 0.45f, 0.88f, -0.08f, 0.040f},
    {0.70f, 0.70f, 0.92f, 0.86f, 0.03f, 0.025f},
}};
//@@ step 15

// One side of a buffer barrier: the stage the work runs at, and what it does to the memory there.
struct Use final
{
    VkPipelineStageFlags2 stage{VK_PIPELINE_STAGE_2_NONE};
    VkAccessFlags2        access{VK_ACCESS_2_NONE};
};
constexpr Use kCopyWrite{VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT};
constexpr Use kComputeRead{VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT};
//@@ step 16
constexpr Use kComputeWrite{VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT};
constexpr Use kVertexRead{VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT, VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT};
//@@ step 15

// One buffer barrier on bytes offset to offset + size - 1, recorded as one dependency.
void RecordRange(VkCommandBuffer cb, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize size, const Use& before,
                 const Use& after)
{
    VkBufferMemoryBarrier2 b{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2};
    b.srcStageMask        = before.stage;
    b.srcAccessMask       = before.access;
    b.dstStageMask        = after.stage;
    b.dstAccessMask       = after.access;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.buffer              = buffer;
    b.offset              = offset;
    b.size                = size;
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.bufferMemoryBarrierCount = 1u;
    dependency.pBufferMemoryBarriers    = &b;
    vkCmdPipelineBarrier2(cb, &dependency);
}
//@@ step 13
} // namespace

//@@ step 13 until 14
Painter::Painter() : App("Painter", "Five brush strokes: copied in, turned into ribbons by compute, drawn from one buffer") {}
//@@ step 14
Painter::Painter() : App("Painter", "Five brush strokes: copied in, turned into ribbons by compute, drawn from one buffer")
{
    AddOption("sections", "How many cross-sections each stroke has, 2 to 256", sections_);
    AddOption("reverse", "Paint the strokes in the opposite order", reverse_);
}
//@@ step 13

Result<void> Painter::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations().ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 14
        {"buffers", [&] { return MakeBuffers(); }},
//@@ step 15
        {"set", [&] { return MakeSet(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 13
    });
}
//@@ step 14

Result<void> Painter::MakeBuffers()
{
    if (sections_ < 2u || sections_ > kMaxSections)
        return Failed(ErrorCode::InvalidArgument,
                      "--sections must be from 2 to " + std::to_string(kMaxSections) + ", got " + std::to_string(sections_));
    std::array<Stroke, kStrokes> strokes{};
    for (uint32_t i = 0; i < kStrokes; ++i)
    {
        const auto& s = kShapes[i];
        const Common::Colour c = Common::Colour::FromHex(kPaint[i]);
        strokes[i].from   = {s[0], s[1]};
        strokes[i].to     = {s[2], s[3]};
        strokes[i].colour = {c.r, c.g, c.b, 1.f};
        strokes[i].bend   = s[4];
        strokes[i].width  = s[5];
    }
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Stroke>(strokes),
                                          VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "strokes")
                        .MoveInto(strokes_);
        !made)
        return made;
    return Resources::BufferBuilder()
        .SetSize(kVertexOffset + kVertexBytes)
        .AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT)
        .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
        .SetDebugName("paint")
        .Build(Device(), Allocator())
        .MoveInto(paint_);
}
//@@ step 15

Result<void> Painter::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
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
        .WriteBuffer(0, paint_->Handle(), 0, kStrokeBytes, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1, paint_->Handle(), kVertexOffset, kVertexBytes, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Painter::MakePipelines()
{
//@@ step 15 until 16
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/ribbons.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(uint32_t))
        .Build(Device())
        .MoveInto(ribbons_);
//@@ step 16
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/ribbons.comp"))
                        .AddDescriptorSetLayout(*setLayout_)
                        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(uint32_t))
                        .Build(Device())
                        .MoveInto(ribbons_);
        !made)
        return made;
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/brush.vert"))
        .AddShader(ShaderPath("Shaders/brush.frag"))
        .AddVertexBinding(0, sizeof(Vertex))
        .AddVertexAttribute(0, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, position))
        .AddVertexAttribute(1, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, brush))
        .AddVertexAttribute(2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(Vertex, colour))
        .SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP)
        .AddColorAttachment(TargetFormat())
        .Build(Device())
        .MoveInto(brush_);
//@@ step 15
}
//@@ step 13

Result<void> Painter::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 14
    const VkBuffer paint = paint_->Handle();

    // 1. Transfer: the strokes into the start of the paint buffer.
    const VkBufferCopy copy{0u, 0u, kStrokeBytes};
    vkCmdCopyBuffer(cb, strokes_->Handle(), paint, 1u, &copy);
//@@ step 15
    RecordRange(cb, paint, 0u, kStrokeBytes, kCopyWrite, kComputeRead);

    // 2. Compute: each stroke into a ribbon of 2 x sections vertices, after the strokes in the same buffer.
    ribbons_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, ribbons_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, ribbons_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(uint32_t), &sections_);
    vkCmdDispatch(cb, (sections_ + kGroup - 1u) / kGroup, kStrokes, 1u);
//@@ step 16
    RecordRange(cb, paint, kVertexOffset, kVertexBytes, kComputeWrite, kVertexRead);
//@@ step 13

//@@ step 13 until 16
    // The canvas: one rendering that clears it.
//@@ step 16
    // 3. Draw: the canvas cleared, then each stroke a triangle strip read from the buffer, in order.
//@@ step 13
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView        = frame.Target().View();
    colour.imageLayout      = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp           = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp          = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue.color = Common::Colour::FromHex(kCanvas).AsClearColor();
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
//@@ step 16
    brush_->Bind(cb);
    frame.SetViewportAndScissor(cb);
    paint_->BindAsVertexBuffer(cb, 0u, kVertexOffset);
    const uint32_t perStroke = 2u * sections_;
    for (uint32_t k = 0; k < kStrokes; ++k)
    {
        const uint32_t stroke = reverse_ ? kStrokes - 1u - k : k;
        vkCmdDraw(cb, perStroke, 1u, stroke * perStroke, 0u);
    }
//@@ step 13
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
