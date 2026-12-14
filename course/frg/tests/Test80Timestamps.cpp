/**
 * @file    Test80Timestamps.cpp
 * @brief   Lesson 80. The device's timer, ticks to nanoseconds across a wrap, a timer of regions written and read on the
 *          GPU, and what cannot be a real time.
 */
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include "TestSupport.hpp"
#include <Profiling/Timestamps.hpp>

#include <cmath>
#include <functional>
#include <optional>
#include <vector>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Profiling;

TEST_SUITE("L80")
{

namespace
{
/// A set of one storage buffer for RawCompute's fill shader, and the buffer, big enough for @p groups groups of 64.
struct Fill
{
    FRG::Test::Kit& kit;
    VkDescriptorSetLayout setLayout{VK_NULL_HANDLE};
    VkDescriptorPool pool{VK_NULL_HANDLE};
    VkDescriptorSet set{VK_NULL_HANDLE};
    std::optional<Buffer> out;
    std::optional<FRG::Test::RawCompute> fill;

    Fill(FRG::Test::Kit& k, uint32_t groups) : kit(k)
    {
        const VkDevice d = kit.gpu.device.Handle();
        const VkDescriptorSetLayoutBinding binding{0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
        VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        li.bindingCount = 1u;
        li.pBindings = &binding;
        REQUIRE(vkCreateDescriptorSetLayout(d, &li, nullptr, &setLayout) == VK_SUCCESS);
        const VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u};
        VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        pi.maxSets = 1u;
        pi.poolSizeCount = 1u;
        pi.pPoolSizes = &size;
        REQUIRE(vkCreateDescriptorPool(d, &pi, nullptr, &pool) == VK_SUCCESS);
        VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ai.descriptorPool = pool;
        ai.descriptorSetCount = 1u;
        ai.pSetLayouts = &setLayout;
        REQUIRE(vkAllocateDescriptorSets(d, &ai, &set) == VK_SUCCESS);
        out.emplace(FRG::Test::MakeBuffer(kit, VkDeviceSize(groups) * 64u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::DeviceLocal));
        FRG::Test::RawWriteBuffer(d, set, 0u, out->Handle());
        fill.emplace(d, FRG::Test::k_fill_comp, setLayout);
    }
    void Record(VkCommandBuffer cb, uint32_t groups) const
    {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill->pipeline);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill->layout, 0u, 1u, &set, 0u, nullptr);
        vkCmdDispatch(cb, groups, 1u, 1u);
    }
    ~Fill()
    {
        vkDeviceWaitIdle(kit.gpu.device.Handle());
        fill.reset();
        out.reset();
        vkDestroyDescriptorPool(kit.gpu.device.Handle(), pool, nullptr);
        vkDestroyDescriptorSetLayout(kit.gpu.device.Handle(), setLayout, nullptr);
    }
};

GpuTimer MakeTimer(FRG::Test::Kit& kit, uint32_t regions)
{
    Result<TimestampProperties> props =
        QueryTimestampProperties(kit.gpu.device.PhysicalHandle(), kit.gpu.device.GraphicsQueue().FamilyIndex());
    REQUIRE_MESSAGE(props, (props ? "" : props.GetError().Detail()));
    Result<GpuTimer> timer = GpuTimer::Create(kit.gpu.device, regions, *props);
    REQUIRE_MESSAGE(timer, (timer ? "" : timer.GetError().Detail()));
    // Before anything is recorded: Begin and End check the region against Regions().
    REQUIRE_MESSAGE(timer->Regions() == regions, "a timer of " << regions << " regions says it has " << timer->Regions());
    return std::move(timer).Value();
}

/// Records @p record into a command buffer that is never submitted, and only then records and runs it for real. A
/// mistake in the timer, a FRG_ASSERT or a query past the end of its pool, which the layer reports as it is recorded,
/// fails the test here, by name, before anything is submitted. (The tests' messenger stops the reported call in the
/// layer, so the GPU would not be handed it either; a query not reset is reported only at the submission.)
void RunChecked(FRG::Test::Kit& kit, const std::function<void(VkCommandBuffer)>& record)
{
    {
        FRG::Test::ExpectAssertions expect;   // a failed FRG_ASSERT is counted here instead of ending the run
        const FRG::Test::ValidationWatch dry;
        Result<VkCommandBuffer> made = kit.pool->AllocatePrimary();
        REQUIRE_MESSAGE(made, (made ? "" : made.GetError().Detail()));
        const VkCommandBuffer cb = *made;
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        REQUIRE(vkBeginCommandBuffer(cb, &begin) == VK_SUCCESS);
        record(cb);
        REQUIRE(vkEndCommandBuffer(cb) == VK_SUCCESS);
        vkFreeCommandBuffers(kit.gpu.device.Handle(), kit.pool->Handle(), 1u, &cb);
        REQUIRE_MESSAGE(expect.fired.empty(), "the timer asserted as it was recorded: "
                                                  << (expect.fired.empty() ? std::string() : expect.fired[0].message)
                                                  << "; not run");
        REQUIRE_MESSAGE(dry.New() == 0u, "the layer reported what the timer recorded, so it was not run: "
                                             << LastValidationErrorOnThisThread());
    }
    FRG::Test::Run(kit, record);
}

