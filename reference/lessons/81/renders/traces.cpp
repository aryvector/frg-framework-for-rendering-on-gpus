// Lesson 81's traces, each with a check for every state its comments claim (frgtools/traces.py 81 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Profiling/Queries.cpp), which is linked first, so the answer's
// definitions are what runs.
// Steps 8 to 11 run on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357,
// through the engine's own Instance, Device, allocator, buffers and ImmediateSubmit, under FRG's messenger (it returns
// VK_FALSE: a reported call goes on). The compute shader is the tests' own (frg/tests/Test81Spirv.hpp: an empty
// shader of 64 invocations a group).
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Profiling/Queries.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"
#include "C:/home/you/gpud-course/frg/tests/Test81Spirv.hpp"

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
using namespace FRG::Profiling;
using namespace FRG::Resources;

namespace
{
const VkQueryPipelineStatisticFlags kTwo =
    VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT | VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT;
// The six statistics the tests ask of a draw (Test81Queries.cpp's kDraw): bits 0, 1, 2, 5, 6, 7.
const VkQueryPipelineStatisticFlags kDraw =
    VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT | VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT |
    VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT | VK_QUERY_PIPELINE_STATISTIC_CLIPPING_INVOCATIONS_BIT |
    VK_QUERY_PIPELINE_STATISTIC_CLIPPING_PRIMITIVES_BIT | VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT;

// The course's GPU through the engine: an instance with validation, a device with both query features, an allocator,
// a command pool, a compute pipeline of the tests' empty shader, and three buffers for Step 11.
struct Gpu
{
    Instance instance;
    Device device;
    std::optional<MemoryAllocator> allocator;
    std::optional<CommandPool> pool;
    VkPipelineLayout layout{VK_NULL_HANDLE};
    VkPipeline pipeline{VK_NULL_HANDLE};
    std::optional<Buffer> words, small, storage;
};
Buffer MakeBuffer(Gpu& g, VkDeviceSize size, VkBufferUsageFlags usage, MemoryUsage memory)
{
    auto b = BufferBuilder().SetSize(size).AddUsage(usage).SetMemory(memory).Build(g.device, *g.allocator);
    if (!b) { std::printf("no buffer: %s\n", b.GetError().Detail().c_str()); std::exit(2); }
    return std::move(b).Value();
}
Gpu& G()
{
    static std::unique_ptr<Gpu> g = [] {
        auto instance = InstanceBuilder().SetApplicationName("lesson 81 traces").SetValidation(true).Build();
        if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
        static VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        features.features.pipelineStatisticsQuery = VK_TRUE;
        features.features.occlusionQueryPrecise = VK_TRUE;
        auto device = DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&features).Build(*instance);
        if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
        auto p = std::unique_ptr<Gpu>(new Gpu{std::move(instance).Value(), std::move(device).Value(), {}, {}});
        auto allocator = AllocatorBuilder().Build(p->device);
        if (!allocator) { std::printf("no allocator: %s\n", allocator.GetError().Detail().c_str()); std::exit(2); }
        p->allocator.emplace(std::move(allocator).Value());
        CommandPoolDesc desc;
        desc.queueFamily = p->device.GraphicsQueue().FamilyIndex();
        auto pool = CommandPool::Create(p->device, desc);
        if (!pool) { std::printf("no pool: %s\n", pool.GetError().Detail().c_str()); std::exit(2); }
        p->pool.emplace(std::move(pool).Value());
        const VkDevice d = p->device.Handle();
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        vkCreatePipelineLayout(d, &pli, nullptr, &p->layout);
        VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        ci.codeSize = sizeof(test81::k_empty_comp);
        ci.pCode = test81::k_empty_comp;
        VkShaderModule m = VK_NULL_HANDLE;
        vkCreateShaderModule(d, &ci, nullptr, &m);
        VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, m, "main", nullptr};
        cpi.layout = p->layout;
        if (vkCreateComputePipelines(d, VK_NULL_HANDLE, 1u, &cpi, nullptr, &p->pipeline) != VK_SUCCESS) std::exit(2);
        vkDestroyShaderModule(d, m, nullptr);
        p->words.emplace(MakeBuffer(*p, 64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached));
        p->small.emplace(MakeBuffer(*p, 24u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::DeviceLocal));
        p->storage.emplace(MakeBuffer(*p, 64u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::DeviceLocal));
        return p;
    }();
    return *g;
}
// Assertions counted instead of ending the program, as the tests' ExpectAssertions does.
struct Asserts
{
    std::vector<std::string> fired;
    Asserts() { SetAssertHandler([this](const AssertionInfo& i) { fired.push_back(i.message); }); }
    ~Asserts() { SetAssertHandler(nullptr); }
};
bool Has(const std::string& text, const char* part) { return text.find(part) != std::string::npos; }
// A command buffer recorded and never submitted, as the tests of the bugs do: a mistake that reaches Vulkan is reported
// by the layer as it is recorded, and the GPU never runs it.
template <class F> void Dry(F record)
{
    Result<VkCommandBuffer> made = G().pool->AllocatePrimary();
    const VkCommandBuffer cb = *made;
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(cb, &bi);
    record(cb);
    vkEndCommandBuffer(cb);
    vkFreeCommandBuffers(G().device.Handle(), G().pool->Handle(), 1u, &cb);
}
std::vector<uint64_t> Words(const Buffer& b)
{
    (void)b.Invalidate();
    std::vector<uint64_t> w(size_t(b.Size() / 8u));
    std::memcpy(w.data(), b.MappedData(), size_t(b.Size()));
    return w;
}
} // namespace

