/**
 * @file    Test21Pipeline.cpp
 * @brief   Lesson 21: shader code (stages, compiling, loading), then the pipeline description, the create-info it
 *          becomes, the checks before anything is created, and pipelines built on the GPU, judged by what they draw.
 *          The tests are in the order the lesson writes the code.
 */
#include "TestSupport.hpp"
#include "GpuDevice.hpp"
#include "Test21Spirv.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Shaders/PipelineVariants.hpp>
#include <Shaders/SpirvReflection.hpp>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <optional>
#include <vector>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Shaders/ShaderModule.hpp>
#include <span>
#include <type_traits>
#include <algorithm>
#include <string>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;

// ------------------------------------------------------------------ shader code helpers
namespace
{
struct Quiet final
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Quiet() { Log::Reset(); Log::AddSink(sink); }
    ~Quiet() { Log::Reset(); }
};

std::filesystem::path Scratch()
{
    const auto dir = std::filesystem::temp_directory_path() / "frg-shader-tests";
    std::filesystem::create_directories(dir);
    return dir;
}

std::filesystem::path Write(const std::string& name, const std::string& text)
{
    const auto path = Scratch() / name;
    std::ofstream(path, std::ios::binary) << text;
    return path;
}

const char* kFragment = "#version 460\nlayout(location = 0) out vec4 colour;\nvoid main() { colour = vec4(1.0, 0.5, 0.25, 1.0); }\n";
} // namespace

// ------------------------------------------------------------------ pipeline helpers
/// A builder with the minimum needed to be valid, so each test can break one
/// thing and see only that failure.
static GraphicsPipelineBuilder Minimal()
{
    GraphicsPipelineBuilder builder;
    builder.SetColorFormat(VK_FORMAT_B8G8R8A8_UNORM);
    return builder;
}

static_assert(!std::is_copy_constructible_v<GraphicsPipelineAssembly> && !std::is_move_constructible_v<GraphicsPipelineAssembly>,
              "the assembly's structures point at each other: a copy's pointers would aim into the original");

/// A description valid enough to build: shaders by path, one colour attachment.
static GraphicsPipelineBuilder Complete()
{
    GraphicsPipelineBuilder b;
    b.AddShader("shaders/lit.vert").AddShader("shaders/lit.frag").AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB);
    return b;
}

static VkShaderModule FakeModule(uintptr_t n) { return reinterpret_cast<VkShaderModule>(n); }

// ------------------------------------------------------------------ pipelines on the GPU, judged by what they draw

namespace {
constexpr uint32_t kSide = 16u;   // a 16 x 16 RGBA8 canvas: small enough to read every pixel

// A device, an allocator, a command pool, and a raw colour image (a raw depth image too, if asked) to draw into. Raw because the
// engine's Image is Lesson 26's. On the heap, device first: the allocator and pool keep a pointer to it (Lesson 15).
struct Canvas final
{
    FRG::Test::Gpu                 gpu;
    std::optional<MemoryAllocator> allocator;
    std::optional<CommandPool>     pool;
    std::optional<Buffer>          readback;
    VkImage color{VK_NULL_HANDLE}, depth{VK_NULL_HANDLE};
    VkImageView colorView{VK_NULL_HANDLE}, depthView{VK_NULL_HANDLE};
    Allocation colorMemory, depthMemory;
    VkFormat depthFormat{VK_FORMAT_UNDEFINED};
    explicit Canvas(FRG::Test::Gpu&& g) : gpu(std::move(g)) {}   // moved in once, before anything points at it
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;
    ~Canvas()
    {
        const VkDevice d = gpu.device.Handle();
        vkDestroyImageView(d, colorView, nullptr); vkDestroyImageView(d, depthView, nullptr);
        vkDestroyImage(d, color, nullptr); vkDestroyImage(d, depth, nullptr);
        if (allocator) { allocator->Free(colorMemory); if (depthMemory.IsValid()) allocator->Free(depthMemory); }
        readback.reset(); pool.reset(); allocator.reset();
    }
};
void MakeImage(Canvas& c, VkFormat format, VkImageUsageFlags usage, VkImageAspectFlags aspect, VkImage& image, VkImageView& view, Allocation& memory)
{
    const VkDevice d = c.gpu.device.Handle();
    VkImageCreateInfo ii{};
    ii.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = format; ii.extent = {kSide, kSide, 1u};
    ii.mipLevels = 1u; ii.arrayLayers = 1u; ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = usage;
    REQUIRE(vkCreateImage(d, &ii, nullptr, &image) == VK_SUCCESS);
    VkMemoryRequirements req{};
    vkGetImageMemoryRequirements(d, image, &req);
    auto a = c.allocator->Allocate(req.size, req.alignment, req.memoryTypeBits, MemoryUsage::DeviceLocal);
    REQUIRE(a);
    memory = *a;
    REQUIRE(vkBindImageMemory(d, image, memory.memory, memory.offset) == VK_SUCCESS);
    VkImageViewCreateInfo vi{};
    vi.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO; vi.image = image; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = format;
    vi.subresourceRange = {aspect, 0u, 1u, 0u, 1u};
    REQUIRE(vkCreateImageView(d, &vi, nullptr, &view) == VK_SUCCESS);
}
std::unique_ptr<Canvas> MakeCanvas(bool withDepth = false)
{
    auto c = std::make_unique<Canvas>(FRG::Test::MakeGpu());
    auto allocator = MemoryAllocator::Create(c->gpu.device);
    REQUIRE(allocator);
    c->allocator.emplace(std::move(allocator).Value());
    CommandPoolDesc pd;
    pd.queueFamily = c->gpu.device.GraphicsQueue().FamilyIndex();
    auto pool = CommandPool::Create(c->gpu.device, pd);
    REQUIRE(pool);
    c->pool.emplace(std::move(pool).Value());
    auto rb = BufferBuilder().SetSize(kSide * kSide * 4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostCached).Build(c->gpu.device, *c->allocator);
    REQUIRE(rb);
    c->readback.emplace(std::move(rb).Value());
    MakeImage(*c, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT, c->color, c->colorView, c->colorMemory);
    if (withDepth) {
        auto f = c->gpu.device.FindSupportedDepthFormat();
        REQUIRE(f);
        c->depthFormat = *f;
        MakeImage(*c, c->depthFormat, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, c->depth, c->depthView, c->depthMemory);
    }
    return c;
}
void Transition(VkCommandBuffer cb, VkImage image, VkImageAspectFlags aspect, VkImageLayout from, VkImageLayout to)
{
    VkImageMemoryBarrier b{};
    b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER; b.oldLayout = from; b.newLayout = to; b.image = image;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.subresourceRange = {aspect, 0u, 1u, 0u, 1u};
    b.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT; b.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0u, 0u, nullptr, 0u, nullptr, 1u, &b);
}
// Clears, binds the pipeline, lets `draw` record, and returns every pixel, R in the low byte.
std::vector<uint32_t> Draw(Canvas& c, const Pipeline& pipeline, const std::function<void(VkCommandBuffer)>& draw, VkClearColorValue clear = {{0.f, 0.f, 0.f, 1.f}})
{
    auto ran = ImmediateSubmit(c.gpu.device, *c.pool, [&](VkCommandBuffer cb) {
        Transition(cb, c.color, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        if (c.depth) Transition(cb, c.depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo ca{};
        ca.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ca.imageView = c.colorView; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ca.clearValue.color = clear;
        VkRenderingAttachmentInfo da{};
        da.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; da.imageView = c.depthView; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil = {1.0f, 0u};
        VkRenderingInfo ri{};
        ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, {kSide, kSide}}; ri.layerCount = 1u;
        ri.colorAttachmentCount = 1u; ri.pColorAttachments = &ca; ri.pDepthAttachment = c.depth ? &da : nullptr;
        vkCmdBeginRendering(cb, &ri);
        pipeline.Bind(cb);
        const VkViewport vp{0.f, 0.f, float(kSide), float(kSide), 0.f, 1.f};
        const VkRect2D sc{{0, 0}, {kSide, kSide}};
        vkCmdSetViewport(cb, 0u, 1u, &vp);
        vkCmdSetScissor(cb, 0u, 1u, &sc);
        draw(cb);
        vkCmdEndRendering(cb);
        Transition(cb, c.color, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {kSide, kSide, 1u};
        vkCmdCopyImageToBuffer(cb, c.color, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, c.readback->Handle(), 1u, &region);
    });
    REQUIRE_MESSAGE(ran, "the draw was not submitted: " << (ran ? "" : ran.GetError().Detail()));
    const auto* px = static_cast<const uint32_t*>(c.readback->MappedData());
    return std::vector<uint32_t>(px, px + kSide * kSide);
}
uint32_t At(const std::vector<uint32_t>& px, uint32_t x, uint32_t y) { return px[y * kSide + x]; }
uint32_t Rgba(uint32_t r, uint32_t g, uint32_t b, uint32_t a = 255u) { return r | (g << 8) | (b << 16) | (a << 24); }
std::string Hex(uint32_t v) { char t[16]; std::snprintf(t, sizeof t, "%08x", v); return t; }
void PushColour(VkCommandBuffer cb, const Pipeline& p, float r, float g, float b, float a)
{
    const float c[4] = {r, g, b, a};
    vkCmdPushConstants(cb, p.Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u, c);
}
// The two stages most tests use: a full-screen triangle, coloured by push constant.
GraphicsPipelineBuilder Fullscreen()
{
    GraphicsPipelineBuilder b;
    b.AddShader(std::span<const uint32_t>(test21::k_fullscreen_vert), ShaderStage::Vertex)
     .AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
     .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u)
     .SetCullMode(CullMode::None)
     .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
    return b;
}
Buffer VertexBuffer(Canvas& c, const std::vector<float>& xyz)
{
    auto b = BufferBuilder().SetSize(xyz.size() * 4u).AddUsage(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT).SetMemory(MemoryUsage::HostVisible).Build(c.gpu.device, *c.allocator);
    REQUIRE(b);
    REQUIRE(b->Write(std::as_bytes(std::span(xyz))));
    return std::move(b).Value();
}
} // namespace