bool CanTime()
{
    FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
    return static_cast<bool>(QueryTimestampProperties(gpu.device.PhysicalHandle(), gpu.device.GraphicsQueue().FamilyIndex()));
}
} // namespace

FRG_TEST("The timer is the device's period and the family's valid bits",
         "Lesson 80 measured the course's GPU: 1 ns a tick, 64 valid bits. Another GPU's tick is its own: a time in "
         "ticks means nothing until it is multiplied by the period.",
         "timestampPeriod from the device's limits; timestampValidBits from the family's properties; a family the device "
         "does not have, InvalidArgument; 0 bits, FeatureUnsupported.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        const VkPhysicalDevice p = gpu.device.PhysicalHandle();
        const uint32_t family = gpu.device.GraphicsQueue().FamilyIndex();
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(p, &props);
        uint32_t n = 0u;
        vkGetPhysicalDeviceQueueFamilyProperties(p, &n, nullptr);
        std::vector<VkQueueFamilyProperties> families(n);
        vkGetPhysicalDeviceQueueFamilyProperties(p, &n, families.data());
        Result<TimestampProperties> t = QueryTimestampProperties(p, family);
        if (families[family].timestampValidBits == 0u)
        {
            REQUIRE_FALSE(t);
            CHECK(t.GetError().Code() == ErrorCode::FeatureUnsupported);
        }
        else
        {
            REQUIRE_MESSAGE(t, (t ? "" : t.GetError().Detail()));
            CHECK(t->period == props.limits.timestampPeriod);
            CHECK(t->validBits == families[family].timestampValidBits);
        }
        Result<TimestampProperties> none = QueryTimestampProperties(p, n);
        REQUIRE_FALSE(none);
        CHECK(none.GetError().Code() == ErrorCode::InvalidArgument);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A difference of ticks is scaled by the period",
         "A tick is the device's unit, not a nanosecond: with a period of 2.5, 400 ticks are 1000 ns.",
         "The difference, times the period.")
{
    TimestampProperties props;
    props.period = 2.5f;
    CHECK(std::abs(ElapsedNanoseconds(1000u, 1400u, props) - 1000.0) < 0.001);
}

FRG_TEST("An end past the top of the counter still gives the time between",
         "The counter \"must wrap back to zero\". Lesson 80, Step 3 read a region in 32 bits whose end was below its "
         "begin: the difference taken modulo 2^32 was the 64-bit values' difference.",
         "Mask both to validBits; subtract modulo 2^validBits.")
{
    TimestampProperties props;
    props.validBits = 32u;
    CHECK(ElapsedNanoseconds(4207474416u, 111043540u, props) == 198536420.0);
    props.validBits = 36u;
    const uint64_t top = (1ull << 36) - 1ull;
    CHECK(ElapsedNanoseconds(top - 100u, 50u, props) == 151.0);
    props.validBits = 32u;
    CHECK(ElapsedNanoseconds(0u, 0xF0000000u, props) == 4026531840.0);   // all 32 bits count, the top one too
    props.validBits = 64u;
    CHECK(ElapsedNanoseconds(~0ull - 9u, 5u, props) == 15.0);
}

FRG_TEST("Bits above validBits are ignored",
         "Only validBits of the counter mean anything; what is above them is not the time.",
         "Mask before subtracting, always.")
{
    TimestampProperties props;
    props.validBits = 32u;
    const uint64_t begin = 0xFFFFFFFF00000064ull;   // low 32 bits: 100
    const uint64_t end = 0xAAAAAAAA000000C8ull;     // low 32 bits: 200
    CHECK(ElapsedNanoseconds(begin, end, props) == 100.0);
}

