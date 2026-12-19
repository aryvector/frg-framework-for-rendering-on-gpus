// Lesson 80's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 80 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Profiling/Timestamps.cpp), which is linked first, so the answer's
// definitions are what runs.
// Steps 8 to 10 run on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357,
// through the engine's own Instance, Device, allocator, buffer and ImmediateSubmit, under FRG's messenger (it returns
// VK_FALSE: a reported call goes on).
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Profiling/Timestamps.hpp>
#include <Resources/Buffer.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <optional>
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
// The course's GPU through the engine: an instance with validation, a device, an allocator, a command pool for the
// graphics family, and a buffer of 4 MiB to fill (the work a region times).
struct Gpu
{
    Instance instance;
    Device device;
    std::optional<MemoryAllocator> allocator;
    std::optional<CommandPool> pool;
    std::optional<Buffer> buffer;
};
Gpu& G()
{
    static std::unique_ptr<Gpu> g = [] {
        auto instance = InstanceBuilder().SetApplicationName("lesson 80 traces").SetValidation(true).Build();
        if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
        auto device = DeviceBuilder().SetPresentRequired(false).Build(*instance);
        if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
        auto p = std::unique_ptr<Gpu>(new Gpu{std::move(instance).Value(), std::move(device).Value(), {}, {}, {}});
        auto allocator = AllocatorBuilder().Build(p->device);
        if (!allocator) { std::printf("no allocator: %s\n", allocator.GetError().Detail().c_str()); std::exit(2); }
        p->allocator.emplace(std::move(allocator).Value());
        CommandPoolDesc desc;
        desc.queueFamily = p->device.GraphicsQueue().FamilyIndex();
        auto pool = CommandPool::Create(p->device, desc);
        if (!pool) { std::printf("no pool: %s\n", pool.GetError().Detail().c_str()); std::exit(2); }
        p->pool.emplace(std::move(pool).Value());
        auto b = BufferBuilder().SetSize(4u << 20).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                     .SetMemory(MemoryUsage::DeviceLocal).Build(p->device, *p->allocator);
        if (!b) { std::printf("no buffer: %s\n", b.GetError().Detail().c_str()); std::exit(2); }
        p->buffer.emplace(std::move(b).Value());
        return p;
    }();
    return *g;
}
// Each query's availability, read straight from the pool (not the page's code: it checks what the comments say).
std::vector<uint64_t> Available(const GpuTimer& timer)
{
    std::vector<uint64_t> w(4u * timer.Regions(), 7u);
    vkGetQueryPoolResults(G().device.Handle(), timer.Handle(), 0u, 2u * timer.Regions(), w.size() * 8u, w.data(), 16u,
                          VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
    std::vector<uint64_t> a;
    for (size_t q = 0; q < w.size() / 2u; ++q) a.push_back(w[2u * q + 1u]);
    return a;
}
// Assertions counted instead of ending the program, as the tests' ExpectAssertions does.
struct Asserts
{
    std::vector<std::string> fired;
    Asserts() { SetAssertHandler([this](const AssertionInfo& i) { fired.push_back(i.message); }); }
    ~Asserts() { SetAssertHandler(nullptr); }
};
bool Has(const std::string& text, const char* part) { return text.find(part) != std::string::npos; }
} // namespace

// ---- Steps 2 to 4: the page's arithmetic on renders/make.out's numbers

TRACE(byhand_steps2to4)
{
    const double runs[] = {31.52, 38.76, 28.33, 40.57, 29.56, 36.34, 24.04, 24.00, 25.68, 26.23};
    double lo = 1e9, hi = 0.0;
    for (double r : runs) { lo = r < lo ? r : lo; hi = r > hi ? r : hi; }
    CHECK(lo == 24.00 && hi == 40.57 && hi / lo > 1.65 && hi / lo < 1.75);        // 1.7 times
    const double steps[] = {6.01, 11.92, 23.57, 47.28};
    for (int k = 0; k < 3; ++k) CHECK(steps[k + 1] / steps[k] > 1.975 && steps[k + 1] / steps[k] < 2.015);   // 1.98 to 2.01
    CHECK(steps[2] / steps[1] < 1.98 && steps[3] / steps[2] > 2.005);              // the ends of that range
    CHECK(4294967296.0 / 1e9 > 4.29 && 4294967296.0 / 1e9 < 4.3);                  // 4.29 seconds
    CHECK(24134400.0 / 1e6 > 24.1 && 4294967296.0 / 24134400.0 > 177.5 && 4294967296.0 / 24134400.0 < 178.5);   // about 24 ms, once in 178
    CHECK(103.45 - 103.39 > 0.059 && 103.45 - 103.39 < 0.061);                     // 0.06 ms
    CHECK(5.85 - 0.03 > 5.815 && 5.85 - 0.03 < 5.825);                             // some 5.8 ms more
}

