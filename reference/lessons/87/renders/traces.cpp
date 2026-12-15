// Lesson 87's traces, each with a check for every state its comments claim (frgtools/traces.py 87 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Rasterizer/TransformFeedback.cpp), which is linked first, so the
// answer's definitions are what runs.
// Steps 9, 12 and 13 run on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357,
// through the engine's own Instance, Device, allocator, buffers and ImmediateSubmit, under FRG's messenger (it returns
// VK_FALSE: a reported call goes on). The two vertex shaders are the tests' own SPIR-V (frg/tests/Test87Spirv.hpp).
#include <Commands/Command.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Rasterizer/TransformFeedback.hpp>
#include <Resources/Buffer.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"
#include "C:/home/you/gpud-course/frg/tests/Test87Spirv.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Commands;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Rasterizer;
using namespace FRG::Resources;

namespace
{
const VkBufferUsageFlags kCapture = VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT;
const VkBufferUsageFlags kCounter = VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_COUNTER_BUFFER_BIT_EXT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;

[[noreturn]] void Stop(const char* what, const std::string& detail)
{
    std::printf("%s: %s\n", what, detail.c_str());
    std::exit(2);
}

// A pipeline of one vertex shader, the rasterizer discarding everything, for a rendering with no attachments; with
// vertexInput, one vec4 at location 0 from binding 0, 16 bytes a vertex (the tests' CapturePipeline).
VkPipeline MakePipeline(VkDevice d, VkPipelineLayout layout, std::span<const uint32_t> words, VkPrimitiveTopology topology,
                        bool vertexInput)
{
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = words.size() * 4u;
    ci.pCode = words.data();
    VkShaderModule vs = VK_NULL_HANDLE;
    if (vkCreateShaderModule(d, &ci, nullptr, &vs) != VK_SUCCESS) Stop("no shader module", "");
    const VkPipelineShaderStageCreateInfo stage{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u,
                                                VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr};
    const VkVertexInputBindingDescription binding{0u, 16u, VK_VERTEX_INPUT_RATE_VERTEX};
    const VkVertexInputAttributeDescription attribute{0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u};
    VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    if (vertexInput)
    {
        vin.vertexBindingDescriptionCount = vin.vertexAttributeDescriptionCount = 1u;
        vin.pVertexBindingDescriptions = &binding;
        vin.pVertexAttributeDescriptions = &attribute;
    }
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = topology;
    const VkViewport vp{0.0f, 0.0f, 16.0f, 16.0f, 0.0f, 1.0f};
    const VkRect2D sc{{0, 0}, {16u, 16u}};
    VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vps.viewportCount = vps.scissorCount = 1u;
    vps.pViewports = &vp;
    vps.pScissors = &sc;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.rasterizerDiscardEnable = VK_TRUE;
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    VkPipelineRenderingCreateInfo ri{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &ri};
    gp.stageCount = 1u;
    gp.pStages = &stage;
    gp.pVertexInputState = &vin;
    gp.pInputAssemblyState = &ia;
    gp.pViewportState = &vps;
    gp.pRasterizationState = &rs;
    gp.pMultisampleState = &ms;
    gp.pColorBlendState = &cb;
    gp.layout = layout;
    VkPipeline p = VK_NULL_HANDLE;
    const VkResult made = vkCreateGraphicsPipelines(d, VK_NULL_HANDLE, 1u, &gp, nullptr, &p);
    vkDestroyShaderModule(d, vs, nullptr);
    if (made != VK_SUCCESS) Stop("no pipeline", "");
    return p;
}

// The course's GPU through the engine: one instance with validation; `device` made with VK_EXT_transform_feedback and
// its transformFeedback feature, with an allocator and a command pool; `plain` made without it. Never destroyed: the
// process ends after the traces.
struct Gpu
{
    Instance instance;
    Device device;
    Device plain;
    std::optional<MemoryAllocator> allocator;
    std::optional<CommandPool> pool;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    VkPipeline list = VK_NULL_HANDLE;    // capture.vert, a triangle list
    VkPipeline relay = VK_NULL_HANDLE;   // relay.vert, points read from binding 0
};
Gpu& G()
{
    static VkPhysicalDeviceTransformFeedbackFeaturesEXT features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT};
    static Gpu* g = [] {
        features.transformFeedback = VK_TRUE;
        auto instance = InstanceBuilder().SetApplicationName("lesson 87 traces").SetValidation(true).Build();
        if (!instance) Stop("no instance", instance.GetError().Detail());
        auto device = DeviceBuilder().SetPresentRequired(false).AddRequiredExtension(VK_EXT_TRANSFORM_FEEDBACK_EXTENSION_NAME)
                          .AddExtensionStruct(&features).Build(*instance);
        if (!device) Stop("no device", device.GetError().Detail());
        auto plain = DeviceBuilder().SetPresentRequired(false).Build(*instance);
        if (!plain) Stop("no plain device", plain.GetError().Detail());
        auto* p = new Gpu{std::move(instance).Value(), std::move(device).Value(), std::move(plain).Value(), {}, {}};
        auto allocator = AllocatorBuilder().Build(p->device);
        if (!allocator) Stop("no allocator", allocator.GetError().Detail());
        p->allocator.emplace(std::move(allocator).Value());
        CommandPoolDesc desc;
        desc.queueFamily = p->device.GraphicsQueue().FamilyIndex();
        auto pool = CommandPool::Create(p->device, desc);
        if (!pool) Stop("no pool", pool.GetError().Detail());
        p->pool.emplace(std::move(pool).Value());
        const VkDevice d = p->device.Handle();
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        if (vkCreatePipelineLayout(d, &pli, nullptr, &p->layout) != VK_SUCCESS) Stop("no layout", "");
        p->list = MakePipeline(d, p->layout, test87::k_capture_vert, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, false);
        p->relay = MakePipeline(d, p->layout, test87::k_relay_vert, VK_PRIMITIVE_TOPOLOGY_POINT_LIST, true);
        return p;
    }();
    return *g;
}