TEST_SUITE("L21")
{

// ------------------------------------------------------------------ Steps 8 to 11: shader code

FRG_TEST("Every stage has a name and a Vulkan stage bit",
         "Messages say \"Fragment shader compiled\", and pipelines need the stage's bit — for all fourteen "
         "stages, mesh and ray tracing included.",
         "Two switches, one case per stage.")
{
    CHECK(NameOf(ShaderStage::Fragment) == "Fragment");
    CHECK(NameOf(ShaderStage::TessControl) == "Tessellation control");
    CHECK(NameOf(ShaderStage::RayGeneration) == "Ray generation");
    CHECK(ToVulkan(ShaderStage::Vertex) == VK_SHADER_STAGE_VERTEX_BIT);
    CHECK(ToVulkan(ShaderStage::TessEval) == VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT);
    CHECK(ToVulkan(ShaderStage::Mesh) == VK_SHADER_STAGE_MESH_BIT_EXT);
    CHECK(ToVulkan(ShaderStage::ClosestHit) == VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR);
    CHECK(ToVulkan(ShaderStage::Callable) == VK_SHADER_STAGE_CALLABLE_BIT_KHR);
}

FRG_TEST("A file's extension names its stage, looking past .spv",
         "lit.frag and lit.frag.spv are both fragment shaders — glslang's convention. An extension that "
         "names no stage names nothing.",
         "Strip a final .spv, then look the extension up.")
{
    CHECK(StageFromExtension("shaders/lit.vert") == ShaderStage::Vertex);
    CHECK(StageFromExtension("lit.frag.spv") == ShaderStage::Fragment);
    CHECK(StageFromExtension("cull.comp") == ShaderStage::Compute);
    CHECK(StageFromExtension("meshlets.mesh") == ShaderStage::Mesh);
    CHECK(StageFromExtension("shadow.rmiss") == ShaderStage::Miss);
    CHECK(StageFromExtension("glass.rchit") == ShaderStage::ClosestHit);
    CHECK_FALSE(StageFromExtension("common.glsl").has_value());
    CHECK_FALSE(StageFromExtension("shader.spv").has_value());
}

FRG_TEST("The shader compiler is available",
         "Compiling GLSL at runtime needs shaderc. TestEngine links the Vulkan SDK's when it finds it "
         "there (Include\\shaderc\\shaderc.hpp and Lib\\shaderc_shared.lib, under VULKAN_SDK). If this fails, the "
         "Vulkan SDK's shaderc was not found there.",
         "Return whether FRG_HAS_SHADERC was defined.")
{
    CHECK(ShaderCompilerAvailable());
}

FRG_TEST("GLSL compiles to SPIR-V, and the log says what and where",
         "One line per shader: the stage, the full path, the size and the time.",
         "shaderc::Compiler, targeting Vulkan 1.3 with debug information; log at Info.")
{
    if (!ShaderCompilerAvailable()) return;
    Quiet q;
    const auto path = Write("ok.frag", kFragment);
    const auto r = LoadShaderCode(path);
    REQUIRE(r.HasValue());
    CHECK(r->spirv.at(0) == 0x07230203u);
    CHECK(r->stage == ShaderStage::Fragment);
    CHECK(r->compiled);
    CHECK(r->source == std::filesystem::absolute(path).lexically_normal());
    const auto logged = q.sink->Records();
    REQUIRE(logged.size() == 1u);
    CHECK(logged[0].level == LogLevel::Info);
    CHECK(logged[0].category == "Shader");
    CHECK(logged[0].message.rfind("Fragment shader compiled: " + r->source.generic_string() + " (", 0) == 0);
    CHECK(logged[0].message.find(" bytes of SPIR-V, ") != std::string::npos);
}

FRG_TEST("A compile error names the file and line, and is logged once",
         "The compiler's own message, with the full path and the line number — which the course interface "
         "turns into a link — as a ShaderCompileFailed error.",
         "Give shaderc the full path as the name; on failure, log the messages and return them.")
{
    if (!ShaderCompilerAvailable()) return;
    Quiet q;
    const auto path = Write("broken.frag", "#version 460\nlayout(location = 0) out vec4 colour;\nvoid main() {\n    colour = normalise(vec4(1.0));\n}\n");
    const auto r = LoadShaderCode(path);
    REQUIRE_FALSE(r.HasValue());
    CHECK(r.GetError().Code() == ErrorCode::ShaderCompileFailed);
    const std::string full = std::filesystem::absolute(path).lexically_normal().generic_string();
    CHECK(r.GetError().Detail().find(full + ":4:") != std::string::npos);
    CHECK(r.GetError().Detail().find("normalise") != std::string::npos);
    const auto logged = q.sink->Records();
    REQUIRE(logged.size() == 1u);
    CHECK(logged[0].level == LogLevel::Error);
    CHECK(logged[0].message.rfind("Fragment shader failed to compile: " + full, 0) == 0);
}

FRG_TEST("Defines reach the preprocessor, and #include is found beside the file",
         "Variants of one shader by #define, and shared code in a header next to it.",
         "AddMacroDefinition for each define; an includer that opens the name relative to the including file.")
{
    if (!ShaderCompilerAvailable()) return;
    Quiet q;
    Write("colour.glsl", "vec4 Tint() { return vec4(0.2, 0.4, 0.6, 1.0); }\n");
    const auto path = Write("uses.frag", "#version 460\n#extension GL_GOOGLE_include_directive : require\n#include \"colour.glsl\"\n"
                                         "#ifndef VARIANT\n#error VARIANT must be defined\n#endif\n"
                                         "layout(location = 0) out vec4 colour;\nvoid main() { colour = Tint() * VARIANT; }\n");
    CHECK_FALSE(LoadShaderCode(path).HasValue());
    const ShaderDefine variant[] = {{"VARIANT", "0.5"}};
    CHECK(LoadShaderCode(path, variant).HasValue());
}

FRG_TEST("A .spv file is loaded, not compiled",
         "SPIR-V built ahead of time is read as it is, and the log says loaded.",
         "Read the bytes; check the size and the magic number; copy them into words.")
{
    if (!ShaderCompilerAvailable()) return;
    Quiet q;
    const auto compiled = CompileGlsl(kFragment, ShaderStage::Fragment, "memory.frag");
    REQUIRE(compiled.HasValue());
    const auto path = Scratch() / "prebuilt.frag.spv";
    std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(compiled->spirv.data()), std::streamsize(compiled->spirv.size() * 4u));
    q.sink->Clear();
    const auto r = LoadShaderCode(path);
    REQUIRE(r.HasValue());
    CHECK(r->spirv == compiled->spirv);
    CHECK_FALSE(r->compiled);
    CHECK(r->stage == ShaderStage::Fragment);
    const auto logged = q.sink->Records();
    REQUIRE(logged.size() == 1u);
    CHECK(logged[0].message.rfind("Fragment shader loaded: ", 0) == 0);
}

FRG_TEST("A .spv that is not SPIR-V is refused, saying why",
         "A size that is not whole words, or a first word that is not SPIR-V's magic number, is not a module "
         "— better said here than by the driver.",
         "size % 4, then words[0] == 0x07230203.")
{
    Quiet q;
    const auto odd = Write("odd.spv", std::string("\x03\x02\x23\x07\x00", 5));
    const auto a = LoadShaderCode(odd, ShaderStage::Vertex);
    REQUIRE_FALSE(a.HasValue());
    CHECK(a.GetError().Code() == ErrorCode::InvalidSpirv);
    CHECK(a.GetError().Detail().find("5 bytes is not a whole number of 4-byte words") != std::string::npos);
    const auto text = Write("text.spv", "void main() {}\n\n");          // 16 bytes: whole words, so the magic number is what fails
    const auto b = LoadShaderCode(text, ShaderStage::Vertex);
    REQUIRE_FALSE(b.HasValue());
    CHECK(b.GetError().Detail().find("not SPIR-V") != std::string::npos);
}

FRG_TEST("A missing file is named in full",
         "\"shadow.frag not found\" is no help when three folders have one; the error gives the whole path it "
         "looked for.",
         "Make the path absolute before anything else; FileNotFound with it.")
{
    Quiet q;
    const auto r = LoadShaderCode("definitely/not/here/shadow.frag");
    REQUIRE_FALSE(r.HasValue());
    CHECK(r.GetError().Code() == ErrorCode::FileNotFound);
    const std::string full = std::filesystem::absolute("definitely/not/here/shadow.frag").lexically_normal().generic_string();
    CHECK(r.GetError().Detail().find(full) != std::string::npos);
    CHECK(q.sink->Records().size() == 1u);
}

FRG_TEST("With no stage given, an extension that names none is refused",
         "common.glsl could be any stage: guessing would compile it as the wrong one.",
         "InvalidArgument, naming the file and the extensions that work.")
{
    Quiet q;
    const auto path = Write("common.glsl", "void Helper() {}\n");
    const auto r = LoadShaderCode(path);
    REQUIRE_FALSE(r.HasValue());
    CHECK(r.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(r.GetError().Detail().find("names no shader stage") != std::string::npos);
}

FRG_TEST("A shader module knows its stage and its words",
         "Reflection, and a pipeline built from a module, both read these back.",
         "No handle means vkCreateShaderModule's handle was not kept; a wrong stage or a word count other than the "
         "SPIR-V's means Create did not keep what it was given.")
{
    FRG_REQUIRE_GPU();
    auto gpu = FRG::Test::MakeGpu();
    auto m = ShaderModule::Create(gpu.device, std::span<const uint32_t>(test21::k_fullscreen_vert), ShaderStage::Vertex);
    REQUIRE(m);
    CHECK(m->Handle() != VK_NULL_HANDLE);
    CHECK(m->Stage() == ShaderStage::Vertex);
    CHECK(m->Spirv().size() == std::size(test21::k_fullscreen_vert));
}

// ------------------------------------------------------------------ Steps 14 to 20: the setters, seen through the assembly

FRG_TEST("Shaders come from a path, code or a module, one per stage",
         "The stage from the extension; SetEntryPoint names the last shader's entry; a stage added twice, a "
         "path whose extension names no stage, SetEntryPoint before any shader, or SetSpecialization for a stage "
         "never added, is a bug.",
         "One ShaderStageDesc per AddShader; FRG_ASSERT on a repeated stage, a path whose extension names none, "
         "LastStage with no stage yet, and SetSpecialization finding no stage of its kind.")
{
    const std::vector<uint32_t> words{0x07230203u, 0x00010600u, 0u, 1u, 0u};
    const auto b = GraphicsPipelineBuilder().AddShader("a/b.vert").SetEntryPoint("vs_main")
        .AddShader(std::span<const uint32_t>(words), ShaderStage::Fragment).AddShader(FakeModule(0x10), ShaderStage::Geometry);
    const auto& st = b.Desc().stages;
    REQUIRE(st.size() == 3u);
    CHECK(st[0].stage == ShaderStage::Vertex);
    CHECK(st[0].file == std::filesystem::path("a/b.vert"));
    CHECK(st[0].entryPoint == "vs_main");
    CHECK(st[1].spirv == words);
    CHECK(st[1].entryPoint == "main");
    CHECK(st[2].module == FakeModule(0x10));
    FRG::Test::ExpectAssertions expect;
    const auto bad = GraphicsPipelineBuilder().AddShader("x.frag").AddShader("y.frag").AddShader("common.glsl");
    CHECK(expect.Count() == 2);
    CHECK(bad.Desc().stages.size() == 1u);
    const auto early = GraphicsPipelineBuilder().SetEntryPoint("vs_main");               // no shader yet to name the entry of
    CHECK(expect.Count() == 3);
    CHECK(early.Desc().stages.empty());
    Specialization spec;
    spec.entries = {{0u, 0u, 4u}};
    spec.data = {1u};
    const auto absent = GraphicsPipelineBuilder().AddShader("a.vert").SetSpecialization(ShaderStage::Fragment, spec);
    CHECK(expect.Count() == 4);
    CHECK(absent.Desc().stages[0].specialization == nullptr);
}

FRG_TEST("Colour setters land in the create-info",
         "Attachments with their blend modes, write masks, a custom equation, the logic op and blend constants. "
         "SetColorFormat replaces whatever was added with one attachment. Naming an attachment that was never added "
         "is a bug.",
         "BlendStateFor per mode; each setter writes the attachment it names, and FRG_ASSERTs on one it does not have.")
{
    const auto b = GraphicsPipelineBuilder().AddShader("a.vert").AddShader("a.frag")
        .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM, BlendMode::AlphaBlend).AddColorAttachment(VK_FORMAT_R16G16B16A16_SFLOAT, BlendMode::Additive)
        .SetColorWriteMask(1u, VK_COLOR_COMPONENT_R_BIT)
        .SetBlendEquation(0u, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_MAX, VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_ADD)
        .SetLogicOp(true, VK_LOGIC_OP_XOR).SetBlendConstants(0.1f, 0.2f, 0.3f, 0.4f);
    GraphicsPipelineAssembly a;
    AssembleGraphicsPipeline(b.Desc(), {}, VK_NULL_HANDLE, a);
    const auto& c = *a.info.pColorBlendState;
    REQUIRE(c.attachmentCount == 2u);
    CHECK(c.pAttachments[0].colorBlendOp == VK_BLEND_OP_MAX);
    CHECK(c.pAttachments[1].blendEnable == VK_TRUE);
    CHECK(c.pAttachments[1].dstColorBlendFactor == VK_BLEND_FACTOR_ONE);
    CHECK(c.pAttachments[1].colorWriteMask == VK_COLOR_COMPONENT_R_BIT);
    CHECK(c.logicOpEnable == VK_TRUE);
    CHECK(c.logicOp == VK_LOGIC_OP_XOR);
    CHECK(c.blendConstants[3] == 0.4f);
    CHECK(BlendStateFor(BlendMode::Opaque).blendEnable == VK_FALSE);
    CHECK(BlendStateFor(BlendMode::AlphaBlend).srcColorBlendFactor == VK_BLEND_FACTOR_SRC_ALPHA);
    CHECK(BlendStateFor(BlendMode::PremultipliedAlpha).srcColorBlendFactor == VK_BLEND_FACTOR_ONE);
    CHECK(Complete().AddColorAttachment(VK_FORMAT_R8_UNORM).SetColorFormat(VK_FORMAT_B8G8R8A8_SRGB).Desc().colorAttachments.size() == 1u);
    FRG::Test::ExpectAssertions expect;                                                 // Complete() has one attachment: 0
    const auto beyond = Complete().SetColorWriteMask(1u, VK_COLOR_COMPONENT_R_BIT)
        .SetBlendEquation(1u, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_MAX, VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_ADD);
    CHECK(expect.Count() == 2);
    REQUIRE(beyond.Desc().colorAttachments.size() == 1u);
    CHECK(beyond.Desc().colorAttachments[0].blend.blendEnable == VK_FALSE);
    CHECK(beyond.Desc().colorAttachments[0].blend.colorWriteMask == BlendStateFor(BlendMode::Opaque).colorWriteMask);
}