// ---- Steps 1 to 3: the page's arithmetic on renders/make.out's numbers

TRACE(byhand_steps1to3)
{
    CHECK(32 * 32 == 1024 && 16 * 32 == 512 && 4 * 1024 == 4096 && 4 * 512 == 2048 && 4 * 1 == 4);   // Step 2
    CHECK(16 * 16 == 256 && 256 * 16 == 64 * 64);       // Step 3: the corner, a sixteenth of the 64 x 64 square
    CHECK(8 * 64 == 512);                               // the dispatch
    CHECK(VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT == (1u << 2) &&
          VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT == (1u << 10));
    // the table's bits: Vulkan 1.0's eleven, 0 to 10, and the three extensions add at 11 to 13
    CHECK(VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT == 1u && VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT == 2u &&
          VK_QUERY_PIPELINE_STATISTIC_GEOMETRY_SHADER_INVOCATIONS_BIT == 8u && VK_QUERY_PIPELINE_STATISTIC_GEOMETRY_SHADER_PRIMITIVES_BIT == 16u &&
          VK_QUERY_PIPELINE_STATISTIC_CLIPPING_INVOCATIONS_BIT == 32u && VK_QUERY_PIPELINE_STATISTIC_CLIPPING_PRIMITIVES_BIT == 64u &&
          VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT == 128u &&
          VK_QUERY_PIPELINE_STATISTIC_TESSELLATION_CONTROL_SHADER_PATCHES_BIT == 256u &&
          VK_QUERY_PIPELINE_STATISTIC_TESSELLATION_EVALUATION_SHADER_INVOCATIONS_BIT == 512u);
    CHECK(VK_QUERY_PIPELINE_STATISTIC_TASK_SHADER_INVOCATIONS_BIT_EXT == (1u << 11) &&
          VK_QUERY_PIPELINE_STATISTIC_MESH_SHADER_INVOCATIONS_BIT_EXT == (1u << 12) &&
          VK_QUERY_PIPELINE_STATISTIC_CLUSTER_CULLING_SHADER_INVOCATIONS_BIT_HUAWEI == (1u << 13));
}

// ---- Step 7

