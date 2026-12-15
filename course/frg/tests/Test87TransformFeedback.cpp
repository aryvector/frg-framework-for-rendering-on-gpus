/**
 * @file    Test87TransformFeedback.cpp
 * @brief   Lesson 87. What the device supports, how many vertices and bytes a capture writes, the rules of a capture
 *          buffer, the extension's commands, and captures on the GPU: a strip, a buffer too small, a capture resumed
 *          and drawn again by its byte count.
 */
#include "GpuKit.hpp"
#include "Test87Spirv.hpp"
#include "TestSupport.hpp"
#include <Rasterizer/TransformFeedback.hpp>

#include <cstring>
#include <functional>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Rasterizer;

TEST_SUITE("L87")
{

namespace
{
const VkBufferUsageFlags kCapture = VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT;
const VkBufferUsageFlags kCounter = VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_COUNTER_BUFFER_BIT_EXT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;

bool Ends(const std::vector<std::string>& problems, const char* vuid)
{
    for (const std::string& p : problems)
        if (p.find(vuid) != std::string::npos) return true;
    return false;
}

TransformFeedbackSupport Course()   // the course's GPU, as Lesson 87 measured it
{
    TransformFeedbackSupport s;
    s.extension = s.transformFeedback = s.geometryStreams = s.queries = s.draw = true;
    s.maxBuffers = 4u;
    s.maxBufferSize = 0xFFFFFFFFu;
    s.maxBufferDataStride = 512u;
    return s;
}

VkShaderModule Module(VkDevice d, std::span<const uint32_t> words)
{
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = words.size() * 4u;
    ci.pCode = words.data();
    VkShaderModule m = VK_NULL_HANDLE;
    REQUIRE(vkCreateShaderModule(d, &ci, nullptr, &m) == VK_SUCCESS);
    return m;
}

bool CanCapture()
{
    FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
    const TransformFeedbackSupport s = QueryTransformFeedback(gpu.device.PhysicalHandle());
    return s.transformFeedback && s.queries && s.draw && s.maxBuffers >= 1u && s.maxBufferDataStride >= 16u;
}

// A GPU may have one stream (maxTransformFeedbackStreams is 1 without geometryStreams) and one capture binding. Call
// these after CanCapture(): the structure is the extension's. The support does not carry the streams, so Vulkan is asked.
bool HasTwoStreams()
{
    FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
    VkPhysicalDeviceTransformFeedbackPropertiesEXT xfb{};
    xfb.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_PROPERTIES_EXT;
    VkPhysicalDeviceProperties2 props{};
    props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    props.pNext = &xfb;
    vkGetPhysicalDeviceProperties2(gpu.device.PhysicalHandle(), &props);
    return xfb.maxTransformFeedbackStreams >= 2u;
}

bool HasTwoBindings()
{
    FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
    return QueryTransformFeedback(gpu.device.PhysicalHandle()).maxBuffers >= 2u;
}

std::unique_ptr<FRG::Test::Kit> MakeCaptureKit()
{
    static VkPhysicalDeviceTransformFeedbackFeaturesEXT features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT};
    features.transformFeedback = VK_TRUE;
    return FRG::Test::MakeKit([](DeviceBuilder& b) {
        b.AddRequiredExtension(VK_EXT_TRANSFORM_FEEDBACK_EXTENSION_NAME).AddExtensionStruct(&features);
    });
}

/// A pipeline of one vertex shader, the rasterizer discarding everything, for a rendering with no attachments; with
/// @p vertexInput, one vec4 at location 0 from binding 0, 16 bytes a vertex.
struct CapturePipeline
{
    VkDevice device{VK_NULL_HANDLE};
    VkPipelineLayout layout{VK_NULL_HANDLE};
    VkPipeline pipeline{VK_NULL_HANDLE};

    CapturePipeline(VkDevice d, std::span<const uint32_t> vertexShader, VkPrimitiveTopology topology, bool vertexInput)
        : device(d)
    {
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        REQUIRE(vkCreatePipelineLayout(d, &pli, nullptr, &layout) == VK_SUCCESS);
        const VkShaderModule vs = Module(d, vertexShader);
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
        const VkResult made = vkCreateGraphicsPipelines(d, VK_NULL_HANDLE, 1u, &gp, nullptr, &pipeline);
        vkDestroyShaderModule(d, vs, nullptr);
        REQUIRE(made == VK_SUCCESS);
    }
    ~CapturePipeline()
    {
        vkDestroyPipeline(device, pipeline, nullptr);
        vkDestroyPipelineLayout(device, layout, nullptr);
    }
    CapturePipeline(const CapturePipeline&) = delete;
    CapturePipeline& operator=(const CapturePipeline&) = delete;
};

/// A rendering with no attachments, @p pipeline bound, @p body inside.
void Rendering(VkCommandBuffer cmd, const CapturePipeline& pipeline, const std::function<void()>& body)
{
    VkRenderingInfo info{VK_STRUCTURE_TYPE_RENDERING_INFO};
    info.renderArea = {{0, 0}, {16u, 16u}};
    info.layerCount = 1u;
    vkCmdBeginRendering(cmd, &info);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.pipeline);
    body();
    vkCmdEndRendering(cmd);
}

