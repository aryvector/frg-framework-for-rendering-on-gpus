// Lesson 123's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 123 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/RayTracing/ShaderBindingTable.cpp), which is linked first, so the
// answer's definitions are what runs; the reference engine supplies the earlier lessons (Lesson 114's AlignUp).
// Steps 9 to 11 need no GPU: the limits are written in, as the tests write them. Step 8's QuerySbtLimits runs on this
// machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) through the engine's own Instance and Device.
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <RayTracing/AccelerationInputs.hpp>
#include <RayTracing/ShaderBindingTable.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::RayTracing;

namespace
{
using V = std::vector<std::string>;

[[noreturn]] void Stop(const char* what, const std::string& detail)
{
    std::printf("%s: %s\n", what, detail.c_str());
    std::exit(2);
}

// The course's GPU through the engine: one instance with validation and one device. Never destroyed: the process
// ends after the traces.
struct Gpu
{
    Instance instance;
    Device device;
};
Gpu& G()
{
    static Gpu* g = [] {
        auto instance = InstanceBuilder().SetApplicationName("lesson 123 traces").SetValidation(true).Build();
        if (!instance) Stop("no instance", instance.GetError().Detail());
        auto device = DeviceBuilder().SetPresentRequired(false).Build(*instance);
        if (!device) Stop("no device", device.GetError().Detail());
        return new Gpu{std::move(instance).Value(), std::move(device).Value()};
    }();
    return *g;
}

bool Is(const SbtRegion& r, VkDeviceSize offset, VkDeviceSize stride, VkDeviceSize size)
{
    return r.offset == offset && r.stride == stride && r.size == size;
}
bool Is(const VkStridedDeviceAddressRegionKHR& r, VkDeviceAddress address, VkDeviceSize stride, VkDeviceSize size)
{
    return r.deviceAddress == address && r.stride == stride && r.size == size;
}
bool AllZero(const std::vector<std::byte>& t)
{
    for (std::byte b : t)
        if (b != std::byte(0)) return false;
    return true;
}
// Bytes first to last (inclusive) all hold v.
bool Bytes(const std::vector<std::byte>& t, size_t first, size_t last, int v)
{
    for (size_t i = first; i <= last; ++i)
        if (t[i] != std::byte(v)) return false;
    return true;
}
std::vector<std::byte> FourHandles()
{
    std::vector<std::byte> handles(4 * 32);
    for (size_t b = 0; b < handles.size(); ++b) handles[b] = std::byte(b / 32 * 16 + 1);
    return handles;
}
const char* const kRaygenOff = "the ray generation region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32 "
                               "(VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682)";
const char* const kMissOff = "the miss region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32 "
                             "(VUID-vkCmdTraceRaysKHR-pMissShaderBindingTable-03685)";
const char* const kHitOff = "the hit region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32 "
                            "(VUID-vkCmdTraceRaysKHR-pHitShaderBindingTable-03689)";
} // namespace

// ---------------------------------------------------------------- Step 8: the limits and the regions
TRACE(step8)
{
    VkPhysicalDevice physicalDevice = G().device.PhysicalHandle();   //~
    SbtLimits limits = QuerySbtLimits(physicalDevice);   // limits: handleSize 32, handleAlignment 16,
                                                         //   baseAlignment 32, maxStride 16384
    CHECK(limits.handleSize == 32u && limits.handleAlignment == 16u && limits.baseAlignment == 32u &&
          limits.maxStride == 16384u);
    SbtRegion raygen{0, 32, 32};
    VkStridedDeviceAddressRegionKHR g = StridedRegion(raygen, 0x10000);     // g: 0x10000, stride 32, size 32
    CHECK(Is(g, 0x10000u, 32u, 32u));
    SbtRegion hit{64, 32, 96};
    VkStridedDeviceAddressRegionKHR h = StridedRegion(hit, 0x10000);        // h: 0x10040, stride 32, size 96
    CHECK(Is(h, 0x10040u, 32u, 96u));
    SbtRegion callable{160, 32, 0};
    VkStridedDeviceAddressRegionKHR c = StridedRegion(callable, 0x10000);   // c: 0, stride 0, size 0
    CHECK(Is(c, 0u, 0u, 0u));
}

TRACE(byhand_step8)
{
    // Also required: Lesson 114's AlignUp takes an alignment of 0 to 0, not to the value.
    CHECK(AlignUp(36u, 0u) == 0u);
    CHECK(AlignUp(36u, 32u) == 64u);
    // The plan does not: an alignment of 0 leaves the value (Step 9's last row, the helper's work).
    SbtLimits l;
    l.handleSize = 32u;
    CHECK(PlanSbt(l, 1, 2, 0, 4).raygen.size == 36u);
    // The limits are all 0 until read.
    const SbtLimits never;
    CHECK(never.handleSize == 0u && never.handleAlignment == 0u && never.baseAlignment == 0u && never.maxStride == 0u);
}