// ---- Step 7

TRACE(step7)
{
    TimestampProperties props;                                    // period 1 ns a tick, validBits 64: the defaults
    CHECK(props.period == 1.0f && props.validBits == 64u);
    props.validBits = 32u;                                        // a counter of 32 bits: after 4294967295 comes 0
    double a = ElapsedNanoseconds(100u, 350u, props);             // a: 250
    CHECK(a == 250.0);
    double b = ElapsedNanoseconds(4294967290u, 4u, props);        // b: 10: 6 ticks to reach 0, then 4 more
    CHECK(b == 10.0);
    WRONG("wrap_not_masked", b == double(18446744069414584330ull));
    WRONG("mask_short", b == 10.0);
    double c = ElapsedNanoseconds(0x100000064u, 0x2000000C8u, props);   // c: 100: only the low 32 bits, 100 and 200, count
    CHECK(c == 100.0);
    WRONG("mask_short", c == 100.0);
    props.period = 2.5f;                                          // a tick of 2.5 ns
    double d = ElapsedNanoseconds(100u, 500u, props);             // d: 1000: 400 ticks
    CHECK(d == 1000.0);
    WRONG("period_ignored", d == 400.0);
}

TRACE(byhand_step7_table)
{
    TimestampProperties props;
    props.validBits = 36u;
    CHECK((1ull << 36) - 101u == 68719476635ull);
    CHECK(ElapsedNanoseconds((1ull << 36) - 101u, 50u, props) == 151.0);
    WRONG("mask_short", ElapsedNanoseconds((1ull << 36) - 101u, 50u, props) == 151.0);
    props.validBits = 32u;
    CHECK(0xF0000000u == 4026531840u);
    CHECK(ElapsedNanoseconds(0u, 0xF0000000u, props) == 4026531840.0);
    WRONG("mask_short", ElapsedNanoseconds(0u, 0xF0000000u, props) == 1879048192.0);
    props.validBits = 64u;
    CHECK(ElapsedNanoseconds(~0ull - 9u, 5u, props) == 15.0);
    WRONG("mask_short", ElapsedNanoseconds(~0ull - 9u, 5u, props) == 15.0);
    // the table's fourth row, the wrap test's first pair; in float the product loses it
    props.validBits = 32u;
    CHECK(ElapsedNanoseconds(4207474416u, 111043540u, props) == 198536420.0);
    CHECK(4294967295ull - 4207474416ull == 87492879ull && 87492879ull + 1ull + 111043540ull == 198536420ull);
    WRONG("mask_short", ElapsedNanoseconds(4207474416u, 111043540u, props) == 198536420.0);
    WRONG("float_ticks", ElapsedNanoseconds(4207474416u, 111043540u, props) == 198536416.0);
    CHECK(double(float(198536420.0)) == 198536416.0 && double(float(16777216.0)) == 16777216.0);
    CHECK(double(float(16777217.0)) != 16777217.0);                 // whole numbers exact only up to 2^24
    // Step 3's region, read in 32 bits (renders/make.out, case 5): the 64-bit values' difference
    props.validBits = 32u;
    CHECK(ElapsedNanoseconds(4279490216u, 8657320u, props) == double(2642929609087400ull - 2642929584953000ull));
    CHECK(2642929609087400ull - 2642929584953000ull == 24134400u);
    CHECK(8657320ll - 4279490216ll + 4294967296ll == 24134400ll);   // Step 3: add 2^32 until not negative
}

// ---- Step 8

