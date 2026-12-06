/**
 * @file    Test45Multisample.cpp
 * @brief   Lesson 45: multisampling and resolve. Two more Vulkan 1.0 features reach the device and are checked by Build;
 *          what the device can draw with several samples is read, a sample count is chosen for a set of attachments,
 *          the resolve rules are checked by themselves, and then the GPU draws into multisampled images and resolves
 *          them through the engine's attachments. The tests are in the order the lesson writes the code.
 */
#include "TestSupport.hpp"
#include "GpuCanvas.hpp"
#include "Test45Spirv.hpp"
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Rasterizer/Multisample.hpp>
#include <Rasterizer/Rasterization.hpp>
#include <Commands/Recording.hpp>
#include <Core/VkNames.hpp>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;
using namespace FRG::Rasterizer;

namespace
{
using Tri = std::array<FramebufferPosition, 3>;

bool Has(const std::vector<std::string>& messages, const char* text)
{
    return std::any_of(messages.begin(), messages.end(), [&](const std::string& m) { return m.find(text) != std::string::npos; });
}
std::string All(const std::vector<std::string>& messages)
{
    std::string s;
    for (const auto& m : messages) s += "\n    " + m;
    return s.empty() ? " none" : s;
}

// Every integer colour format of Vulkan 1.0's VkFormat (values 1 to 184), from vk.xml: no depth or stencil, and every
// component's numericFormat UINT or SINT.
constexpr VkFormat kIntegerFormats[] = {
    VK_FORMAT_R8_UINT, VK_FORMAT_R8_SINT, VK_FORMAT_R8G8_UINT, VK_FORMAT_R8G8_SINT, VK_FORMAT_R8G8B8_UINT, VK_FORMAT_R8G8B8_SINT,
    VK_FORMAT_B8G8R8_UINT, VK_FORMAT_B8G8R8_SINT, VK_FORMAT_R8G8B8A8_UINT, VK_FORMAT_R8G8B8A8_SINT, VK_FORMAT_B8G8R8A8_UINT,
    VK_FORMAT_B8G8R8A8_SINT, VK_FORMAT_A8B8G8R8_UINT_PACK32, VK_FORMAT_A8B8G8R8_SINT_PACK32, VK_FORMAT_A2R10G10B10_UINT_PACK32,
    VK_FORMAT_A2R10G10B10_SINT_PACK32, VK_FORMAT_A2B10G10R10_UINT_PACK32, VK_FORMAT_A2B10G10R10_SINT_PACK32, VK_FORMAT_R16_UINT,
    VK_FORMAT_R16_SINT, VK_FORMAT_R16G16_UINT, VK_FORMAT_R16G16_SINT, VK_FORMAT_R16G16B16_UINT, VK_FORMAT_R16G16B16_SINT,
    VK_FORMAT_R16G16B16A16_UINT, VK_FORMAT_R16G16B16A16_SINT, VK_FORMAT_R32_UINT, VK_FORMAT_R32_SINT, VK_FORMAT_R32G32_UINT,
    VK_FORMAT_R32G32_SINT, VK_FORMAT_R32G32B32_UINT, VK_FORMAT_R32G32B32_SINT, VK_FORMAT_R32G32B32A32_UINT,
    VK_FORMAT_R32G32B32A32_SINT, VK_FORMAT_R64_UINT, VK_FORMAT_R64_SINT, VK_FORMAT_R64G64_UINT, VK_FORMAT_R64G64_SINT,
    VK_FORMAT_R64G64B64_UINT, VK_FORMAT_R64G64B64_SINT, VK_FORMAT_R64G64B64A64_UINT, VK_FORMAT_R64G64B64A64_SINT};

// A device that can do multisampling's optional parts, where the GPU offers them.
auto WithBoth = [](DeviceBuilder& b) { b.SetSampleRateShading(true).SetAlphaToOne(true); };
VkPhysicalDeviceFeatures Offered(const Device& d)
{
    VkPhysicalDeviceFeatures f{};
    vkGetPhysicalDeviceFeatures(d.PhysicalHandle(), &f);
    return f;
}

// A pipeline drawing white (`mask`: white with gl_SampleMask[0] from a push constant; `sampleId`: gl_SampleID / 3; `uint`:
// the integer 10, with gl_SampleMask[0] from a push constant), a vec4 clip position a vertex, both faces drawn.
enum class Frag { White, Mask, SampleId, Uint };
GraphicsPipelineBuilder Pipe(Frag frag, VkSampleCountFlagBits samples, VkFormat colour = VK_FORMAT_R8G8B8A8_UNORM)
{
    std::span<const uint32_t> code = test45::k_white_frag;
    if (frag == Frag::Mask) code = test45::k_mask_frag;
    if (frag == Frag::SampleId) code = test45::k_sampleid_frag;
    if (frag == Frag::Uint) code = test45::k_umask_frag;
    GraphicsPipelineBuilder b;
    b.AddShader(std::span<const uint32_t>(test45::k_pos4_vert), ShaderStage::Vertex).AddShader(code, ShaderStage::Fragment)
     .AddVertexBinding(0u, 16u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u)
     .SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetCullMode(CullMode::None)
     .AddColorAttachment(colour, BlendMode::Opaque).SetSampleCount(samples);
    if (frag == Frag::Mask || frag == Frag::Uint) b.AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 4u);
    return b;
}
// Triangles in pixels, as clip coordinates for the 16 by 16 viewport: x_clip = x / 8 - 1.
std::vector<float> Clip(const std::vector<Tri>& tris)
{
    std::vector<float> d;
    for (const Tri& t : tris)
        for (const FramebufferPosition& p : t) d.insert(d.end(), {p.x / 8.0f - 1.0f, p.y / 8.0f - 1.0f, p.z, 1.0f});
    return d;
}
const std::vector<Tri> kWhole{Tri{{{0, 0, 0.25f}, {16, 0, 0.25f}, {0, 16, 0.25f}}}, Tri{{{16, 0, 0.25f}, {16, 16, 0.25f}, {0, 16, 0.25f}}}};
const std::vector<Tri> kEdge{Tri{{{1.0f, 1.0f, 0.25f}, {15.0f, 5.0f, 0.25f}, {5.0f, 15.0f, 0.25f}}}};