// ---------------------------------------------------------------- Step 9: the plan
TRACE(step9)
{
    SbtLimits course{32, 16, 32, 16384};         // the course's GPU's limits, as Step 8 read them
    SbtLayout plan = PlanSbt(course, 1, 3, 0);
        // plan: raygen {0, 32, 32}, miss {32, 32, 32}, hit {64, 32, 96}, callable {160, 32, 0}; totalSize 160
    CHECK(Is(plan.raygen, 0u, 32u, 32u) && Is(plan.miss, 32u, 32u, 32u) && Is(plan.hit, 64u, 32u, 96u) &&
          Is(plan.callable, 160u, 32u, 0u) && plan.totalSize == 160u);
    SbtLayout data = PlanSbt(course, 1, 3, 0, 8);
        // data: raygen {0, 64, 64}, miss {64, 48, 48}, hit {128, 48, 144}, callable {288, 48, 0}; totalSize 272
    CHECK(Is(data.raygen, 0u, 64u, 64u) && Is(data.miss, 64u, 48u, 48u) && Is(data.hit, 128u, 48u, 144u) &&
          Is(data.callable, 288u, 48u, 0u) && data.totalSize == 272u);
    WRONG("raygen_not_rounded", Is(data.raygen, 0u, 48u, 48u) && data.miss.offset == 64u);
}

TRACE(byhand_step9)
{
    SbtLimits common{32, 32, 64, 4096};
    // Row 1: PlanSbt(common, 2, 3, 1)
    const SbtLayout a = PlanSbt(common, 2, 3, 1);
    CHECK(Is(a.raygen, 0u, 64u, 64u) && Is(a.miss, 64u, 32u, 64u) && Is(a.hit, 128u, 32u, 96u) &&
          Is(a.callable, 256u, 32u, 32u) && a.totalSize == 288u);
    // Row 2: PlanSbt(common, 0, 2, 1)
    const SbtLayout b = PlanSbt(common, 0, 2, 1);
    CHECK(Is(b.miss, 64u, 32u, 0u) && b.hit.offset == 64u && b.callable.offset == 128u && b.totalSize == 160u);
    // Row 3: PlanSbt(common, 2, 3, 0)
    const SbtLayout c = PlanSbt(common, 2, 3, 0);
    CHECK(Is(c.callable, 256u, 32u, 0u) && c.totalSize == 224u);
    WRONG("empty_moves_end", c.totalSize == 256u);
    // Row 4: only handleSize 32 set, 4 bytes of data
    SbtLimits handleOnly;
    handleOnly.handleSize = 32u;
    const SbtLayout d = PlanSbt(handleOnly, 1, 2, 0, 4);
    CHECK(Is(d.raygen, 0u, 36u, 36u) && Is(d.miss, 36u, 36u, 36u) && Is(d.hit, 72u, 36u, 72u) && d.totalSize == 144u);
    // By hand 1: 8 bytes of data at a handle alignment of 32
    CHECK(PlanSbt(common, 1, 1, 0, 8).hit.stride == 64u);
}

// ---------------------------------------------------------------- Step 10: the check
TRACE(step10)
{
    SbtLimits course{32, 16, 32, 16384};
    SbtLayout plan = PlanSbt(course, 1, 3, 0);    // raygen {0, 32, 32}, miss {32, 32, 32}, hit {64, 32, 96}
    std::vector<std::string> placed = ValidateSbt(plan, course, 0x10000);   // placed: empty
    CHECK(placed.empty());
    WRONG("end_ge", placed == V{"the hit region ends at byte 160, past the table's 160 "
                                "(VUID-VkStridedDeviceAddressRegionKHR-size-04631)"});
    std::vector<std::string> off = ValidateSbt(plan, course, 0x10010);
        // off, three sentences, in this order:
        //   "the ray generation region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32
        //    (VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682)"
        //   "the miss region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32
        //    (VUID-vkCmdTraceRaysKHR-pMissShaderBindingTable-03685)"
        //   "the hit region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32
        //    (VUID-vkCmdTraceRaysKHR-pHitShaderBindingTable-03689)"
    CHECK((off == V{kRaygenOff, kMissOff, kHitOff}));
    WRONG("first_only", off == V{kRaygenOff});
    WRONG("offset_alone", off.empty());
}