// A host-visible buffer, every byte 0xFF: a 16-byte slot nothing wrote reads as all ones.
Buffer Filled(VkDeviceSize size, VkBufferUsageFlags usage)
{
    auto b = BufferBuilder().SetSize(size).AddUsage(usage).SetMemory(MemoryUsage::HostVisible).Build(G().device, *G().allocator);
    if (!b) Stop("no buffer", b.GetError().Detail());
    std::memset(b->MappedData(), 0xFF, size);
    return std::move(b).Value();
}

// The vertex index captured in each 16-byte slot from byte `from`, until a slot nothing wrote.
std::vector<int> Captured(const Buffer& b, VkDeviceSize size = 256u, VkDeviceSize from = 0u)
{
    std::vector<int> out;
    const auto* bytes = static_cast<const uint8_t*>(b.MappedData());
    for (VkDeviceSize at = from; at + 16u <= size; at += 16u)
    {
        uint32_t word;
        std::memcpy(&word, bytes + at, 4u);
        if (word == 0xFFFFFFFFu) break;
        float index;
        std::memcpy(&index, bytes + at, 4u);
        out.push_back(int(index));
    }
    return out;
}

uint32_t Word(const Buffer& b, VkDeviceSize at)
{
    uint32_t w;
    std::memcpy(&w, static_cast<const uint8_t*>(b.MappedData()) + at, 4u);
    return w;
}

// A rendering with no attachments, the pipeline bound: what every capture here is recorded inside.
void StartRendering(VkCommandBuffer cb, VkPipeline pipeline)
{
    VkRenderingInfo info{VK_STRUCTURE_TYPE_RENDERING_INFO};
    info.renderArea = {{0, 0}, {16u, 16u}};
    info.layerCount = 1u;
    vkCmdBeginRendering(cb, &info);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
}

