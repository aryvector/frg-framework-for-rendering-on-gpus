// Lesson 45's measurements on the course's GPU, built against the reference engine (make.py): what the device says it
// can draw with several samples; an edge at 1 and 4 samples; which run of the fragment shader writes which sample, read
// back after the resolve; an integer colour image and a depth image resolved; the resolve rules broken, with what the
// validation layer reports; the memory a multisampled image takes; and alpha to coverage. The canvas is the tests'
// own (GpuCanvas.hpp), 16 by 16; positions are in pixels, x_clip = x / 8 - 1.
#include "TestSupport.hpp"
#include "GpuCanvas.hpp"
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Core/Log.hpp>
#include <Rasterizer/Multisample.hpp>
#include <Rasterizer/Rasterization.hpp>
#include <Core/VkNames.hpp>
#include <array>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Pipelines;
using namespace FRG::Rasterizer;

namespace {
const std::string kDir = FRGP_REPO "/reference/lessons/45/renders/glsl/";
std::shared_ptr<MemorySink> gSink;
using Tri = std::array<FramebufferPosition, 3>;

// The validation messages since the last call, by VUID (or the layer's UNASSIGNED id), each counted once; or "nothing".
// Only the layer's messages (the log category "Validation") are read. Layer 1.4.357 names the VUID only in the
// specification link at the end of its message, on a line of its own. A message with no id is shown by its first 100
// characters.
std::string Messages()
{
    std::vector<std::string> seen;
    for (const auto& r : gSink->Records()) {
        if (r.category != "Validation") continue;
        const std::string& m = r.message;
        const auto v = m.find("VUID-"), u = m.find("UNASSIGNED-");
        const auto at = v != std::string::npos ? v : u;
        std::string key;
        if (at != std::string::npos) key = m.substr(at, m.find_first_of(" ])\n", at) - at);
        else {
            key = "(no id) " + m.substr(0, 100);
            for (char& ch : key) if (ch == '\n' || ch == '\r') ch = ' ';
        }
        bool again = false;
        for (const auto& s : seen) again = again || s == key;
        if (!again) seen.push_back(key);
    }
    gSink->Clear();
    std::string out;
    for (const auto& s : seen) out += (out.empty() ? "" : "\n      ") + s;
    return out.empty() ? "nothing" : out;
}

GraphicsPipelineBuilder Pipe(const char* frag, VkSampleCountFlagBits samples, VkFormat colour = VK_FORMAT_R8G8B8A8_UNORM)
{
    GraphicsPipelineBuilder b;
    b.AddShader(std::filesystem::path(kDir + "pos4.vert")).AddShader(std::filesystem::path(kDir + frag))
     .AddVertexBinding(0u, 16u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u).SetCullMode(CullMode::None)
     .AddColorAttachment(colour, BlendMode::Opaque).SetSampleCount(samples);
    return b;
}
std::vector<float> Clip(const std::vector<Tri>& tris)
{
    std::vector<float> d;
    for (const Tri& t : tris)
        for (const FramebufferPosition& p : t) d.insert(d.end(), {p.x / 8.0f - 1.0f, p.y / 8.0f - 1.0f, p.z, 1.0f});
    return d;
}
const std::vector<Tri> kWhole{Tri{{{0, 0, 0.25f}, {16, 0, 0.25f}, {0, 16, 0.25f}}}, Tri{{{16, 0, 0.25f}, {16, 16, 0.25f}, {0, 16, 0.25f}}}};
const Tri kEdge{{{1.0f, 1.0f, 0.25f}, {15.0f, 5.0f, 0.25f}, {5.0f, 15.0f, 0.25f}}};

std::vector<uint32_t> Draw(FRG::Test::Canvas& c, const Pipeline& p, const std::vector<Tri>& tris, int push = -1, float pushF = -1.0f)
{
    const std::vector<float> d = Clip(tris);
    const Buffer vb = FRG::Test::VertexBuffer(c, d);
    return FRG::Test::Draw(c, p, [&](VkCommandBuffer cb) {
        const VkBuffer b = vb.Handle(); const VkDeviceSize zero = 0u;
        vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
        if (push >= 0) vkCmdPushConstants(cb, p.Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 4u, &push);
        if (pushF >= 0.0f) vkCmdPushConstants(cb, p.Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 4u, &pushF);
        vkCmdDraw(cb, uint32_t(d.size() / 4u), 1u, 0u, 0u);
    });
}
uint32_t R(const std::vector<uint32_t>& px, uint32_t x, uint32_t y) { return FRG::Test::At(px, x, y) & 0xFFu; }
// Each pixel as the number of its 4 samples that are white: the resolved value is 0, 64, 128, 191 or 255.
void PrintSamples(const char* title, const std::vector<uint32_t>& px)
{
    std::printf("== %s\n", title);
    for (uint32_t y = 0; y < FRG::Test::kSide; ++y) {
        std::string row = "  ";
        for (uint32_t x = 0; x < FRG::Test::kSide; ++x) { const uint32_t v = R(px, x, y); row += v ? char('0' + (v + 32u) / 64u) : '.'; row += ' '; }
        std::printf("%s\n", row.c_str());
    }
}
void Census(const char* what, const std::vector<uint32_t>& px)
{
    uint32_t n[256] = {};
    for (uint32_t i = 0; i < FRG::Test::kSide * FRG::Test::kSide; ++i) ++n[px[i] & 0xFFu];
    std::string s;
    for (uint32_t v = 0; v < 256u; ++v) if (n[v]) s += " " + std::to_string(v) + ": " + std::to_string(n[v]);
    std::printf("  %s, pixels by value:%s\n", what, s.c_str());
}
std::string Counts(VkSampleCountFlags f)
{
    std::string s;
    for (uint32_t b = 1u; b <= 64u; b <<= 1u) if (f & b) s += (s.empty() ? "" : " ") + std::to_string(b);
    return s.empty() ? "none" : s;
}
std::string Modes(VkResolveModeFlags f)
{
    std::string s;
    const std::pair<VkResolveModeFlags, const char*> names[] = {{VK_RESOLVE_MODE_SAMPLE_ZERO_BIT, "SAMPLE_ZERO"}, {VK_RESOLVE_MODE_AVERAGE_BIT, "AVERAGE"},
                                                                {VK_RESOLVE_MODE_MIN_BIT, "MIN"}, {VK_RESOLVE_MODE_MAX_BIT, "MAX"}};
    for (const auto& [bit, name] : names) if (f & bit) s += (s.empty() ? "" : " ") + std::string(name);
    return s.empty() ? "none" : s;
}

// Raw images on the canvas's device: an attachment of `samples` and the single-sampled image it is resolved into.
struct Pair { VkImage ms{}, one{}; VkImageView msView{}, oneView{}; Allocation msMem, oneMem; VkFormat format{}; };
Pair MakePair(FRG::Test::Canvas& c, VkFormat ms, VkSampleCountFlagBits samples, VkFormat one, VkSampleCountFlagBits oneSamples = VK_SAMPLE_COUNT_1_BIT)
{
    Pair p;
    p.format = ms;
    const VkImageAspectFlags aspect = AspectFromFormat(ms);
    const bool depth = (aspect & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)) != 0u;
    const VkImageUsageFlags att = depth ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    FRG::Test::MakeImage(c, ms, att, aspect, p.ms, p.msView, p.msMem, samples);
    FRG::Test::MakeImage(c, one, att | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, aspect, p.one, p.oneView, p.oneMem, oneSamples);
    return p;
}
void Free(FRG::Test::Canvas& c, Pair& p)
{
    const VkDevice d = c.gpu.device.Handle();
    vkDestroyImageView(d, p.msView, nullptr); vkDestroyImageView(d, p.oneView, nullptr);
    vkDestroyImage(d, p.ms, nullptr); vkDestroyImage(d, p.one, nullptr);
    c.allocator->Free(p.msMem); c.allocator->Free(p.oneMem);
}
// Records a rendering with these attachments and, if `submit`, runs it and copies `one` (4 bytes a pixel) back.
std::vector<uint32_t> Render(FRG::Test::Canvas& c, const Pipeline* pipe, const std::vector<Tri>& tris, Pair& p, const VkRenderingAttachmentInfo& a, bool depth, bool submit)
{
    const std::vector<float> d = Clip(tris);
    std::optional<Buffer> vb;
    if (!d.empty()) vb.emplace(FRG::Test::VertexBuffer(c, d));
    auto rb = BufferBuilder().SetSize(FRG::Test::kSide * FRG::Test::kSide * 4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostCached).Build(c.gpu.device, *c.allocator);
    REQUIRE(rb);
    const VkImageAspectFlags aspect = depth ? AspectFromFormat(p.format) : VK_IMAGE_ASPECT_COLOR_BIT;
    const bool stencil = (aspect & VK_IMAGE_ASPECT_STENCIL_BIT) != 0u;
    const VkImageLayout layout = !depth ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
                               : stencil ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    auto record = [&](VkCommandBuffer cb) {
        FRG::Test::Transition(cb, p.ms, aspect, VK_IMAGE_LAYOUT_UNDEFINED, layout);
        FRG::Test::Transition(cb, p.one, aspect, VK_IMAGE_LAYOUT_UNDEFINED, layout);
        VkRenderingInfo ri{};
        ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, {FRG::Test::kSide, FRG::Test::kSide}}; ri.layerCount = 1u;
        VkRenderingAttachmentInfo b = a;
        b.imageLayout = b.resolveImageLayout = layout;
        if (depth) { ri.pDepthAttachment = &b; if (stencil) ri.pStencilAttachment = &b; }
        else { ri.colorAttachmentCount = 1u; ri.pColorAttachments = &a; }
        vkCmdBeginRendering(cb, &ri);
        if (pipe) {
            pipe->Bind(cb);
            const VkViewport vp{0.f, 0.f, float(FRG::Test::kSide), float(FRG::Test::kSide), 0.f, 1.f};
            const VkRect2D sc{{0, 0}, {FRG::Test::kSide, FRG::Test::kSide}};
            vkCmdSetViewport(cb, 0u, 1u, &vp); vkCmdSetScissor(cb, 0u, 1u, &sc);
            const VkBuffer b = vb->Handle(); const VkDeviceSize zero = 0u;
            vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
            vkCmdDraw(cb, uint32_t(d.size() / 4u), 1u, 0u, 0u);
        }
        vkCmdEndRendering(cb);
        if (!submit) return;                                    // nothing to read back
        FRG::Test::Transition(cb, p.one, aspect, layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {aspect, 0u, 0u, 1u};
        region.imageExtent = {FRG::Test::kSide, FRG::Test::kSide, 1u};
        vkCmdCopyImageToBuffer(cb, p.one, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb->Handle(), 1u, &region);
    };
    if (!submit) {                                              // recorded only: the layer checks the commands as they are recorded
        auto cb = c.pool->AllocatePrimary();
        REQUIRE(cb);
        VkCommandBufferBeginInfo bi{}; bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        vkBeginCommandBuffer(*cb, &bi);
        record(*cb);
        vkEndCommandBuffer(*cb);
        vkFreeCommandBuffers(c.gpu.device.Handle(), c.pool->Handle(), 1u, &*cb);
        return {};
    }
    REQUIRE(ImmediateSubmit(c.gpu.device, *c.pool, record));
    const auto* px = static_cast<const uint32_t*>(rb->MappedData());
    return std::vector<uint32_t>(px, px + FRG::Test::kSide * FRG::Test::kSide);
}
VkDeviceSize Bytes(const Device& dev, VkFormat f, VkImageUsageFlags u, VkSampleCountFlagBits s)
{
    VkImageCreateInfo ii{};
    ii.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = f; ii.extent = {1920u, 1080u, 1u};
    ii.mipLevels = 1u; ii.arrayLayers = 1u; ii.samples = s; ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = u;
    VkImage image{};
    REQUIRE(vkCreateImage(dev.Handle(), &ii, nullptr, &image) == VK_SUCCESS);
    VkMemoryRequirements req{};
    vkGetImageMemoryRequirements(dev.Handle(), image, &req);
    vkDestroyImage(dev.Handle(), image, nullptr);
    return req.size;
}
} // namespace