FRG_TEST("Stages, vertex input, assembly, tessellation and viewports land in the create-info",
         "Each stage with its module, its entry point and, when it has one, its specialization constants; the vertex "
         "arrays; topology and restart; tessellation state only when patch control points are set; viewport and "
         "scissor counts.",
         "Point at the description's arrays; leave pTessellationState null without patch control points; a stage's "
         "pSpecializationInfo points at an Info() kept in the assembly, null for a stage without one; size that array "
         "before taking the first pointer into it, so a later stage's Info cannot move an earlier one's.")
{
    auto b = Complete().SetEntryPoint("fs").AddVertexBinding(0u, 32u, VK_VERTEX_INPUT_RATE_INSTANCE)
        .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u).SetTopology(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP).SetPrimitiveRestart(true).SetViewportCount(4u);
    const VkShaderModule modules[] = {FakeModule(1), FakeModule(2)};
    GraphicsPipelineAssembly a;
    AssembleGraphicsPipeline(b.Desc(), modules, VK_NULL_HANDLE, a);
    REQUIRE(a.info.stageCount == 2u);
    CHECK(a.info.pStages[0].stage == VK_SHADER_STAGE_VERTEX_BIT);
    CHECK(a.info.pStages[1].module == FakeModule(2));
    CHECK(std::string(a.info.pStages[1].pName) == "fs");
    CHECK(a.info.pVertexInputState->vertexBindingDescriptionCount == 1u);
    CHECK(a.info.pVertexInputState->pVertexBindingDescriptions[0].inputRate == VK_VERTEX_INPUT_RATE_INSTANCE);
    CHECK(a.info.pVertexInputState->pVertexAttributeDescriptions[0].format == VK_FORMAT_R32G32B32_SFLOAT);
    CHECK(a.info.pInputAssemblyState->topology == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP);
    CHECK(a.info.pInputAssemblyState->primitiveRestartEnable == VK_TRUE);
    CHECK(a.info.pTessellationState == nullptr);
    CHECK(a.info.pViewportState->viewportCount == 4u);
    CHECK(a.info.pViewportState->scissorCount == 4u);
    GraphicsPipelineAssembly t;
    AssembleGraphicsPipeline(Complete().SetPatchControlPoints(3u).Desc(), {}, VK_NULL_HANDLE, t);
    REQUIRE(t.info.pTessellationState != nullptr);
    CHECK(t.info.pTessellationState->patchControlPoints == 3u);
    Specialization spec;
    spec.entries = {{0u, 0u, 4u}};
    spec.data = {7u};
    CHECK(spec.Info().mapEntryCount == 1u);
    CHECK(spec.Info().dataSize == 4u);
    CHECK(spec.Info().pData == spec.data.data());
    const auto special = Complete().SetSpecialization(ShaderStage::Fragment, spec);
    GraphicsPipelineAssembly sp;
    AssembleGraphicsPipeline(special.Desc(), {}, VK_NULL_HANDLE, sp);
    REQUIRE(sp.info.stageCount == 2u);
    CHECK(sp.info.pStages[0].pSpecializationInfo == nullptr);
    REQUIRE(sp.info.pStages[1].pSpecializationInfo != nullptr);
    CHECK(sp.info.pStages[1].pSpecializationInfo->pMapEntries == spec.entries.data());
    CHECK(sp.info.pStages[1].pSpecializationInfo->pData == spec.data.data());
    // Both stages specialized: the vertex stage's Info must still be where its pointer says once the fragment
    // stage's is stored. A vector grown by push_back after the first pointer was taken has moved it.
    Specialization vertexSpec;
    vertexSpec.entries = {{1u, 0u, 4u}};
    vertexSpec.data = {9u};
    const auto both = Complete().SetSpecialization(ShaderStage::Vertex, vertexSpec).SetSpecialization(ShaderStage::Fragment, spec);
    GraphicsPipelineAssembly bt;
    AssembleGraphicsPipeline(both.Desc(), {}, VK_NULL_HANDLE, bt);
    REQUIRE(bt.info.stageCount == 2u);
    const auto kept = [&](const VkSpecializationInfo* p) {
        return std::any_of(bt.specializations.begin(), bt.specializations.end(), [&](const VkSpecializationInfo& x) { return &x == p; }); };
    REQUIRE_MESSAGE(kept(bt.info.pStages[0].pSpecializationInfo), "the vertex stage's pSpecializationInfo points outside the assembly's specializations");
    REQUIRE_MESSAGE(kept(bt.info.pStages[1].pSpecializationInfo), "the fragment stage's pSpecializationInfo points outside the assembly's specializations");
    CHECK(bt.info.pStages[0].pSpecializationInfo->pData == vertexSpec.data.data());
    CHECK(bt.info.pStages[1].pSpecializationInfo->pData == spec.data.data());
}

FRG_TEST("Rasterisation setters land in the create-info",
         "Polygon mode, culling, winding, line width, depth bias, clamp and discard — each where Vulkan reads it.",
         "Each setter writes one field of desc.rasterization; the assembly copies it.")
{
    const auto b = Complete().SetPolygonMode(PolygonMode::Line).SetCullMode(CullMode::Front).SetFrontFace(FrontFace::Clockwise)
        .SetLineWidth(2.0f).SetDepthBias(1.25f, 1.75f, 0.5f).SetDepthClamp(true).SetRasterizerDiscard(true);
    const VkShaderModule modules[] = {FakeModule(1), FakeModule(2)};
    GraphicsPipelineAssembly a;
    AssembleGraphicsPipeline(b.Desc(), modules, VK_NULL_HANDLE, a);
    const auto& r = *a.info.pRasterizationState;
    CHECK(r.polygonMode == VK_POLYGON_MODE_LINE);
    CHECK(r.cullMode == VK_CULL_MODE_FRONT_BIT);
    CHECK(r.frontFace == VK_FRONT_FACE_CLOCKWISE);
    CHECK(r.lineWidth == 2.0f);
    CHECK(r.depthBiasEnable == VK_TRUE);
    CHECK(r.depthBiasConstantFactor == 1.25f);
    CHECK(r.depthBiasSlopeFactor == 1.75f);
    CHECK(r.depthBiasClamp == 0.5f);
    CHECK(r.depthClampEnable == VK_TRUE);
    CHECK(r.rasterizerDiscardEnable == VK_TRUE);
    CHECK(Complete().SetDepthBias(1.0f, 1.0f).SetDepthBias(false).Desc().rasterization.depthBiasEnable == VK_FALSE);
}

FRG_TEST("Multisample setters land in the create-info",
         "Sample count, per-sample shading and its fraction, the sample mask, alpha to coverage and to one. A whole "
         "multisample state of yours keeps the builder's mask: the mask is SetSampleMask's.",
         "The mask is pointed at, not copied: pSampleMask points into the description, whatever the state given had.")
{
    const auto b = Complete().SetSampleCount(VK_SAMPLE_COUNT_4_BIT).SetSampleShading(true, 0.5f).SetSampleMask(0x5u)
        .SetAlphaToCoverage(true).SetAlphaToOne(true);
    GraphicsPipelineAssembly a;
    AssembleGraphicsPipeline(b.Desc(), {}, VK_NULL_HANDLE, a);
    const auto& m = *a.info.pMultisampleState;
    CHECK(m.rasterizationSamples == VK_SAMPLE_COUNT_4_BIT);
    CHECK(m.sampleShadingEnable == VK_TRUE);
    CHECK(m.minSampleShading == 0.5f);
    REQUIRE(m.pSampleMask != nullptr);
    CHECK(*m.pSampleMask == 0x5u);
    CHECK(m.alphaToCoverageEnable == VK_TRUE);
    CHECK(m.alphaToOneEnable == VK_TRUE);
    const VkSampleMask yours = 0x1u;
    VkPipelineMultisampleStateCreateInfo state{};
    state.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    state.rasterizationSamples = VK_SAMPLE_COUNT_2_BIT;
    state.pSampleMask = &yours;
    const auto whole = Complete().SetMultisampleState(state).SetSampleMask(0x3u);
    GraphicsPipelineAssembly w;
    AssembleGraphicsPipeline(whole.Desc(), {}, VK_NULL_HANDLE, w);
    CHECK(w.info.pMultisampleState->rasterizationSamples == VK_SAMPLE_COUNT_2_BIT);
    REQUIRE(w.info.pMultisampleState->pSampleMask != nullptr);
    CHECK(*w.info.pMultisampleState->pSampleMask == 0x3u);
}

FRG_TEST("Depth and stencil setters land in the create-info",
         "The depth test and its comparison, writes, bounds; the stencil test, its operations for each face, "
         "and masks that SetStencilOps does not disturb.",
         "SetStencilOps keeps each face's masks and reference; SetStencilMasks sets both faces.")
{
    VkStencilOpState front{}; front.failOp = VK_STENCIL_OP_ZERO; front.passOp = VK_STENCIL_OP_REPLACE; front.compareOp = VK_COMPARE_OP_EQUAL;
    VkStencilOpState back{};  back.passOp = VK_STENCIL_OP_INVERT;
    const auto b = Complete().SetDepthTest(true, VK_COMPARE_OP_GREATER).SetDepthWrite(false).SetDepthBoundsTest(true, 0.25f, 0.75f)
        .SetStencilTest(true).SetStencilMasks(0x0Fu, 0xF0u, 7u).SetStencilOps(front, back).SetDepthFormat(VK_FORMAT_D24_UNORM_S8_UINT);
    GraphicsPipelineAssembly a;
    AssembleGraphicsPipeline(b.Desc(), {}, VK_NULL_HANDLE, a);
    const auto& z = *a.info.pDepthStencilState;
    CHECK(z.depthTestEnable == VK_TRUE);
    CHECK(z.depthCompareOp == VK_COMPARE_OP_GREATER);
    CHECK(z.depthWriteEnable == VK_FALSE);
    CHECK(z.depthBoundsTestEnable == VK_TRUE);
    CHECK(z.minDepthBounds == 0.25f);
    CHECK(z.maxDepthBounds == 0.75f);
    CHECK(z.stencilTestEnable == VK_TRUE);
    CHECK(z.front.passOp == VK_STENCIL_OP_REPLACE);
    CHECK(z.front.compareOp == VK_COMPARE_OP_EQUAL);
    CHECK(z.back.passOp == VK_STENCIL_OP_INVERT);
    CHECK(z.front.compareMask == 0x0Fu);
    CHECK(z.back.writeMask == 0xF0u);
    CHECK(z.back.reference == 7u);
}