/// A host-visible buffer, every byte 0xFF: a 16-byte slot nothing wrote reads as all ones.
Buffer Filled(FRG::Test::Kit& kit, VkDeviceSize size, VkBufferUsageFlags usage)
{
    Buffer b = FRG::Test::MakeBuffer(kit, size, usage, MemoryUsage::HostVisible);
    std::memset(b.MappedData(), 0xFF, size);
    return b;
}

/// The vertex index captured in each 16-byte slot from byte @p from, until a slot nothing wrote.
std::vector<int> Captured(const Buffer& b, VkDeviceSize size, VkDeviceSize from = 0u)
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

/// Whether @p got, three at a time, holds the triangles of a draw of @p vertexCount vertices of @p topology in order,
/// each as Lesson 22's PrimitiveVertices lists it or turned round in the same winding: which vertex is written first is
/// the implementation's to choose.
bool SameTriangles(const std::vector<int>& got, VkPrimitiveTopology topology, uint32_t vertexCount)
{
    const uint32_t triangles = PrimitiveCount(topology, vertexCount);
    if (got.size() != size_t(triangles) * 3u) return false;
    for (uint32_t t = 0; t < triangles; ++t)
    {
        const std::vector<uint32_t> want = PrimitiveVertices(topology, vertexCount, t);
        bool any = false;
        for (int r = 0; r < 3; ++r)
            any = any || (got[3 * t] == int(want[r]) && got[3 * t + 1] == int(want[(r + 1) % 3]) && got[3 * t + 2] == int(want[(r + 2) % 3]));
        if (!any) return false;
    }
    return true;
}

uint32_t Word(const Buffer& b, VkDeviceSize at)
{
    uint32_t w;
    std::memcpy(&w, static_cast<const uint8_t*>(b.MappedData()) + at, 4u);
    return w;
}
} // namespace