bool Has(const std::vector<std::string>& problems, const char* vuid)
{
    for (const std::string& p : problems)
        if (p.find(vuid) != std::string::npos) return true;
    return false;
}

// True when the device gives a pointer for each of the extension's six commands.
bool HasSix(VkDevice d)
{
    for (const char* name : {"vkCmdBindTransformFeedbackBuffersEXT", "vkCmdBeginTransformFeedbackEXT",
                             "vkCmdEndTransformFeedbackEXT", "vkCmdBeginQueryIndexedEXT", "vkCmdEndQueryIndexedEXT",
                             "vkCmdDrawIndirectByteCountEXT"})
        if (vkGetDeviceProcAddr(d, name) == nullptr) return false;
    return true;
}

std::vector<int> Range(int from, int to)
{
    std::vector<int> v;
    for (int k = from; k <= to; ++k) v.push_back(k);
    return v;
}

// Step 13's helpers, named on the page in words: Step 12's lines for one capture, and a draw by byte count.
const TransformFeedback* g_x = nullptr;
const Buffer* g_counter = nullptr;
void Capture(VkCommandBuffer cb, const Buffer& into, uint32_t firstVertex, uint32_t count, bool resume)
{
    StartRendering(cb, G().list);
    g_x->Bind(cb, 0u, into.Handle(), 0u);
    if (resume) g_x->Begin(cb, g_counter->Handle(), 0u);
    else g_x->Begin(cb);
    vkCmdDraw(cb, count, 1u, firstVertex, 0u);
    g_x->End(cb, g_counter->Handle(), 0u);
    vkCmdEndRendering(cb);
}
void DrawAgain(VkCommandBuffer cb, const Buffer& from, const Buffer& into)
{
    StartRendering(cb, G().relay);
    const VkDeviceSize zero = 0u;
    const VkBuffer vertices = from.Handle();
    vkCmdBindVertexBuffers(cb, 0u, 1u, &vertices, &zero);
    g_x->Bind(cb, 0u, into.Handle(), 0u);
    g_x->Begin(cb);
    g_x->DrawByteCount(cb, g_counter->Handle(), 0u, 16u);
    g_x->End(cb);
    vkCmdEndRendering(cb);
}
} // namespace

// ---- Part 1: the page's arithmetic on renders/make.out's numbers

TRACE(byhand_part1)
{
    CHECK(100.0 / 16.0 == 6.25);                    // Step 3: 100 bytes, room for 6.25 vertices
    CHECK(2 * 3 * 16 == 96 && 3 * 3 * 16 == 144);   // 2 triangles 96 bytes; a strip of 5, 3 triangles, 144
    CHECK(144 / 20 == 7 && (144 - 16) / 16 == 8 && 144 / 16 == 9);   // Step 4's three draws
    CHECK(32 * 32 == 1024);                          // Step 5's pixels
    CHECK(5 - 2 == 3 && 4 - 1 == 3);                // a strip of 5: 3 triangles; a line strip of 4: 3 lines
}

// ---- Step 9

TRACE(step9)
{
    Device& device = G().device;                                                 //~
    TransformFeedbackSupport s = QueryTransformFeedback(device.PhysicalHandle());
    // s.extension, s.transformFeedback, s.geometryStreams, s.queries, s.draw: all true
    // s.maxBuffers 4, s.maxBufferSize 4294967295, s.maxBufferDataStride 512
    CHECK(s.extension && s.transformFeedback && s.geometryStreams && s.queries && s.draw);
    CHECK(s.maxBuffers == 4u && s.maxBufferSize == 4294967295ull && s.maxBufferDataStride == 512u);
    WRONG("stride_from_size", s.maxBufferDataStride == 4294967295u);
    WRONG("no_stype", !s.transformFeedback && !s.geometryStreams && s.maxBuffers == 4u);
}

// ---- Step 10