FRG_TEST("A state of your own replaces the builder's, pNext and all",
         "For anything the setters do not cover: Vulkan's own structure, used as given — including an extension "
         "structure you chained onto it, like conservative rasterisation.",
         "Assign the whole structure; the assembly copies it, pNext included.")
{
    VkPipelineRasterizationConservativeStateCreateInfoEXT conservative{};
    conservative.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_CONSERVATIVE_STATE_CREATE_INFO_EXT;
    VkPipelineRasterizationStateCreateInfo mine{};  mine.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    mine.pNext = &conservative; mine.cullMode = VK_CULL_MODE_NONE; mine.lineWidth = 1.0f;
    VkPipelineDepthStencilStateCreateInfo depth{};  depth.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO; depth.depthCompareOp = VK_COMPARE_OP_ALWAYS;
    const auto b = Complete().SetCullMode(CullMode::Back).SetRasterizationState(mine).SetDepthStencilState(depth);
    GraphicsPipelineAssembly a;
    AssembleGraphicsPipeline(b.Desc(), {}, VK_NULL_HANDLE, a);
    CHECK(a.info.pRasterizationState->pNext == &conservative);
    CHECK(a.info.pRasterizationState->cullMode == VK_CULL_MODE_NONE);
    CHECK(a.info.pDepthStencilState->depthCompareOp == VK_COMPARE_OP_ALWAYS);
}

FRG_TEST("Rendering formats, your structures, flags, base pipeline and layout land in the create-info",
         "Dynamic rendering's colour, depth and stencil formats and view mask, chained first; your structures "
         "after it; flags ORed; a base pipeline with the derivative flag; the layout; dynamic states, once each.",
         "pNext: rendering info, then LinkExtensionStructs; DERIVATIVE only with a base.")
{
    VkPipelineRobustnessCreateInfoEXT robust{};  robust.sType = VK_STRUCTURE_TYPE_PIPELINE_ROBUSTNESS_CREATE_INFO_EXT;
    const auto base = reinterpret_cast<VkPipeline>(uintptr_t{0x77});
    const auto layout = reinterpret_cast<VkPipelineLayout>(uintptr_t{0x88});
    const auto b = Complete().SetDepthFormat(VK_FORMAT_D32_SFLOAT).SetStencilFormat(VK_FORMAT_S8_UINT).SetViewMask(0x3u)
        .AddExtensionStruct(&robust).AddFlags(VK_PIPELINE_CREATE_DISABLE_OPTIMIZATION_BIT).SetBasePipeline(base)
        .AddDynamicState(VK_DYNAMIC_STATE_LINE_WIDTH).AddDynamicState(VK_DYNAMIC_STATE_VIEWPORT);
    GraphicsPipelineAssembly a;
    AssembleGraphicsPipeline(b.Desc(), {}, layout, a);
    REQUIRE(a.info.pNext == &a.rendering);
    CHECK(a.rendering.colorAttachmentCount == 1u);
    CHECK(a.rendering.pColorAttachmentFormats[0] == VK_FORMAT_B8G8R8A8_SRGB);
    CHECK(a.rendering.depthAttachmentFormat == VK_FORMAT_D32_SFLOAT);
    CHECK(a.rendering.stencilAttachmentFormat == VK_FORMAT_S8_UINT);
    CHECK(a.rendering.viewMask == 0x3u);
    CHECK(a.rendering.pNext == &robust);
    CHECK(a.info.flags == (VK_PIPELINE_CREATE_DISABLE_OPTIMIZATION_BIT | VK_PIPELINE_CREATE_DERIVATIVE_BIT));
    CHECK(a.info.basePipelineHandle == base);
    CHECK(a.info.basePipelineIndex == -1);
    CHECK(a.info.layout == layout);
    CHECK(a.info.pDynamicState->dynamicStateCount == 3u);
}

FRG_TEST("The remaining graphics setters land in the description",
         "A setter that stores nothing is invisible until the day its setting matters - a multisampled target, a named "
         "pipeline in a capture.",
         "A field still at its default means the setter did not store its argument in desc_. AddLayoutFromReflection adds the "
         "shader's push-constant range: this fragment shader declares 16 bytes. Reflected again as a vertex shader, the "
         "same 16-byte block must widen that range to both stages, not add a second range at offset 0.")
{
    VkPipelineMultisampleStateCreateInfo ms{};
    ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = VK_SAMPLE_COUNT_4_BIT;
    auto reflected = ReflectSpirv(std::span<const uint32_t>(test21::k_push_frag));
    REQUIRE(reflected);
    GraphicsPipelineBuilder b;
    b.SetMultisampleState(ms).SetDebugName("sky").AddLayoutFromReflection(*reflected);
    CHECK(b.Desc().multisample.rasterizationSamples == VK_SAMPLE_COUNT_4_BIT);
    CHECK(b.Desc().debugName == "sky");
    REQUIRE_MESSAGE(b.Desc().pushConstants.size() == 1u, b.Desc().pushConstants.size() << " push-constant ranges from a shader that declares one");
    CHECK((b.Desc().pushConstants[0].stageFlags == VK_SHADER_STAGE_FRAGMENT_BIT && b.Desc().pushConstants[0].size == 16u));
    ReflectionResult asVertex = *reflected;                                            // the same block, declared by a vertex shader
    asVertex.stage = ShaderStage::Vertex;
    b.AddLayoutFromReflection(asVertex);
    REQUIRE_MESSAGE(b.Desc().pushConstants.size() == 1u, b.Desc().pushConstants.size() << " ranges for one block two stages declare");
    CHECK(b.Desc().pushConstants[0].stageFlags == (VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT));
    CHECK(b.Desc().pushConstants[0].size == 16u);
}

// ------------------------------------------------------------------ Step 21: the checks before anything is created

FRG_TEST("An empty builder reports what it is missing",
         "A builder with nothing set must not produce a pipeline, and must say "
         "which pieces are absent rather than failing with one vague message.",
         "Collect every problem rather than returning on the first. The caller "
         "would rather fix three things at once.")
{
    const auto problems = GraphicsPipelineBuilder{}.Validate();
    CHECK(problems.size() >= 2u);                    // no vertex stage, and nothing to write: no colour attachment, no depth
}

FRG_TEST("A pipeline without shader stages is rejected",
         "One way to reach Build with an unusable builder is to forget a "
         "shader, or to lose one when loading it failed and the error was "
         "swallowed.",
         "Check that both a vertex and a fragment stage were added.")
{
    auto builder = Minimal();
    CHECK_FALSE(builder.Validate().empty());
}

FRG_TEST("A pipeline with no colour attachment is rejected",
         "Dynamic rendering takes the attachment formats from the pipeline, and "
         "Vulkan says a draw's counts must match. Measured on the course's GPU "
         "(validation layer 1.4.357): a pipeline with none is created without a "
         "message; only at the draw does the layer report it, and with the "
         "tests' messenger (VK_TRUE) it leaves that draw out. This check catches "
         "it before anything is created, layer or not.",
         "SetColorFormat is the single-attachment convenience; "
         "AddColorAttachment is the general form. Either must have been called.")
{
    GraphicsPipelineBuilder builder;
    const auto problems = builder.Validate();
    bool mentionsColour = false;
    for (const auto& text : problems) {
        if (text.find("colour") != std::string::npos ||
            text.find("color") != std::string::npos) { mentionsColour = true; }
    }
    CHECK(mentionsColour);
}

FRG_TEST("A depth-only pipeline is accepted, and a colour attachment still needs a fragment stage",
         "A shadow map is drawn by a pipeline with a vertex stage, a depth format and nothing else: no colour attachment "
         "and no fragment shader. Vulkan allows it: the depth test and write need no fragment shader. But a colour "
         "attachment with no fragment stage would be written with undefined values.",
         "The fragment stage is required only when there is a colour attachment, and a pipeline must write something: "
         "a colour attachment, or a depth or stencil format.")
{
    GraphicsPipelineBuilder depthOnly;
    depthOnly.AddShader("shaders/shadow.vert").SetDepthFormat(VK_FORMAT_D32_SFLOAT).SetDepthTest(true, VK_COMPARE_OP_LESS).SetDepthWrite(true);
    const auto none = depthOnly.Validate();
    CHECK_MESSAGE(none.empty(), "a depth-only pipeline was refused: " << (none.empty() ? std::string() : none.front()));

    GraphicsPipelineBuilder colourOnly;
    colourOnly.AddShader("shaders/lit.vert").AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB);
    const auto problems = colourOnly.Validate();
    CHECK(std::find(problems.begin(), problems.end(), "no fragment shader stage was set") != problems.end());

    GraphicsPipelineBuilder nothing;
    nothing.AddShader("shaders/lit.vert");
    const auto empty = nothing.Validate();
    CHECK(std::find(empty.begin(), empty.end(),
                    "no colour attachment was added, and no depth or stencil format was set: the pipeline would write "
                    "nothing") != empty.end());
}

FRG_TEST("Depth testing without a depth format is rejected",
         "Measured on the course's GPU (validation layer 1.4.357): no validation "
         "error and no crash. The "
         "pipeline is created, depth testing does nothing, and what is drawn "
         "last covers what is nearer. It looks like a depth buffer bug and is a "
         "pipeline setup bug.",
         "If depthTest is on, a depth format must have been supplied.")
{
    auto builder = Minimal();
    builder.SetDepthTest(true, VK_COMPARE_OP_LESS);
    bool mentionsDepth = false;
    for (const auto& text : builder.Validate()) {
        if (text.find("depth") != std::string::npos) { mentionsDepth = true; }
    }
    CHECK(mentionsDepth);
}

FRG_TEST("Depth testing with a depth format is accepted",
         "The corresponding success case, so the check above cannot be passed "
         "by rejecting depth testing outright.",
         "Nothing extra to write; this should follow from the previous check.")
{
    auto builder = Minimal();
    builder.SetDepthTest(true, VK_COMPARE_OP_LESS).SetDepthFormat(VK_FORMAT_D32_SFLOAT);
    bool mentionsDepth = false;
    for (const auto& text : builder.Validate()) {
        if (text.find("depth") != std::string::npos) { mentionsDepth = true; }
    }
    CHECK_FALSE(mentionsDepth);
}

FRG_TEST("A vertex attribute referring to an absent binding is rejected",
         "An attribute names the binding it reads from, and Vulkan forbids one "
         "that names a binding never added. Measured on the course's GPU "
         "(validation layer 1.4.357): the layer reports it, and with the tests' "
         "messenger (VK_TRUE) refuses the pipeline; with FRG's own messenger "
         "(VK_FALSE), or the layer off, the call reaches the driver.",
         "Every attribute's binding number must match one that was added.")
{
    auto builder = Minimal();
    builder.AddVertexBinding(0u, 32u)
           .AddVertexAttribute(0u, 7u, VK_FORMAT_R32G32B32_SFLOAT, 0u);
    const auto problems = builder.Validate();                    // Minimal() has no shaders: look for this rule's message
    CHECK(std::any_of(problems.begin(), problems.end(), [](const std::string& m) { return m.find("binding 7") != std::string::npos; }));
}