TRACE(step7)
{
    VkQueryPipelineStatisticFlags two = VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT     // bit 2
                                      | VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT;   // bit 10
    uint32_t n = StatisticsCount(two);        // n: 2: two bits set, so a query of these writes two values
    CHECK(n == 2u);
    std::optional<uint32_t> c = StatisticIndex(two, VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT);
                                              // c: 1: one asked-for bit, bit 2, is below bit 10
    CHECK(c == 1u);
    WRONG("bit_itself", c == 2u);
    std::optional<uint32_t> f = StatisticIndex(two, VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT);
                                              // f: nothing: bit 7 is not asked for
    CHECK(!f.has_value());
    WRONG("absent_not_refused", f == 1u);
    const char* name = StatisticName(VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT);
                                              // name: "compute shader invocations"
    CHECK(std::string(name) == "compute shader invocations");
}

TRACE(byhand_step7)
{
    // the table
    CHECK(StatisticsCount(0u) == 0u);
    CHECK(StatisticsCount(kDraw) == 6u);
    CHECK(StatisticIndex(kDraw, VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT) == 0u);
    CHECK(StatisticIndex(kDraw, VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT) == 5u);
    CHECK(std::string(StatisticName(VkQueryPipelineStatisticFlagBits(1u << 30))) == "unknown");
    CHECK(std::string(StatisticName(VK_QUERY_PIPELINE_STATISTIC_MESH_SHADER_INVOCATIONS_BIT_EXT)) == "unknown");
    // the figure's flags, bits 0, 2 and 7: the fragment shader's value is value 2
    const VkQueryPipelineStatisticFlags fig = VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT |
        VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT | VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT;
    CHECK(StatisticIndex(fig, VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT) == 2u);
    // the statistic's bit minus one: every bit below it
    CHECK(VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT - 1u == 127u);
}

// ---- Step 8

TRACE(step8_device)
{
    Instance& instance = G().instance;   //~
    VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    features.features.pipelineStatisticsQuery = VK_TRUE;   // statistics pools allowed on the device
    features.features.occlusionQueryPrecise = VK_TRUE;     // PRECISE allowed on the device
    Result<Device> device = DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&features).Build(instance);
                                                           // device: made with both features
    CHECK(device.HasValue());
    const uint64_t errors = ValidationErrorsOnThisThread();   //~
    Result<QueryPool> s = QueryPool::CreateStatistics(*device, 1u, kTwo);   //~
    CHECK(s.HasValue() && ValidationErrorsOnThisThread() == errors);   // the layer: nothing
}

TRACE(step8)
{
    const Device& device = G().device;   //~
    VkQueryPipelineStatisticFlags two = kTwo;   //~
    Result<QueryPool> occlusion = QueryPool::CreateOcclusion(device, 4u);
                                              // occlusion: 4 occlusion queries; Count() 4, ValuesPerQuery() 1
    CHECK(occlusion.HasValue() && occlusion->Count() == 4u && occlusion->ValuesPerQuery() == 1u && occlusion->Handle() != VK_NULL_HANDLE);
    Result<QueryPool> stats = QueryPool::CreateStatistics(device, 2u, two);
                                              // stats: 2 queries of Step 7's two statistics; ValuesPerQuery() 2
    CHECK(stats.HasValue() && stats->Count() == 2u && stats->ValuesPerQuery() == 2u);
    WRONG("values_1", stats.HasValue() && stats->ValuesPerQuery() == 1u);
    Result<QueryPool> none = QueryPool::CreateOcclusion(device, 0u);
                                              // none: InvalidArgument, "a pool of 0 queries"
    CHECK(!none.HasValue() && none.GetError().Code() == ErrorCode::InvalidArgument && Has(none.GetError().Detail(), "a pool of 0 queries"));
}

