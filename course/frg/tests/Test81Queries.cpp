/**
 * @file    Test81Queries.cpp
 * @brief   Lesson 81. The statistics' order and names, pools of occlusion and statistics queries, their results on the
 *          GPU, and occlusion culling's decision.
 */
#include "GpuKit.hpp"
#include "Test81Spirv.hpp"
#include "TestSupport.hpp"
#include <Profiling/Queries.hpp>
#include <Resources/Image.hpp>
#include <Sync/Sync.hpp>

#include <chrono>
#include <cstring>
#include <future>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <thread>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Profiling;
using namespace FRG::Resources;

TEST_SUITE("L81")
{

namespace
{
const VkQueryPipelineStatisticFlags kDraw =
    VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT | VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT |
    VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT | VK_QUERY_PIPELINE_STATISTIC_CLIPPING_INVOCATIONS_BIT |
    VK_QUERY_PIPELINE_STATISTIC_CLIPPING_PRIMITIVES_BIT | VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT;

bool HasQueryFeatures()
{
    FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
    VkPhysicalDeviceFeatures f;
    vkGetPhysicalDeviceFeatures(gpu.device.PhysicalHandle(), &f);
    return f.pipelineStatisticsQuery && f.occlusionQueryPrecise;
}

/// @p synchronizationValidation: the layer checks every barrier too (the copy's test).
std::unique_ptr<FRG::Test::Kit> MakeQueryKit(bool synchronizationValidation = false)
{
    static VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    features.features.pipelineStatisticsQuery = VK_TRUE;
    features.features.occlusionQueryPrecise = VK_TRUE;
    return FRG::Test::MakeKit([](DeviceBuilder& b) { b.AddExtensionStruct(&features); }, false, synchronizationValidation);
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

/// A 64 x 64 colour and depth target, cleared to depth 1 and tested LESS, and a pipeline that draws a rectangle.
struct Target
{
    VkDevice d;
    VkImage images[2]{};
    VkDeviceMemory memory[2]{};
    VkImageView views[2]{};
    VkPipelineLayout layout{VK_NULL_HANDLE};
    VkPipeline pipeline{VK_NULL_HANDLE};

    explicit Target(FRG::Test::Kit& kit) : d(kit.gpu.device.Handle())
    {
        const VkFormat formats[2] = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_D32_SFLOAT};
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(kit.gpu.device.PhysicalHandle(), &mp);
        for (int k = 0; k < 2; ++k)
        {
            VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
            ii.imageType = VK_IMAGE_TYPE_2D;
            ii.format = formats[k];
            ii.extent = {64u, 64u, 1u};
            ii.mipLevels = ii.arrayLayers = 1u;
            ii.samples = VK_SAMPLE_COUNT_1_BIT;
            ii.usage = k == 0 ? VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT : VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
            REQUIRE(vkCreateImage(d, &ii, nullptr, &images[k]) == VK_SUCCESS);
            VkMemoryRequirements r;
            vkGetImageMemoryRequirements(d, images[k], &r);
            uint32_t type = 0u;
            while (type < mp.memoryTypeCount && !((r.memoryTypeBits >> type) & 1u)) ++type;
            VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
            ai.allocationSize = r.size;
            ai.memoryTypeIndex = type;
            REQUIRE(vkAllocateMemory(d, &ai, nullptr, &memory[k]) == VK_SUCCESS);
            REQUIRE(vkBindImageMemory(d, images[k], memory[k], 0u) == VK_SUCCESS);
            VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
            vi.image = images[k];
            vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
            vi.format = formats[k];
            vi.subresourceRange = {k == 0 ? VkImageAspectFlags(VK_IMAGE_ASPECT_COLOR_BIT) : VkImageAspectFlags(VK_IMAGE_ASPECT_DEPTH_BIT), 0u, 1u, 0u, 1u};
            REQUIRE(vkCreateImageView(d, &vi, nullptr, &views[k]) == VK_SUCCESS);
        }
        const VkPushConstantRange range{VK_SHADER_STAGE_VERTEX_BIT, 0u, 20u};
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.pushConstantRangeCount = 1u;
        pli.pPushConstantRanges = &range;
        REQUIRE(vkCreatePipelineLayout(d, &pli, nullptr, &layout) == VK_SUCCESS);
        const VkShaderModule vs = Module(d, test81::k_rect_vert), fs = Module(d, test81::k_flat_frag);
        const VkPipelineShaderStageCreateInfo stages[2] = {
            {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr},
            {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr}};
        VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
        ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        const VkViewport vp{0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 1.0f};
        const VkRect2D sc{{0, 0}, {64u, 64u}};
        VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        vps.viewportCount = vps.scissorCount = 1u;
        vps.pViewports = &vp;
        vps.pScissors = &sc;
        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        rs.polygonMode = VK_POLYGON_MODE_FILL;
        rs.cullMode = VK_CULL_MODE_NONE;
        rs.lineWidth = 1.0f;
        VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        ds.depthTestEnable = ds.depthWriteEnable = VK_TRUE;
        ds.depthCompareOp = VK_COMPARE_OP_LESS;
        VkPipelineColorBlendAttachmentState cba{};
        cba.colorWriteMask = 0xFu;
        VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        cb.attachmentCount = 1u;
        cb.pAttachments = &cba;
        VkPipelineRenderingCreateInfo ri{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
        ri.colorAttachmentCount = 1u;
        ri.pColorAttachmentFormats = &formats[0];
        ri.depthAttachmentFormat = formats[1];
        VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &ri};
        gp.stageCount = 2u;
        gp.pStages = stages;
        gp.pVertexInputState = &vin;
        gp.pInputAssemblyState = &ia;
        gp.pViewportState = &vps;
        gp.pRasterizationState = &rs;
        gp.pMultisampleState = &ms;
        gp.pDepthStencilState = &ds;
        gp.pColorBlendState = &cb;
        gp.layout = layout;
        const VkResult made = vkCreateGraphicsPipelines(d, VK_NULL_HANDLE, 1u, &gp, nullptr, &pipeline);
        vkDestroyShaderModule(d, vs, nullptr);
        vkDestroyShaderModule(d, fs, nullptr);
        REQUIRE(made == VK_SUCCESS);
    }
    ~Target()
    {
        vkDeviceWaitIdle(d);
        vkDestroyPipeline(d, pipeline, nullptr);
        vkDestroyPipelineLayout(d, layout, nullptr);
        for (int k = 0; k < 2; ++k)
        {
            vkDestroyImageView(d, views[k], nullptr);
            vkDestroyImage(d, images[k], nullptr);
            vkFreeMemory(d, memory[k], nullptr);
        }
    }
    /// The targets made ready and rendering begun, cleared; the pipeline bound.
    void BeginRendering(VkCommandBuffer cb) const
    {
        VkImageMemoryBarrier2 b[2]{};
        for (int k = 0; k < 2; ++k)
        {
            b[k].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
            b[k].dstStageMask = k == 0 ? VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT
                                       : VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
            b[k].dstAccessMask = k == 0 ? VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT
                                        : VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
            b[k].oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
            b[k].newLayout = k == 0 ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
            b[k].srcQueueFamilyIndex = b[k].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            b[k].image = images[k];
            b[k].subresourceRange = {k == 0 ? VkImageAspectFlags(VK_IMAGE_ASPECT_COLOR_BIT) : VkImageAspectFlags(VK_IMAGE_ASPECT_DEPTH_BIT), 0u, 1u, 0u, 1u};
        }
        VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dep.imageMemoryBarrierCount = 2u;
        dep.pImageMemoryBarriers = b;
        vkCmdPipelineBarrier2(cb, &dep);
        VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        ca.imageView = views[0];
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingAttachmentInfo da{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        da.imageView = views[1];
        da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        da.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        da.clearValue.depthStencil = {1.0f, 0u};
        VkRenderingInfo info{VK_STRUCTURE_TYPE_RENDERING_INFO};
        info.renderArea = {{0, 0}, {64u, 64u}};
        info.layerCount = 1u;
        info.colorAttachmentCount = 1u;
        info.pColorAttachments = &ca;
        info.pDepthAttachment = &da;
        vkCmdBeginRendering(cb, &info);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    }
    void Rect(VkCommandBuffer cb, float x0, float y0, float x1, float y1, float z) const
    {
        const float pc[5] = {x0, y0, x1, y1, z};
        vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(pc), pc);
        vkCmdDraw(cb, 6u, 1u, 0u, 0u);
    }
};
} // namespace

FRG_TEST("A statistics query writes one value a statistic asked for",
         "Lesson 81 asked for seven statistics and read seven values a query; a read sized for any other number reads "
         "another query's values as this one's.",
         "The bits set in the flags: std::popcount.")
{
    CHECK(StatisticsCount(0u) == 0u);
    CHECK(StatisticsCount(kDraw) == 6u);
    CHECK(StatisticsCount(VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT) == 1u);
}

FRG_TEST("A statistic's value comes after the values of the bits below it",
         "The values are written in the order of their bits: in Lesson 81's dispatch, asked for vertex and compute "
         "invocations, the vertex shader's 0 came first and the compute shader's 512 second.",
         "The bits of the flags below the statistic's, counted; nullopt when the flags do not ask for it.")
{
    CHECK(StatisticIndex(kDraw, VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT) == 0u);
    CHECK(StatisticIndex(kDraw, VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT) == 5u);
    const VkQueryPipelineStatisticFlags two =
        VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT | VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT;
    CHECK(StatisticIndex(two, VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT) == 1u);
    CHECK_FALSE(StatisticIndex(two, VK_QUERY_PIPELINE_STATISTIC_CLIPPING_PRIMITIVES_BIT).has_value());
}

FRG_TEST("Each statistic has its name",
         "A profiler shows a statistic by name; a name for the wrong bit puts one stage's work under another's.",
         "One name for each of Vulkan 1.0's eleven statistics; \"unknown\" otherwise.")
{
    const struct { VkQueryPipelineStatisticFlagBits bit; const char* name; } names[11] = {
        {VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT, "input assembly vertices"},
        {VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT, "input assembly primitives"},
        {VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT, "vertex shader invocations"},
        {VK_QUERY_PIPELINE_STATISTIC_GEOMETRY_SHADER_INVOCATIONS_BIT, "geometry shader invocations"},
        {VK_QUERY_PIPELINE_STATISTIC_GEOMETRY_SHADER_PRIMITIVES_BIT, "geometry shader primitives"},
        {VK_QUERY_PIPELINE_STATISTIC_CLIPPING_INVOCATIONS_BIT, "clipping invocations"},
        {VK_QUERY_PIPELINE_STATISTIC_CLIPPING_PRIMITIVES_BIT, "clipping primitives"},
        {VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT, "fragment shader invocations"},
        {VK_QUERY_PIPELINE_STATISTIC_TESSELLATION_CONTROL_SHADER_PATCHES_BIT, "tessellation control shader patches"},
        {VK_QUERY_PIPELINE_STATISTIC_TESSELLATION_EVALUATION_SHADER_INVOCATIONS_BIT, "tessellation evaluation shader invocations"},
        {VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT, "compute shader invocations"}};
    for (const auto& n : names)
        CHECK_MESSAGE(std::string(StatisticName(n.bit)) == n.name, "bit 0x" << std::hex << unsigned(n.bit) << std::dec << ": \""
                                                                      << StatisticName(n.bit) << "\", not \"" << n.name << "\"");
    CHECK(std::string(StatisticName(VkQueryPipelineStatisticFlagBits(1u << 30))) == "unknown");
}

FRG_TEST("Occlusion visibility: an answer of 0 hides, no answer shows",
         "Culling draws last frame's results: an object whose query has not come back must be drawn, or it would vanish "
         "for a frame; one whose draw passed no sample is hidden.",
         "nullopt: visible; otherwise the samples at least the threshold.")
{
    CHECK(IsVisible(std::nullopt));
    CHECK_FALSE(IsVisible(uint64_t(0u)));
    CHECK(IsVisible(uint64_t(1u)));
    CHECK_FALSE(IsVisible(uint64_t(15u), 16u));
    CHECK(IsVisible(uint64_t(16u), 16u));
}

FRG_TEST("Pools are made with what a query of each kind writes",
         "An occlusion query writes one value, a statistics query one a statistic; a pool of nothing, or a statistics "
         "query of no statistics, is a mistake, refused before Vulkan sees it.",
         "CreateOcclusion: 1 a query. CreateStatistics: StatisticsCount; 0 queries or 0 statistics, InvalidArgument; the "
         "GPU without pipelineStatisticsQuery, FeatureUnsupported.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(HasQueryFeatures(), "the GPU lacks pipelineStatisticsQuery or occlusionQueryPrecise");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeQueryKit();
        Result<QueryPool> o = QueryPool::CreateOcclusion(kit->gpu.device, 4u);
        REQUIRE_MESSAGE(o, (o ? "" : o.GetError().Detail()));
        CHECK(o->Count() == 4u);
        CHECK(o->ValuesPerQuery() == 1u);
        CHECK(o->Handle() != VK_NULL_HANDLE);
        Result<QueryPool> s = QueryPool::CreateStatistics(kit->gpu.device, 2u, kDraw);
        REQUIRE_MESSAGE(s, (s ? "" : s.GetError().Detail()));
        CHECK(s->ValuesPerQuery() == 6u);
        CHECK(s->Count() == 2u);
        CHECK(QueryPool::CreateOcclusion(kit->gpu.device, 0u).GetError().Code() == ErrorCode::InvalidArgument);
        CHECK(QueryPool::CreateStatistics(kit->gpu.device, 2u, 0u).GetError().Code() == ErrorCode::InvalidArgument);
        CHECK(QueryPool::CreateStatistics(kit->gpu.device, 0u, kDraw).GetError().Code() == ErrorCode::InvalidArgument);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("An occlusion query counts the samples that passed",
         "Lesson 81 measured a 32 x 32 square: 1024 in front, 0 behind it, 512 half behind; a square off the target, 0. "
         "That is what occlusion culling decides with.",
         "Reset; Begin and End around each draw; Read: one value a query, 64 bits, with availability.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(HasQueryFeatures(), "the GPU lacks pipelineStatisticsQuery or occlusionQueryPrecise");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeQueryKit();
        Target target(*kit);
        Result<QueryPool> pool = QueryPool::CreateOcclusion(kit->gpu.device, 4u);
        REQUIRE_MESSAGE(pool, (pool ? "" : pool.GetError().Detail()));
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            pool->Reset(cb);
            target.BeginRendering(cb);
            const float rects[4][5] = {{0, 0, 32, 32, 0.5f}, {0, 0, 32, 32, 0.7f}, {16, 0, 48, 32, 0.6f}, {80, 80, 112, 112, 0.1f}};
            for (uint32_t q = 0; q < 4u; ++q)
            {
                pool->Begin(cb, q, q == 2u);   // the third precise
                target.Rect(cb, rects[q][0], rects[q][1], rects[q][2], rects[q][3], rects[q][4]);
                pool->End(cb, q);
            }
            vkCmdEndRendering(cb);
        });
        Result<std::vector<std::optional<std::vector<uint64_t>>>> r = pool->Read();
        REQUIRE_MESSAGE(r, (r ? "" : r.GetError().Detail()));
        REQUIRE(r->size() == 4u);
        const uint64_t want[4] = {1024u, 0u, 512u, 0u};
        for (uint32_t q = 0; q < 4u; ++q)
        {
            REQUIRE((*r)[q].has_value());
            REQUIRE((*r)[q]->size() == 1u);
            CHECK_MESSAGE((*(*r)[q])[0] == want[q], "query " << q << ": " << (*(*r)[q])[0] << " samples");
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A statistics query counts each stage's work, in the order of the bits",
         "Lesson 81 measured a square of two triangles: 6 vertices, 2 primitives, 6 vertex shader invocations, 2 primitives "
         "into clipping and 2 out of it (nothing was cut), and 1024 fragment shader invocations in front, 0 behind.",
         "Begin and End around each draw; Read: ValuesPerQuery values a query.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(HasQueryFeatures(), "the GPU lacks pipelineStatisticsQuery or occlusionQueryPrecise");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeQueryKit();
        Target target(*kit);
        Result<QueryPool> pool = QueryPool::CreateStatistics(kit->gpu.device, 2u, kDraw);
        REQUIRE_MESSAGE(pool, (pool ? "" : pool.GetError().Detail()));
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            pool->Reset(cb);
            target.BeginRendering(cb);
            pool->Begin(cb, 0u);
            target.Rect(cb, 0, 0, 32, 32, 0.5f);
            pool->End(cb, 0u);
            pool->Begin(cb, 1u);
            target.Rect(cb, 0, 0, 32, 32, 0.7f);
            pool->End(cb, 1u);
            vkCmdEndRendering(cb);
        });
        Result<std::vector<std::optional<std::vector<uint64_t>>>> r = pool->Read();
        REQUIRE_MESSAGE(r, (r ? "" : r.GetError().Detail()));
        REQUIRE((*r)[0].has_value());
        REQUIRE((*r)[1].has_value());
        const std::vector<uint64_t>& front = *(*r)[0];
        const std::vector<uint64_t>& behind = *(*r)[1];
        REQUIRE(front.size() == 6u);
        CHECK(front[*StatisticIndex(kDraw, VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT)] == 6u);
        CHECK(front[*StatisticIndex(kDraw, VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT)] == 2u);
        CHECK(front[*StatisticIndex(kDraw, VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT)] >= 4u);
        CHECK(front[*StatisticIndex(kDraw, VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT)] == 1024u);
        CHECK(behind[*StatisticIndex(kDraw, VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT)] == 0u);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A query never begun reads as nothing, and the read does not wait for it",
         "Culling reads last frame's queries without waiting; a query that has no answer yet must say so, not stop the "
         "frame or give a stale count.",
         "WITH_AVAILABILITY, no WAIT; an unavailable query is nullopt.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(HasQueryFeatures(), "the GPU lacks pipelineStatisticsQuery or occlusionQueryPrecise");
    const FRG::Test::ValidationWatch watch;
    {
        // The kit and the pool are shared with the thread that reads, so they stay alive even if the read never returns.
        struct Shared
        {
            std::unique_ptr<FRG::Test::Kit> kit;
            std::optional<QueryPool> pool;   // after the kit: destroyed before it
        };
        auto shared = std::make_shared<Shared>();
        shared->kit = MakeQueryKit();
        FRG::Test::Kit& kit = *shared->kit;
        {
            Target target(kit);
            Result<QueryPool> made = QueryPool::CreateOcclusion(kit.gpu.device, 2u);
            REQUIRE_MESSAGE(made, (made ? "" : made.GetError().Detail()));
            shared->pool.emplace(std::move(made).Value());
            const QueryPool& pool = *shared->pool;
            FRG::Test::Run(kit, [&](VkCommandBuffer cb) {
                pool.Reset(cb);
                target.BeginRendering(cb);
                pool.Begin(cb, 0u);
                target.Rect(cb, 0, 0, 8, 8, 0.5f);
                pool.End(cb, 0u);   // query 1 is never begun
                vkCmdEndRendering(cb);
            });
        }
        // A Read with VK_QUERY_RESULT_WAIT_BIT waits for query 1, which never becomes available. The course's GPU returned
        // anyway; a GPU that keeps the promise to wait would wait forever. So the read runs on a thread of its own: a read
        // that has not returned after 10 seconds fails this test, instead of stopping every test after it.
        using Answer = Result<std::vector<std::optional<std::vector<uint64_t>>>>;
        struct Reply
        {
            Answer answer;
            uint64_t layerErrors;   // the validation layer's errors on the reading thread
        };
        auto done = std::make_shared<std::promise<Reply>>();
        std::future<Reply> reply = done->get_future();
        std::thread([shared, done]() mutable {
            const uint64_t before = ValidationErrorsOnThisThread();
            Answer answer = shared->pool->Read();
            const uint64_t errors = ValidationErrorsOnThisThread() - before;
            shared.reset();   // the test's own reference still holds them; it destroys them on its thread
            done->set_value(Reply{std::move(answer), errors});
        }).detach();
        REQUIRE_MESSAGE(reply.wait_for(std::chrono::seconds(10)) == std::future_status::ready,
                        "Read had not returned after 10 seconds: it waits for a query that is never begun "
                        "(VK_QUERY_RESULT_WAIT_BIT)");
        Reply got = reply.get();
        CHECK_MESSAGE(got.layerErrors == 0u, "the validation layer reported " << got.layerErrors << " errors during Read");
        const Answer& r = got.answer;
        REQUIRE_MESSAGE(r, (r ? "" : r.GetError().Detail()));
        REQUIRE((*r)[0].has_value());
        CHECK((*(*r)[0])[0] == 64u);
        CHECK_FALSE((*r)[1].has_value());
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Compute work is counted too",
         "Lesson 81 measured 8 groups of 64: 512 compute shader invocations, and 0 vertex shader invocations.",
         "A statistics query around a dispatch, outside any rendering.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(HasQueryFeatures(), "the GPU lacks pipelineStatisticsQuery or occlusionQueryPrecise");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeQueryKit();
        const VkDevice d = kit->gpu.device.Handle();
        const VkQueryPipelineStatisticFlags two =
            VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT | VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT;
        Result<QueryPool> pool = QueryPool::CreateStatistics(kit->gpu.device, 1u, two);
        REQUIRE_MESSAGE(pool, (pool ? "" : pool.GetError().Detail()));
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        VkPipelineLayout layout = VK_NULL_HANDLE;
        REQUIRE(vkCreatePipelineLayout(d, &pli, nullptr, &layout) == VK_SUCCESS);
        const VkShaderModule m = Module(d, test81::k_empty_comp);
        VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, m, "main", nullptr};
        cpi.layout = layout;
        VkPipeline pipeline = VK_NULL_HANDLE;
        REQUIRE(vkCreateComputePipelines(d, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipeline) == VK_SUCCESS);
        vkDestroyShaderModule(d, m, nullptr);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            pool->Reset(cb);
            pool->Begin(cb, 0u);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
            vkCmdDispatch(cb, 8u, 1u, 1u);
            pool->End(cb, 0u);
        });
        Result<std::vector<std::optional<std::vector<uint64_t>>>> r = pool->Read();
        REQUIRE_MESSAGE(r, (r ? "" : r.GetError().Detail()));
        REQUIRE((*r)[0].has_value());
        CHECK((*(*r)[0])[0] == 0u);
        CHECK((*(*r)[0])[1] == 512u);
        vkDestroyPipeline(d, pipeline, nullptr);
        vkDestroyPipelineLayout(d, layout, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Reset makes every query unavailable again",
         "A query must be reset before it is begun again; after the reset its old count is gone, not stale.",
         "vkCmdResetQueryPool of every query of the pool.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(HasQueryFeatures(), "the GPU lacks pipelineStatisticsQuery or occlusionQueryPrecise");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeQueryKit();
        Target target(*kit);
        Result<QueryPool> pool = QueryPool::CreateOcclusion(kit->gpu.device, 3u);
        REQUIRE_MESSAGE(pool, (pool ? "" : pool.GetError().Detail()));
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            pool->Reset(cb);
            target.BeginRendering(cb);
            for (uint32_t q = 0; q < 3u; ++q)
            {
                pool->Begin(cb, q);
                target.Rect(cb, float(8u * q), 0, float(8u * q + 8u), 8, 0.5f);
                pool->End(cb, q);
            }
            vkCmdEndRendering(cb);
        });
        Result<std::vector<std::optional<std::vector<uint64_t>>>> before = pool->Read();
        REQUIRE(before);
        CHECK((*before)[2].has_value());
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) { pool->Reset(cb); });
        Result<std::vector<std::optional<std::vector<uint64_t>>>> after = pool->Read();
        REQUIRE(after);
        for (uint32_t q = 0; q < 3u; ++q) CHECK_FALSE((*after)[q].has_value());
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Begin and End refuse a query past the last, and PRECISE on a statistics query",
         "A query past the pool's last is a bug in the program; so is PRECISE on a statistics query, which Vulkan forbids "
         "(VUID-vkCmdBeginQuery-queryType-00800). Each is reported where it is made, and Vulkan never sees it.",
         "Begin and End: past the last, FRG_ASSERT and return before recording anything. Begin with precise on a "
         "statistics pool: FRG_ASSERT, then begin the query without the flag.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(HasQueryFeatures(), "the GPU lacks pipelineStatisticsQuery or occlusionQueryPrecise");
    const FRG::Test::ValidationWatch watch;
    FRG::Test::ExpectAssertions expect;   // each failed assert is counted here instead of ending the run
    {
        auto kit = MakeQueryKit();
        const VkDevice d = kit->gpu.device.Handle();
        Result<QueryPool> occlusion = QueryPool::CreateOcclusion(kit->gpu.device, 2u);
        REQUIRE_MESSAGE(occlusion, (occlusion ? "" : occlusion.GetError().Detail()));
        Result<QueryPool> statistics = QueryPool::CreateStatistics(kit->gpu.device, 1u, kDraw);
        REQUIRE_MESSAGE(statistics, (statistics ? "" : statistics.GetError().Detail()));
        // Recorded and never submitted: if a mistake reaches Vulkan, the layer reports it here and the GPU never runs it.
        Result<VkCommandBuffer> made = kit->pool->AllocatePrimary();
        REQUIRE_MESSAGE(made, (made ? "" : made.GetError().Detail()));
        const VkCommandBuffer cb = *made;
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        REQUIRE(vkBeginCommandBuffer(cb, &begin) == VK_SUCCESS);
        occlusion->Reset(cb);
        statistics->Reset(cb);
        occlusion->Begin(cb, 2u);   // a pool of 2: queries 0 and 1
        CHECK_MESSAGE(expect.Count() == 1u, "Begin of query 2 of a pool of 2 did not assert");
        occlusion->End(cb, 2u);
        CHECK_MESSAGE(expect.Count() == 2u, "End of query 2 of a pool of 2 did not assert");
        statistics->Begin(cb, 0u, true);
        CHECK_MESSAGE(expect.Count() == 3u, "Begin with PRECISE on a statistics pool did not assert");
        statistics->End(cb, 0u);
        CHECK_MESSAGE(expect.Count() == 3u, "End of a query of the pool asserted");
        REQUIRE(vkEndCommandBuffer(cb) == VK_SUCCESS);
        vkFreeCommandBuffers(d, kit->pool->Handle(), 1u, &cb);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("RecordCopyResults copies on the GPU what Read reads",
         "A GPU that decides from its own queries (an indirect draw's count, a compute pass's culling) needs the answers "
         "in a buffer, not on the CPU. The words must be the ones Read reads, in its order, or the reader decodes "
         "something else.",
         "ResultStride: (ValuesPerQuery() + 1) * 8. RecordCopyResults: one vkCmdCopyQueryPoolResults from firstQuery, of "
         "count queries (kToTheLast: to the pool's last), into the buffer from the offset, with a stride of "
         "ResultStride() and 64_BIT | WITH_AVAILABILITY | WAIT.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(HasQueryFeatures(), "the GPU lacks pipelineStatisticsQuery or occlusionQueryPrecise");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeQueryKit(true);   // synchronization validation: the fill, the copies and the read are ordered
        Target target(*kit);
        Result<QueryPool> occlusion = QueryPool::CreateOcclusion(kit->gpu.device, 4u);
        REQUIRE_MESSAGE(occlusion, (occlusion ? "" : occlusion.GetError().Detail()));
        Result<QueryPool> statistics = QueryPool::CreateStatistics(kit->gpu.device, 2u, kDraw);
        REQUIRE_MESSAGE(statistics, (statistics ? "" : statistics.GetError().Detail()));
        CHECK(occlusion->ResultStride() == 16u);    // 1 value and the availability
        CHECK(statistics->ResultStride() == 56u);   // 6 values and the availability
        // Bytes 0 to 8 stay as filled; occlusion queries 1, 2 and 3 at 8 to 56; both statistics queries at 56 to 168.
        const Buffer words = FRG::Test::MakeBuffer(*kit, 168u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            vkCmdFillBuffer(cb, words.Handle(), 0u, VK_WHOLE_SIZE, 0xAAAAAAAAu);
            occlusion->Reset(cb);
            statistics->Reset(cb);
            target.BeginRendering(cb);
            const float rects[4][5] = {{0, 0, 32, 32, 0.5f}, {0, 0, 32, 32, 0.7f}, {16, 0, 48, 32, 0.6f}, {80, 80, 112, 112, 0.1f}};
            for (uint32_t q = 0; q < 4u; ++q)
            {
                occlusion->Begin(cb, q);
                target.Rect(cb, rects[q][0], rects[q][1], rects[q][2], rects[q][3], rects[q][4]);
                occlusion->End(cb, q);
            }
            statistics->Begin(cb, 0u);
            target.Rect(cb, 32, 32, 64, 64, 0.3f);
            statistics->End(cb, 0u);
            statistics->Begin(cb, 1u);
            target.Rect(cb, 32, 32, 64, 64, 0.9f);   // behind the one before: no fragment shaded
            statistics->End(cb, 1u);
            vkCmdEndRendering(cb);
            FRG::Sync::RecordBufferBarrier(cb, words.Handle(), 0u, VK_WHOLE_SIZE, VK_PIPELINE_STAGE_2_CLEAR_BIT,
                                           VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
            occlusion->RecordCopyResults(cb, words, 8u, 1u);   // from query 1 to the last
            statistics->RecordCopyResults(cb, words, 56u);     // every query
            RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        });
        REQUIRE(words.Invalidate());
        std::vector<uint64_t> copied(21u);
        std::memcpy(copied.data(), words.MappedData(), 168u);
        CHECK_MESSAGE(copied[0] == 0xAAAAAAAAAAAAAAAAull, "bytes 0 to 8 were written: the offset was not kept, or query 0 was copied");
        Result<std::vector<std::optional<std::vector<uint64_t>>>> o = occlusion->Read();
        REQUIRE_MESSAGE(o, (o ? "" : o.GetError().Detail()));
        for (uint32_t q = 1; q < 4u; ++q)
        {
            REQUIRE((*o)[q].has_value());
            const size_t at = 1u + 2u * (q - 1u);
            CHECK_MESSAGE(copied[at] == (*(*o)[q])[0], "occlusion query " << q << ": copied " << copied[at] << ", Read " << (*(*o)[q])[0]);
            CHECK_MESSAGE(copied[at + 1u] != 0u, "occlusion query " << q << ": its availability word is 0");
        }
        Result<std::vector<std::optional<std::vector<uint64_t>>>> st = statistics->Read();
        REQUIRE_MESSAGE(st, (st ? "" : st.GetError().Detail()));
        for (uint32_t q = 0; q < 2u; ++q)
        {
            REQUIRE((*st)[q].has_value());
            const size_t at = 7u + 7u * q;
            for (uint32_t v = 0; v < 6u; ++v)
                CHECK_MESSAGE(copied[at + v] == (*(*st)[q])[v],
                              "statistics query " << q << ", value " << v << ": copied " << copied[at + v] << ", Read " << (*(*st)[q])[v]);
            CHECK_MESSAGE(copied[at + 6u] != 0u, "statistics query " << q << ": its availability word is 0");
        }
        CHECK((*(*st)[0])[*StatisticIndex(kDraw, VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT)] == 1024u);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("RecordCopyResults refuses a range outside the pool, an offset off 8, and a buffer that cannot take the copy",
         "Each is a bug in the program that Vulkan forbids (VUID-vkCmdCopyQueryPoolResults-firstQuery-09436 and -09437, "
         "-flags-00823, -dstBuffer-00824, -dstBuffer-00825). Each is reported where it is made, and Vulkan never sees it.",
         "FRG_ASSERT for each broken rule, then return before recording anything; a copy that keeps every rule is "
         "recorded with no assertion.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(HasQueryFeatures(), "the GPU lacks pipelineStatisticsQuery or occlusionQueryPrecise");
    const FRG::Test::ValidationWatch watch;
    FRG::Test::ExpectAssertions expect;   // each failed assert is counted here instead of ending the run
    {
        auto kit = MakeQueryKit();
        const VkDevice d = kit->gpu.device.Handle();
        Result<QueryPool> pool = QueryPool::CreateOcclusion(kit->gpu.device, 2u);   // 16 bytes a query
        REQUIRE_MESSAGE(pool, (pool ? "" : pool.GetError().Detail()));
        const Buffer room = FRG::Test::MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::DeviceLocal);
        const Buffer small = FRG::Test::MakeBuffer(*kit, 24u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::DeviceLocal);
        const Buffer storage = FRG::Test::MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::DeviceLocal);
        // Recorded and never submitted: if a mistake reaches Vulkan, the layer reports it here and the GPU never runs it.
        Result<VkCommandBuffer> made = kit->pool->AllocatePrimary();
        REQUIRE_MESSAGE(made, (made ? "" : made.GetError().Detail()));
        const VkCommandBuffer cb = *made;
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        REQUIRE(vkBeginCommandBuffer(cb, &begin) == VK_SUCCESS);
        pool->Reset(cb);
        for (uint32_t q = 0; q < 2u; ++q)
        {
            pool->Begin(cb, q);
            pool->End(cb, q);
        }
        pool->RecordCopyResults(cb, room, 0u, 2u);   // a pool of 2: queries 0 and 1
        CHECK_MESSAGE(expect.Count() == 1u, "a copy from query 2 of a pool of 2 did not assert");
        pool->RecordCopyResults(cb, room, 0u, 1u, 2u);
        CHECK_MESSAGE(expect.Count() == 2u, "a copy of queries 1 and 2 of a pool of 2 did not assert");
        pool->RecordCopyResults(cb, room, 0u, 0u, 0u);
        CHECK_MESSAGE(expect.Count() == 3u, "a copy of no query did not assert");
        pool->RecordCopyResults(cb, room, 4u);
        CHECK_MESSAGE(expect.Count() == 4u, "a copy to byte 4, not a multiple of 8, did not assert");
        pool->RecordCopyResults(cb, small, 0u);
        CHECK_MESSAGE(expect.Count() == 5u, "32 bytes copied into a buffer of 24 did not assert");
        pool->RecordCopyResults(cb, small, 16u, 0u, 1u);
        CHECK_MESSAGE(expect.Count() == 6u, "16 bytes copied to byte 16 of a buffer of 24 did not assert");
        pool->RecordCopyResults(cb, storage, 0u);
        CHECK_MESSAGE(expect.Count() == 7u, "a copy into a buffer made without TRANSFER_DST did not assert");
        pool->RecordCopyResults(cb, small, 8u, 1u, 1u);   // bytes 8 to 24 of 24: every rule kept
        CHECK_MESSAGE(expect.Count() == 7u, "a copy that keeps every rule asserted");
        REQUIRE(vkEndCommandBuffer(cb) == VK_SUCCESS);
        vkFreeCommandBuffers(d, kit->pool->Handle(), 1u, &cb);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