TRACE(step10)
{
    uint32_t per = CapturedVerticesPerPrimitive(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP);   // per: 3
    CHECK(per == 3u);
    VkDeviceSize bytes = CapturedBytes(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 5u, 16u);   // bytes: 144: 3 triangles x 3 x 16
    CHECK(bytes == 144u);
    WRONG("draw_vertices", bytes == 80u);
    uint32_t fit = PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 100u, 16u);    // fit: 2: 48 bytes a triangle
    CHECK(fit == 2u);
    WRONG("fit_part", fit == 3u);
    uint32_t drawn = ByteCountVertices(144u, 16u, 16u);                                  // drawn: 8: (144 - 16) / 16
    CHECK(drawn == 8u);
}

TRACE(byhand_step10_table)
{
    CHECK(CapturedBytes(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 7u, 16u) == 96u);
    CHECK(CapturedBytes(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP, 4u, 16u) == 96u);
    WRONG("line_strip_1", CapturedBytes(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP, 4u, 16u) == 48u);
    CHECK(CapturedBytes(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 2u, 16u) == 0u);
    CHECK(CapturedBytes(VK_PRIMITIVE_TOPOLOGY_POINT_LIST, 3u, 16u) == 48u);
    CHECK(CapturedBytes(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY, 8u, 16u) == 0u);
    CHECK(CapturedVerticesPerPrimitive(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST_WITH_ADJACENCY) == 0u);
    CHECK(CapturedVerticesPerPrimitive(VK_PRIMITIVE_TOPOLOGY_PATCH_LIST) == 0u);
    CHECK(PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 47u, 16u) == 0u);
    CHECK(PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 96u, 16u) == 2u);
    CHECK(PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP, 100u, 16u) == 3u && 3 * 2 * 16 == 96);
    CHECK(PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 100u, 0u) == 0u);
    CHECK(PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_PATCH_LIST, 100u, 16u) == 0u);
    CHECK(ByteCountVertices(144u, 160u, 16u) == 0u);
    CHECK(ByteCountVertices(144u, 144u, 16u) == 0u);
    CHECK(ByteCountVertices(144u, 0u, 0u) == 0u);
}

TRACE(byhand_step10)
{
    // Q1: the whole product in 32 bits: 4294967295 points at 512 bytes
    const VkDeviceSize big = CapturedBytes(VK_PRIMITIVE_TOPOLOGY_POINT_LIST, 0xFFFFFFFFu, 512u);
    CHECK(big == 2199023255040ull && big == 0xFFFFFFFFull * 512u);
    WRONG("bytes_32", big == 4294966784ull);
    // Q2: a strip of 4294967295 vertices at 16, the first product (triangles x 3) in 32 bits
    const VkDeviceSize strip = CapturedBytes(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 0xFFFFFFFFu, 16u);
    CHECK(strip == 206158430064ull && strip == 0xFFFFFFFDull * 48u);
    WRONG("first_product_32", strip == 68719476592ull);
    // Q3: 2^40 bytes of points at 1 byte each, the quotient cut to 32 bits
    const uint32_t many = PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_POINT_LIST, 1ull << 40, 1u);
    CHECK(many == 0xFFFFFFFFu);
    WRONG("no_clamp", many == 0u);
    // Q4: no max(0, ...): an offset of 160 in a counter of 144
    const uint32_t past = ByteCountVertices(144u, 160u, 16u);
    CHECK(past == 0u);
    WRONG("no_max", past == 268435455u);
    CHECK(uint32_t(144u - 160u) == 4294967280u && 4294967280u / 16u == 268435455u);
}

// ---- Step 11