TRACE(step8)
{
    const Device& device = G().device;   //~
    uint32_t n = 0u;   //~
    vkGetPhysicalDeviceQueueFamilyProperties(device.PhysicalHandle(), &n, nullptr);   //~
    CHECK(n == 1u);
    Result<TimestampProperties> t = QueryTimestampProperties(device.PhysicalHandle(), 0u);
                                                      // t: a value: period 1, validBits 64: the course's GPU's family 0
    CHECK(t.HasValue() && t->period == 1.0f && t->validBits == 64u);
    WRONG("bits_always_64", t.HasValue() && t->validBits == 64u);
    Result<TimestampProperties> none = QueryTimestampProperties(device.PhysicalHandle(), 1u);
                                                      // none: InvalidArgument, "queue family 1 does not exist"
    CHECK(!none.HasValue() && none.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(Has(none.GetError().Detail(), "queue family 1 does not exist"));
}

// ---- Step 9

TRACE(step9)
{
    const Device& device = G().device;   //~
    CommandPool& pool = *G().pool;   //~
    Buffer& buffer = *G().buffer;   //~
    Result<TimestampProperties> t = QueryTimestampProperties(device.PhysicalHandle(), 0u);   //~
    Result<GpuTimer> made = GpuTimer::Create(device, 2u, *t);
                                                      // made: a timer of 2 regions: a pool of 4 timestamp queries
    CHECK(made.HasValue());
    GpuTimer timer = std::move(made).Value();         // timer.Regions(): 2; timer.Handle(): the pool, not null
    CHECK(timer.Regions() == 2u && timer.Handle() != VK_NULL_HANDLE);
    // the pool's size, as the layer reads it: a write to query 4, recorded and never submitted   //~
    Result<VkCommandBuffer> made_dry = pool.AllocatePrimary();   //~
    const VkCommandBuffer dry = *made_dry;   //~
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};   //~
    vkBeginCommandBuffer(dry, &bi);   //~
    vkCmdWriteTimestamp2(dry, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, timer.Handle(), 4u);   //~
    vkEndCommandBuffer(dry);   //~
    vkFreeCommandBuffers(device.Handle(), pool.Handle(), 1u, &dry);   //~
    CHECK(Has(LastValidationErrorOnThisThread(), "query (4) is not lower than the number of queries (4)"));
    const uint64_t errors = ValidationErrorsOnThisThread();   //~
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        timer.Reset(cb);                              // queries 0 to 3: reset, when this command runs
        timer.Begin(cb, 0u);                          // query 0: the counter, at TOP_OF_PIPE
        vkCmdFillBuffer(cb, buffer.Handle(), 0u, VK_WHOLE_SIZE, 0u);   // the work: 4 MiB of zeros
        timer.End(cb, 0u);                            // query 1: the counter, once the fill is done
    });                                               // ran: success; queries 0 and 1 available, 2 and 3 not
    CHECK(ran.HasValue());
    CHECK((Available(timer) == std::vector<uint64_t>{1u, 1u, 0u, 0u}));
    CHECK(ValidationErrorsOnThisThread() == errors);   // the layer: nothing, the read of queries 2 and 3 included; None-09401 would name a query never reset
}

TRACE(byhand_step9)
{
    const Device& device = G().device;
    CommandPool& pool = *G().pool;
    Result<TimestampProperties> t = QueryTimestampProperties(device.PhysicalHandle(), 0u);
    Result<GpuTimer> made = GpuTimer::Create(device, 2u, *t);
    GpuTimer timer = std::move(made).Value();
    // Begin(cb, 2u) on a timer of 2 regions: the assertion, and nothing recorded (no layer message, the run succeeds)
    const std::string before = LastValidationErrorOnThisThread();
    Asserts asserts;
    // recorded and never submitted, as the tests do: a write past the pool must not run under FRG's messenger
    Result<VkCommandBuffer> made_cb = pool.AllocatePrimary();
    const VkCommandBuffer cb = *made_cb;
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(cb, &bi);
    timer.Reset(cb);
    timer.Begin(cb, 2u);
    vkEndCommandBuffer(cb);
    vkFreeCommandBuffers(device.Handle(), pool.Handle(), 1u, &cb);
    CHECK(asserts.fired == std::vector<std::string>{"a region past the timer's last"});
    CHECK(LastValidationErrorOnThisThread() == before);
    WRONG("begin_no_check", asserts.fired.empty() && Has(LastValidationErrorOnThisThread(), "VUID-vkCmdWriteTimestamp2-query-04903"));
    WRONG("begin_no_check", Has(LastValidationErrorOnThisThread(), "query (4) is not lower than the number of queries (4)"));
    // Create with 0 regions
    Result<GpuTimer> none = GpuTimer::Create(device, 0u, *t);
    CHECK(!none.HasValue() && none.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(Has(none.GetError().Detail(), "a timer of 0 regions"));
    // Region 1 is queries 2 and 3
    Result<void> ran1 = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        timer.Reset(cb);
        timer.Begin(cb, 1u);
        timer.End(cb, 1u);
    });
    CHECK(ran1.HasValue());
    CHECK((Available(timer) == std::vector<uint64_t>{0u, 0u, 1u, 1u}));
}

// ---- Step 10