TRACE(byhand_step8)
{
    const Device& device = G().device;
    Result<QueryPool> no = QueryPool::CreateStatistics(device, 2u, 0u);
    CHECK(!no.HasValue() && no.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(Has(no.GetError().Detail(), "a statistics query of no statistics"));
    Result<QueryPool> zero = QueryPool::CreateStatistics(device, 0u, kTwo);
    CHECK(!zero.HasValue() && zero.GetError().Code() == ErrorCode::InvalidArgument);
    // A device made without the feature, on a GPU that has it, under FRG's messenger (VK_FALSE): a pool, and the layer
    // reports 00791.
    VkPhysicalDeviceFeatures has;
    vkGetPhysicalDeviceFeatures(device.PhysicalHandle(), &has);
    CHECK(has.pipelineStatisticsQuery == VK_TRUE && has.occlusionQueryPrecise == VK_TRUE);
    Result<Device> plain = DeviceBuilder().SetPresentRequired(false).Build(G().instance);
    CHECK(plain.HasValue());
    const uint64_t errors = ValidationErrorsOnThisThread();
    Result<QueryPool> s = QueryPool::CreateStatistics(*plain, 1u, kTwo);
    CHECK(s.HasValue() && s->Handle() != VK_NULL_HANDLE);
    CHECK(ValidationErrorsOnThisThread() == errors + 1u);
    CHECK(Has(LastValidationErrorOnThisThread(), "VUID-VkQueryPoolCreateInfo-queryType-00791"));
}

// ---- Step 9

TRACE(step9)
{
    bool a = IsVisible(std::nullopt);              // a: true: no answer yet, so the object is drawn
    CHECK(a);
    WRONG("no_answer_hides", !a);
    bool b = IsVisible(uint64_t(0u));              // b: false: no sample passed
    CHECK(!b);
    bool c = IsVisible(uint64_t(15u), 16u);        // c: false: fewer than 16
    CHECK(!c);
    bool d = IsVisible(uint64_t(16u), 16u);        // d: true: 16 is enough
    CHECK(d);
    WRONG("strict", !d);
}

TRACE(byhand_step9)
{
    CHECK(IsVisible(uint64_t(1u)));
    WRONG("strict", !IsVisible(uint64_t(1u)));
}

// ---- Step 10

TRACE(step10)
{
    const Device& device = G().device;   //~
    CommandPool& pool = *G().pool;   //~
    VkPipeline pipeline = G().pipeline;   //~
    QueryPool stats = QueryPool::CreateStatistics(device, 2u, kTwo).Value();   //~
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        stats.Reset(cb);                                   // queries 0 and 1: reset, when this runs
        stats.Begin(cb, 0u);                               // query 0: active
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);   // 64 invocations a group
        vkCmdDispatch(cb, 8u, 1u, 1u);                     // 8 groups: 512 invocations
        stats.End(cb, 0u);                                 // query 0: ended. Query 1 is never begun
    });                                                    // ran: success
    CHECK(ran.HasValue());
    Result<std::vector<std::optional<std::vector<uint64_t>>>> r = stats.Read();
                                                           // r: 2 entries: [0] 0 and 512; [1] nothing
    CHECK((r.HasValue() && r->size() == 2u && (*r)[0].has_value() && *(*r)[0] == std::vector<uint64_t>{0u, 512u} && !(*r)[1].has_value()));
    WRONG("not_ready_error", !r.HasValue() && r.GetError().Code() == ErrorCode::VulkanCallFailed);
    WRONG("one_too_many", r.HasValue() && r->size() == 3u);
}