FRG_TEST("Two attributes at the same location are rejected",
         "A location is the wire between the buffer and the vertex shader, and "
         "Vulkan forbids two attributes on one. Measured on the course's GPU "
         "(validation layer 1.4.357): the layer reports it, and with the tests' "
         "messenger (VK_TRUE) refuses the pipeline; with FRG's own messenger "
         "(VK_FALSE), or the layer off, the call reaches the driver.",
         "Locations must be unique across all attributes, not merely within a "
         "binding.")
{
    auto builder = Minimal();
    builder.AddVertexBinding(0u, 32u)
           .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u)
           .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32_SFLOAT, 12u);
    const auto problems = builder.Validate();                    // Minimal() has no shaders: look for this rule's message
    CHECK(std::any_of(problems.begin(), problems.end(), [](const std::string& m) { return m.find("location 0") != std::string::npos; }));
}

FRG_TEST("A push-constant range beyond the guaranteed minimum is rejected",
         "Every Vulkan device guarantees 128 bytes of push constants (Vulkan 1.4 "
         "devices 256; the course's GPU has 256). A range past 128 works where "
         "you developed it and fails on a device that has only the 128.",
         "Check offset plus size against 128, added in 64 bits: in 32, 0xFFFFFFF0 + 0x20 wraps round to 16. "
         "Validate has no device to ask for its own limit, so it checks the floor every device meets.")
{
    const auto mentionsPush = [](const std::vector<std::string>& problems) {
        return std::any_of(problems.begin(), problems.end(), [](const std::string& m) { return m.find("push") != std::string::npos; }); };
    auto builder = Minimal();
    builder.AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, 256u);
    CHECK(mentionsPush(builder.Validate()));
    auto wraps = Minimal();
    wraps.AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0xFFFFFFF0u, 0x20u);
    CHECK_MESSAGE(mentionsPush(wraps.Validate()), "a range at offset 0xFFFFFFF0 of 0x20 bytes was let through: 32-bit sum wrapped to 16?");
}

FRG_TEST("A push-constant range within the guarantee is accepted",
         "The success case, so the check above cannot be passed by rejecting "
         "all push constants.",
         "128 bytes exactly should be allowed; it is the guaranteed minimum, "
         "not one byte below it.")
{
    auto builder = Minimal();
    builder.AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, 128u);
    bool mentionsPush = false;
    for (const auto& text : builder.Validate()) {
        if (text.find("push") != std::string::npos) { mentionsPush = true; }
    }
    CHECK_FALSE(mentionsPush);
}

FRG_TEST("Reset clears everything so one builder can make several pipelines",
         "A builder reused in a loop over materials carries whatever the last "
         "pipeline left behind: a bug that only appears on the second time "
         "round.",
         "Reset should leave the builder exactly as a fresh one, which means "
         "clearing every container as well as every scalar.")
{
    auto builder = Minimal();
    builder.SetDepthTest(true, VK_COMPARE_OP_LESS)
           .AddVertexBinding(0u, 32u)
           .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, 64u)
           .AddShader("a.vert")
           .SetCullMode(CullMode::None)
           .SetBlendConstants(0.1f, 0.2f, 0.3f, 0.4f);
    builder.Reset();
    const GraphicsPipelineDesc& d = builder.Desc();
    CHECK(d.colorAttachments.empty());
    CHECK(d.vertexBindings.empty());
    CHECK(d.pushConstants.empty());
    CHECK(d.depthStencil.depthTestEnable == VK_FALSE);
    CHECK(d.rasterization.sType == VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO);   // the defaults are back
    CHECK(d.rasterization.lineWidth == 1.0f);
    CHECK(builder.Hash() == GraphicsPipelineBuilder{}.Hash());
}

FRG_TEST("A complete description validates cleanly",
         "Shaders given by path are only data until Build, so a valid pipeline can now be described — and "
         "checked — without a device.",
         "Validate returns nothing when every rule is met.")
{
    CHECK(Complete().Validate().empty());
}

FRG_TEST("The new rules are checked before anything is created",
         "Stencil testing without a stencil format; tessellation shaders without patch control points, or the "
         "reverse; a layout of yours together with set layouts that would be ignored; the DERIVATIVE flag with no "
         "base pipeline; a stage with no code, as AddShader gives an empty ShaderCode of a failed load whose error "
         "was ignored. A mesh shader stands in for the vertex shader.",
         "One message per rule broken; count each stage's sources: a path, SPIR-V words, a module.")
{
    const auto contains = [](const std::vector<std::string>& v, const char* text) {
        return std::any_of(v.begin(), v.end(), [&](const std::string& m) { return m.find(text) != std::string::npos; }); };
    CHECK(contains(Complete().SetStencilTest(true).Validate(), "no stencil format"));
    CHECK(contains(Complete().AddShader("t.tesc").AddShader("t.tese").Validate(), "without patch control points"));
    CHECK(contains(Complete().SetPatchControlPoints(3u).Validate(), "without tessellation shaders"));
    CHECK(contains(Complete().SetLayout(reinterpret_cast<VkPipelineLayout>(uintptr_t{1})).AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, 16u).Validate(), "would be ignored"));
    CHECK(contains(Complete().AddFlags(VK_PIPELINE_CREATE_DERIVATIVE_BIT).Validate(), "no base pipeline"));
    ShaderCode failedLoad;                                                               // what a failed load leaves: no words
    failedLoad.stage = ShaderStage::Vertex;
    CHECK(contains(GraphicsPipelineBuilder().AddShader(failedLoad).AddShader("m.frag").AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Validate(),
                   "the Vertex shader has 0 sources"));
    CHECK(contains(GraphicsPipelineBuilder().AddShader(std::span<const uint32_t>{}, ShaderStage::Vertex).AddShader("m.frag")
                       .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Validate(), "0 sources"));
    CHECK(GraphicsPipelineBuilder().AddShader("m.mesh").AddShader("m.frag").AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Validate().empty());
}

// ------------------------------------------------------------------ Step 22: the log line and the hash

FRG_TEST("The log describes a pipeline by what it is made of",
         "\"Pipeline built: 2 stages, 1 colour attachment, depth test LESS\" — no name needed.",
         "Count stages and attachments; add the depth comparison, stencil and sample count when they apply.")
{
    CHECK(DescribePipeline(Complete().Desc()) == "2 stages, 1 colour attachment");
    CHECK(DescribePipeline(Complete().SetDepthTest(true, VK_COMPARE_OP_LESS).SetDepthFormat(VK_FORMAT_D32_SFLOAT).Desc()) ==
          "2 stages, 1 colour attachment, depth test LESS");
    CHECK(DescribePipeline(Complete().AddColorAttachment(VK_FORMAT_R8_UNORM).SetStencilTest(true).SetSampleCount(VK_SAMPLE_COUNT_4_BIT).Desc()) ==
          "2 stages, 2 colour attachments, stencil test, 4x multisampled");
}

FRG_TEST("The hash sees every kind of state",
         "Culling, blending, a shader's path, a specialization constant, the topology, the depth test: change any one "
         "setting and the pipeline is a different pipeline. The order the stages, push ranges, vertex bindings, "
         "attributes or dynamic states were added in is not part of it.",
         "Combine every field of the description, each one explicitly, the specialization's entries and data included; "
         "sort the stages by stage, and the push ranges, bindings, attributes and dynamic states, before mixing them. "
         "The first failing line names the setting the hash missed.")
{
    const uint64_t base = Complete().Hash();
    CHECK(Complete().SetCullMode(CullMode::None).Hash() != base);
    CHECK(Complete().SetBlendConstants(1.0f, 0.0f, 0.0f, 0.0f).Hash() != base);
    CHECK(GraphicsPipelineBuilder().AddShader("shaders/lit.vert").AddShader("shaders/other.frag").AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB).Hash() != base);
    CHECK(Complete().Hash() == base);
    Specialization one, two;
    one.entries = two.entries = {{0u, 0u, 4u}};
    one.data = {1u};
    two.data = {2u};
    const uint64_t withOne = Complete().SetSpecialization(ShaderStage::Fragment, one).Hash();
    CHECK(withOne != base);
    CHECK(withOne != Complete().SetSpecialization(ShaderStage::Fragment, two).Hash());
    const auto twoStages = [](const char* first, const char* second) {
        return GraphicsPipelineBuilder().AddShader(first).AddShader(second).AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB).Hash(); };
    CHECK(twoStages("shaders/lit.vert", "shaders/lit.frag") == twoStages("shaders/lit.frag", "shaders/lit.vert"));
    const uint64_t vertexFirst = Complete().AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, 16u)
                                           .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 16u, 16u).Hash();
    const uint64_t fragmentFirst = Complete().AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 16u, 16u)
                                             .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, 16u).Hash();
    CHECK(vertexFirst == fragmentFirst);
    // Each setting changed once from Complete(): every one must give a hash of its own.
    VkStencilOpState ops{};
    ops.passOp = VK_STENCIL_OP_REPLACE;
    const auto layout = reinterpret_cast<VkPipelineLayout>(uintptr_t{0x88});
    const auto basePipe = reinterpret_cast<VkPipeline>(uintptr_t{0x77});
    const std::vector<std::pair<const char*, std::function<void(GraphicsPipelineBuilder&)>>> changes = {
        {"SetTopology", [](auto& b) { b.SetTopology(VK_PRIMITIVE_TOPOLOGY_LINE_LIST); }},
        {"SetPrimitiveRestart", [](auto& b) { b.SetPrimitiveRestart(true); }},
        {"SetPatchControlPoints", [](auto& b) { b.SetPatchControlPoints(3u); }},
        {"SetViewportCount", [](auto& b) { b.SetViewportCount(2u); }},
        {"SetPolygonMode", [](auto& b) { b.SetPolygonMode(PolygonMode::Line); }},
        {"SetFrontFace", [](auto& b) { b.SetFrontFace(FrontFace::Clockwise); }},
        {"SetLineWidth", [](auto& b) { b.SetLineWidth(2.0f); }},
        {"SetDepthBias", [](auto& b) { b.SetDepthBias(1.0f, 1.0f); }},
        {"SetDepthClamp", [](auto& b) { b.SetDepthClamp(true); }},
        {"SetRasterizerDiscard", [](auto& b) { b.SetRasterizerDiscard(true); }},
        {"SetSampleCount", [](auto& b) { b.SetSampleCount(VK_SAMPLE_COUNT_4_BIT); }},
        {"SetSampleShading", [](auto& b) { b.SetSampleShading(true, 0.5f); }},
        {"SetSampleMask", [](auto& b) { b.SetSampleMask(0x1u); }},
        {"SetAlphaToCoverage", [](auto& b) { b.SetAlphaToCoverage(true); }},
        {"SetAlphaToOne", [](auto& b) { b.SetAlphaToOne(true); }},
        {"SetDepthTest", [](auto& b) { b.SetDepthTest(true); }},
        {"SetDepthWrite", [](auto& b) { b.SetDepthWrite(false); }},
        {"SetDepthBoundsTest", [](auto& b) { b.SetDepthBoundsTest(true, 0.25f, 0.75f); }},
        {"SetStencilTest", [](auto& b) { b.SetStencilTest(true); }},
        {"SetStencilOps", [&](auto& b) { b.SetStencilOps(ops, ops); }},
        {"SetStencilMasks", [](auto& b) { b.SetStencilMasks(0x0Fu, 0x0Fu, 1u); }},
        {"AddColorAttachment", [](auto& b) { b.AddColorAttachment(VK_FORMAT_R8_UNORM); }},
        {"SetColorWriteMask", [](auto& b) { b.SetColorWriteMask(0u, VK_COLOR_COMPONENT_R_BIT); }},
        {"SetBlendEquation", [](auto& b) { b.SetBlendEquation(0u, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_ADD,
                                                              VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_ADD); }},
        {"SetLogicOp", [](auto& b) { b.SetLogicOp(true, VK_LOGIC_OP_XOR); }},
        {"SetDepthFormat", [](auto& b) { b.SetDepthFormat(VK_FORMAT_D32_SFLOAT); }},
        {"SetStencilFormat", [](auto& b) { b.SetStencilFormat(VK_FORMAT_S8_UINT); }},
        {"SetViewMask", [](auto& b) { b.SetViewMask(0x3u); }},
        {"AddFlags", [](auto& b) { b.AddFlags(VK_PIPELINE_CREATE_DISABLE_OPTIMIZATION_BIT); }},
        {"SetLayout", [&](auto& b) { b.SetLayout(layout); }},
        {"SetBasePipeline", [&](auto& b) { b.SetBasePipeline(basePipe); }},
        {"AddPushConstantRange", [](auto& b) { b.AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, 16u); }},
        {"AddDynamicState", [](auto& b) { b.AddDynamicState(VK_DYNAMIC_STATE_LINE_WIDTH); }},
        {"AddVertexBinding", [](auto& b) { b.AddVertexBinding(0u, 12u); }},
        {"AddVertexAttribute", [](auto& b) { b.AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u); }},
        {"SetEntryPoint", [](auto& b) { b.SetEntryPoint("other"); }},
    };
    for (const auto& [setter, change] : changes) {
        auto changed = Complete();
        change(changed);
        CHECK_MESSAGE(changed.Hash() != base, setter << " changed the description and not the hash");
    }
    // Bindings, attributes and dynamic states in two orders: one pipeline.
    const auto bindings = [](uint32_t first, uint32_t second) {
        return Complete().AddVertexBinding(first, 12u).AddVertexBinding(second, 12u).Hash(); };
    CHECK_MESSAGE(bindings(0u, 1u) == bindings(1u, 0u), "two vertex bindings, added in the other order, hashed differently");
    const auto attributes = [](uint32_t first, uint32_t second) {
        return Complete().AddVertexBinding(0u, 24u).AddVertexAttribute(first, 0u, VK_FORMAT_R32G32B32_SFLOAT, first * 12u)
                         .AddVertexAttribute(second, 0u, VK_FORMAT_R32G32B32_SFLOAT, second * 12u).Hash(); };
    CHECK_MESSAGE(attributes(0u, 1u) == attributes(1u, 0u), "two vertex attributes, added in the other order, hashed differently");
    const auto dynamic = [](VkDynamicState first, VkDynamicState second) {
        return Complete().AddDynamicState(first).AddDynamicState(second).Hash(); };
    CHECK_MESSAGE(dynamic(VK_DYNAMIC_STATE_LINE_WIDTH, VK_DYNAMIC_STATE_DEPTH_BIAS) == dynamic(VK_DYNAMIC_STATE_DEPTH_BIAS, VK_DYNAMIC_STATE_LINE_WIDTH),
                  "two dynamic states, added in the other order, hashed differently");
}