FRG_TEST("The support is what Vulkan reports for it",
         "Lesson 87 measured the course's GPU with both features, 4 buffers, a stride of up to 512, queries and the draw "
         "by byte count; a device without the extension must say so, not report zeros as limits it has.",
         "The extension asked for by name; its feature and property structures in the pNext of "
         "vkGetPhysicalDeviceFeatures2 and vkGetPhysicalDeviceProperties2, only with it.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        const VkPhysicalDevice p = gpu.device.PhysicalHandle();
        uint32_t n = 0u;
        vkEnumerateDeviceExtensionProperties(p, nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> ext(n);
        vkEnumerateDeviceExtensionProperties(p, nullptr, &n, ext.data());
        bool has = false;
        for (const VkExtensionProperties& e : ext) has = has || std::strcmp(e.extensionName, VK_EXT_TRANSFORM_FEEDBACK_EXTENSION_NAME) == 0;
        const TransformFeedbackSupport s = QueryTransformFeedback(p);
        CHECK(s.extension == has);
        if (has)
        {
            VkPhysicalDeviceTransformFeedbackFeaturesEXT f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT};
            VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f};
            vkGetPhysicalDeviceFeatures2(p, &f2);
            VkPhysicalDeviceTransformFeedbackPropertiesEXT q{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_PROPERTIES_EXT};
            VkPhysicalDeviceProperties2 q2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &q};
            vkGetPhysicalDeviceProperties2(p, &q2);
            CHECK(s.transformFeedback == (f.transformFeedback == VK_TRUE));
            CHECK(s.geometryStreams == (f.geometryStreams == VK_TRUE));
            CHECK(s.maxBuffers == q.maxTransformFeedbackBuffers);
            CHECK(s.maxBufferSize == q.maxTransformFeedbackBufferSize);
            CHECK(s.maxBufferDataStride == q.maxTransformFeedbackBufferDataStride);
            CHECK(s.queries == (q.transformFeedbackQueries == VK_TRUE));
            CHECK(s.draw == (q.transformFeedbackDraw == VK_TRUE));
        }
        else
        {
            CHECK_FALSE((s.transformFeedback || s.geometryStreams || s.queries || s.draw));
            CHECK(s.maxBuffers == 0u);
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Strips and fans are captured as the separate primitives they make",
         "Lesson 87 measured a strip of 5 vertices captured as 3 triangles, 9 vertices, a fan of 5 the same, a line "
         "strip of 4 as 3 lines, 6 vertices, and a list of 7 as 2 triangles, the seventh vertex left out.",
         "Vertices per captured primitive 1, 2 or 3; bytes = Lesson 22's PrimitiveCount x those vertices x the stride.")
{
    CHECK(CapturedVerticesPerPrimitive(VK_PRIMITIVE_TOPOLOGY_POINT_LIST) == 1u);
    CHECK(CapturedVerticesPerPrimitive(VK_PRIMITIVE_TOPOLOGY_LINE_LIST) == 2u);
    CHECK(CapturedVerticesPerPrimitive(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP) == 2u);
    CHECK(CapturedVerticesPerPrimitive(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP) == 3u);
    CHECK(CapturedVerticesPerPrimitive(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN) == 3u);
    CHECK(CapturedVerticesPerPrimitive(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST_WITH_ADJACENCY) == 0u);
    CHECK(CapturedVerticesPerPrimitive(VK_PRIMITIVE_TOPOLOGY_PATCH_LIST) == 0u);
    CHECK(CapturedBytes(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 6u, 16u) == 6u * 16u);
    CHECK(CapturedBytes(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 7u, 16u) == 6u * 16u);
    CHECK(CapturedBytes(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 5u, 16u) == 9u * 16u);
    CHECK(CapturedBytes(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN, 5u, 16u) == 9u * 16u);
    CHECK(CapturedBytes(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP, 4u, 16u) == 6u * 16u);
    CHECK(CapturedBytes(VK_PRIMITIVE_TOPOLOGY_POINT_LIST, 3u, 16u) == 3u * 16u);
    CHECK(CapturedBytes(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 2u, 16u) == 0u);   // not one triangle yet
    CHECK(CapturedBytes(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY, 8u, 16u) == 0u);
}

FRG_TEST("A capture's bytes in 64 bits, and how many whole primitives fit",
         "A large capture passes 4 GiB, and Lesson 87 measured three triangles into 100 bytes writing two: a "
         "primitive that does not fit is not written at all.",
         "Primitives x vertices per primitive x stride, in 64 bits from the first product; room / (vertices per "
         "primitive x stride), clamped to the largest uint32_t.")
{
    CHECK(CapturedBytes(VK_PRIMITIVE_TOPOLOGY_POINT_LIST, 0xFFFFFFFFu, 512u) == 0xFFFFFFFFull * 512u);   // past 32 bits
    CHECK(CapturedBytes(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 0xFFFFFFFFu, 16u) == 0xFFFFFFFDull * 3u * 16u);   // x 3 wraps in 32
    CHECK(PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_POINT_LIST, 1ull << 40, 1u) == 0xFFFFFFFFu);   // clamped, not cut to 0
    CHECK(PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 100u, 16u) == 2u);
    CHECK(PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 96u, 16u) == 2u);
    CHECK(PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 47u, 16u) == 0u);
    CHECK(PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP, 100u, 16u) == 3u);
    CHECK(PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 100u, 0u) == 0u);
    CHECK(PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_PATCH_LIST, 100u, 16u) == 0u);
}