FRG_TEST("A timer is two queries a region",
         "A region is a begin and an end: region r is queries 2r and 2r + 1. A timer of nothing is a mistake, not a pool.",
         "vkCreateQueryPool of VK_QUERY_TYPE_TIMESTAMP and 2 * regions queries; 0 regions, InvalidArgument.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanTime(), "the GPU's queue writes no timestamps");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        GpuTimer timer = MakeTimer(*kit, 3u);
        CHECK(timer.Handle() != VK_NULL_HANDLE);
        CHECK(timer.Regions() == 3u);
        Result<GpuTimer> none = GpuTimer::Create(kit->gpu.device, 0u, TimestampProperties{});
        REQUIRE_FALSE(none);
        CHECK(none.GetError().Code() == ErrorCode::InvalidArgument);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A region past the last is a bug, and nothing is recorded for it",
         "A timer of 3 regions has queries 0 to 5: a timestamp for region 3 would go past the pool "
         "(VUID-vkCmdWriteTimestamp2-query-04903), and a GPU that runs it may write past the pool or crash. A bug, not "
         "a failure: "
         "FRG_ASSERT, and Vulkan never sees it.",
         "Begin and End: FRG_ASSERT that the region is below Regions(), and return before recording anything.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanTime(), "the GPU's queue writes no timestamps");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        GpuTimer timer = MakeTimer(*kit, 3u);
        FRG::Test::ExpectAssertions expect;   // each failed assert is counted here instead of ending the run
        // Recorded and never submitted: if a write past the pool reaches Vulkan, the layer reports it here, and the GPU
        // never runs it.
        Result<VkCommandBuffer> made = kit->pool->AllocatePrimary();
        REQUIRE_MESSAGE(made, (made ? "" : made.GetError().Detail()));
        const VkCommandBuffer cb = *made;
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        REQUIRE(vkBeginCommandBuffer(cb, &begin) == VK_SUCCESS);
        timer.Reset(cb);
        timer.Begin(cb, 3u);
        CHECK_MESSAGE(expect.Count() == 1u, "Begin of region 3 of a timer of 3 did not assert");
        timer.End(cb, 3u);
        CHECK_MESSAGE(expect.Count() == 2u, "End of region 3 of a timer of 3 did not assert");
        timer.Begin(cb, 2u);
        timer.End(cb, 2u);
        CHECK_MESSAGE(expect.Count() == 2u, "region 2, the last, asserted");
        REQUIRE(vkEndCommandBuffer(cb) == VK_SUCCESS);
        vkFreeCommandBuffers(kit->gpu.device.Handle(), kit->pool->Handle(), 1u, &cb);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A region times the work between its begin and its end",
         "Lesson 80, Step 2 measured a dispatch taking longer with more steps, about twice as long for twice the steps. "
         "A region around 65,535 groups must take longer "
         "than one around a single group.",
         "Reset; Begin at TOP_OF_PIPE into query 2r; the work; End at BOTTOM_OF_PIPE into 2r + 1; Read: each region's "
         "two values through ElapsedNanoseconds.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanTime(), "the GPU's queue writes no timestamps");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        GpuTimer timer = MakeTimer(*kit, 2u);
        Fill work(*kit, 65535u);   // the most groups every GPU must take in x: far more work than one group
        RunChecked(*kit, [&](VkCommandBuffer cb) {
            work.Record(cb, 1u);  // untimed: a GPU may do work once, at a pipeline's first dispatch (Lesson 80, Step 4)
            timer.Reset(cb);
            timer.Begin(cb, 0u);
            work.Record(cb, 1u);
            timer.End(cb, 0u);
            timer.Begin(cb, 1u);
            work.Record(cb, 65535u);
            timer.End(cb, 1u);
        });
        Result<std::vector<std::optional<double>>> times = timer.Read();
        REQUIRE_MESSAGE(times, (times ? "" : times.GetError().Detail()));
        REQUIRE(times->size() == 2u);
        REQUIRE((*times)[0].has_value());
        REQUIRE((*times)[1].has_value());
        CHECK(*(*times)[0] >= 0.0);
        CHECK_MESSAGE(*(*times)[1] > *(*times)[0], "65,535 groups took " << *(*times)[1] << " ns, one group " << *(*times)[0]);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A region not written reads as nothing, and the read does not wait for it",
         "Lesson 80 measured queries reset and never written: unavailable, their values left untouched. Asked to wait "
         "for them, a read could wait for ever.",
         "WITH_AVAILABILITY, no WAIT; a region whose begin or end is not available is nullopt.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanTime(), "the GPU's queue writes no timestamps");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        GpuTimer timer = MakeTimer(*kit, 3u);
        Fill work(*kit, 1u);
        RunChecked(*kit, [&](VkCommandBuffer cb) {
            timer.Reset(cb);
            timer.Begin(cb, 0u);
            work.Record(cb, 1u);
            timer.End(cb, 0u);
            timer.Begin(cb, 2u);   // region 2 begun and never ended; region 1 never touched
        });
        Result<std::vector<std::optional<double>>> times = timer.Read();
        REQUIRE_MESSAGE(times, (times ? "" : times.GetError().Detail()));
        REQUIRE(times->size() == 3u);
        CHECK((*times)[0].has_value());
        CHECK_FALSE((*times)[1].has_value());
        CHECK_FALSE((*times)[2].has_value());
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Reset makes every region unavailable again",
         "A query must be reset before its first write and before every later one: Lesson 80 measured the layer "
         "reporting VUID-vkCmdWriteTimestamp2-None-03864 for a new pool's queries written with no reset. After the "
         "reset the old times are gone, not stale.",
         "vkCmdResetQueryPool of all 2 * regions queries.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanTime(), "the GPU's queue writes no timestamps");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        GpuTimer timer = MakeTimer(*kit, 2u);
        Fill work(*kit, 1u);
        RunChecked(*kit, [&](VkCommandBuffer cb) {
            timer.Reset(cb);
            for (uint32_t r = 0; r < 2u; ++r)
            {
                timer.Begin(cb, r);
                work.Record(cb, 1u);
                timer.End(cb, r);
            }
        });
        Result<std::vector<std::optional<double>>> before = timer.Read();
        REQUIRE(before);
        CHECK((*before)[1].has_value());
        RunChecked(*kit, [&](VkCommandBuffer cb) { timer.Reset(cb); });
        Result<std::vector<std::optional<double>>> after = timer.Read();
        REQUIRE(after);
        CHECK_FALSE((*after)[0].has_value());
        CHECK_FALSE((*after)[1].has_value());
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A region longer than its frame is reported",
         "A region inside a frame cannot take longer than the frame: such a number is a wrap mishandled or a query read "
         "wrong, not slow work.",
         "Each region against the frame's time.")
{
    const std::vector<TimedRegion> regions = {{"shadow", 2'000'000.0}, {"broken", 900'000'000.0}};
    const std::vector<std::string> p = ValidateTimings(regions, 16'000'000.0);
    REQUIRE(p.size() == 1u);
    CHECK(p[0] == "broken: longer than the frame containing it; suspect a counter wrap");
}