Image Target(FRG::Test::Canvas& c, VkFormat format, VkSampleCountFlagBits samples, VkImageUsageFlags more = 0u)
{
    const bool depth = (AspectFromFormat(format) & VK_IMAGE_ASPECT_DEPTH_BIT) != 0u;
    auto im = ImageBuilder().SetExtent(FRG::Test::kSide, FRG::Test::kSide).SetFormat(format).SetSamples(samples)
                  .AddUsage((depth ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) | more)
                  .Build(c.gpu.device, *c.allocator);
    REQUIRE_MESSAGE(im, "the image could not be made: " << (im ? "" : im.GetError().Detail()));
    return std::move(im).Value();
}

// What a draw into 4-sample images left after the resolve: the colour (4 bytes a pixel) and, with a depth image, the depth.
struct Resolved { std::vector<uint32_t> colour; std::vector<float> depth; };

// Draws `tris` with `pipeline` into a 16 by 16 image of `samples` of `format`, cleared to 0, resolved with your
// MakeResolvingColorAttachment and `mode` into a single-sampled image. With `depth`, a D32_SFLOAT image of as many samples
// too, cleared to 1 and resolved with your MakeResolvingDepthAttachment and SAMPLE_ZERO. With `transient`, the multisampled
// images are made by MakeMultisampledAttachment instead.
Resolved DrawResolved(FRG::Test::Canvas& c, const Pipeline& pipeline, VkFormat format, VkSampleCountFlagBits samples, VkResolveModeFlagBits mode,
                      const std::vector<Tri>& tris, int mask = -1, bool depth = false, bool transient = false)
{
    auto Made = [&](VkFormat f) {
        auto im = MakeMultisampledAttachment(c.gpu.device, *c.allocator, f, FRG::Test::kSide, FRG::Test::kSide, samples);
        REQUIRE_MESSAGE(im, "MakeMultisampledAttachment failed: " << (im ? "" : im.GetError().Detail()));
        return std::move(im).Value();
    };
    Image ms = transient ? Made(format) : Target(c, format, samples), one = Target(c, format, VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    std::optional<Image> dms, done;
    if (depth) { dms.emplace(transient ? Made(VK_FORMAT_D32_SFLOAT) : Target(c, VK_FORMAT_D32_SFLOAT, samples)); done.emplace(Target(c, VK_FORMAT_D32_SFLOAT, VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_USAGE_TRANSFER_SRC_BIT)); }
    const std::vector<float> d = Clip(tris);
    const Buffer vb = FRG::Test::VertexBuffer(c, d);
    auto rb = BufferBuilder().SetSize(FRG::Test::kSide * FRG::Test::kSide * 8u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostCached).Build(c.gpu.device, *c.allocator);
    REQUIRE(rb);
    const VkRenderingAttachmentInfo ca = MakeResolvingColorAttachment(ms.View(), one.View(), VkClearColorValue{}, mode);
    const VkRenderingAttachmentInfo da = depth ? MakeResolvingDepthAttachment(dms->View(), done->View(), 1.0f, VK_RESOLVE_MODE_SAMPLE_ZERO_BIT)
                                               : VkRenderingAttachmentInfo{};
    auto ran = ImmediateSubmit(c.gpu.device, *c.pool, [&](VkCommandBuffer cb) {
        for (VkImage im : {ms.Handle(), one.Handle()})
            FRG::Test::Transition(cb, im, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        if (depth)
            for (VkImage im : {dms->Handle(), done->Handle()})
                FRG::Test::Transition(cb, im, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
        VkRenderingInfo ri{};
        ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, {FRG::Test::kSide, FRG::Test::kSide}}; ri.layerCount = 1u;
        ri.colorAttachmentCount = 1u; ri.pColorAttachments = &ca; ri.pDepthAttachment = depth ? &da : nullptr;
        vkCmdBeginRendering(cb, &ri);
        pipeline.Bind(cb);
        const VkViewport vp{0.f, 0.f, float(FRG::Test::kSide), float(FRG::Test::kSide), 0.f, 1.f};
        const VkRect2D sc{{0, 0}, {FRG::Test::kSide, FRG::Test::kSide}};
        vkCmdSetViewport(cb, 0u, 1u, &vp);
        vkCmdSetScissor(cb, 0u, 1u, &sc);
        if (mask >= 0) vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 4u, &mask);
        const VkBuffer b = vb.Handle(); const VkDeviceSize zero = 0u;
        vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
        vkCmdDraw(cb, uint32_t(d.size() / 4u), 1u, 0u, 0u);
        vkCmdEndRendering(cb);
        FRG::Test::Transition(cb, one.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {FRG::Test::kSide, FRG::Test::kSide, 1u};
        vkCmdCopyImageToBuffer(cb, one.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb->Handle(), 1u, &region);
        if (depth) {
            FRG::Test::Transition(cb, done->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            region.imageSubresource = {VK_IMAGE_ASPECT_DEPTH_BIT, 0u, 0u, 1u};
            region.bufferOffset = FRG::Test::kSide * FRG::Test::kSide * 4u;
            vkCmdCopyImageToBuffer(cb, done->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb->Handle(), 1u, &region);
        }
    });
    REQUIRE_MESSAGE(ran, "the draw was not submitted: " << (ran ? "" : ran.GetError().Detail()));
    const auto* px = static_cast<const uint32_t*>(rb->MappedData());
    Resolved r;
    r.colour.assign(px, px + FRG::Test::kSide * FRG::Test::kSide);
    if (depth) {
        r.depth.resize(FRG::Test::kSide * FRG::Test::kSide);
        std::memcpy(r.depth.data(), px + FRG::Test::kSide * FRG::Test::kSide, r.depth.size() * 4u);
    }
    return r;
}
uint32_t Red(const std::vector<uint32_t>& px, uint32_t x, uint32_t y) { return FRG::Test::At(px, x, y) & 0xFFu; }
} // namespace

TEST_SUITE("L45")
{
// ------------------------------------------------------------------ two more features

FRG_TEST("The device builder records sampleRateShading and alphaToOne",
         "Both are Vulkan 1.0 features like Lessons 23 to 26's: off unless asked for.",
         "Two setters, and two rows in Lesson 23's table of Vulkan 1.0 features.")
{
    CHECK_FALSE(DeviceBuilder().Desc().features.sampleRateShading);
    CHECK_FALSE(DeviceBuilder().Desc().features.alphaToOne);
    DeviceBuilder b;
    WithBoth(b);
    CHECK(b.Desc().features.sampleRateShading);
    CHECK(b.Desc().features.alphaToOne);
}

FRG_TEST("sampleRateShading reaches the device, and gl_SampleID runs the shader once a sample",
         "On a device made with SetSampleRateShading(true), a shader that reads gl_SampleID runs for each of the 4 samples: "
         "each writes its own number, 0 to 3 over 3, and the resolve averages them to a half, with no validation error.",
         "A validation error naming the shader module means sampleRateShading did not reach the device: is its row in the table?")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto plain = FRG::Test::MakeCanvas();
        FRG_REQUIRE_GPU_SUPPORT(Offered(plain->gpu.device).sampleRateShading == VK_TRUE, "the GPU lacks sampleRateShading");
        // The tests' own canvas of Lesson 25, which draws into 4 samples and resolves them by hand.
        FRG::Test::CanvasOptions o;
        o.samples = VK_SAMPLE_COUNT_4_BIT;
        o.tweak = [](DeviceBuilder& b) { b.SetSampleRateShading(true); };
        auto canvas = FRG::Test::MakeCanvas(o);
        CHECK(canvas->gpu.device.EnabledFeatures().sampleRateShading);
        const auto p = Pipe(Frag::SampleId, VK_SAMPLE_COUNT_4_BIT).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(p, "Build failed: " << (p ? "" : p.GetError().Detail()));
        const std::vector<float> d = Clip(kWhole);
        const Buffer vb = FRG::Test::VertexBuffer(*canvas, d);
        const auto px = FRG::Test::Draw(*canvas, *p, [&](VkCommandBuffer cb) {
            const VkBuffer b = vb.Handle(); const VkDeviceSize zero = 0u;
            vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
            vkCmdDraw(cb, uint32_t(d.size() / 4u), 1u, 0u, 0u);
        });
        const uint32_t v = Red(px, 8u, 8u);
        CHECK_MESSAGE((v == 127u || v == 128u), "pixel (8, 8) is " << v << ": the average of 0, 1/3, 2/3 and 1 is 127.5 of 255");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("alphaToOne reaches the device when it is offered",
         "With SetAlphaToOne(true), EnabledFeatures says alphaToOne is on: Build compares a pipeline with it.",
         "The row in the table reports the feature back through EnabledFeatures.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto plain = FRG::Test::MakeCanvas();
        FRG_REQUIRE_GPU_SUPPORT(Offered(plain->gpu.device).alphaToOne == VK_TRUE, "the GPU lacks alphaToOne");
        auto canvas = FRG::Test::MakeCanvas(false, [](DeviceBuilder& b) { b.SetAlphaToOne(true); });
        CHECK(canvas->gpu.device.EnabledFeatures().alphaToOne);
        CHECK_FALSE(canvas->gpu.device.EnabledFeatures().sampleRateShading);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ what a pipeline needs of the device

FRG_TEST("MissingDeviceFeatures names sampleRateShading for sample shading and alphaToOne for alpha to one",
         "Sample shading without sampleRateShading is invalid (VUID-VkPipelineMultisampleStateCreateInfo-sampleShadingEnable-00784), "
         "and so is alpha to one without alphaToOne (-alphaToOneEnable-00785).",
         "Two more rules, each on one field of desc.multisample and one feature.")
{
    DeviceFeatures none, both;
    both.sampleRateShading = both.alphaToOne = true;
    const auto shading = MissingDeviceFeatures(GraphicsPipelineBuilder().SetSampleShading(true, 1.0f).Desc(), none);
    CHECK(Has(shading, "sampleRateShading"));
    CHECK(Has(shading, "SetSampleRateShading(true)"));
    const auto one = MissingDeviceFeatures(GraphicsPipelineBuilder().SetAlphaToOne(true).Desc(), none);
    CHECK(Has(one, "alphaToOne"));
    CHECK(Has(one, "SetAlphaToOne(true)"));
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().SetSampleShading(true, 1.0f).SetAlphaToOne(true).Desc(), both).empty());
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().SetSampleShading(false).SetAlphaToOne(false).Desc(), none).empty());
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().SetSampleShading(true, 1.0f).SetAlphaToOne(true).Desc(), none).size() == 2u);
}