FRG_TEST("A draw by byte count draws what the specification's formula gives",
         "Lesson 87 measured 9, 8 and 7 vertices from a counter of 144 with an offset of 0 and a stride of 16, an "
         "offset of 16, and a stride of 20; and an offset of 160, past the counter, where the course's GPU drew 9 and the "
         "formula gives 0.",
         "floor(max(0, counter - counterOffset) / vertexStride): the subtraction checked before it is made; 0 for a "
         "stride of 0.")
{
    CHECK(ByteCountVertices(144u, 0u, 16u) == 9u);
    CHECK(ByteCountVertices(144u, 16u, 16u) == 8u);
    CHECK(ByteCountVertices(144u, 0u, 20u) == 7u);
    CHECK(ByteCountVertices(144u, 144u, 16u) == 0u);
    CHECK(ByteCountVertices(144u, 160u, 16u) == 0u);
    CHECK(ByteCountVertices(144u, 0u, 0u) == 0u);
}

FRG_TEST("A capture buffer bound by the rules has no problem",
         "A check that fires on a correct binding teaches its reader to ignore it.",
         "The binding below the limit, the usage, the offset a multiple of 4 and inside, the size inside from it.")
{
    CHECK(ValidateCaptureBuffer(Course(), 0u, kCapture, 256u, 0u, VK_WHOLE_SIZE).empty());
    CHECK(ValidateCaptureBuffer(Course(), 3u, kCapture, 256u, 252u, 4u).empty());
    CHECK(ValidateCaptureBuffer(Course(), 0u, kCapture, 256u, 100u, 156u).empty());   // exactly to the end
}

FRG_TEST("Each broken rule of a capture buffer is reported with its VUID",
         "Lesson 87 measured layer 1.4.357 reporting each: 02356 for binding 4 of 4, 02360 for the usage, 02359 for an offset "
         "of 2, 02358 for an offset of 256 in 256 bytes, 02363 for a size of 512 and for 200 bytes from offset 100; "
         "this test expects the engine's own 02362 for the size of 512, a VUID the 1.4.357 registry does not have.",
         "One problem a rule, each ending with its VUID; all of them collected; offset + size compared without "
         "wrapping.")
{
    CHECK(Ends(ValidateCaptureBuffer(Course(), 4u, kCapture, 256u, 0u, VK_WHOLE_SIZE), "02356"));
    CHECK(Ends(ValidateCaptureBuffer(Course(), 0u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 256u, 0u, VK_WHOLE_SIZE), "02360"));
    CHECK(Ends(ValidateCaptureBuffer(Course(), 0u, kCapture, 256u, 2u, 128u), "02359"));
    CHECK(Ends(ValidateCaptureBuffer(Course(), 0u, kCapture, 256u, 256u, VK_WHOLE_SIZE), "02358"));
    CHECK(Ends(ValidateCaptureBuffer(Course(), 0u, kCapture, 256u, 0u, 512u), "02362"));
    CHECK(Ends(ValidateCaptureBuffer(Course(), 0u, kCapture, 256u, 100u, 200u), "02363"));
    CHECK(Ends(ValidateCaptureBuffer(Course(), 0u, kCapture, 256u, 8u, 0xFFFFFFFFFFFFFFF8ull), "02362"));
    CHECK_FALSE(Ends(ValidateCaptureBuffer(Course(), 0u, kCapture, 256u, 8u, 0xFFFFFFFFFFFFFFF8ull), "02363"));
    CHECK(Ends(ValidateCaptureBuffer(Course(), 0u, kCapture, 256u, 0xFFFFFFFFFFFFFFF8ull, 16u), "02363"));   // would wrap to 8
    CHECK(ValidateCaptureBuffer(Course(), 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 256u, 258u, VK_WHOLE_SIZE).size() == 4u);
}

