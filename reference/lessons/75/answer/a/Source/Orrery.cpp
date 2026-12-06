//@@ step 8
#include "Orrery.hpp"

#include <Common/Colour.hpp>
//@@ step 9
#include <Core/Log.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 11
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 13
#include <Rasterizer/Multisample.hpp>
//@@ step 8
#include <Resources/Image.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kSky      = 0x0A0E1Fu;
//@@ step 9
constexpr uint32_t kSlots    = 8u;     // nodes the pool holds: the shaders' kMaxNodes
constexpr uint32_t kBodies   = 5u;
//@@ step 11
constexpr uint32_t kSegments = 48u;    // triangles in a body's disc: the shader's kSegments
//@@ step 9
static_assert(sizeof(Orrery::Node) == 32u, "the shaders' Node is 32 bytes");
//@@ step 11
static_assert(sizeof(Orrery::Push) == 24u, "the shaders' push block is 24 bytes");
//@@ step 9

struct Body final
{
    uint32_t slot;
    float    orbit, size, phase, speed;
    uint32_t colour;   // 0xRRGGBB
};
// The chain, first to last; each body sits in the pool at its slot, not in the chain's order.
constexpr std::array<Body, kBodies> kChain{{
    {5u, 0.f, 34.f, 0.0f, 0.0f, 0xFFC94Au},      // the sun, at the target's middle
    {2u, 150.f, 18.f, 0.4f, 0.011f, 0x4FA3FFu},  // a planet
    {7u, 58.f, 10.f, 2.0f, -0.047f, 0xE5E9F0u},  // its moon
    {0u, 24.f, 6.f, 4.0f, 0.13f, 0xFF6B6Bu},     // the moon's moon
    {3u, 11.f, 3.f, 1.0f, -0.29f, 0xA3E635u},    // and the last
}};

// 0xRRGGBB as the bytes red, green, blue, 255: what unpackUnorm4x8 reads back as (r, g, b, 1).
constexpr uint32_t Packed(uint32_t rgb) noexcept
{
    return ((rgb >> 16) & 0xFFu) | (rgb & 0xFF00u) | ((rgb & 0xFFu) << 16) | 0xFF000000u;
}
//@@ step 8
} // namespace

Orrery::Orrery() : App("Orrery", "A chain of orbiting bodies, a linked list walked by address in the shaders")
{
//@@ step 12
    AddOption("trail", "How many frames of each body's path its trail shows", trail_);
//@@ step 8
}

Result<void> Orrery::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress)
                 .Require(&VkPhysicalDeviceFeatures::shaderInt64);
             return CreateDevice(std::move(features));
         }},
//@@ step 9
        {"chain", [&] { return MakeChain(); }},
//@@ step 13
        {"samples", [&] { return MakeSamples(); }},
//@@ step 11
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Orrery::MakeChain()
{
    if (auto made = Resources::BufferBuilder()
                        .SetSize(kSlots * sizeof(Node) + 15u)   // room to start the nodes on a multiple of 16
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::HostVisible)
                        .SetDebugName("bodies")
                        .Build(Device(), Allocator())
                        .MoveInto(pool_);
        !made)
        return made;
    // The nodes point into their own buffer: its address is known only now that it exists.
    VkDeviceAddress first = 0u;
    if (auto asked = pool_->DeviceAddress().MoveInto(first); !asked)
        return asked;
    // The shaders read the nodes as 16-byte aligned, and the buffer's own address need not be: the nodes start at the
    // first multiple of 16 in it, at most 15 bytes in.
    const VkDeviceAddress pool = (first + 15u) / 16u * 16u;
    std::array<Node, kSlots> nodes{};
    for (uint32_t k = 0; k < kBodies; ++k)
    {
        const Body& b = kChain[k];
        const VkDeviceAddress next = k + 1u < kBodies ? pool + kChain[k + 1u].slot * sizeof(Node) : 0u;
        nodes[b.slot] = Node{next, b.orbit, b.size, b.phase, b.speed, Packed(b.colour), 0u};
    }
    head_ = pool + kChain[0].slot * sizeof(Node);
    LogInfo() << LogCategory() << "the chain starts at slot " << kChain[0].slot << ", " << (head_ - pool)
              << " bytes into the pool" << End();
    return pool_->Write(std::as_bytes(std::span(nodes)), pool - first);
}
//@@ step 13

Result<void> Orrery::MakeSamples()
{
    const std::array<VkFormat, 1> formats{TargetFormat()};
    if (auto chosen = Rasterizer::ChooseSampleCount(Device().PhysicalHandle(), formats, VK_SAMPLE_COUNT_4_BIT)
                          .MoveInto(samples_);
        !chosen)
        return chosen;
    if (samples_ != VK_SAMPLE_COUNT_4_BIT)
        return Failed(ErrorCode::NotSupported, "this GPU cannot draw the target's format with 4 samples a pixel");
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(TargetFormat())
        .SetSamples(samples_)
        .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT)
        .SetDebugName("samples")
        .Build(Device(), Allocator())
        .MoveInto(samplesImage_);
}
//@@ step 11

Result<void> Orrery::MakePipelines()
{
//@@ step 12
    if (auto made = Pipelines::GraphicsPipelineBuilder()
                        .AddShader(ShaderPath("Shaders/trail.vert"))
                        .AddShader(ShaderPath("Shaders/orrery.frag"))
                        .SetTopology(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP)
                        .SetColorFormat(TargetFormat())
//@@ step 13
                        .SetSampleCount(samples_)
//@@ step 12
                        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(Push))
                        .Build(Device())
                        .MoveInto(trails_);
        !made)
        return made;
//@@ step 11
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/orrery.vert"))
        .AddShader(ShaderPath("Shaders/orrery.frag"))
        .SetColorFormat(TargetFormat())
//@@ step 13
        .SetSampleCount(samples_)
//@@ step 11
        .SetCullMode(Pipelines::CullMode::None)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(Push))
        .Build(Device())
        .MoveInto(bodies_);
}
//@@ step 8

Result<void> Orrery::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

//@@ step 8 until 13
    // The target, cleared to the sky by the rendering that draws into it.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue.color = Common::Colour::FromHex(kSky).AsClearColor();
//@@ step 13
    // Drawn into 4 samples a pixel, cleared to the sky, and resolved into the target when the rendering ends.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, samplesImage_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    const VkRenderingAttachmentInfo colour = Rasterizer::MakeResolvingColorAttachment(
        samplesImage_->View(), frame.Target().View(), Common::Colour::FromHex(kSky).AsClearColor());
//@@ step 8
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
//@@ step 11
    frame.SetViewportAndScissor(cb);
    const Push push{head_, {static_cast<float>(TargetWidth()), static_cast<float>(TargetHeight())},
                    static_cast<float>(frame.Index()), trail_};
//@@ step 12
    // The trails first, under the bodies: body k's is instance k, for k from 1.
    trails_->Bind(cb);
    vkCmdPushConstants(cb, trails_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(Push), &push);
    vkCmdDraw(cb, trail_, kBodies - 1u, 0u, 1u);
//@@ step 11
    // The bodies: one disc an instance, instance k the k-th body of the chain.
    bodies_->Bind(cb);
    vkCmdPushConstants(cb, bodies_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(Push), &push);
    vkCmdDraw(cb, 3u * kSegments, kBodies, 0u, 0u);
//@@ step 8
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