TRACE(step11)
{
    TransformFeedbackSupport s = QueryTransformFeedback(G().device.PhysicalHandle());   //~
    std::vector<std::string> fine = ValidateCaptureBuffer(s, 0u, kCapture, 256u, 0u, VK_WHOLE_SIZE);
    // fine: empty: binding 0 of 4, the usage, offset 0, the whole buffer
    CHECK(fine.empty());
    std::vector<std::string> bad = ValidateCaptureBuffer(s, 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 256u, 258u, VK_WHOLE_SIZE);
    // bad: 4 problems, ending 02356 (binding 4 of 4), 02360 (a storage buffer), 02359 (258 is not
    //      a multiple of 4) and 02358 (258 is past 256 bytes)
    CHECK(bad.size() == 4u && Has(bad, "02356") && Has(bad, "02360") && Has(bad, "02359") && Has(bad, "02358"));
    WRONG("first_only", bad.size() == 1u && Has(bad, "02356"));
}

TRACE(byhand_step11_table)
{
    const TransformFeedbackSupport s = QueryTransformFeedback(G().device.PhysicalHandle());
    CHECK(ValidateCaptureBuffer(s, 3u, kCapture, 256u, 252u, 4u).empty());
    CHECK(ValidateCaptureBuffer(s, 0u, kCapture, 256u, 100u, 156u).empty());
    const auto big = ValidateCaptureBuffer(s, 0u, kCapture, 256u, 0u, 512u);
    CHECK(big.size() == 1u && Has(big, "pSizes-02362"));
    WRONG("also_after_02362", big.size() == 2u && Has(big, "02363"));
    const auto run = ValidateCaptureBuffer(s, 0u, kCapture, 256u, 100u, 200u);
    CHECK(run.size() == 1u && Has(run, "pOffsets-02363"));
    const auto huge = ValidateCaptureBuffer(s, 0u, kCapture, 256u, 8u, 0xFFFFFFFFFFFFFFF8ull);
    CHECK(huge.size() == 1u && Has(huge, "02362") && !Has(huge, "02363"));
    const auto wrapsAt = ValidateCaptureBuffer(s, 0u, kCapture, 256u, 0xFFFFFFFFFFFFFFF8ull, 16u);
    CHECK(wrapsAt.size() == 2u && Has(wrapsAt, "02358") && Has(wrapsAt, "02363"));
    WRONG("wraps", wrapsAt.size() == 1u && Has(wrapsAt, "02358") && !Has(wrapsAt, "02363"));
    const auto end = ValidateCaptureBuffer(s, 0u, kCapture, 256u, 256u, VK_WHOLE_SIZE);
    CHECK(end.size() == 1u && Has(end, "02358"));
    WRONG("offset_end_allowed", end.empty());
    CHECK(uint64_t(0xFFFFFFFFFFFFFFF8ull + 16u) == 8u);
    CHECK(uint64_t(8u + 0xFFFFFFFFFFFFFFF8ull) == 0u);   // row 3: offset 8 plus that size would wrap to 0
}

// ---- Step 12