FRG_TEST("A device made without the extension has no commands to load",
         "The commands belong to VK_EXT_transform_feedback: a device made without it gives null for every one.",
         "vkGetDeviceProcAddr for each of the six; any null is FeatureUnsupported.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        Result<TransformFeedback> x = TransformFeedback::Load(gpu.device);
        REQUIRE_FALSE(x);
        CHECK(x.GetError().Code() == ErrorCode::FeatureUnsupported);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A strip and a fan are captured as separate triangles, each in its own winding",
         "Lesson 87 measured a strip of 5 captured as 0 1 2, 1 3 2, 2 3 4, and a fan of 5 as 1 2 0, 2 3 0, 3 4 0: "
         "Lesson 22's three triangles each, each in its order. Which vertex is written first is the implementation's "
         "to choose, the winding kept.",
         "Bind the buffer, Begin, the draw, End writing the counter, the barrier; the counter holds the bytes.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanCapture(), "the GPU lacks transform feedback, its queries or its draw");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeCaptureKit();
        Result<TransformFeedback> x = TransformFeedback::Load(kit->gpu.device);
        REQUIRE_MESSAGE(x, (x ? "" : x.GetError().Detail()));
        for (const VkPrimitiveTopology topology : {VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN})
        {
            const bool strip = topology == VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
            const CapturePipeline p(kit->gpu.device.Handle(), test87::k_capture_vert, topology, false);
            Buffer out = Filled(*kit, 256u, kCapture);
            Buffer counter = Filled(*kit, 16u, kCounter);
            FRG::Test::Run(*kit, [&](VkCommandBuffer cmd) {
                Rendering(cmd, p, [&] {
                    x->Bind(cmd, 0u, out.Handle(), 0u);
                    x->Begin(cmd);
                    vkCmdDraw(cmd, 5u, 1u, 0u, 0u);
                    x->End(cmd, counter.Handle(), 0u);
                });
                RecordCaptureBarrier(cmd);
            });
            const std::vector<int> got = Captured(out, 256u);
            CHECK_MESSAGE(SameTriangles(got, topology, 5u), (strip ? "the strip: " : "the fan: ") << "captured " << got.size() << " vertices");
            CHECK(Word(counter, 0u) == CapturedBytes(topology, 5u, 16u));
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A buffer too small keeps whole primitives, and the query counts the rest",
         "Lesson 87 measured three triangles into 100 bytes: two written, 96 bytes, nothing of the third; the query "
         "of stream 0 said 2 written and 3 needed, the query of stream 1 (which a vertex shader never writes) 0 and 0, "
         "and the counter 96.",
         "BeginQuery and EndQuery around the draw, inside the capture, the stream as the query's index; the query's "
         "two values are written and needed.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanCapture(), "the GPU lacks transform feedback, its queries or its draw");
    FRG_REQUIRE_GPU_SUPPORT(HasTwoStreams(), "the GPU has one transform feedback stream, and this test queries stream 1");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeCaptureKit();
        Result<TransformFeedback> x = TransformFeedback::Load(kit->gpu.device);
        REQUIRE_MESSAGE(x, (x ? "" : x.GetError().Detail()));
        const VkDevice d = kit->gpu.device.Handle();
        const CapturePipeline p(d, test87::k_capture_vert, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, false);
        Buffer out = Filled(*kit, 256u, kCapture);
        Buffer counter = Filled(*kit, 16u, kCounter);
        VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        qi.queryType = VK_QUERY_TYPE_TRANSFORM_FEEDBACK_STREAM_EXT;
        qi.queryCount = 2u;
        VkQueryPool pool = VK_NULL_HANDLE;
        REQUIRE(vkCreateQueryPool(d, &qi, nullptr, &pool) == VK_SUCCESS);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cmd) {
            vkCmdResetQueryPool(cmd, pool, 0u, 2u);
            Rendering(cmd, p, [&] {
                x->Bind(cmd, 0u, out.Handle(), 0u, 100u);
                x->Begin(cmd);
                x->BeginQuery(cmd, pool, 0u);
                x->BeginQuery(cmd, pool, 1u, 1u);   // query 1, of stream 1
                vkCmdDraw(cmd, 9u, 1u, 0u, 0u);
                x->EndQuery(cmd, pool, 1u, 1u);
                x->EndQuery(cmd, pool, 0u);
                x->End(cmd, counter.Handle(), 0u);
            });
            RecordCaptureBarrier(cmd);
        });
        uint64_t values[4] = {};   // query 0's two values, then query 1's
        REQUIRE(vkGetQueryPoolResults(d, pool, 0u, 2u, sizeof values, values, 2u * sizeof(uint64_t),
                                      VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT) == VK_SUCCESS);
        const std::vector<int> got = Captured(out, 256u);
        CHECK_MESSAGE(got == std::vector<int>({0, 1, 2, 3, 4, 5}), "captured " << got.size() << " vertices");
        CHECK(PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 100u, 16u) == 2u);
        CHECK(values[0] == 2u);
        CHECK(values[1] == 3u);
        CHECK(values[2] == 0u);   // stream 1: nothing written, nothing needed
        CHECK(values[3] == 0u);
        CHECK(Word(counter, 0u) == 96u);
        vkDestroyQueryPool(d, pool, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A capture resumed from its counter appends, and is drawn again by its byte count",
         "Lesson 87 measured 6 vertices, then 3 more begun from the counter, 0 to 8 in order and a counter of 144; drawn "
         "again by that count, 9 points read them all, with no CPU read. With every offset not 0 (the capture bound "
         "from byte 16, the counter at byte 4, drawn with a counterOffset of 16 and the vertices bound from byte 32), "
         "the counter said 144, counted from the binding's start, and the draw read 8 vertices, 1 to 8.",
         "Begin with the counter at its offset; End writing it there; Bind at the binding and offset given; "
         "RecordCaptureBarrier between a capture and what reads it; DrawByteCount with both offsets.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanCapture(), "the GPU lacks transform feedback, its queries or its draw");
    FRG_REQUIRE_GPU_SUPPORT(HasTwoBindings(), "the GPU has one capture binding, and this test binds a second");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeCaptureKit();
        Result<TransformFeedback> x = TransformFeedback::Load(kit->gpu.device);
        REQUIRE_MESSAGE(x, (x ? "" : x.GetError().Detail()));
        const VkDevice d = kit->gpu.device.Handle();
        const CapturePipeline capture(d, test87::k_capture_vert, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, false);
        const CapturePipeline relay(d, test87::k_relay_vert, VK_PRIMITIVE_TOPOLOGY_POINT_LIST, true);
        Buffer first = Filled(*kit, 256u, kCapture | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        Buffer second = Filled(*kit, 256u, kCapture);
        Buffer counter = Filled(*kit, 16u, kCounter);
        Buffer moved = Filled(*kit, 256u, kCapture | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);   // every offset not 0
        Buffer movedOut = Filled(*kit, 256u, kCapture);
        Buffer spare = Filled(*kit, 256u, kCapture);                                       // bound at binding 1
        Buffer movedCounter = Filled(*kit, 16u, kCounter);
        std::memset(movedCounter.MappedData(), 0, 4u);   // byte 0 holds 0: a counter read from the wrong offset is 0
        FRG::Test::Run(*kit, [&](VkCommandBuffer cmd) {
            Rendering(cmd, capture, [&] {
                x->Bind(cmd, 0u, first.Handle(), 0u);
                x->Begin(cmd);
                vkCmdDraw(cmd, 6u, 1u, 0u, 0u);
                x->End(cmd, counter.Handle(), 0u);
            });
            RecordCaptureBarrier(cmd);
            Rendering(cmd, capture, [&] {
                x->Bind(cmd, 0u, first.Handle(), 0u);
                x->Begin(cmd, counter.Handle(), 0u);
                vkCmdDraw(cmd, 3u, 1u, 6u, 0u);
                x->End(cmd, counter.Handle(), 0u);
            });
            RecordCaptureBarrier(cmd);
            Rendering(cmd, relay, [&] {
                const VkDeviceSize zero = 0u;
                const VkBuffer vertices = first.Handle();
                vkCmdBindVertexBuffers(cmd, 0u, 1u, &vertices, &zero);
                x->Bind(cmd, 0u, second.Handle(), 0u);
                x->Begin(cmd);
                x->DrawByteCount(cmd, counter.Handle(), 0u, 16u);
                x->End(cmd);
            });
            RecordCaptureBarrier(cmd);
            for (uint32_t firstVertex : {0u, 6u})               // the same two captures, from byte 16, the counter at byte 4
            {
                Rendering(cmd, capture, [&] {
                    x->Bind(cmd, 0u, moved.Handle(), 16u, 240u);
                    if (firstVertex == 0u) x->Begin(cmd);
                    else x->Begin(cmd, movedCounter.Handle(), 4u);
                    vkCmdDraw(cmd, firstVertex == 0u ? 6u : 3u, 1u, firstVertex, 0u);
                    x->End(cmd, movedCounter.Handle(), 4u);
                });
                RecordCaptureBarrier(cmd);
            }
            Rendering(cmd, relay, [&] {
                const VkDeviceSize from = 32u;                    // the binding's start, 16, and one vertex more
                const VkBuffer vertices = moved.Handle();
                vkCmdBindVertexBuffers(cmd, 0u, 1u, &vertices, &from);
                x->Bind(cmd, 0u, movedOut.Handle(), 16u);
                x->Bind(cmd, 1u, spare.Handle(), 0u);             // the relay writes binding 0 only
                x->Begin(cmd);
                x->DrawByteCount(cmd, movedCounter.Handle(), 4u, 16u, 16u);
                x->End(cmd);
            });
            RecordCaptureBarrier(cmd);
        });
        const std::vector<int> appended = Captured(first, 256u);
        CHECK_MESSAGE(appended == std::vector<int>({0, 1, 2, 3, 4, 5, 6, 7, 8}), "captured " << appended.size() << " vertices");
        CHECK(Word(counter, 0u) == 144u);
        const std::vector<int> drawn = Captured(second, 256u);
        CHECK_MESSAGE(drawn == std::vector<int>({100, 101, 102, 103, 104, 105, 106, 107, 108}),
                      "the draw by byte count read " << drawn.size() << " vertices");
        CHECK_MESSAGE(Captured(moved, 256u).empty(), "a capture bound from byte 16 wrote before it");
        const std::vector<int> movedAppended = Captured(moved, 256u, 16u);
        CHECK_MESSAGE(movedAppended == std::vector<int>({0, 1, 2, 3, 4, 5, 6, 7, 8}),
                      "every offset not 0: captured " << movedAppended.size() << " vertices from byte 16");
        CHECK(Word(movedCounter, 4u) == 144u);            // counted from the binding's start, not the buffer's
        CHECK(Word(movedCounter, 0u) == 0u);              // nothing written at byte 0
        CHECK_MESSAGE(Captured(movedOut, 256u).empty(), "a capture bound from byte 16 wrote before it");
        const std::vector<int> movedDrawn = Captured(movedOut, 256u, 16u);
        CHECK_MESSAGE(movedDrawn == std::vector<int>({101, 102, 103, 104, 105, 106, 107, 108}),
                      "every offset not 0: the draw by byte count read " << movedDrawn.size() << " vertices");
        CHECK_MESSAGE(Captured(spare, 256u).empty(), "binding 1 was written: the relay writes binding 0 only");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