// ------------------------------------------------------------------ Step 24: pipelines on the GPU, judged by what they draw

FRG_TEST("A pipeline built from SPIR-V draws what its shaders say",
         "The whole of Lesson 21's description comes down to this: a VkPipeline the GPU can draw with, and a layout that "
         "matches what the shaders expect.",
         "A failed Build means a stage, a layout or the attachment formats did not reach vkCreateGraphicsPipelines as "
         "AssembleGraphicsPipeline arranged them. A validation error at the push means the layout lacks the push-constant "
         "range the builder was given.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = MakeCanvas();
        auto pipeline = Fullscreen().Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        CHECK(pipeline->Handle() != VK_NULL_HANDLE);
        CHECK(pipeline->Layout() != VK_NULL_HANDLE);
        CHECK(pipeline->BindPoint() == VK_PIPELINE_BIND_POINT_GRAPHICS);
        const auto px = Draw(*canvas, *pipeline, [&](VkCommandBuffer cb) { PushColour(cb, *pipeline, 1.f, 0.f, 0.f, 1.f); vkCmdDraw(cb, 3u, 1u, 0u, 0u); });
        CHECK_MESSAGE(std::all_of(px.begin(), px.end(), [](uint32_t v) { return v == Rgba(255, 0, 0); }), "not every pixel is the pushed red; one is " << Hex(px[0]));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A layout of yours is used as it is, and left for you to destroy",
         "One layout shared by many pipelines is made once and outlives them all: a pipeline that destroyed it would "
         "leave every other pipeline, and the code that destroys it later, holding a dead handle.",
         "A different Layout() means Build made a layout of its own; a validation error (or a crash) when the test "
         "destroys its layout means the Pipeline destroyed it first: a layout given with SetLayout gets a deleter with "
         "no device.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = MakeCanvas();
        const VkDevice d = canvas->gpu.device.Handle();
        VkPushConstantRange range{};
        range.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT; range.size = 16u;
        VkPipelineLayoutCreateInfo li{};
        li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO; li.pushConstantRangeCount = 1u; li.pPushConstantRanges = &range;
        VkPipelineLayout mine = VK_NULL_HANDLE;
        REQUIRE(vkCreatePipelineLayout(d, &li, nullptr, &mine) == VK_SUCCESS);
        {
            auto pipeline = GraphicsPipelineBuilder()
                                .AddShader(std::span<const uint32_t>(test21::k_fullscreen_vert), ShaderStage::Vertex)
                                .AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
                                .SetLayout(mine).SetCullMode(CullMode::None)
                                .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(canvas->gpu.device);
            REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
            CHECK_MESSAGE(pipeline->Layout() == mine, "the pipeline's layout is not the one given to SetLayout");
        }                                                                // the Pipeline is destroyed here; the layout must not be
        vkDestroyPipelineLayout(d, mine, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Vertex input reaches the vertex shader",
         "Every mesh drawn from a vertex buffer arrives through vertex bindings and attributes: a wrong stride or format "
         "moves every vertex somewhere else, and the picture is garbage with no error at all.",
         "The corner drawn in the wrong place, or not at all, means the binding's stride or the attribute's format and "
         "offset did not reach VkPipelineVertexInputStateCreateInfo as given.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = MakeCanvas();
        auto pipeline = GraphicsPipelineBuilder()
                            .AddShader(std::span<const uint32_t>(test21::k_position_vert), ShaderStage::Vertex)
                            .AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
                            .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u).SetCullMode(CullMode::None)
                            .AddVertexBinding(0u, 12u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u)
                            .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const Buffer vertices = VertexBuffer(*canvas, {-1.f, -1.f, 0.f, 0.f, -1.f, 0.f, -1.f, 0.f, 0.f});   // the top-left corner only
        const auto px = Draw(*canvas, *pipeline, [&](VkCommandBuffer cb) {
            const VkBuffer vb = vertices.Handle(); const VkDeviceSize zero = 0u;
            vkCmdBindVertexBuffers(cb, 0u, 1u, &vb, &zero);
            PushColour(cb, *pipeline, 0.f, 0.f, 1.f, 1.f);
            vkCmdDraw(cb, 3u, 1u, 0u, 0u);
        });
        CHECK_MESSAGE(At(px, 1, 1) == Rgba(0, 0, 255), "the top-left corner is " << Hex(At(px, 1, 1)) << ", not the triangle's blue");
        CHECK_MESSAGE(At(px, 14, 14) == Rgba(0, 0, 0), "the bottom-right corner is " << Hex(At(px, 14, 14)) << " - the triangle is somewhere it was never placed");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A vertex layout reflected from the shader places every input where it is",
         "Reading the layout from the shader keeps it from drifting away from the shader - the classic bug where the vertex "
         "struct changes and the pipeline description does not.",
         "The corner drawn in the vertex's position values instead of its blue means the second input was read from the wrong "
         "offset: AddVertexLayoutFromReflection puts one binding of the given stride, and each float input right after the one "
         "before - a vec2 is 8 bytes, so the colour starts at 8 - with the format its component count says.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = MakeCanvas();
        auto reflected = ReflectSpirv(std::span<const uint32_t>(test21::k_twoinputs_vert));
        REQUIRE(reflected);
        auto pipeline = GraphicsPipelineBuilder()
                            .AddShader(std::span<const uint32_t>(test21::k_twoinputs_vert), ShaderStage::Vertex)
                            .AddShader(std::span<const uint32_t>(test21::k_colour_frag), ShaderStage::Fragment)
                            .SetCullMode(CullMode::None).AddVertexLayoutFromReflection(*reflected, 0u, 20u)
                            .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        // Interleaved: a vec2 position, then a vec3 colour - pure blue - 20 bytes a vertex. The top-left corner only.
        const Buffer vertices = VertexBuffer(*canvas, {-1.f, -1.f, 0.f, 0.f, 1.f,   0.f, -1.f, 0.f, 0.f, 1.f,   -1.f, 0.f, 0.f, 0.f, 1.f});
        const auto px = Draw(*canvas, *pipeline, [&](VkCommandBuffer cb) {
            const VkBuffer vb = vertices.Handle(); const VkDeviceSize zero = 0u;
            vkCmdBindVertexBuffers(cb, 0u, 1u, &vb, &zero);
            vkCmdDraw(cb, 3u, 1u, 0u, 0u);
        });
        CHECK_MESSAGE(At(px, 1, 1) == Rgba(0, 0, 255), "the corner is " << Hex(At(px, 1, 1)) << ", not the vertices' blue");
        CHECK_MESSAGE(At(px, 14, 14) == Rgba(0, 0, 0), "the far corner is " << Hex(At(px, 14, 14)) << " - the triangle is not where it was placed");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Culling removes exactly the faces it should",
         "Back-face culling skips the faces that point away, about half of a closed mesh - and a front face set the wrong way round makes every mesh "
         "vanish, with nothing wrong anywhere but the picture.",
         "Drawn when it should be culled, or the reverse, means the cull mode or the front face did not reach the "
         "rasterization state - check both, since each alone changes the answer.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = MakeCanvas();
        // Top-left, top-right, bottom-left in framebuffer terms: clockwise on screen, so back-facing when counter-clockwise is front.
        const Buffer vertices = VertexBuffer(*canvas, {-1.f, -1.f, 0.f, 1.f, -1.f, 0.f, -1.f, 1.f, 0.f});
        auto build = [&](FrontFace face) {
            auto p = GraphicsPipelineBuilder()
                         .AddShader(std::span<const uint32_t>(test21::k_position_vert), ShaderStage::Vertex)
                         .AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
                         .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u)
                         .AddVertexBinding(0u, 12u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u)
                         .SetCullMode(CullMode::Back).SetFrontFace(face).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(canvas->gpu.device);
            REQUIRE_MESSAGE(p, "Build failed: " << (p ? "" : p.GetError().Detail()));
            return std::move(p).Value();
        };
        auto drawWith = [&](const Pipeline& p) {
            return Draw(*canvas, p, [&](VkCommandBuffer cb) {
                const VkBuffer vb = vertices.Handle(); const VkDeviceSize zero = 0u;
                vkCmdBindVertexBuffers(cb, 0u, 1u, &vb, &zero);
                PushColour(cb, p, 0.f, 1.f, 0.f, 1.f);
                vkCmdDraw(cb, 3u, 1u, 0u, 0u);
            });
        };
        const Pipeline ccw = build(FrontFace::CounterClockwise), cw = build(FrontFace::Clockwise);
        CHECK_MESSAGE(At(drawWith(ccw), 2, 2) == Rgba(0, 0, 0), "a back face was drawn with back-face culling on");
        CHECK_MESSAGE(At(drawWith(cw), 2, 2) == Rgba(0, 255, 0), "the same triangle, now a front face, was culled");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("The depth test keeps the nearer surface, whatever is drawn last",
         "Without a depth test, whatever is drawn last wins - a wall behind you painted over the floor in front of you.",
         "The far surface winning means the depth test, the depth write or the depth attachment's format did not reach "
         "the pipeline: all three are needed - test to compare, write to remember, the format to match the attachment.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = MakeCanvas(true);
        auto pipeline = GraphicsPipelineBuilder()
                            .AddShader(std::span<const uint32_t>(test21::k_position_vert), ShaderStage::Vertex)
                            .AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
                            .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u).SetCullMode(CullMode::None)
                            .AddVertexBinding(0u, 12u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u)
                            .SetDepthFormat(canvas->depthFormat).SetDepthTest(true, VK_COMPARE_OP_LESS).SetDepthWrite(true)
                            .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        // Two full-screen triangles: the near one (z 0.2) drawn first, the far one (z 0.8) second.
        const Buffer vertices = VertexBuffer(*canvas, {-1.f, -1.f, 0.2f, 3.f, -1.f, 0.2f, -1.f, 3.f, 0.2f,
                                                       -1.f, -1.f, 0.8f, 3.f, -1.f, 0.8f, -1.f, 3.f, 0.8f});
        const auto px = Draw(*canvas, *pipeline, [&](VkCommandBuffer cb) {
            const VkBuffer vb = vertices.Handle(); const VkDeviceSize zero = 0u;
            vkCmdBindVertexBuffers(cb, 0u, 1u, &vb, &zero);
            PushColour(cb, *pipeline, 1.f, 0.f, 0.f, 1.f); vkCmdDraw(cb, 3u, 1u, 0u, 0u);   // near: red
            PushColour(cb, *pipeline, 0.f, 1.f, 0.f, 1.f); vkCmdDraw(cb, 3u, 1u, 3u, 0u);   // far: green, drawn last
        });
        CHECK_MESSAGE(At(px, 8, 8) == Rgba(255, 0, 0), "the far surface, drawn last, covered the near one: " << Hex(At(px, 8, 8)));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A depth-only pipeline writes depth, and a later draw is tested against it",
         "A shadow pass draws depth alone: Build must accept the pipeline, and the depth it writes must be real. Here a "
         "depth-only pass covers the left half at depth 0.2; a colour pass then draws the whole canvas at 0.5 with the "
         "test LESS. Where the first pass wrote, the colour pass loses.",
         "Green on the left means the depth-only pass wrote no depth: its depth format, test or write did not reach "
         "the pipeline. No pixel drawn at all means Build or the second pass failed.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = MakeCanvas(true);
        auto depthOnly = GraphicsPipelineBuilder()
                             .AddShader(std::span<const uint32_t>(test21::k_position_vert), ShaderStage::Vertex)
                             .SetCullMode(CullMode::None)
                             .AddVertexBinding(0u, 12u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u)
                             .SetDepthFormat(canvas->depthFormat).SetDepthTest(true, VK_COMPARE_OP_LESS).SetDepthWrite(true)
                             .Build(canvas->gpu.device);
        REQUIRE_MESSAGE(depthOnly, "Build refused a depth-only pipeline: " << (depthOnly ? "" : depthOnly.GetError().Detail()));
        auto colour = GraphicsPipelineBuilder()
                          .AddShader(std::span<const uint32_t>(test21::k_position_vert), ShaderStage::Vertex)
                          .AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
                          .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u).SetCullMode(CullMode::None)
                          .AddVertexBinding(0u, 12u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u)
                          .SetDepthFormat(canvas->depthFormat).SetDepthTest(true, VK_COMPARE_OP_LESS).SetDepthWrite(false)
                          .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(colour, "Build failed: " << (colour ? "" : colour.GetError().Detail()));
        // The left half at depth 0.2 (two triangles), then one triangle over the whole canvas at 0.5.
        const Buffer vertices = VertexBuffer(*canvas, {-1.f, -1.f, 0.2f, 0.f, -1.f, 0.2f, -1.f, 1.f, 0.2f,
                                                       0.f, -1.f, 0.2f, 0.f, 1.f, 0.2f, -1.f, 1.f, 0.2f,
                                                       -1.f, -1.f, 0.5f, 3.f, -1.f, 0.5f, -1.f, 3.f, 0.5f});
        auto ran = ImmediateSubmit(canvas->gpu.device, *canvas->pool, [&](VkCommandBuffer cb) {
            const VkViewport vp{0.f, 0.f, float(kSide), float(kSide), 0.f, 1.f};
            const VkRect2D sc{{0, 0}, {kSide, kSide}};
            const VkBuffer vb = vertices.Handle(); const VkDeviceSize zero = 0u;
            Transition(cb, canvas->depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
            Transition(cb, canvas->color, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            VkRenderingAttachmentInfo da{};
            da.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; da.imageView = canvas->depthView;
            da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
            da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil = {1.0f, 0u};
            VkRenderingInfo ri{};
            ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, {kSide, kSide}}; ri.layerCount = 1u;
            ri.pDepthAttachment = &da;                                   // the depth pass: no colour attachment at all
            vkCmdBeginRendering(cb, &ri);
            depthOnly->Bind(cb);
            vkCmdSetViewport(cb, 0u, 1u, &vp); vkCmdSetScissor(cb, 0u, 1u, &sc);
            vkCmdBindVertexBuffers(cb, 0u, 1u, &vb, &zero);
            vkCmdDraw(cb, 6u, 1u, 0u, 0u);
            vkCmdEndRendering(cb);
            Transition(cb, canvas->depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
            VkRenderingAttachmentInfo ca{};
            ca.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ca.imageView = canvas->colorView; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ca.clearValue.color = {{0.f, 0.f, 0.f, 1.f}};
            da.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            ri.colorAttachmentCount = 1u; ri.pColorAttachments = &ca;    // the colour pass, testing against that depth
            vkCmdBeginRendering(cb, &ri);
            colour->Bind(cb);
            vkCmdSetViewport(cb, 0u, 1u, &vp); vkCmdSetScissor(cb, 0u, 1u, &sc);
            vkCmdBindVertexBuffers(cb, 0u, 1u, &vb, &zero);
            PushColour(cb, *colour, 0.f, 1.f, 0.f, 1.f);
            vkCmdDraw(cb, 3u, 1u, 6u, 0u);
            vkCmdEndRendering(cb);
            Transition(cb, canvas->color, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            VkBufferImageCopy region{};
            region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            region.imageExtent = {kSide, kSide, 1u};
            vkCmdCopyImageToBuffer(cb, canvas->color, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, canvas->readback->Handle(), 1u, &region);
        });
        REQUIRE_MESSAGE(ran, "not submitted: " << (ran ? "" : ran.GetError().Detail()));
        const auto* raw = static_cast<const uint32_t*>(canvas->readback->MappedData());
        const std::vector<uint32_t> px(raw, raw + kSide * kSide);
        CHECK_MESSAGE(At(px, 2, 8) == Rgba(0, 0, 0), "the left half, behind the depth-only pass's 0.2, was drawn: " << Hex(At(px, 2, 8)));
        CHECK_MESSAGE(At(px, 13, 8) == Rgba(0, 255, 0), "the right half, with no depth written, was not drawn: " << Hex(At(px, 13, 8)));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Blending mixes colours as its mode says",
         "Glass, smoke, UI over the scene: all blending. The mode is a formula; get a factor wrong and the colour is subtly "
         "wrong everywhere, which no error reports.",
         "A result other than half red over half blue means the attachment's blend state is not BlendStateFor(mode): for "
         "alpha blending, source times its alpha plus destination times one minus that alpha.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = MakeCanvas();
        auto alpha = GraphicsPipelineBuilder()
                         .AddShader(std::span<const uint32_t>(test21::k_fullscreen_vert), ShaderStage::Vertex)
                         .AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
                         .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u).SetCullMode(CullMode::None)
                         .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM, BlendMode::AlphaBlend).Build(canvas->gpu.device);
        auto opaque = Fullscreen().Build(canvas->gpu.device);
        REQUIRE((alpha && opaque));
        const VkClearColorValue blue{{0.f, 0.f, 1.f, 1.f}};
        const uint32_t mixed = At(Draw(*canvas, *alpha, [&](VkCommandBuffer cb) { PushColour(cb, *alpha, 1.f, 0.f, 0.f, 0.5f); vkCmdDraw(cb, 3u, 1u, 0u, 0u); }, blue), 8, 8);
        const auto channel = [](uint32_t v, int k) { return int((v >> (8 * k)) & 0xFFu); };
        CHECK_MESSAGE((std::abs(channel(mixed, 0) - 128) <= 1 && channel(mixed, 1) == 0 && std::abs(channel(mixed, 2) - 128) <= 1),
                      "half red over blue gave " << Hex(mixed) << ", not about 0x80 red and 0x80 blue");
        const uint32_t solid = At(Draw(*canvas, *opaque, [&](VkCommandBuffer cb) { PushColour(cb, *opaque, 1.f, 0.f, 0.f, 0.5f); vkCmdDraw(cb, 3u, 1u, 0u, 0u); }, blue), 8, 8);
        CHECK_MESSAGE((channel(solid, 0) == 255 && channel(solid, 2) == 0), "opaque red over blue gave " << Hex(solid) << " - blending is on");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A specialization constant reaches the fragment shader",
         "Lesson 99 builds pipeline variants from one shader this way: the constant is decided when the pipeline is built, "
         "and compiled in as if it had been written into the source.",
         "The shader's default (green 0) means the constants never reached the stage: point its pSpecializationInfo at "
         "Info() of the Specialization given, kept alive until Build returns.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = MakeCanvas();
        Specialization green;
        green.entries = {{0u, 0u, 4u}};
        green.data = {200u};
        auto pipeline = GraphicsPipelineBuilder()
                            .AddShader(std::span<const uint32_t>(test21::k_fullscreen_vert), ShaderStage::Vertex)
                            .AddShader(std::span<const uint32_t>(test21::k_special_frag), ShaderStage::Fragment)
                            .SetSpecialization(ShaderStage::Fragment, green).SetCullMode(CullMode::None)
                            .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const uint32_t v = At(Draw(*canvas, *pipeline, [&](VkCommandBuffer cb) { vkCmdDraw(cb, 3u, 1u, 0u, 0u); }), 8, 8);
        CHECK_MESSAGE(v == Rgba(0, 200, 0), "the pixel is " << Hex(v) << "; the constant says green 200");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Shader modules made from SPIR-V words and from a .spv file both draw",
         "A module is made once and used by many pipelines; files are how shaders arrive from a build step.",
         "A failed Create means vkCreateShaderModule was not given codeSize in BYTES - four times the word count. A failed "
         "FromFile means the file was not read whole, as bytes, into 32-bit words.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = MakeCanvas();
        auto vert = ShaderModule::Create(canvas->gpu.device, std::span<const uint32_t>(test21::k_fullscreen_vert), ShaderStage::Vertex);
        REQUIRE_MESSAGE(vert, "Create failed: " << (vert ? "" : vert.GetError().Detail()));
        const std::filesystem::path file = std::filesystem::temp_directory_path() / "frg_test21_push.frag.spv";
        std::ofstream(file, std::ios::binary).write(reinterpret_cast<const char*>(test21::k_push_frag), sizeof test21::k_push_frag);
        auto frag = ShaderModule::FromFile(canvas->gpu.device, file, ShaderStage::Fragment);
        REQUIRE_MESSAGE(frag, "FromFile failed: " << (frag ? "" : frag.GetError().Detail()));
        auto pipeline = GraphicsPipelineBuilder().AddShader(*vert).AddShader(*frag).AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u)
                            .SetCullMode(CullMode::None).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const uint32_t v = At(Draw(*canvas, *pipeline, [&](VkCommandBuffer cb) { PushColour(cb, *pipeline, 1.f, 1.f, 0.f, 1.f); vkCmdDraw(cb, 3u, 1u, 0u, 0u); }), 8, 8);
        CHECK_MESSAGE(v == Rgba(255, 255, 0), "the pixel is " << Hex(v) << ", not the pushed yellow");
        std::filesystem::remove(file);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Bad SPIR-V, and a pipeline with no vertex stage, are refused before the driver sees them",
         "A driver given invalid SPIR-V may crash rather than refuse; a graphics pipeline without a vertex shader is "
         "invalid Vulkan. Both are cheap to catch first, with a message that says what is wrong.",
         "Accepted anyway means nothing checked: a module must hold at least SPIR-V's 5-word header and begin with its "
         "magic number, 0x07230203; Build runs Validate before creating anything.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = MakeCanvas();
        const uint32_t garbage[] = {0xDEADBEEFu, 0u, 0u, 0u, 0u, 0u};
        CHECK_MESSAGE(!ShaderModule::Create(canvas->gpu.device, std::span<const uint32_t>(garbage), ShaderStage::Vertex),
                      "a module was made from words that are not SPIR-V");
        const uint32_t cut[] = {0x07230203u, 0x00010600u, 0u};                       // the magic number, then too few words for a header
        const auto shortModule = ShaderModule::Create(canvas->gpu.device, std::span<const uint32_t>(cut), ShaderStage::Vertex);
        REQUIRE_MESSAGE(!shortModule, "a module was made from 3 words, fewer than SPIR-V's 5-word header");
        CHECK(shortModule.GetError().Code() == ErrorCode::InvalidSpirv);
        CHECK(shortModule.GetError().Detail().find("3 words") != std::string::npos);
        auto noVertex = GraphicsPipelineBuilder().AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
                            .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(canvas->gpu.device);
        CHECK_MESSAGE(!noVertex, "a graphics pipeline was built with no vertex stage");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A GLSL file is compiled while the program runs, and draws",
         "GLSL compiled while the program runs needs no separate shader build: edit the file, rerun, see the change.",
         "A failed Build means the file was not compiled: AddShader(path) keeps the path, and Build compiles it with the "
         "stage taken from the extension, through LoadShaderCode and CompileGlsl, with the defines AddShader was given "
         "(a file that #errors without GREEN must build). A broken file must be one error, logged once, where it was found.")
{
    FRG_REQUIRE_GPU();
#if !(defined(FRG_HAS_SHADERC) && FRG_HAS_SHADERC)
    MESSAGE("this build has no shaderc, so GLSL cannot be compiled at run time; the SPIR-V tests above still ran");
    return;
#else
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = MakeCanvas();
        const std::filesystem::path dir = std::filesystem::temp_directory_path();
        std::ofstream(dir / "frg_test21.vert") << "#version 450\nvoid main() { vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2); gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0); }\n";
        std::ofstream(dir / "frg_test21.frag") << "#version 450\nlayout(location = 0) out vec4 o;\nvoid main() { o = vec4(0.0, 1.0, 1.0, 1.0); }\n";
        auto pipeline = GraphicsPipelineBuilder().AddShader(dir / "frg_test21.vert").AddShader(dir / "frg_test21.frag").SetCullMode(CullMode::None)
                            .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const uint32_t v = At(Draw(*canvas, *pipeline, [&](VkCommandBuffer cb) { vkCmdDraw(cb, 3u, 1u, 0u, 0u); }), 8, 8);
        CHECK_MESSAGE(v == Rgba(0, 255, 255), "the pixel is " << Hex(v) << ", not the shader's cyan");
        {                                                                // a define given to AddShader reaches the compiler
            std::ofstream(dir / "frg_test21_defined.frag") << "#version 450\n#ifndef GREEN\n#error GREEN must be defined\n#endif\n"
                                                              "layout(location = 0) out vec4 o;\nvoid main() { o = vec4(0.0, GREEN, 0.0, 1.0); }\n";
            auto defined = GraphicsPipelineBuilder().AddShader(dir / "frg_test21.vert")
                               .AddShader(dir / "frg_test21_defined.frag", ShaderStage::Fragment, {{"GREEN", "1.0"}}).SetCullMode(CullMode::None)
                               .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(canvas->gpu.device);
            REQUIRE_MESSAGE(defined, "Build failed: " << (defined ? "" : defined.GetError().Detail()));
            const uint32_t g = At(Draw(*canvas, *defined, [&](VkCommandBuffer cb) { vkCmdDraw(cb, 3u, 1u, 0u, 0u); }), 8, 8);
            CHECK_MESSAGE(g == Rgba(0, 255, 0), "the pixel is " << Hex(g) << ", not the green the define GREEN gives");
            std::filesystem::remove(dir / "frg_test21_defined.frag");
        }
        {
            Quiet q;                                                     // the log, collected: one Error record expected
            std::ofstream(dir / "frg_test21_broken.frag") << "#version 450\nlayout(location = 0) out vec4 o;\nvoid main() { o = missing; }\n";
            auto broken = GraphicsPipelineBuilder().AddShader(dir / "frg_test21.vert").AddShader(dir / "frg_test21_broken.frag")
                              .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(canvas->gpu.device);
            REQUIRE_FALSE(broken);
            CHECK(broken.GetError().Code() == ErrorCode::ShaderCompileFailed);
            const auto records = q.sink->Records();
            const auto errors = std::count_if(records.begin(), records.end(), [](const LogRecord& r) { return r.level == LogLevel::Error; });
            CHECK_MESSAGE(errors == 1, errors << " Error records for one compile error: it was logged where it was found, and again by Build");
            std::filesystem::remove(dir / "frg_test21_broken.frag");
        }
        std::filesystem::remove(dir / "frg_test21.vert"); std::filesystem::remove(dir / "frg_test21.frag");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
#endif
}