TRACE(step12)
{
    Device& device = G().device;                                                 //~
    Device& plain = G().plain;                                                   //~
    CommandPool& pool = *G().pool;                                               //~
    Buffer out = Filled(256u, kCapture);                                         //~
    Buffer counter = Filled(16u, kCounter);                                      //~
    VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};          //~
    qi.queryType = VK_QUERY_TYPE_TRANSFORM_FEEDBACK_STREAM_EXT;                  //~
    qi.queryCount = 1u;                                                          //~
    VkQueryPool queries = VK_NULL_HANDLE;                                        //~
    const VkResult made = vkCreateQueryPool(device.Handle(), &qi, nullptr, &queries);   //~
    CHECK(made == VK_SUCCESS);
    Result<TransformFeedback> none = TransformFeedback::Load(plain);   // none: FeatureUnsupported
    CHECK(!none && none.GetError().Code() == ErrorCode::FeatureUnsupported);
    WRONG("load_no_check", bool(none));
    Result<TransformFeedback> x = TransformFeedback::Load(device);     // x: a value: the six commands
    CHECK(bool(x) && HasSix(device.Handle()));
    if (!x) return;                                                              //~
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        vkCmdResetQueryPool(cb, queries, 0u, 1u);                                //~
        StartRendering(cb, G().list);                                            //~
        x->Bind(cb, 0u, out.Handle(), 0u, 100u);   // capture binding 0: bytes 0 to 99 of out
        x->Begin(cb);                              // a capture, from the binding's start
        x->BeginQuery(cb, queries, 0u);            // query 0 counts stream 0 from here
        vkCmdDraw(cb, 9u, 1u, 0u, 0u);             // 3 triangles drawn; room for 2
        x->EndQuery(cb, queries, 0u);              // query 0 stops counting
        x->End(cb, counter.Handle(), 0u);          // the capture's byte count, to byte 0 of counter
        vkCmdEndRendering(cb);                                                   //~
        RecordCaptureBarrier(cb);                                                //~
    });   // ran: success. out: vertices 0 to 5; query 0: 2 written, 3 needed; counter: 96
    CHECK(bool(ran));
    uint64_t values[2] = {};                                                     //~
    const VkResult read = vkGetQueryPoolResults(device.Handle(), queries, 0u, 1u, sizeof values, values, sizeof values, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);   //~
    CHECK(read == VK_SUCCESS);
    CHECK(Captured(out) == Range(0, 5) && values[0] == 2u && values[1] == 3u && Word(counter, 0u) == 96u);
    WRONG("size_ignored", Captured(out) == Range(0, 8) && values[0] == 3u && values[1] == 3u);
    vkDestroyQueryPool(device.Handle(), queries, nullptr);                       //~
}

// ---- Step 13

// The state after the first line of Step 13's trace, which the page's run overwrites: the first capture alone.
TRACE(byhand_step13_first)
{
    Device& device = G().device;
    CommandPool& pool = *G().pool;
    Result<TransformFeedback> x = TransformFeedback::Load(device);
    CHECK(bool(x));
    if (!x) return;
    Buffer first = Filled(256u, kCapture | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    Buffer counter = Filled(16u, kCounter);
    g_x = &*x;
    g_counter = &counter;
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        Capture(cb, first, 0u, 6u, false);   // vertices 0 to 5 into first; counter: 96
        RecordCaptureBarrier(cb);
    });
    CHECK(bool(ran));
    CHECK(Captured(first) == Range(0, 5) && Word(counter, 0u) == 96u);
}

TRACE(step13)
{
    Device& device = G().device;                                                 //~
    CommandPool& pool = *G().pool;                                               //~
    Result<TransformFeedback> x = TransformFeedback::Load(device);               //~
    CHECK(bool(x));
    if (!x) return;                                                              //~
    Buffer first = Filled(256u, kCapture | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);   //~
    Buffer second = Filled(256u, kCapture);                                      //~
    Buffer counter = Filled(16u, kCounter);                                      //~
    g_x = &*x;                                                                   //~
    g_counter = &counter;                                                        //~
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        Capture(cb, first, 0u, 6u, false);   // vertices 0 to 5 into first; counter: 96
        RecordCaptureBarrier(cb);            // the counter's write, before a resume reads it
        Capture(cb, first, 6u, 3u, true);    // from the counter: vertices 6 to 8 after them; counter: 144
        RecordCaptureBarrier(cb);            // first's vertices and the counter, before the draw reads them
        DrawAgain(cb, first, second);        // 144 / 16 = 9 points, each read from first, plus 100
        RecordCaptureBarrier(cb);            // second and the counter, before the CPU reads them
    });   // ran: success. first: 0 to 8; counter: 144; second: 100 to 108
    CHECK(bool(ran));
    CHECK(Captured(first) == Range(0, 8) && Word(counter, 0u) == 144u && Captured(second) == Range(100, 108));
    WRONG("never_resumes", Captured(first) == std::vector<int>({6, 7, 8, 3, 4, 5}) && Word(counter, 0u) == 48u);
}