TEST_CASE("Lesson 45 measurements")
{
    FRG_REQUIRE_GPU();
    gSink = std::make_shared<MemorySink>();
    Log::AddSink(gSink);
    FRG::Test::CanvasOptions o;
    o.samples = VK_SAMPLE_COUNT_4_BIT;
    o.tweak = [](DeviceBuilder& b) { b.SetSampleRateShading(true); b.SetAlphaToOne(true); };
    auto c = FRG::Test::MakeCanvas(o);
    const VkPhysicalDevice phys = c->gpu.device.PhysicalHandle();
    // ------------------------------------------------------------------------------------------- what the device says
    const MultisampleLimits l = ReadMultisampleLimits(phys);
    VkPhysicalDeviceFeatures have{};
    vkGetPhysicalDeviceFeatures(phys, &have);
    std::printf("== the course's GPU: %s, ReadMultisampleLimits\n", c->gpu.device.Properties().deviceName);
    std::printf("  framebuffer sample counts: colour %s, integer colour %s, depth %s, stencil %s\n", Counts(l.color).c_str(),
                Counts(l.integerColor).c_str(), Counts(l.depth).c_str(), Counts(l.stencil).c_str());
    std::printf("  resolve modes: depth %s, stencil %s\n", Modes(l.depthResolveModes).c_str(), Modes(l.stencilResolveModes).c_str());
    std::printf("  independentResolveNone %s, independentResolve %s\n", l.independentResolveNone ? "true" : "false", l.independentResolve ? "true" : "false");
    std::printf("  Lesson 10's MaxUsableSampleCount: %u; sampleRateShading %s, alphaToOne %s\n", unsigned(c->gpu.device.MaxUsableSampleCount()),
                have.sampleRateShading ? "offered" : "not offered", have.alphaToOne ? "offered" : "not offered");
    std::printf("== ImageSampleCounts, an optimal 2D image\n");
    const std::pair<VkFormat, VkImageUsageFlags> fs[] = {
        {VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT}, {VK_FORMAT_R16G16B16A16_SFLOAT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT},
        {VK_FORMAT_R32G32B32A32_SFLOAT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT}, {VK_FORMAT_R32_UINT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT},
        {VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT}, {VK_FORMAT_D24_UNORM_S8_UINT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT},
        {VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT},
        {VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT}};
    for (const auto& [f, u] : fs) {
        const auto n = ImageSampleCounts(phys, f, u);
        std::string use = (u & VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT) ? "depth-stencil attachment" : "colour attachment";
        if (u & VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT) use += ", transient";
        std::printf("  %-30s %-30s %s\n", std::string(NameOf(f)).c_str(), use.c_str(), n ? Counts(*n).c_str() : std::string(NameOf(n.GetError().Code())).c_str());
        if (!n) std::printf("    %s\n", n.GetError().Detail().c_str());
    }
    const VkFormat colourDepth[] = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_D32_SFLOAT}, integer[] = {VK_FORMAT_R32_UINT};
    std::printf("  ChooseSampleCount: R8G8B8A8_UNORM with D32_SFLOAT, up to 64: %u; R32_UINT, up to 4: %u\n",
                unsigned(*ChooseSampleCount(phys, colourDepth, VK_SAMPLE_COUNT_64_BIT)), unsigned(*ChooseSampleCount(phys, integer, VK_SAMPLE_COUNT_4_BIT)));
    // ------------------------------------------------------------------------------------------------ an edge
    {
        auto one = FRG::Test::MakeCanvas(false);
        const auto p1 = Pipe("white.frag", VK_SAMPLE_COUNT_1_BIT).Build(one->gpu.device);
        const auto p4 = Pipe("white.frag", VK_SAMPLE_COUNT_4_BIT).Build(c->gpu.device);
        REQUIRE(p1); REQUIRE(p4);
        const auto a = Draw(*one, *p1, {kEdge}), b = Draw(*c, *p4, {kEdge});
        std::printf("== the triangle, white on black, 1 sample a pixel: 4 where the pixel's centre is covered\n");
        for (uint32_t y = 0; y < FRG::Test::kSide; ++y) { std::string row = "  "; for (uint32_t x = 0; x < FRG::Test::kSide; ++x) { row += R(a, x, y) ? '4' : '.'; row += ' '; } std::printf("%s\n", row.c_str()); }
        Census("1 sample", a);
        PrintSamples("the same at 4 samples, resolved: each pixel as how many of its samples are white", b);
        Census("4 samples", b);
    }
    // ----------------------------------------------------------------------------------- which run writes what
    std::printf("== which run writes which sample: 4 samples, all covered, pixel (8, 8) after the resolve\n");
    struct Case { const char* frag; bool shading; int k; const char* what; };
    const Case cases[] = {
        {"maskin.frag", false, -1, "bitCount(gl_SampleMaskIn[0]) / 4                       "},
        {"maskin.frag", true, -1, "the same, with SetSampleShading(true, 1.0)              "},
        {"sampleid.frag", false, -1, "gl_SampleID / 3, without SetSampleShading               "},
        {"stripe.frag", false, -1, "white if fract(gl_FragCoord.x) > 0.5                    "},
        {"stripe.frag", true, -1, "the same, with SetSampleShading(true, 1.0)              "},
        {"mask1.frag", false, -1, "white, gl_SampleMask[0] = 1                             "}};
    for (const Case& k : cases) {
        auto b = Pipe(k.frag, VK_SAMPLE_COUNT_4_BIT);
        if (k.shading) b.SetSampleShading(true, 1.0f);
        const auto p = b.Build(c->gpu.device);
        REQUIRE(p);
        const auto px = Draw(*c, *p, kWhole);
        std::printf("  %s %3u   (validation: %s)\n", k.what, R(px, 8, 8), Messages().c_str());
    }
    {
        auto b = Pipe("position.frag", VK_SAMPLE_COUNT_4_BIT);
        b.AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 4u);
        const auto p = b.Build(c->gpu.device);
        REQUIRE(p);
        std::printf("  gl_SamplePosition of sample k, written to it alone (gl_SampleMask[0] = 1 << k):\n    r and g at (8, 8), times 4 / 255\n");
        const auto table = StandardSampleLocations(VK_SAMPLE_COUNT_4_BIT);
        for (int k = 0; k < 4; ++k) {
            const auto px = Draw(*c, *p, kWhole, k);
            const uint32_t v = FRG::Test::At(px, 8, 8);
            std::printf("    k = %d: (%.3f, %.3f); Lesson 25's StandardSampleLocations: (%g, %g)\n", k, (v & 0xFFu) * 4.0 / 255.0, ((v >> 8) & 0xFFu) * 4.0 / 255.0,
                        double(table[size_t(k)].x), double(table[size_t(k)].y));
        }
        std::printf("    (validation: %s)\n", Messages().c_str());
    }
    {
        // The run writes bitCount / 4 to the samples it covers, c of 4, and the resolve averages all 4: the pixel holds
        // bitCount x c / 16, and white alone gives c / 4. So bitCount = 4 x (the first) / (the second).
        const auto mi = Pipe("maskin.frag", VK_SAMPLE_COUNT_4_BIT).Build(c->gpu.device);
        const auto wh = Pipe("white.frag", VK_SAMPLE_COUNT_4_BIT).Build(c->gpu.device);
        REQUIRE(mi); REQUIRE(wh);
        const auto m = Draw(*c, *mi, {kEdge}), w = Draw(*c, *wh, {kEdge});
        std::printf("== bits in gl_SampleMaskIn on the edge, without sample shading (4 x pixel / white's pixel)\n");
        uint32_t same = 0u, partial = 0u;
        for (uint32_t y = 0; y < FRG::Test::kSide; ++y) {
            std::string row = "  ";
            for (uint32_t x = 0; x < FRG::Test::kSide; ++x) {
                const uint32_t covered = (R(w, x, y) + 32u) / 64u;
                const uint32_t bits = covered ? (4u * R(m, x, y) + R(w, x, y) / 2u) / R(w, x, y) : 0u;
                row += covered ? char('0' + bits) : '.'; row += ' ';
                if (covered && covered < 4u) { ++partial; same += bits == covered; }
            }
            std::printf("%s\n", row.c_str());
        }
        std::printf("  pixels partly covered: %u; with as many bits as samples covered: %u\n", partial, same);
    }
    {
        auto plain = FRG::Test::MakeCanvas(FRG::Test::CanvasOptions{false, VK_FORMAT_UNDEFINED, VK_SAMPLE_COUNT_4_BIT, {}, false});
        const auto p = Pipe("sampleid.frag", VK_SAMPLE_COUNT_4_BIT).Build(plain->gpu.device);
        std::printf("== gl_SampleID in a pipeline on a device without sampleRateShading: Build %s\n    (validation: %s)\n",
                    p ? "succeeds" : ("fails: " + p.GetError().Detail()).c_str(), Messages().c_str());
        auto q = Pipe("white.frag", VK_SAMPLE_COUNT_4_BIT);
        q.SetSampleShading(true, 1.0f);
        const auto r = q.Build(plain->gpu.device);
        std::printf("  SetSampleShading(true) there: Build %s\n", r ? "succeeds" : ("fails: " + r.GetError().Detail()).c_str());
        gSink->Clear();
        // An input declared with the `sample` qualifier, there and on the canvas made with SetSampleRateShading(true).
        auto SampleIn = [](const Device& device) {
            GraphicsPipelineBuilder b;
            b.AddShader(std::filesystem::path(kDir + "uv.vert")).AddShader(std::filesystem::path(kDir + "sampleq.frag"))
             .AddVertexBinding(0u, 16u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u).SetCullMode(CullMode::None)
             .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM, BlendMode::Opaque).SetSampleCount(VK_SAMPLE_COUNT_4_BIT);
            const auto p = b.Build(device);
            return p ? std::string("succeeds") : "fails: " + p.GetError().Detail();
        };
        const std::string without = SampleIn(plain->gpu.device);
        std::printf("  a `sample in` input there: Build %s\n    (validation: %s)\n", without.c_str(), Messages().c_str());
        const std::string with = SampleIn(c->gpu.device);
        std::printf("  the same on a device made with SetSampleRateShading(true): Build %s\n    (validation: %s)\n", with.c_str(), Messages().c_str());
    }
    // ----------------------------------------------------------------------------------------- integer colour
    {
        auto pipe = Pipe("uint.frag", VK_SAMPLE_COUNT_4_BIT, VK_FORMAT_R32_UINT).Build(c->gpu.device);
        REQUIRE(pipe);
        Messages();
        Pair p = MakePair(*c, VK_FORMAT_R32_UINT, VK_SAMPLE_COUNT_4_BIT, VK_FORMAT_R32_UINT);
        VkClearColorValue zero{}; zero.uint32[0] = 0u;
        const auto px = Render(*c, &*pipe, kWhole, p, MakeResolvingColorAttachment(p.msView, p.oneView, zero, VK_RESOLVE_MODE_SAMPLE_ZERO_BIT), false, true);
        std::printf("== R32_UINT at 4 samples, sample s writing 10 (s + 1), resolved with SAMPLE_ZERO\n  pixel (8, 8) = %u\n    (validation: %s)\n", px[8u * FRG::Test::kSide + 8u], Messages().c_str());
        (void)Render(*c, &*pipe, kWhole, p, MakeResolvingColorAttachment(p.msView, p.oneView, zero, VK_RESOLVE_MODE_AVERAGE_BIT), false, false);
        std::printf("  the same with AVERAGE, recorded only\n    (validation: %s)\n", Messages().c_str());
        Free(*c, p);
    }
    // --------------------------------------------------------------------------------- the resolve rules broken
    {
        std::printf("== resolve rules broken, recorded only, not submitted: ResolveProblems, then the layer\n");
        struct Broken { const char* what; VkFormat ms, one; VkSampleCountFlagBits oneSamples; VkResolveModeFlagBits mode;
                        VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_4_BIT; };
        const Broken bs[] = {
            {"D32_SFLOAT resolved with AVERAGE", VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT, VK_SAMPLE_COUNT_1_BIT, VK_RESOLVE_MODE_AVERAGE_BIT},
            {"R8G8B8A8_UNORM resolved with SAMPLE_ZERO", VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_1_BIT, VK_RESOLVE_MODE_SAMPLE_ZERO_BIT},
            {"R8G8B8A8_UNORM into an image of 4 samples", VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_4_BIT, VK_RESOLVE_MODE_AVERAGE_BIT},
            {"R8G8B8A8_UNORM into R8G8B8A8_SRGB", VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_SRGB, VK_SAMPLE_COUNT_1_BIT, VK_RESOLVE_MODE_AVERAGE_BIT},
            {"R8G8B8A8_UNORM of 1 sample, resolved", VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_1_BIT, VK_RESOLVE_MODE_AVERAGE_BIT, VK_SAMPLE_COUNT_1_BIT},
            {"D24_UNORM_S8_UINT, depth and stencil, resolved with MAX", VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT, VK_SAMPLE_COUNT_1_BIT, VK_RESOLVE_MODE_MAX_BIT}};
        for (const Broken& b : bs) {
            Messages();
            const bool depth = (AspectFromFormat(b.ms) & VK_IMAGE_ASPECT_COLOR_BIT) == 0u;
            Pair p = MakePair(*c, b.ms, b.samples, b.one, b.oneSamples);
            const VkRenderingAttachmentInfo a = depth ? MakeResolvingDepthAttachment(p.msView, p.oneView, 1.0f, b.mode)
                                                      : MakeResolvingColorAttachment(p.msView, p.oneView, VkClearColorValue{}, b.mode);
            const auto problems = ResolveProblems(ResolveDesc{b.ms, b.samples, b.one, b.oneSamples, b.mode}, l);
            std::printf("  %s\n", b.what);
            for (const auto& s : problems) {
                // Wrapped at a space before 88 columns, the VUID on a line of its own.
                const size_t v = s.find(" (VUID");
                std::string text = "    ResolveProblems: " + s.substr(0, v);
                while (text.size() > 88u) {
                    const size_t cut = text.rfind(' ', 88u);
                    std::printf("%s\n", text.substr(0, cut).c_str());
                    text = "      " + text.substr(cut + 1);
                }
                std::printf("%s\n      %s\n", text.c_str(), s.substr(v + 1).c_str());
            }
            (void)Render(*c, nullptr, {}, p, a, depth, false);
            std::printf("    the layer: %s\n", Messages().c_str());
            Free(*c, p);
        }
    }
    // ------------------------------------------------------------------------------------------ depth, resolved
    {
        // Colour and depth both at 4 samples and both resolved; the depth, cleared to 1, is read back from its resolve.
        auto pb = Pipe("mask1.frag", VK_SAMPLE_COUNT_4_BIT);
        pb.SetDepthFormat(VK_FORMAT_D32_SFLOAT).SetDepthTest(true, VK_COMPARE_OP_ALWAYS);
        const auto pipe = pb.Build(c->gpu.device);
        REQUIRE(pipe);
        Messages();
        Pair col = MakePair(*c, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_4_BIT, VK_FORMAT_R8G8B8A8_UNORM);
        Pair dep = MakePair(*c, VK_FORMAT_D32_SFLOAT, VK_SAMPLE_COUNT_4_BIT, VK_FORMAT_D32_SFLOAT);
        const std::vector<float> d = Clip({kEdge});
        const Buffer vb = FRG::Test::VertexBuffer(*c, d);
        auto rbc = BufferBuilder().SetSize(FRG::Test::kSide * FRG::Test::kSide * 4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostCached).Build(c->gpu.device, *c->allocator);
        auto rbd = BufferBuilder().SetSize(FRG::Test::kSide * FRG::Test::kSide * 4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostCached).Build(c->gpu.device, *c->allocator);
        REQUIRE(rbc); REQUIRE(rbd);
        const VkRenderingAttachmentInfo ca = MakeResolvingColorAttachment(col.msView, col.oneView, VkClearColorValue{});
        const VkRenderingAttachmentInfo da = MakeResolvingDepthAttachment(dep.msView, dep.oneView, 1.0f, VK_RESOLVE_MODE_SAMPLE_ZERO_BIT);
        REQUIRE(ImmediateSubmit(c->gpu.device, *c->pool, [&](VkCommandBuffer cb) {
            for (VkImage im : {col.ms, col.one}) FRG::Test::Transition(cb, im, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            for (VkImage im : {dep.ms, dep.one}) FRG::Test::Transition(cb, im, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
            VkRenderingInfo ri{};
            ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, {FRG::Test::kSide, FRG::Test::kSide}}; ri.layerCount = 1u;
            ri.colorAttachmentCount = 1u; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da;
            vkCmdBeginRendering(cb, &ri);
            pipe->Bind(cb);
            const VkViewport vp{0.f, 0.f, float(FRG::Test::kSide), float(FRG::Test::kSide), 0.f, 1.f};
            const VkRect2D sc{{0, 0}, {FRG::Test::kSide, FRG::Test::kSide}};
            vkCmdSetViewport(cb, 0u, 1u, &vp); vkCmdSetScissor(cb, 0u, 1u, &sc);
            const VkBuffer b = vb.Handle(); const VkDeviceSize zero = 0u;
            vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
            vkCmdDraw(cb, uint32_t(d.size() / 4u), 1u, 0u, 0u);
            vkCmdEndRendering(cb);
            FRG::Test::Transition(cb, col.one, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            FRG::Test::Transition(cb, dep.one, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            VkBufferImageCopy region{};
            region.imageExtent = {FRG::Test::kSide, FRG::Test::kSide, 1u};
            region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            vkCmdCopyImageToBuffer(cb, col.one, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rbc->Handle(), 1u, &region);
            region.imageSubresource = {VK_IMAGE_ASPECT_DEPTH_BIT, 0u, 0u, 1u};
            vkCmdCopyImageToBuffer(cb, dep.one, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rbd->Handle(), 1u, &region);
        }));
        const auto* colour = static_cast<const uint32_t*>(rbc->MappedData());
        const auto* depth = static_cast<const float*>(rbd->MappedData());
        std::printf("== colour and D32_SFLOAT depth at 4 samples: the triangle at depth 0.25, the depth cleared\n"
                    "   to 1; white to sample 0 only; depth resolved with SAMPLE_ZERO: a = 0.25, . = 1\n");
        uint32_t agree = 0u, kept = 0u;
        for (uint32_t y = 0; y < FRG::Test::kSide; ++y) {
            std::string row = "  ";
            for (uint32_t x = 0; x < FRG::Test::kSide; ++x) {
                const float z = depth[y * FRG::Test::kSide + x];
                row += z == 0.25f ? 'a' : z == 1.0f ? '.' : '?'; row += ' ';
                kept += z == 0.25f;
                agree += (z == 0.25f) == ((colour[y * FRG::Test::kSide + x] & 0xFFu) != 0u);
            }
            std::printf("%s\n", row.c_str());
        }
        std::printf("  depth 0.25 at %u pixels; there exactly where white reached sample 0: %u of 256 pixels\n    (validation: %s)\n",
                    kept, agree, Messages().c_str());
        Free(*c, col); Free(*c, dep);
    }
    // ------------------------------------------------------------------------------------------------ memory
    {
        const Device& dev = c->gpu.device;
        std::printf("== memory for 1920 by 1080 (vkGetImageMemoryRequirements size, bytes)\n");
        for (const auto& [f, u] : {std::pair{VK_FORMAT_R8G8B8A8_UNORM, VkImageUsageFlags(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)},
                                   std::pair{VK_FORMAT_D32_SFLOAT, VkImageUsageFlags(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)}})
            std::printf("  %-16s 1 sample %10llu   4 samples %10llu\n", std::string(NameOf(f)).substr(10).c_str(),
                        (unsigned long long)Bytes(dev, f, u, VK_SAMPLE_COUNT_1_BIT), (unsigned long long)Bytes(dev, f, u, VK_SAMPLE_COUNT_4_BIT));
        VkPhysicalDeviceMemoryProperties mp{};
        vkGetPhysicalDeviceMemoryProperties(dev.PhysicalHandle(), &mp);
        uint32_t lazy = 0u;
        for (uint32_t i = 0; i < mp.memoryTypeCount; ++i) lazy += (mp.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT) != 0u;
        std::printf("  memory types: %u, of them LAZILY_ALLOCATED: %u\n", mp.memoryTypeCount, lazy);
    }
    // ----------------------------------------------------------------------------------------- alpha to coverage
    {
        auto b = Pipe("alpha.frag", VK_SAMPLE_COUNT_4_BIT);
        b.AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 4u).SetAlphaToCoverage(true);
        const auto p = b.Build(c->gpu.device);
        REQUIRE(p);
        std::printf("== alpha to coverage: white of alpha a over black, 4 samples, all covered:\n   pixel (8, 8), and every value seen with how many pixels have it\n");
        for (const float a : {0.0f, 0.125f, 0.25f, 0.375f, 0.5f, 0.625f, 0.75f, 0.875f, 1.0f}) {
            const auto px = Draw(*c, *p, kWhole, -1, a);
            uint32_t seen[256] = {};
            for (uint32_t i = 0; i < FRG::Test::kSide * FRG::Test::kSide; ++i) ++seen[px[i] & 0xFFu];
            std::string s;
            for (uint32_t v = 0; v < 256u; ++v) if (seen[v]) s += " " + std::to_string(v) + " (" + std::to_string(seen[v]) + ")";
            std::printf("  alpha %-5g (8, 8) = %3u; seen:%s\n", double(a), R(px, 8, 8), s.c_str());
        }
        std::printf("    (validation: %s)\n", Messages().c_str());
    }
}