// ------------------------------------------------------------------ Step 25: compute

FRG_TEST("A compute pipeline's description and create-info",
         "One shader — a path, code or a module — its entry point, layout pieces, flags and your structures.",
         "SetShader replaces the shader; the create-info points at the entry point in the description.")
{
    VkPipelineRobustnessCreateInfoEXT robust{};  robust.sType = VK_STRUCTURE_TYPE_PIPELINE_ROBUSTNESS_CREATE_INFO_EXT;
    const auto b = ComputePipelineBuilder().SetShader(std::filesystem::path("cull.comp")).SetEntryPoint("cs")
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 16u).AddFlags(VK_PIPELINE_CREATE_DISPATCH_BASE_BIT).AddExtensionStruct(&robust);
    CHECK(b.Desc().shader.stage == ShaderStage::Compute);
    CHECK(b.Desc().shader.file == std::filesystem::path("cull.comp"));
    const auto info = MakeComputePipelineCreateInfo(b.Desc(), FakeModule(5), reinterpret_cast<VkPipelineLayout>(uintptr_t{9}));
    CHECK(info.stage.stage == VK_SHADER_STAGE_COMPUTE_BIT);
    CHECK(info.stage.module == FakeModule(5));
    CHECK(std::string(info.stage.pName) == "cs");
    CHECK(info.flags == VK_PIPELINE_CREATE_DISPATCH_BASE_BIT);
    CHECK(info.pNext == &robust);
}