TRACE(byhand_step10)
{
    const SbtLimits course{32, 16, 32, 16384};
    const SbtLayout plan = PlanSbt(course, 1, 3, 0);
    // Row: the miss region moved to offset 48
    SbtLayout moved = plan;
    moved.miss.offset = 48u;
    CHECK((ValidateSbt(moved, course, 0x10000u) == V{kMissOff}));
    // Row: every stride 40, the ray generation size 40 too, the total 1000
    SbtLayout forty = PlanSbt(course, 1, 1, 1);
    forty.miss.stride = forty.hit.stride = forty.callable.stride = 40u;
    forty.raygen.stride = forty.raygen.size = 40u;
    forty.totalSize = 1000u;
    CHECK((ValidateSbt(forty, course, 0x10000u) ==
           V{"the miss stride 40 is not a multiple of shaderGroupHandleAlignment, 16 (VUID-vkCmdTraceRaysKHR-stride-03686)",
             "the hit stride 40 is not a multiple of shaderGroupHandleAlignment, 16 (VUID-vkCmdTraceRaysKHR-stride-03690)",
             "the callable stride 40 is not a multiple of shaderGroupHandleAlignment, 16 (VUID-vkCmdTraceRaysKHR-stride-03694)"}));
    // Rows: the hit stride 16400, the miss stride 16384; then the hit stride 16408
    SbtLayout big = PlanSbt(course, 1, 1, 0);
    big.miss.stride = 16384u;
    big.hit.stride = 16400u;
    big.totalSize = 100000u;
    CHECK((ValidateSbt(big, course, 0x10000u) ==
           V{"the hit stride 16400 exceeds maxShaderGroupStride, 16384 (VUID-vkCmdTraceRaysKHR-stride-04035)"}));
    big.hit.stride = 16408u;
    CHECK((ValidateSbt(big, course, 0x10000u) ==
           V{"the hit stride 16408 is not a multiple of shaderGroupHandleAlignment, 16 (VUID-vkCmdTraceRaysKHR-stride-03690)",
             "the hit stride 16408 exceeds maxShaderGroupStride, 16384 (VUID-vkCmdTraceRaysKHR-stride-04035)"}));
    // Row: Step 3's hit region, {64, 64, 192}
    SbtLayout twice = plan;
    twice.hit.stride = 64u;
    twice.hit.size = 192u;
    CHECK((ValidateSbt(twice, course, 0x10000u) ==
           V{"the hit region ends at byte 256, past the table's 160 (VUID-VkStridedDeviceAddressRegionKHR-size-04631)"}));
    // Row: the ray generation stride 16, its size 32
    SbtLayout gen = PlanSbt(course, 1, 1, 0);
    gen.raygen.stride = 16u;
    CHECK((ValidateSbt(gen, course, 0x10000u) ==
           V{"the ray generation region's size 32 is not its stride 16 (VUID-vkCmdTraceRaysKHR-size-04023)"}));
    // Row: the ray generation size 0
    gen.raygen.size = 0u;
    CHECK((ValidateSbt(gen, course, 0x10000u) == V{"the ray generation region is empty: a trace reads its one record from it"}));
    // Row: limits never read
    CHECK((ValidateSbt(PlanSbt(SbtLimits{}, 1, 1, 0), SbtLimits{}, 0x10010u) ==
           V{"shaderGroupHandleSize is 0: the limits were never read"}));
    // Row: both alignments 0
    SbtLimits z;
    z.handleSize = 32u;
    z.maxStride = 16384u;
    CHECK(ValidateSbt(PlanSbt(z, 1, 2, 0, 4), z, 0x10004u).empty());
    // By hand 2: four faults, six sentences
    SbtLayout four = PlanSbt(course, 1, 1, 0);
    four.raygen.stride = 16u;
    four.hit.stride = 40u;
    four.hit.size = 400u;
    const V six = ValidateSbt(four, course, 0x10010u);
    CHECK(six.size() == 6u);
    CHECK(six.size() == 6u && six[0].find("the ray generation region starts 16 bytes past") == 0u &&
          six[1].find("the miss region starts 16 bytes past") == 0u && six[2].find("the hit region starts 16 bytes past") == 0u &&
          six[3].find("the hit stride 40 is not a multiple") == 0u &&
          six[4].find("the hit region ends at byte 464, past the table's 96") == 0u &&
          six[5].find("the ray generation region's size 32 is not its stride 16") == 0u);
}

