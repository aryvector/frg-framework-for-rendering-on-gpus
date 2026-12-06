//@@ step 14
#include "Soup.hpp"

#include <Common/Colour.hpp>
//@@ step 15
#include <Core/Log.hpp>
//@@ step 14
#include <Framework/Steps.hpp>
//@@ step 16
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 14
#include <Resources/Image.hpp>
//@@ step 17
#include <Sync/Sync.hpp>
//@@ step 14

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kBowl      = 0x10242Au;
//@@ step 15
constexpr uint32_t kStrands   = 64u;
constexpr uint32_t kLength    = 64u;                    // particles a strand, the head first
constexpr uint32_t kParticles = kStrands * kLength;     // 4096
//@@ step 16
constexpr uint32_t kGroup     = 64u;                    // the compute shader's local size
//@@ step 15
// The buffer: positions 0, positions 1 (a vec2 each), then the colours (a vec4 each).
constexpr VkDeviceSize kPositionBytes = kParticles * 8u;
constexpr VkDeviceSize kColourOffset  = 2u * kPositionBytes;
constexpr VkDeviceSize kSoupBytes     = kColourOffset + kParticles * 16u;
//@@ step 16
static_assert(sizeof(Soup::Move) == 24u, "the compute shader's push block is 24 bytes");
//@@ step 17
static_assert(sizeof(Soup::Draw) == 24u, "the vertex shader's push block is 24 bytes");
//@@ step 15

constexpr std::array<uint32_t, 8> kPalette{0xFF5D73u, 0xFFB347u, 0xF9F871u, 0x7CE38Bu,
                                           0x4CC9F0u, 0x7B8CFFu, 0xC77DFFu, 0xFF8FD8u};

// Where strand s's head is at time t: the compute shader's Head.
void Head(uint32_t s, float t, float& x, float& y)
{
    const float a = 6.2831853f * static_cast<float>(s) / static_cast<float>(kStrands);
    x = 256.f + 170.f * std::cos(a + 0.021f * t) + 50.f * std::cos(3.f * a - 0.053f * t);
    y = 256.f + 170.f * std::sin(a + 0.021f * t) + 50.f * std::sin(3.f * a - 0.053f * t);
}
//@@ step 14
} // namespace

Soup::Soup() : App("Soup", "Strands of particles in a bowl, read and written by address, drawn as points")
{
//@@ step 16
    AddOption("follow", "How far each particle goes, each frame, towards the one ahead of it (above 0, at most 1)",
              follow_);
//@@ step 14
}

Result<void> Soup::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             features.Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress)
                 .Require(&VkPhysicalDeviceFeatures::shaderInt64);
//@@ step 17
             features.Require(&VkPhysicalDeviceFeatures::largePoints);
//@@ step 14
             return CreateDevice(std::move(features));
         }},
//@@ step 15
        {"soup", [&] { return MakeSoup(); }},
//@@ step 16
        {"move", [&] { return MakeMove(); }},
//@@ step 17
        {"draw", [&] { return MakeDraw(); }},
//@@ step 14
    });
}
//@@ step 15

Result<void> Soup::MakeSoup()
{
    if (auto made = Resources::BufferBuilder()
                        .SetSize(kSoupBytes + 15u)   // room to start the soup on a multiple of 16
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::HostVisible)
                        .SetDebugName("soup")
                        .Build(Device(), Allocator())
                        .MoveInto(soup_);
        !made)
        return made;
    // Time 0: every particle of a strand at its head. Positions 0 is what frame 0 reads.
    std::vector<float> start(2u * kParticles);
    std::vector<float> colours(4u * kParticles);
    for (uint32_t s = 0; s < kStrands; ++s)
        for (uint32_t j = 0; j < kLength; ++j)
        {
            const uint32_t i = s * kLength + j;
            Head(s, 0.f, start[2u * i], start[2u * i + 1u]);
            const Common::Colour c = Common::Colour::FromHex(kPalette[s % kPalette.size()]);
            const float dim = 1.f - 0.75f * static_cast<float>(j) / static_cast<float>(kLength - 1u);
            colours[4u * i]      = c.r * dim;
            colours[4u * i + 1u] = c.g * dim;
            colours[4u * i + 2u] = c.b * dim;
            colours[4u * i + 3u] = 1.f;
        }
    // The shaders declare the arrays 16-byte aligned (buffer_reference_align), and the buffer's own address need not
    // be: the soup starts at the first multiple of 16 in it, at most 15 bytes in.
    VkDeviceAddress first = 0u;
    if (auto asked = soup_->DeviceAddress().MoveInto(first); !asked)
        return asked;
    const VkDeviceAddress base = (first + 15u) / 16u * 16u;
    const VkDeviceSize    at   = base - first;   // where the soup starts in the buffer
    if (auto written = soup_->Write(std::as_bytes(std::span(start)), at); !written)
        return written;
    if (auto written = soup_->Write(std::as_bytes(std::span(colours)), at + kColourOffset); !written)
        return written;
    // One soup, three addresses: where each array starts.
    positions_ = {base, base + kPositionBytes};
    colours_   = base + kColourOffset;
    LogInfo() << LogCategory() << "the soup: positions at +0 and +" << kPositionBytes << ", colours at +"
              << kColourOffset << ", " << kSoupBytes << " bytes" << End();
    return Ok();
}
//@@ step 16

Result<void> Soup::MakeMove()
{
    if (!(follow_ > 0.f && follow_ <= 1.f))
        return Failed(ErrorCode::InvalidArgument, "--follow must be above 0 and at most 1");
    groups_ = Pipelines::DispatchFor({kParticles, 1u, 1u}, {kGroup, 1u, 1u});
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/soup.comp"))
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Move))
        .Build(Device())
        .MoveInto(move_);
}
//@@ step 17

Result<void> Soup::MakeDraw()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/soup.vert"))
        .AddShader(ShaderPath("Shaders/soup.frag"))
        .SetTopology(VK_PRIMITIVE_TOPOLOGY_POINT_LIST)
        .SetColorFormat(TargetFormat())
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(Draw))
        .Build(Device())
        .MoveInto(draw_);
}
//@@ step 14

Result<void> Soup::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 16

    // The ring: the frame reads the positions the frame before wrote, and writes the other array.
    const VkDeviceAddress read    = positions_[ring_.SlotFor(frame.Index())];
    const VkDeviceAddress written = positions_[ring_.SlotFor(frame.Index() + 1u)];
    const Move move{read, written, static_cast<float>(frame.Index() + 1u), follow_};
    move_->Bind(cb);
    vkCmdPushConstants(cb, move_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Move), &move);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
//@@ step 17
    // The vertex shader reads what the compute shader wrote.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
//@@ step 14

    // The bowl: the target, cleared by the rendering that draws the points.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue.color = Common::Colour::FromHex(kBowl).AsClearColor();
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
//@@ step 17
    // The points: the positions this frame wrote and the colours, by two addresses into the one buffer.
    draw_->Bind(cb);
    frame.SetViewportAndScissor(cb);
    const Draw draw{written, colours_, {static_cast<float>(TargetWidth()), static_cast<float>(TargetHeight())}};
    vkCmdPushConstants(cb, draw_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(Draw), &draw);
    vkCmdDraw(cb, kParticles, 1u, 0u, 0u);
//@@ step 14
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