TRACE(step10)
{
    const Device& device = G().device;   //~
    CommandPool& pool = *G().pool;   //~
    Buffer& buffer = *G().buffer;   //~
    Result<TimestampProperties> t = QueryTimestampProperties(device.PhysicalHandle(), 0u);   //~
    GpuTimer timer = GpuTimer::Create(device, 2u, *t).Value();   //~
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {   //~
        timer.Reset(cb);   //~
        timer.Begin(cb, 0u);   //~
        vkCmdFillBuffer(cb, buffer.Handle(), 0u, VK_WHOLE_SIZE, 0u);   //~
        timer.End(cb, 0u);   //~
    });   //~
    CHECK(ran.HasValue());
    Result<std::vector<std::optional<double>>> times = timer.Read();
                                             // times: 2 entries: [0] the fill's time, above 0 ns; [1] nothing
    CHECK(times.HasValue() && times->size() == 2u && (*times)[0].has_value() && *(*times)[0] > 0.0 && !(*times)[1].has_value());
    WRONG("not_ready_error", !times.HasValue() && times.GetError().Code() == ErrorCode::VulkanCallFailed);
    WRONG("swapped", times.HasValue() && (*times)[0].has_value() && *(*times)[0] > 1.8e19);
    WRONG("one_too_many", times.HasValue() && times->size() == 3u);
    ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) { timer.Reset(cb); });
    times = timer.Read();                    // times: 2 entries, both nothing: every query reset, none written
    CHECK(ran.HasValue() && times.HasValue() && times->size() == 2u && !(*times)[0].has_value() && !(*times)[1].has_value());
}

TRACE(byhand_step10)
{
    const Device& device = G().device;
    CommandPool& pool = *G().pool;
    Result<TimestampProperties> t = QueryTimestampProperties(device.PhysicalHandle(), 0u);
    GpuTimer timer = GpuTimer::Create(device, 2u, *t).Value();
    // Region 1 begun and never ended, region 0 written whole
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        timer.Reset(cb);
        timer.Begin(cb, 0u);
        timer.End(cb, 0u);
        timer.Begin(cb, 1u);
    });
    CHECK(ran.HasValue());
    CHECK((Available(timer) == std::vector<uint64_t>{1u, 1u, 1u, 0u}));
    Result<std::vector<std::optional<double>>> times = timer.Read();
    CHECK(times.HasValue() && (*times)[0].has_value() && !(*times)[1].has_value());
    WRONG("begin_avail_only", times.HasValue() && (*times)[1].has_value());
    WRONG("avail_ignored", times.HasValue() && (*times)[1].has_value());
    // The words: region k's begin is word 4k, its availability 4k + 1, its end 4k + 2, that availability 4k + 3
    const uint32_t k = 1u;
    CHECK(4u * k + 3u == 7u && 4u * k == 4u);
}

// ---- Step 11

TRACE(step11)
{
    std::vector<TimedRegion> frame = {{"shadow", 2'000'000.0}, {"sky", 0.0}, {"lights", 20'000'000.0}};
    std::vector<std::string> p = ValidateTimings(frame, 16'000'000.0);
                                   // p: "sky: not a duration; the query was probably never written",
                                   //    "lights: longer than the frame containing it; suspect a counter wrap"
    CHECK((p == std::vector<std::string>{"sky: not a duration; the query was probably never written",
                                         "lights: longer than the frame containing it; suspect a counter wrap"}));
    WRONG("zero_allowed", (p == std::vector<std::string>{"lights: longer than the frame containing it; suspect a counter wrap"}));
    double s = SmoothedEstimate(std::nullopt, 8.0, 0.1);          // s: 8: the first sample, as it is
    CHECK(s == 8.0);
    WRONG("first_from_zero", s > 0.79 && s < 0.81);
    s = SmoothedEstimate(s, 18.0, 0.1);                           // s: 9: a tenth of the way from 8 to 18
    CHECK(s > 8.999999 && s < 9.000001);
    WRONG("weights_swapped", s > 16.999999 && s < 17.000001);
}

TRACE(byhand_step11)
{
    const std::vector<TimedRegion> whole = {{"gbuffer", 16'000'000.0}};
    CHECK(ValidateTimings(whole, 16'000'000.0).empty());
    WRONG("frame_ge", (ValidateTimings(whole, 16'000'000.0) == std::vector<std::string>{
                          "gbuffer: longer than the frame containing it; suspect a counter wrap"}));
    CHECK(ValidateTimings({{"a", -5.0}}, 16'000'000.0) == std::vector<std::string>{"a: not a duration; the query was probably never written"});
    CHECK(SmoothedEstimate(8.0, 18.0, 1.0) == 18.0);
    CHECK(ValidateTimings({}, 16'000'000.0).empty());
}