FRG_TEST("A buffer binds itself as the vertex buffer and the index buffer of a draw",
         "Every draw from a mesh binds its vertices and its indices: the buffer knows its own handle, so the call is "
         "one line, and a buffer made for something else is caught before Vulkan sees it.",
         "BindAsVertexBuffer: vkCmdBindVertexBuffers with one buffer, at the binding and offset given. "
         "BindAsIndexBuffer: vkCmdBindIndexBuffer with the type and offset given.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = MakeCanvas();
        auto pipeline = GraphicsPipelineBuilder()
                            .AddShader(std::span<const uint32_t>(test21::k_position_vert), ShaderStage::Vertex)
                            .AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
                            .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u).SetCullMode(CullMode::None)
                            .AddVertexBinding(0u, 12u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u)
                            .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        // Four corners; the indices draw the top-left triangle only, starting 2 indices in (an offset of 4 bytes).
        const Buffer vertices = VertexBuffer(*canvas, {-1.f, -1.f, 0.f, 0.f, -1.f, 0.f, -1.f, 0.f, 0.f, 1.f, 1.f, 0.f});
        const std::vector<uint16_t> list{3u, 3u, 0u, 1u, 2u, 0u};
        auto indices = BufferBuilder().SetSize(list.size() * 2u).AddUsage(VK_BUFFER_USAGE_INDEX_BUFFER_BIT)
                           .SetMemory(MemoryUsage::HostVisible).Build(canvas->gpu.device, *canvas->allocator);
        REQUIRE(indices);
        REQUIRE(indices->Write(std::as_bytes(std::span(list))));
        const auto px = Draw(*canvas, *pipeline, [&](VkCommandBuffer cb) {
            vertices.BindAsVertexBuffer(cb);
            indices->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT16, 4u);
            PushColour(cb, *pipeline, 0.f, 1.f, 0.f, 1.f);
            vkCmdDrawIndexed(cb, 3u, 1u, 0u, 0, 0u);
        });
        CHECK_MESSAGE(At(px, 1, 1) == Rgba(0, 255, 0), "the top-left corner is " << Hex(At(px, 1, 1)) << ", not the triangle's green");
        CHECK_MESSAGE(At(px, 14, 14) == Rgba(0, 0, 0), "the bottom-right corner is " << Hex(At(px, 14, 14)) << ": the offset into the indices was not used");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Binding a buffer made without that usage is a bug, and records nothing",
         "Vulkan requires VERTEX_BUFFER usage of a vertex buffer and INDEX_BUFFER usage of an index buffer; the buffer "
         "remembers its usage, so the mistake is caught at the line that made it.",
         "Check Usage() first: if the bit is missing, AssertionFailed(\"vertex buffer usage\", ...) or "
         "(\"index buffer usage\", ...), and return before any vkCmd call.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = MakeCanvas();
        auto storage = BufferBuilder().SetSize(64u).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(MemoryUsage::HostVisible)
                           .Build(canvas->gpu.device, *canvas->allocator);
        REQUIRE(storage);
        FRG::Test::ExpectAssertions expect;
        auto ran = ImmediateSubmit(canvas->gpu.device, *canvas->pool, [&](VkCommandBuffer cb) {
            storage->BindAsVertexBuffer(cb);
            storage->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);
        });
        REQUIRE(ran);
        REQUIRE(expect.fired.size() == 2u);
        CHECK(expect.fired[0].condition == "vertex buffer usage");
        CHECK(expect.fired[1].condition == "index buffer usage");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