TRACE(byhand_step10)
{
    const Device& device = G().device;
    QueryPool stats = QueryPool::CreateStatistics(device, 2u, kTwo).Value();
    // Begin(cb, 2u) on a pool of 2: one assertion, nothing recorded, the layer says nothing
    {
        const uint64_t errors = ValidationErrorsOnThisThread();
        Asserts asserts;
        Dry([&](VkCommandBuffer cb) { stats.Reset(cb); stats.Begin(cb, 2u); });
        CHECK(asserts.fired == std::vector<std::string>{"Begin: a query past the pool's last"});
        CHECK(ValidationErrorsOnThisThread() == errors);
    }
    // Begin(cb, 0u, true), then End(cb, 0u), on the statistics pool: one assertion, at Begin; the layer says nothing
    {
        const uint64_t errors = ValidationErrorsOnThisThread();
        Asserts asserts;
        size_t atBegin = 0u;
        Dry([&](VkCommandBuffer cb) { stats.Reset(cb); stats.Begin(cb, 0u, true); atBegin = asserts.fired.size(); stats.End(cb, 0u); });
        CHECK(atBegin == 1u && asserts.fired == std::vector<std::string>{"Begin: PRECISE asked of a statistics query"});
        CHECK(ValidationErrorsOnThisThread() == errors);
        WRONG("precise_passed", Has(LastValidationErrorOnThisThread(), "VUID-vkCmdBeginQuery-queryType-00800"));
    }
    // the words: 2 values a query and the availability, so query 1's availability is word 3 x 1 + 2
    CHECK(stats.ValuesPerQuery() + 1u == 3u && 3u * 1u + 2u == 5u);
    // after a reset that ran, every entry is nothing
    Result<void> ran = ImmediateSubmit(device, *G().pool, [&](VkCommandBuffer cb) { stats.Reset(cb); });
    CHECK(ran.HasValue());
    Result<std::vector<std::optional<std::vector<uint64_t>>>> r = stats.Read();
    CHECK(r.HasValue() && r->size() == 2u && !(*r)[0].has_value() && !(*r)[1].has_value());
    WRONG("avail_ignored", r.HasValue() && (*r)[0].has_value());
}

// ---- Step 11

TRACE(step11)
{
    const Device& device = G().device;   //~
    CommandPool& pool = *G().pool;   //~
    VkPipeline pipeline = G().pipeline;   //~
    Buffer& words = *G().words;   //~
    QueryPool stats = QueryPool::CreateStatistics(device, 2u, kTwo).Value();   //~
    std::vector<uint64_t> sevens(8u, 7u);   //~
    (void)words.Write(std::as_bytes(std::span<const uint64_t>(sevens)));   //~
    VkDeviceSize s = stats.ResultStride();                 // s: 24: two values and the availability, 8 bytes each
    CHECK(s == 24u);
    WRONG("stride_no_avail", s == 16u);
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        stats.Reset(cb);                                   // as in Step 10: queries 0 and 1 reset
        stats.Begin(cb, 0u);                               // query 0: active
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);   // 64 invocations a group
        vkCmdDispatch(cb, 8u, 1u, 1u);                     // 512 invocations
        stats.End(cb, 0u);                                 // query 0: ended
        stats.RecordCopyResults(cb, words, 8u, 0u, 1u);    // words, bytes 8 to 32: 0, 512, then query 0's availability
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);   // for the CPU's read
    });                                                    // ran: success; bytes 0 to 8 and 32 on still 7s
    CHECK(ran.HasValue());
    const std::vector<uint64_t> w = Words(words);   //~
    CHECK(w[0] == 7u && w[1] == 0u && w[2] == 512u && w[3] != 0u && w[4] == 7u && w[7] == 7u);
}