FRG_TEST("A region of no time, or less, is reported",
         "An end at or before its begin is not a duration: a query never written, read as whatever was there.",
         "At or below 0 ns.")
{
    const std::vector<TimedRegion> regions = {{"bad", -5.0}, {"empty", 0.0}};
    const std::vector<std::string> p = ValidateTimings(regions, 16'000'000.0);
    REQUIRE(p.size() == 2u);
    CHECK(p[0] == "bad: not a duration; the query was probably never written");
    CHECK(p[1] == "empty: not a duration; the query was probably never written");
}

FRG_TEST("Plausible timings produce nothing",
         "A check that fires on correct times teaches its reader to ignore it.",
         "Above 0, and no longer than the frame.")
{
    const std::vector<TimedRegion> regions = {{"shadow", 2'000'000.0}, {"gbuffer", 16'000'000.0}};
    CHECK(ValidateTimings(regions, 16'000'000.0).empty());
}

FRG_TEST("The first sample is taken as it is",
         "There is nothing to blend it with; starting from 0 would show the first frames far too fast.",
         "No previous: the sample.")
{
    CHECK(SmoothedEstimate(std::nullopt, 5.0, 0.1) == 5.0);
}

FRG_TEST("Later samples are blended",
         "Lesson 80, Step 2 measured one dispatch's time varying from run to run: a single frame's time jumps, the "
         "average moves slowly.",
         "previous + alpha * (sample - previous).")
{
    CHECK(std::abs(SmoothedEstimate(10.0, 20.0, 0.1) - 11.0) < 1e-12);
    CHECK(std::abs(SmoothedEstimate(10.0, 20.0, 1.0) - 20.0) < 1e-12);
}

} // TEST_SUITE