// ---------------------------------------------------------------- Step 11: filling
TRACE(step11)
{
    SbtLimits course{32, 16, 32, 16384};
    SbtLayout plan = PlanSbt(course, 1, 2, 1, 8);
        // plan: raygen {0, 64, 64}, miss {64, 48, 48}, hit {128, 48, 96}, callable {224, 48, 48}; totalSize 272
    CHECK(Is(plan.raygen, 0u, 64u, 64u) && Is(plan.miss, 64u, 48u, 48u) && Is(plan.hit, 128u, 48u, 96u) &&
          Is(plan.callable, 224u, 48u, 48u) && plan.totalSize == 272u);
    std::vector<std::byte> handles(4 * 32);         // four groups' handles, 32 bytes each, in group order
    for (size_t b = 0; b < handles.size(); ++b)
        handles[b] = std::byte(b / 32 * 16 + 1);    // every byte of group g's handle is g * 16 + 1: 1, 17, 33, 49
    CHECK(handles == FourHandles());
    std::vector<std::byte> table(plan.totalSize);   // 272 bytes, all 0
    const uint32_t miss[] = {1}, hit[] = {3, 2}, callable[] = {2};
    bool filled = FillSbt(table, plan, course, handles, 0, miss, hit, callable);   // filled: true
        // table: bytes 0-31 hold 1 (group 0), 64-95 hold 17 (group 1), 128-159 hold 49 (group 3),
        //        176-207 hold 33 (group 2), 224-255 hold 33 (group 2); every other byte is still 0
    CHECK(filled);
    CHECK(Bytes(table, 0, 31, 1) && Bytes(table, 32, 63, 0) && Bytes(table, 64, 95, 17) && Bytes(table, 96, 127, 0) &&
          Bytes(table, 128, 159, 49) && Bytes(table, 160, 175, 0) && Bytes(table, 176, 207, 33) &&
          Bytes(table, 208, 223, 0) && Bytes(table, 224, 255, 33) && Bytes(table, 256, 271, 0));
    WRONG("records_handle_apart", Bytes(table, 160, 191, 33) && Bytes(table, 192, 207, 0));
}

TRACE(byhand_step11)
{
    const SbtLimits course{32, 16, 32, 16384};
    const SbtLayout small = PlanSbt(course, 1, 2, 0);
    CHECK(Is(small.raygen, 0u, 32u, 32u) && Is(small.miss, 32u, 32u, 32u) && Is(small.hit, 64u, 32u, 64u) &&
          small.totalSize == 128u);
    const std::vector<std::byte> handles = FourHandles();
    const uint32_t miss[] = {1}, hit[] = {3, 2};
    std::vector<std::byte> t(small.totalSize);
    // Row: hit {3, 4}
    const uint32_t badHit[] = {3, 4};
    const bool refused = !FillSbt(t, small, course, handles, 0, miss, badHit, {});
    CHECK(refused && AllZero(t));
    WRONG("write_while_checking", !AllZero(t) && Bytes(t, 0, 31, 1) && Bytes(t, 32, 63, 17) && Bytes(t, 64, 95, 49));
    // Row: ray generation group 4
    CHECK(!FillSbt(t, small, course, handles, 4, miss, hit, {}) && AllZero(t));
    // Row: hit {1, 2, 3}
    const uint32_t threeHits[] = {1, 2, 3};
    CHECK(!FillSbt(t, small, course, handles, 0, miss, threeHits, {}) && AllZero(t));
    // Row: miss {1, 2}
    const uint32_t twoMiss[] = {1, 2};
    CHECK(!FillSbt(t, small, course, handles, 0, twoMiss, hit, {}) && AllZero(t));
    // Row: callable {1}
    const uint32_t oneCallable[] = {1};
    CHECK(!FillSbt(t, small, course, handles, 0, miss, hit, oneCallable) && AllZero(t));
    // Rows: the hit stride 16, two groups, then one
    SbtLayout close = small;
    close.hit.stride = 16u;
    CHECK(!FillSbt(t, close, course, handles, 0, miss, hit, {}) && AllZero(t));
    const uint32_t oneHit[] = {2};
    std::vector<std::byte> one(small.totalSize);
    CHECK(FillSbt(one, close, course, handles, 0, miss, oneHit, {}) && Bytes(one, 64, 95, 33));
    // Row: a table one byte short
    std::vector<std::byte> shortTable(small.totalSize - 1u);
    CHECK(!FillSbt(shortTable, small, course, handles, 0, miss, hit, {}) && AllZero(shortTable));
    // Row: limits never read
    CHECK(!FillSbt(t, small, SbtLimits{}, handles, 0, miss, hit, {}) && AllZero(t));
    // Row: the ray generation region's size 16
    SbtLayout tiny = small;
    tiny.raygen.size = 16u;
    CHECK(!FillSbt(t, tiny, course, handles, 0, miss, hit, {}) && AllZero(t));
    // The same call as the trace's first, with the plain plan: true
    CHECK(FillSbt(t, small, course, handles, 0, miss, hit, {}));
}