FRG_TEST("Build refuses sample shading on a device without sampleRateShading",
         "Refused by Build, the pipeline fails the same way on every GPU, with the setter that fixes it in the message.",
         "Lesson 23's check in Build already calls MissingDeviceFeatures: the new rule is enough.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        const auto pipeline = Pipe(Frag::White, VK_SAMPLE_COUNT_4_BIT).SetSampleShading(true, 1.0f).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(!pipeline, "Build made the pipeline: sample shading was not compared with the device's features");
        const bool named = pipeline.GetError().Code() == ErrorCode::FeatureUnsupported &&
                           pipeline.GetError().Detail().find("SetSampleRateShading") != std::string::npos;
        CHECK_MESSAGE(named, "the error is " << NameOf(pipeline.GetError().Code()) << ": " << pipeline.GetError().Detail());
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ what the device can draw with

FRG_TEST("ReadMultisampleLimits reads the counts every device must offer",
         "The specification requires 1 and 4 samples for colour, depth and stencil attachments, 1 for integer colour, and "
         "SAMPLE_ZERO among the depth and stencil resolve modes; the limits read must say so, and match the properties.",
         "VkPhysicalDeviceVulkan12Properties, chained to VkPhysicalDeviceProperties2, holds the integer counts and the resolve modes.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        const MultisampleLimits l = ReadMultisampleLimits(canvas->gpu.device.PhysicalHandle());
        const VkSampleCountFlags oneAndFour = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;
        CHECK((l.color & oneAndFour) == oneAndFour);
        CHECK((l.depth & oneAndFour) == oneAndFour);
        CHECK((l.stencil & oneAndFour) == oneAndFour);
        CHECK((l.integerColor & VK_SAMPLE_COUNT_1_BIT) != 0u);
        CHECK((l.depthResolveModes & VK_RESOLVE_MODE_SAMPLE_ZERO_BIT) != 0u);
        CHECK((l.stencilResolveModes & VK_RESOLVE_MODE_SAMPLE_ZERO_BIT) != 0u);
        const VkPhysicalDeviceLimits& limits = canvas->gpu.device.Properties().limits;
        CHECK(l.color == limits.framebufferColorSampleCounts);
        CHECK(l.depth == limits.framebufferDepthSampleCounts);
        CHECK(l.stencil == limits.framebufferStencilSampleCounts);
        VkPhysicalDeviceVulkan12Properties p12{};
        p12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_PROPERTIES;
        VkPhysicalDeviceProperties2 p{};
        p.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
        p.pNext = &p12;
        vkGetPhysicalDeviceProperties2(canvas->gpu.device.PhysicalHandle(), &p);
        CHECK(l.integerColor == p12.framebufferIntegerColorSampleCounts);
        CHECK(l.depthResolveModes == p12.supportedDepthResolveModes);
        CHECK(l.stencilResolveModes == p12.supportedStencilResolveModes);
        CHECK(l.independentResolveNone == (p12.independentResolveNone == VK_TRUE));
        CHECK(l.independentResolve == (p12.independentResolve == VK_TRUE));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("HighestSampleCount takes the largest allowed count not above the most wanted",
         "A renderer asks for 8 and draws with what the device has: 4 if it has 1 and 4, never more than asked, and 1 when "
         "nothing else fits.",
         "Walk the bits from 64 down; the first that is allowed and not above the limit wins. 1 is the answer of last resort.")
{
    const VkSampleCountFlags oneFour = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;
    CHECK(HighestSampleCount(oneFour, VK_SAMPLE_COUNT_64_BIT) == VK_SAMPLE_COUNT_4_BIT);
    CHECK(HighestSampleCount(oneFour, VK_SAMPLE_COUNT_8_BIT) == VK_SAMPLE_COUNT_4_BIT);
    CHECK(HighestSampleCount(oneFour, VK_SAMPLE_COUNT_4_BIT) == VK_SAMPLE_COUNT_4_BIT);
    CHECK(HighestSampleCount(oneFour, VK_SAMPLE_COUNT_2_BIT) == VK_SAMPLE_COUNT_1_BIT);
    CHECK(HighestSampleCount(0x7Fu, VK_SAMPLE_COUNT_8_BIT) == VK_SAMPLE_COUNT_8_BIT);
    CHECK(HighestSampleCount(0x7Fu, VK_SAMPLE_COUNT_64_BIT) == VK_SAMPLE_COUNT_64_BIT);
    CHECK(HighestSampleCount(VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_16_BIT, VK_SAMPLE_COUNT_8_BIT) == VK_SAMPLE_COUNT_1_BIT);
    CHECK(HighestSampleCount(0u, VK_SAMPLE_COUNT_4_BIT) == VK_SAMPLE_COUNT_1_BIT);
    CHECK(HighestSampleCount(oneFour, VK_SAMPLE_COUNT_1_BIT) == VK_SAMPLE_COUNT_1_BIT);
}

FRG_TEST("CommonSampleCounts keeps the counts every attachment allows",
         "Attachments drawn together share one sample count, so only a count all of them allow will do: the AND of their "
         "counts. Made-up counts here, as other GPUs have them; on the course's GPU every attachment format Lesson 45 measured "
         "allows 1 and 4.",
         "Start from every bit, ~VkSampleCountFlags{0u}, and AND each in; with nothing to AND, every bit stays.")
{
    const VkSampleCountFlags oneFour = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;
    const VkSampleCountFlags upToEight = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_2_BIT | VK_SAMPLE_COUNT_4_BIT | VK_SAMPLE_COUNT_8_BIT;
    const VkSampleCountFlags a[] = {oneFour, upToEight};
    CHECK(CommonSampleCounts(a) == oneFour);
    const VkSampleCountFlags b[] = {upToEight, VK_SAMPLE_COUNT_1_BIT};
    CHECK(CommonSampleCounts(b) == VK_SAMPLE_COUNT_1_BIT);
    const VkSampleCountFlags c[] = {upToEight, oneFour, upToEight};
    CHECK(CommonSampleCounts(c) == oneFour);                        // the middle one counts as much as the last
    const VkSampleCountFlags d[] = {VK_SAMPLE_COUNT_2_BIT, VK_SAMPLE_COUNT_4_BIT};
    CHECK(CommonSampleCounts(d) == 0u);                             // nothing in common
    CHECK(CommonSampleCounts(std::span<const VkSampleCountFlags>{}) == ~VkSampleCountFlags{0u});
    CHECK(HighestSampleCount(CommonSampleCounts(a), VK_SAMPLE_COUNT_8_BIT) == VK_SAMPLE_COUNT_4_BIT);
}

FRG_TEST("IsIntegerColorFormat is true for exactly the integer colour formats",
         "An integer colour attachment is resolved with SAMPLE_ZERO and every other colour attachment with AVERAGE: the "
         "test is every Vulkan 1.0 format, 1 to 184, against the list taken from vk.xml.",
         "The name ends in _UINT or _SINT, perhaps followed by _PACKnn; and S8_UINT, D16_UNORM_S8_UINT, D24_UNORM_S8_UINT "
         "and D32_SFLOAT_S8_UINT end in _UINT too, but have stencil.")
{
    std::string wrong;
    for (int v = 1; v <= 184; ++v) {
        const VkFormat f = VkFormat(v);
        const bool expected = std::find(std::begin(kIntegerFormats), std::end(kIntegerFormats), f) != std::end(kIntegerFormats);
        if (IsIntegerColorFormat(f) != expected) wrong += "\n    " + std::string(NameOf(f)) + (expected ? ": integer, but false" : ": not integer, but true");
    }
    CHECK_MESSAGE(wrong.empty(), "wrong for:" << wrong);
    CHECK_FALSE(IsIntegerColorFormat(VK_FORMAT_UNDEFINED));
}

FRG_TEST("ImageSampleCounts reports a format's counts, at least its kind's limit",
         "The specification makes the counts of a colour attachment format a superset of framebufferColorSampleCounts (of "
         "the integer limit for an integer format), and a depth format's a superset of framebufferDepthSampleCounts. A "
         "format the device cannot make with that usage is NotSupported, named.",
         "vkGetPhysicalDeviceImageFormatProperties, 2D, optimal tiling, no flags; VK_ERROR_FORMAT_NOT_SUPPORTED is the "
         "answer \"no such image\".")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        const VkPhysicalDevice phys = canvas->gpu.device.PhysicalHandle();
        const MultisampleLimits l = ReadMultisampleLimits(phys);
        const auto rgba = ImageSampleCounts(phys, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
        REQUIRE_MESSAGE(rgba, rgba.GetError().Detail());
        CHECK((*rgba & l.color) == l.color);
        const auto uint = ImageSampleCounts(phys, VK_FORMAT_R32_UINT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
        REQUIRE_MESSAGE(uint, uint.GetError().Detail());
        CHECK((*uint & l.integerColor) == l.integerColor);
        // Not D32_SFLOAT by name: a GPU must have one of D24_UNORM_S8_UINT and D32_SFLOAT_S8_UINT, both candidates here.
        const auto depthFormat = canvas->gpu.device.FindSupportedDepthFormat();
        REQUIRE_MESSAGE(depthFormat, depthFormat.GetError().Detail());
        const auto depth = ImageSampleCounts(phys, *depthFormat, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
        REQUIRE_MESSAGE(depth, depth.GetError().Detail());
        CHECK((*depth & l.depth) == l.depth);
        const auto bad = ImageSampleCounts(phys, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
        REQUIRE_MESSAGE(!bad, "a colour format as a depth attachment gave counts " << (bad ? *bad : 0u));
        CHECK(bad.GetError().Code() == ErrorCode::NotSupported);
        CHECK(bad.GetError().Detail().find("VK_FORMAT_R8G8B8A8_UNORM") != std::string::npos);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("ChooseSampleCount takes the highest count every attachment can have, at most the one wanted",
         "A colour and a depth attachment drawn together need one sample count both can have: the AND of their counts, "
         "then HighestSampleCount. No attachments is InvalidArgument, and a format that cannot be an attachment passes its "
         "error on.",
         "Colour usage for a colour format, depth-stencil usage for one with depth or stencil (AspectFromFormat, Lesson 26).")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        const VkPhysicalDevice phys = canvas->gpu.device.PhysicalHandle();
        // Not D32_SFLOAT by name: a GPU must have one of D24_UNORM_S8_UINT and D32_SFLOAT_S8_UINT, both candidates here.
        const auto depthFormat = canvas->gpu.device.FindSupportedDepthFormat();
        REQUIRE_MESSAGE(depthFormat, depthFormat.GetError().Detail());
        const VkFormat both[] = {VK_FORMAT_R8G8B8A8_UNORM, *depthFormat};
        const auto c = ImageSampleCounts(phys, both[0], VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
        const auto d = ImageSampleCounts(phys, both[1], VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
        REQUIRE(c); REQUIRE(d);
        for (const VkSampleCountFlagBits wanted : {VK_SAMPLE_COUNT_1_BIT, VK_SAMPLE_COUNT_2_BIT, VK_SAMPLE_COUNT_4_BIT, VK_SAMPLE_COUNT_8_BIT, VK_SAMPLE_COUNT_64_BIT}) {
            const auto chosen = ChooseSampleCount(phys, both, wanted);
            REQUIRE_MESSAGE(chosen, chosen.GetError().Detail());
            CHECK_MESSAGE(*chosen == HighestSampleCount(*c & *d, wanted), "wanted " << uint32_t(wanted) << ", chose " << uint32_t(*chosen));
        }
        const auto four = ChooseSampleCount(phys, both, VK_SAMPLE_COUNT_4_BIT);
        CHECK(*four == VK_SAMPLE_COUNT_4_BIT);                      // every device has 4 for these two: each holds its kind's limit, which must have 4
        const auto none = ChooseSampleCount(phys, std::span<const VkFormat>{}, VK_SAMPLE_COUNT_4_BIT);
        REQUIRE(!none);
        CHECK(none.GetError().Code() == ErrorCode::InvalidArgument);
        // A stencil-only format is a depth-stencil attachment too: asked as a colour attachment it would be refused.
        const auto s8 = ImageSampleCounts(phys, VK_FORMAT_S8_UINT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
        if (s8) {
            const VkFormat stencil[] = {VK_FORMAT_S8_UINT};
            const auto chosen = ChooseSampleCount(phys, stencil, VK_SAMPLE_COUNT_4_BIT);
            CHECK_MESSAGE(chosen, "S8_UINT: " << (chosen ? "" : chosen.GetError().Detail()));
        }
        const VkFormat compressed[] = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_BC1_RGB_UNORM_BLOCK};
        const auto bad = ChooseSampleCount(phys, compressed, VK_SAMPLE_COUNT_4_BIT);
        REQUIRE_MESSAGE(!bad, "a compressed format as a colour attachment was given a count");
        CHECK(bad.GetError().Code() == ErrorCode::NotSupported);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ the resolve rules

FRG_TEST("ResolveProblems finds each broken resolve rule, with its VUID",
         "Each rule broken is one message naming its VUID, the same one the validation layer reports; a valid resolve, and "
         "any resolve with mode NONE, has none.",
         "In order: more than one sample, the target one sample, the same format, the colour mode by IsIntegerColorFormat, "
         "the depth and stencil modes from the limits.")
{
    MultisampleLimits l;
    l.color = l.depth = l.stencil = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;
    l.integerColor = VK_SAMPLE_COUNT_1_BIT;
    l.depthResolveModes = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT | VK_RESOLVE_MODE_MIN_BIT;
    l.stencilResolveModes = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;
    const auto x4 = VK_SAMPLE_COUNT_4_BIT, x1 = VK_SAMPLE_COUNT_1_BIT;
    auto P = [&](VkFormat f, VkSampleCountFlagBits s, VkFormat rf, VkSampleCountFlagBits rs, VkResolveModeFlagBits m) {
        return ResolveProblems(ResolveDesc{f, s, rf, rs, m}, l);
    };
    CHECK_MESSAGE(P(VK_FORMAT_R8G8B8A8_UNORM, x4, VK_FORMAT_R8G8B8A8_UNORM, x1, VK_RESOLVE_MODE_AVERAGE_BIT).empty(), "a valid colour resolve:" << All(P(VK_FORMAT_R8G8B8A8_UNORM, x4, VK_FORMAT_R8G8B8A8_UNORM, x1, VK_RESOLVE_MODE_AVERAGE_BIT)));
    CHECK(P(VK_FORMAT_R8G8B8A8_UNORM, x1, VK_FORMAT_R8G8B8A8_SRGB, x4, VK_RESOLVE_MODE_NONE).empty());
    CHECK(Has(P(VK_FORMAT_R8G8B8A8_UNORM, x1, VK_FORMAT_R8G8B8A8_UNORM, x1, VK_RESOLVE_MODE_AVERAGE_BIT), "imageView-06861"));
    CHECK(Has(P(VK_FORMAT_R8G8B8A8_UNORM, x4, VK_FORMAT_R8G8B8A8_UNORM, x4, VK_RESOLVE_MODE_AVERAGE_BIT), "imageView-06864"));
    CHECK(Has(P(VK_FORMAT_R8G8B8A8_UNORM, x4, VK_FORMAT_R8G8B8A8_UNORM, x4, VK_RESOLVE_MODE_AVERAGE_BIT), "has 4 samples"));
    CHECK(Has(P(VK_FORMAT_R8G8B8A8_UNORM, x4, VK_FORMAT_R8G8B8A8_SRGB, x1, VK_RESOLVE_MODE_AVERAGE_BIT), "imageView-06865"));
    CHECK(Has(P(VK_FORMAT_R8G8B8A8_UNORM, x4, VK_FORMAT_R8G8B8A8_UNORM, x1, VK_RESOLVE_MODE_SAMPLE_ZERO_BIT), "imageView-06129"));
    CHECK(Has(P(VK_FORMAT_R32_UINT, x4, VK_FORMAT_R32_UINT, x1, VK_RESOLVE_MODE_AVERAGE_BIT), "imageView-06130"));
    CHECK(P(VK_FORMAT_R32_UINT, x4, VK_FORMAT_R32_UINT, x1, VK_RESOLVE_MODE_SAMPLE_ZERO_BIT).empty());
    CHECK(Has(P(VK_FORMAT_D32_SFLOAT, x4, VK_FORMAT_D32_SFLOAT, x1, VK_RESOLVE_MODE_AVERAGE_BIT), "pDepthAttachment-06102"));
    CHECK(P(VK_FORMAT_D32_SFLOAT, x4, VK_FORMAT_D32_SFLOAT, x1, VK_RESOLVE_MODE_MIN_BIT).empty());
    const auto ds = P(VK_FORMAT_D24_UNORM_S8_UINT, x4, VK_FORMAT_D24_UNORM_S8_UINT, x1, VK_RESOLVE_MODE_MIN_BIT);
    CHECK_MESSAGE((ds.size() == 1u && Has(ds, "pStencilAttachment-06103")), "MIN on D24_UNORM_S8_UINT, depth allows it and stencil not:" << All(ds));
    const auto neither = P(VK_FORMAT_D24_UNORM_S8_UINT, x4, VK_FORMAT_D24_UNORM_S8_UINT, x1, VK_RESOLVE_MODE_MAX_BIT);
    CHECK_MESSAGE((neither.size() == 2u && neither[0].find("06102") != std::string::npos && neither[1].find("06103") != std::string::npos),
                  "MAX on D24_UNORM_S8_UINT, which neither depth nor stencil allows:" << All(neither));
    const auto many = P(VK_FORMAT_R8G8B8A8_UNORM, x1, VK_FORMAT_R8G8B8A8_SRGB, x4, VK_RESOLVE_MODE_SAMPLE_ZERO_BIT);
    REQUIRE_MESSAGE(many.size() == 4u, "four rules broken at once:" << All(many));
    CHECK(many[0].find("06861") != std::string::npos);
    CHECK(many[1].find("06864") != std::string::npos);
    CHECK(many[2].find("06865") != std::string::npos);
    CHECK(many[3].find("06129") != std::string::npos);
    CHECK(Has(many, "VK_FORMAT_R8G8B8A8_SRGB"));
}

// ------------------------------------------------------------------ the attachments

FRG_TEST("MakeResolvingColorAttachment draws into the multisampled view and resolves into the other",
         "The samples are cleared, drawn, resolved when the rendering ends, and not stored: after the resolve nothing reads "
         "them, and DONT_CARE lets a GPU that keeps them in tile memory never write them out.",
         "imageView and resolveImageView, both COLOR_ATTACHMENT_OPTIMAL; loadOp CLEAR with the clear colour; storeOp DONT_CARE.")
{
    const auto ms = reinterpret_cast<VkImageView>(uintptr_t(0x10)), one = reinterpret_cast<VkImageView>(uintptr_t(0x20));
    VkClearColorValue clear{}; clear.float32[0] = 0.25f; clear.float32[3] = 1.0f;
    const VkRenderingAttachmentInfo a = MakeResolvingColorAttachment(ms, one, clear);
    CHECK(a.sType == VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO);
    CHECK(a.pNext == nullptr);
    CHECK(a.imageView == ms);
    CHECK(a.imageLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    CHECK(a.resolveMode == VK_RESOLVE_MODE_AVERAGE_BIT);
    CHECK(a.resolveImageView == one);
    CHECK(a.resolveImageLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    CHECK(a.loadOp == VK_ATTACHMENT_LOAD_OP_CLEAR);
    CHECK(a.storeOp == VK_ATTACHMENT_STORE_OP_DONT_CARE);
    CHECK(a.clearValue.color.float32[0] == 0.25f);
    CHECK(a.clearValue.color.float32[3] == 1.0f);
    CHECK(MakeResolvingColorAttachment(ms, one, clear, VK_RESOLVE_MODE_SAMPLE_ZERO_BIT).resolveMode == VK_RESOLVE_MODE_SAMPLE_ZERO_BIT);
}

FRG_TEST("MakeResolvingDepthAttachment does the same for depth",
         "A depth image of several samples is resolved too, if anything reads the depth afterwards: with one of the device's "
         "depth resolve modes, SAMPLE_ZERO unless asked.",
         "The same fields as the colour attachment's, with DEPTH_ATTACHMENT_OPTIMAL and the clear in depthStencil.depth.")
{
    const auto ms = reinterpret_cast<VkImageView>(uintptr_t(0x30)), one = reinterpret_cast<VkImageView>(uintptr_t(0x40));
    const VkRenderingAttachmentInfo a = MakeResolvingDepthAttachment(ms, one, 0.5f);
    CHECK(a.sType == VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO);
    CHECK(a.imageView == ms);
    CHECK(a.imageLayout == VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    CHECK(a.resolveMode == VK_RESOLVE_MODE_SAMPLE_ZERO_BIT);
    CHECK(a.resolveImageView == one);
    CHECK(a.resolveImageLayout == VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    CHECK(a.loadOp == VK_ATTACHMENT_LOAD_OP_CLEAR);
    CHECK(a.storeOp == VK_ATTACHMENT_STORE_OP_DONT_CARE);
    CHECK(a.clearValue.depthStencil.depth == 0.5f);
    CHECK(MakeResolvingDepthAttachment(ms, one, 1.0f, VK_RESOLVE_MODE_MIN_BIT).resolveMode == VK_RESOLVE_MODE_MIN_BIT);
}

FRG_TEST("A triangle drawn at 4 samples and resolved has edges of a quarter, a half and three quarters",
         "Each pixel the edge crosses keeps as many of its 4 samples as the triangle covers, and the resolve averages them: "
         "0, 64, 128, 191 or 255, where one sample a pixel gives only 0 or 255.",
         "The views go to MakeResolvingColorAttachment as multisampled first, resolved second; the resolve mode is AVERAGE.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        const auto p = Pipe(Frag::White, VK_SAMPLE_COUNT_4_BIT).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(p, "Build failed: " << (p ? "" : p.GetError().Detail()));
        const auto r = DrawResolved(*canvas, *p, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_4_BIT, VK_RESOLVE_MODE_AVERAGE_BIT, kEdge);
        uint32_t partial = 0u, other = 0u;
        for (uint32_t y = 0; y < FRG::Test::kSide; ++y)
            for (uint32_t x = 0; x < FRG::Test::kSide; ++x) {
                const uint32_t v = Red(r.colour, x, y);
                partial += v == 64u || v == 128u || v == 191u;
                other += !(v == 0u || v == 64u || v == 128u || v == 191u || v == 255u);
            }
        CHECK_MESSAGE(Red(r.colour, 8u, 8u) == 255u, "the inside is " << Red(r.colour, 8u, 8u) << ", not white");
        CHECK_MESSAGE(Red(r.colour, 15u, 15u) == 0u, "outside the triangle is " << Red(r.colour, 15u, 15u) << ", not black");
        CHECK_MESSAGE(partial >= 10u, "only " << partial << " pixels are between black and white: was the image drawn with 4 samples, and resolved?");
        CHECK_MESSAGE(other == 0u, other << " pixels are not a whole number of quarters");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("An integer image is resolved with SAMPLE_ZERO: sample 0's value, not an average",
         "R32_UINT at 4 samples: 10 written to sample 0 only resolves to 10, and 10 written to sample 1 only resolves to the "
         "clear value, 0. AVERAGE is not allowed for an integer format.",
         "MakeResolvingColorAttachment with VK_RESOLVE_MODE_SAMPLE_ZERO_BIT; the shader writes gl_SampleMask[0] from the push constant.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        const auto counts = ImageSampleCounts(canvas->gpu.device.PhysicalHandle(), VK_FORMAT_R32_UINT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
        FRG_REQUIRE_GPU_SUPPORT(counts && (*counts & VK_SAMPLE_COUNT_4_BIT), "the GPU cannot make an R32_UINT colour attachment of 4 samples");
        const auto p = Pipe(Frag::Uint, VK_SAMPLE_COUNT_4_BIT, VK_FORMAT_R32_UINT).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(p, "Build failed: " << (p ? "" : p.GetError().Detail()));
        const auto zero = DrawResolved(*canvas, *p, VK_FORMAT_R32_UINT, VK_SAMPLE_COUNT_4_BIT, VK_RESOLVE_MODE_SAMPLE_ZERO_BIT, kWhole, 1);
        const auto first = DrawResolved(*canvas, *p, VK_FORMAT_R32_UINT, VK_SAMPLE_COUNT_4_BIT, VK_RESOLVE_MODE_SAMPLE_ZERO_BIT, kWhole, 2);
        CHECK_MESSAGE(FRG::Test::At(zero.colour, 8u, 8u) == 10u, "with sample 0 written, the pixel is " << FRG::Test::At(zero.colour, 8u, 8u));
        CHECK_MESSAGE(FRG::Test::At(first.colour, 8u, 8u) == 0u, "with only sample 1 written, the pixel is " << FRG::Test::At(first.colour, 8u, 8u));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Depth resolved with SAMPLE_ZERO holds sample 0's depth",
         "A triangle at depth 0.25 over a depth cleared to 1, at 4 samples: after the resolve a pixel holds 0.25 exactly where "
         "the triangle covers sample 0, which the same draw shows by writing white to sample 0 only.",
         "MakeResolvingDepthAttachment, cleared to 1, with SAMPLE_ZERO, in the same rendering as the colour attachment.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        const auto counts = ImageSampleCounts(canvas->gpu.device.PhysicalHandle(), VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
        FRG_REQUIRE_GPU_SUPPORT(counts && (*counts & VK_SAMPLE_COUNT_4_BIT), "the GPU cannot make a D32_SFLOAT depth attachment of 4 samples");
        const auto p = Pipe(Frag::Mask, VK_SAMPLE_COUNT_4_BIT).SetDepthFormat(VK_FORMAT_D32_SFLOAT).SetDepthTest(true, VK_COMPARE_OP_ALWAYS).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(p, "Build failed: " << (p ? "" : p.GetError().Detail()));
        const auto r = DrawResolved(*canvas, *p, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_4_BIT, VK_RESOLVE_MODE_AVERAGE_BIT, kEdge, 1, true);
        uint32_t kept = 0u, wrong = 0u;
        for (uint32_t i = 0; i < FRG::Test::kSide * FRG::Test::kSide; ++i) {
            const bool near = r.depth[i] == 0.25f, sample0 = (r.colour[i] & 0xFFu) != 0u;
            kept += near;
            wrong += near != sample0 || !(r.depth[i] == 0.25f || r.depth[i] == 1.0f);
        }
        CHECK_MESSAGE(kept > 0u, "no pixel holds the triangle's depth");
        CHECK_MESSAGE(wrong == 0u, wrong << " pixels hold a depth that is not sample 0's");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("MakeMultisampledAttachment makes colour and depth images a rendering draws into and resolves",
         "Given in Rasterizer/Multisample.hpp: the samples live only inside the rendering, so the image is TRANSIENT and has "
         "no other use. A colour format gets COLOR_ATTACHMENT usage, a depth format DEPTH_STENCIL_ATTACHMENT.",
         "MultisampledAttachmentBuilder's usage, exactly: COLOR_ATTACHMENT or DEPTH_STENCIL_ATTACHMENT by the format, and "
         "TRANSIENT_ATTACHMENT. Then "
         "the same draw as the depth test above, into images from MakeMultisampledAttachment: the same colour and depth.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        const auto counts = ImageSampleCounts(canvas->gpu.device.PhysicalHandle(), VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
        FRG_REQUIRE_GPU_SUPPORT(counts && (*counts & VK_SAMPLE_COUNT_4_BIT), "the GPU cannot make a D32_SFLOAT depth attachment of 4 samples");
        for (const VkFormat f : {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_D32_SFLOAT}) {
            const ImageDesc desc = MultisampledAttachmentBuilder(f, 4u, 4u, VK_SAMPLE_COUNT_4_BIT).Desc();
            const VkImageUsageFlags kind = f == VK_FORMAT_D32_SFLOAT ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
            CHECK_MESSAGE(desc.usage == (kind | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT),
                          "the usage is 0x" << std::hex << desc.usage << ", not the attachment's and TRANSIENT only");
            CHECK(desc.samples == VK_SAMPLE_COUNT_4_BIT);
            CHECK(desc.format == f);
        }
        const auto p = Pipe(Frag::Mask, VK_SAMPLE_COUNT_4_BIT).SetDepthFormat(VK_FORMAT_D32_SFLOAT).SetDepthTest(true, VK_COMPARE_OP_ALWAYS).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(p, "Build failed: " << (p ? "" : p.GetError().Detail()));
        const auto plain = DrawResolved(*canvas, *p, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_4_BIT, VK_RESOLVE_MODE_AVERAGE_BIT, kEdge, 1, true);
        const auto made = DrawResolved(*canvas, *p, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_4_BIT, VK_RESOLVE_MODE_AVERAGE_BIT, kEdge, 1, true, true);
        const auto drawn = std::count_if(made.colour.begin(), made.colour.end(), [](uint32_t v) { return (v & 0xFFu) != 0u; });
        CHECK_MESSAGE(drawn > 0, "nothing was drawn into the images MakeMultisampledAttachment made");
        CHECK_MESSAGE(made.colour == plain.colour, "the resolved colour differs from the same draw into ordinary images");
        CHECK_MESSAGE(made.depth == plain.depth, "the resolved depth differs from the same draw into ordinary images");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("RecordClearColorImage and RecordResolve: a cleared 4-sample image, drawn on, resolves outside a rendering",
         "Given in Commands/Recording.hpp. vkCmdClearColorImage sets every sample; vkCmdResolveImage combines each pixel's "
         "samples into one value of a one-sample image (how is the GPU's choice for this format; most average), as the "
         "attachment's resolve does, but as its own transfer command.",
         "Cleared to green in TRANSFER_DST_OPTIMAL, drawn white with LOAD and STORE, resolved from TRANSFER_SRC_OPTIMAL into "
         "TRANSFER_DST_OPTIMAL: outside the triangle green, inside white, edges between. A wrong layout is asserted.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        auto& c = *canvas;
        const auto p = Pipe(Frag::White, VK_SAMPLE_COUNT_4_BIT).Build(c.gpu.device);
        REQUIRE_MESSAGE(p, "Build failed: " << (p ? "" : p.GetError().Detail()));
        constexpr VkImageUsageFlags kTransfer = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        Image ms = Target(c, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_4_BIT, kTransfer);
        Image one = Target(c, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_1_BIT, kTransfer);
        const std::vector<float> d = Clip(kEdge);
        const Buffer vb = FRG::Test::VertexBuffer(c, d);
        auto rb = BufferBuilder().SetSize(FRG::Test::kSide * FRG::Test::kSide * 4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostCached).Build(c.gpu.device, *c.allocator);
        REQUIRE(rb);
        VkClearColorValue green{}; green.float32[1] = 1.0f; green.float32[3] = 1.0f;
        auto ran = ImmediateSubmit(c.gpu.device, *c.pool, [&](VkCommandBuffer cb) {
            FRG::Test::Transition(cb, ms.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            RecordClearColorImage(cb, ms.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, green);
            FRG::Test::Transition(cb, ms.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            VkRenderingAttachmentInfo ca{};
            ca.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ca.imageView = ms.View(); ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            ca.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri{};
            ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, {FRG::Test::kSide, FRG::Test::kSide}}; ri.layerCount = 1u;
            ri.colorAttachmentCount = 1u; ri.pColorAttachments = &ca;
            vkCmdBeginRendering(cb, &ri);
            p->Bind(cb);
            const VkViewport vp{0.f, 0.f, float(FRG::Test::kSide), float(FRG::Test::kSide), 0.f, 1.f};
            const VkRect2D sc{{0, 0}, {FRG::Test::kSide, FRG::Test::kSide}};
            vkCmdSetViewport(cb, 0u, 1u, &vp);
            vkCmdSetScissor(cb, 0u, 1u, &sc);
            const VkBuffer b = vb.Handle(); const VkDeviceSize zero = 0u;
            vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
            vkCmdDraw(cb, uint32_t(d.size() / 4u), 1u, 0u, 0u);
            vkCmdEndRendering(cb);
            FRG::Test::Transition(cb, ms.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            FRG::Test::Transition(cb, one.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            VkImageResolve region{};
            region.srcSubresource = region.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            region.extent = {FRG::Test::kSide, FRG::Test::kSide, 1u};
            RecordResolve(cb, ms.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, one.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, region);
            FRG::Test::Transition(cb, one.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            VkBufferImageCopy copy{};
            copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            copy.imageExtent = {FRG::Test::kSide, FRG::Test::kSide, 1u};
            vkCmdCopyImageToBuffer(cb, one.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb->Handle(), 1u, &copy);
        });
        REQUIRE_MESSAGE(ran, "the commands were not submitted: " << (ran ? "" : ran.GetError().Detail()));
        const auto* px = static_cast<const uint32_t*>(rb->MappedData());
        const std::vector<uint32_t> out(px, px + FRG::Test::kSide * FRG::Test::kSide);
        uint32_t partial = 0u;
        for (uint32_t v : out) partial += (v & 0xFFu) > 0u && (v & 0xFFu) < 255u;
        CHECK_MESSAGE(FRG::Test::At(out, 15u, 15u) == 0xFF00FF00u, "outside the triangle is 0x" << std::hex << FRG::Test::At(out, 15u, 15u) << ", not the clear's green");
        CHECK_MESSAGE(FRG::Test::At(out, 8u, 8u) == 0xFFFFFFFFu, "the inside is 0x" << std::hex << FRG::Test::At(out, 8u, 8u) << ", not white");
        CHECK_MESSAGE(partial >= 10u, "only " << partial << " pixels are between: were the 4 samples combined?");
        {
            FRG::Test::ExpectAssertions expect;
            RecordClearColorImage(VK_NULL_HANDLE, ms.Handle(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, green);
            RecordResolve(VK_NULL_HANDLE, ms.Handle(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, one.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VkImageResolve{});
            RecordResolve(VK_NULL_HANDLE, ms.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, one.Handle(), VK_IMAGE_LAYOUT_UNDEFINED, VkImageResolve{});
            CHECK_MESSAGE(expect.Count() == 3u, expect.Count() << " of the 3 wrong layouts were asserted");
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
}