TRACE(byhand_step11_table)
{
    const Device& device = G().device;
    const Buffer& room = *G().words;      // 64 bytes, TRANSFER_DST
    const Buffer& small = *G().small;     // 24 bytes, TRANSFER_DST
    const Buffer& storage = *G().storage; // 64 bytes, STORAGE only
    QueryPool p = QueryPool::CreateOcclusion(device, 2u).Value();   // 16 bytes a query
    CHECK(p.ResultStride() == 16u);
    CHECK(QueryPool::CreateStatistics(device, 2u, kDraw).Value().ResultStride() == 56u);
    const uint64_t errors = ValidationErrorsOnThisThread();
    Asserts asserts;
    std::vector<size_t> after;
    Dry([&](VkCommandBuffer cb) {
        p.Reset(cb);
        for (uint32_t q = 0; q < 2u; ++q) { p.Begin(cb, q); p.End(cb, q); }
        p.RecordCopyResults(cb, room, 0u, 2u);          after.push_back(asserts.fired.size());
        p.RecordCopyResults(cb, room, 0u, 1u, 2u);      after.push_back(asserts.fired.size());
        p.RecordCopyResults(cb, room, 0u, 0u, 0u);      after.push_back(asserts.fired.size());
        p.RecordCopyResults(cb, room, 4u);              after.push_back(asserts.fired.size());
        p.RecordCopyResults(cb, small, 0u);             after.push_back(asserts.fired.size());
        p.RecordCopyResults(cb, small, 16u, 0u, 1u);    after.push_back(asserts.fired.size());
        p.RecordCopyResults(cb, storage, 0u);           after.push_back(asserts.fired.size());
        p.RecordCopyResults(cb, small, 8u, 1u, 1u);     after.push_back(asserts.fired.size());
    });
    CHECK((after == std::vector<size_t>{1u, 2u, 3u, 4u, 5u, 6u, 7u, 7u}));
    CHECK(asserts.fired.size() == 7u);
    CHECK(asserts.fired.size() == 7u && asserts.fired[0] == "RecordCopyResults: no query, or a query past the pool's last" &&
          asserts.fired[1] == asserts.fired[0] && asserts.fired[2] == asserts.fired[0] &&
          asserts.fired[3] == "RecordCopyResults: an offset that is not a multiple of 8" &&
          asserts.fired[4] == "RecordCopyResults: the results do not fit in the buffer from the offset" &&
          asserts.fired[5] == asserts.fired[4] &&
          asserts.fired[6] == "RecordCopyResults: a buffer made without VK_BUFFER_USAGE_TRANSFER_DST_BIT");
    CHECK(ValidationErrorsOnThisThread() == errors);   // the layer: nothing; every broken copy stopped before Vulkan
    WRONG("align_4", after[3] == 3u);
    WRONG("none_let_through", after[2] == 2u);
}

TRACE(byhand_step11)
{
    const Device& device = G().device;
    const Buffer& storage = *G().storage;
    const Buffer& room = *G().words;
    // an occlusion pool of 4, copied from byte 8 from query 1 to the last: 3 queries, bytes 8 to 56
    QueryPool four = QueryPool::CreateOcclusion(device, 4u).Value();
    CHECK(four.Count() - 1u == 3u && 8u + 3u * four.ResultStride() == 56u);
    // offset 4 into a buffer without TRANSFER_DST: two assertions
    QueryPool p = QueryPool::CreateOcclusion(device, 2u).Value();
    {
        Asserts asserts;
        Dry([&](VkCommandBuffer cb) {
            p.Reset(cb);
            for (uint32_t q = 0; q < 2u; ++q) { p.Begin(cb, q); p.End(cb, q); }
            p.RecordCopyResults(cb, storage, 4u);
        });
        CHECK((asserts.fired == std::vector<std::string>{"RecordCopyResults: an offset that is not a multiple of 8",
                                                         "RecordCopyResults: a buffer made without VK_BUFFER_USAGE_TRANSFER_DST_BIT"}));
    }
    // an offset of 2^64 - 8 (a multiple of 8), one query of 16 bytes, a buffer of 64: the sum wraps to 8
    {
        const VkDeviceSize huge = ~VkDeviceSize(0) - 7u;
        CHECK(huge == 18446744073709551608ull && huge % 8u == 0u && VkDeviceSize(huge + 16u) == 8u);
        Asserts asserts;
        Dry([&](VkCommandBuffer cb) {
            p.Reset(cb);
            for (uint32_t q = 0; q < 2u; ++q) { p.Begin(cb, q); p.End(cb, q); }
            p.RecordCopyResults(cb, room, huge, 0u, 1u);
        });
        CHECK(asserts.fired == std::vector<std::string>{"RecordCopyResults: the results do not fit in the buffer from the offset"});
        WRONG("fit_sum", asserts.fired.empty());
    }
}
