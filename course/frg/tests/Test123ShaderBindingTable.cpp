// Lesson 123 — The shader binding table
#include "GpuKit.hpp"
#include "Test123Spirv.hpp"
#include "TestSupport.hpp"
#include <RayTracing/AccelerationInputs.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/RtPipelineBuilder.hpp>
#include <RayTracing/ShaderBindingTable.hpp>
#include <Shaders/ShaderModule.hpp>

#include <array>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Descriptors;
using namespace FRG::RayTracing;

namespace
{
// The course's GPU's limits, as Lesson 123 measured them, and a second, larger set.
SbtLimits Course() { SbtLimits l; l.handleSize = 32u; l.handleAlignment = 16u; l.baseAlignment = 32u; l.maxStride = 16384u; return l; }
SbtLimits Common() { SbtLimits l; l.handleSize = 32u; l.handleAlignment = 32u; l.baseAlignment = 64u; l.maxStride = 4096u; return l; }

// Four group handles of Course()'s 32 bytes, each byte of group g the value g * 16 + 1.
std::vector<std::byte> FourHandles()
{
    std::vector<std::byte> h(4u * 32u);
    for (size_t g = 0; g < 4u; ++g)
        for (size_t b = 0; b < 32u; ++b) h[g * 32u + b] = std::byte(g * 16u + 1u);
    return h;
}
bool AllZero(const std::vector<std::byte>& t)
{
    for (std::byte b : t)
        if (b != std::byte(0)) return false;
    return true;
}
} // namespace

TEST_SUITE("L123") {

FRG_TEST("A record's stride is the handle plus its data, rounded to the handle alignment",
         "VUIDs 03686, 03690 and 03694: every miss, hit and callable stride a multiple of shaderGroupHandleAlignment. "
         "A 32-byte handle with 8 bytes of data is 40 bytes of record: a 48-byte stride at an alignment of 16, 64 at 32.",
         "AlignUp(handleSize + recordDataBytes, handleAlignment), for every region.")
{
    const SbtLayout d = PlanSbt(Course(), 1, 1, 1);
    CHECK(d.miss.stride == 32u);
    CHECK(d.hit.stride == 32u);
    CHECK(d.callable.stride == 32u);
    const SbtLayout e = PlanSbt(Course(), 1, 1, 1, 8u);
    CHECK(e.miss.stride == 48u);
    CHECK(e.hit.stride == 48u);
    CHECK(e.callable.stride == 48u);
    CHECK(PlanSbt(Common(), 1, 1, 0, 8u).hit.stride == 64u);
}

FRG_TEST("The ray generation region's size equals its stride",
         "VUID-vkCmdTraceRaysKHR-size-04023: the size of pRayGenShaderBindingTable must equal its stride. It holds one "
         "record, rounded up to the base alignment so that it reaches where the next region starts.",
         "stride = size = AlignUp(record stride, baseAlignment), at offset 0.")
{
    const SbtLayout l = PlanSbt(Common(), 2, 3, 0);
    CHECK(l.raygen.offset == 0u);
    CHECK(l.raygen.stride == 64u);
    CHECK(l.raygen.size == 64u);
    const SbtLayout d = PlanSbt(Course(), 1, 3, 0, 8u);
    CHECK(d.raygen.stride == 64u);
    CHECK(d.raygen.size == 64u);
}

FRG_TEST("Every region starts on the base alignment",
         "VUIDs 03682, 03685, 03689 and 03693: each region's address a multiple of shaderGroupBaseAlignment. At 64, ray "
         "generation takes 0 to 64 and two 32-byte miss records 64 to 128; three hit records end at 224, so callable "
         "starts at 256.",
         "Round each region's start up to baseAlignment, from where the one before ended.")
{
    const SbtLayout l = PlanSbt(Common(), 2, 3, 1);
    CHECK(l.miss.offset == 64u);
    CHECK(l.hit.offset == 128u);
    CHECK(l.callable.offset == 256u);
    CHECK(l.totalSize == 288u);
    const SbtLayout d = PlanSbt(Course(), 1, 3, 0);
    CHECK(d.miss.offset == 32u);
    CHECK(d.hit.offset == 64u);
    CHECK(d.totalSize == 160u);
}

FRG_TEST("A region's size is its records times its stride",
         "Three hit records of a 32-byte handle and 8 bytes of data, at a 48-byte stride, are 144 bytes: the "
         "specification's \"All data accessed must be less than pHitShaderBindingTable->size bytes from the base address\".",
         "count * stride.")
{
    const SbtLayout l = PlanSbt(Course(), 2, 3, 4, 8u);
    CHECK(l.miss.size == 96u);
    CHECK(l.hit.size == 144u);
    CHECK(l.callable.size == 192u);
}

FRG_TEST("An empty region has size zero, and the total ends at the last record",
         "No callable shaders, no callable records. The table's total is where the last region with records ends, so "
         "an empty region at the end adds nothing; one in the middle still lets the next start on the alignment.",
         "size 0 for a count of 0, its offset where it would start; total = the end of the last region with records.")
{
    const SbtLayout l = PlanSbt(Course(), 1, 3, 0);
    CHECK(l.callable.size == 0u);
    CHECK(l.callable.offset == 160u);
    CHECK(l.totalSize == 160u);
    const SbtLayout m = PlanSbt(Common(), 0, 2, 1);
    CHECK(m.miss.size == 0u);
    CHECK(m.miss.offset == 64u);
    CHECK(m.hit.offset == 64u);
    CHECK(m.callable.offset == 128u);
    CHECK(m.totalSize == 160u);
    const SbtLayout e = PlanSbt(Common(), 2, 3, 0);
    CHECK(e.callable.offset == 256u);
    CHECK(e.totalSize == 224u);
}

FRG_TEST("An alignment of 0 is taken as 1",
         "Limits that were never read are all 0; rounding up to a multiple of 0 would divide by zero. Taken as 1, a "
         "plan is still made, and ValidateSbt says what is wrong with it.",
         "Round only when the alignment is above 1.")
{
    SbtLimits l;
    l.handleSize = 32u;
    const SbtLayout p = PlanSbt(l, 1, 2, 0, 4u);
    CHECK(p.raygen.size == 36u);
    CHECK(p.miss.offset == 36u);
    CHECK(p.hit.offset == 72u);
    CHECK(p.totalSize == 144u);
    // Validated too: with a handle size and a stride limit read, alignments of 0 ask nothing, and divide nothing.
    SbtLimits z;
    z.handleSize = 32u;
    z.maxStride = 16384u;
    CHECK(ValidateSbt(PlanSbt(z, 1, 2, 0, 4u), z, 0x10004u).empty());
}

FRG_TEST("The hit record index follows the specification's formula",
         "instanceShaderBindingTableRecordOffset + geometryIndex × sbtRecordStride + sbtRecordOffset. An instance at "
         "offset 2, second geometry, ray stride 2, ray offset 1: record 5.",
         "Exactly the formula.")
{
    CHECK(HitRecordIndex(0, 0, 1, 0) == 0u);
    CHECK(HitRecordIndex(2, 1, 2, 1) == 5u);
    CHECK(HitRecordIndex(4, 0, 2, 1) == 5u);
    CHECK(HitRecordIndex(1, 3, 1, 0) == 4u);
}

FRG_TEST("A planned layout validates at an aligned address",
         "The plan's output, placed at an address on the base alignment, breaks no rule.",
         "Nothing to report: each check is against the region's own address, the table's plus its offset.")
{
    CHECK(ValidateSbt(PlanSbt(Course(), 2, 3, 1, 8u), Course(), 0x10000u).empty());
    CHECK(ValidateSbt(PlanSbt(Common(), 2, 3, 1), Common(), 0x10040u).empty());
    CHECK(ValidateSbt(PlanSbt(Course(), 1, 3, 0), Course(), 0x10020u).empty());
}

FRG_TEST("A table off the base alignment is reported, region by region",
         "Measured (layer 1.4.357, renders/make.out), with a messenger that lets the call go on: a table placed 16 bytes "
         "past the base alignment drew the "
         "right picture, and the layer reported three VUIDs, one a region (the tests' messenger stops that trace). The "
         "regions' offsets are aligned; the table's address is not, and every region inherits it. "
         "A region of its own placed off the alignment is reported alone.",
         "Check (tableAddress + offset) % baseAlignment for each region with records, and say by how much it is off.")
{
    const auto p = ValidateSbt(PlanSbt(Course(), 1, 3, 0), Course(), 0x10010u);
    REQUIRE(p.size() == 3u);
    CHECK(p[0] == "the ray generation region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32 "
                  "(VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682)");
    CHECK(p[1] == "the miss region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32 "
                  "(VUID-vkCmdTraceRaysKHR-pMissShaderBindingTable-03685)");
    CHECK(p[2] == "the hit region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32 "
                  "(VUID-vkCmdTraceRaysKHR-pHitShaderBindingTable-03689)");
    const auto q = ValidateSbt(PlanSbt(Common(), 1, 1, 1), Common(), 0x10020u);
    REQUIRE(q.size() == 4u);
    CHECK(q[3] == "the callable region starts 32 bytes past a multiple of shaderGroupBaseAlignment, 64 "
                  "(VUID-vkCmdTraceRaysKHR-pCallableShaderBindingTable-03693)");
    SbtLayout moved = PlanSbt(Course(), 1, 3, 0);
    moved.miss.offset = 48u;
    const auto r = ValidateSbt(moved, Course(), 0x10000u);
    REQUIRE(r.size() == 1u);
    CHECK(r[0] == "the miss region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32 "
                  "(VUID-vkCmdTraceRaysKHR-pMissShaderBindingTable-03685)");
}

FRG_TEST("A stride that is not a multiple of the handle alignment is reported",
         "VUIDs 03686, 03690 and 03694. A 40-byte stride at an alignment of 16: the second record's handle would start "
         "off the alignment. The ray generation stride has no such rule: its size must equal it instead.",
         "stride % handleAlignment, for the miss, hit and callable regions only.")
{
    SbtLayout l = PlanSbt(Course(), 1, 1, 1);
    l.miss.stride = l.hit.stride = l.callable.stride = 40u;
    l.raygen.stride = l.raygen.size = 40u;
    l.totalSize = 1000u;
    const auto p = ValidateSbt(l, Course(), 0x10000u);
    REQUIRE(p.size() == 3u);
    CHECK(p[0] == "the miss stride 40 is not a multiple of shaderGroupHandleAlignment, 16 (VUID-vkCmdTraceRaysKHR-stride-03686)");
    CHECK(p[1] == "the hit stride 40 is not a multiple of shaderGroupHandleAlignment, 16 (VUID-vkCmdTraceRaysKHR-stride-03690)");
    CHECK(p[2] == "the callable stride 40 is not a multiple of shaderGroupHandleAlignment, 16 (VUID-vkCmdTraceRaysKHR-stride-03694)");
}

FRG_TEST("A stride above maxShaderGroupStride is reported",
         "VUIDs 04029, 04035 and 04041. The course's GPU allows 16,384; a record carrying more data than that cannot be "
         "strided at all. A stride equal to the limit is allowed.",
         "stride > maxStride, for the miss, hit and callable regions.")
{
    SbtLayout l = PlanSbt(Course(), 1, 1, 1);
    l.miss.stride = 16384u;
    l.hit.stride = l.callable.stride = 16400u;
    l.totalSize = 100000u;
    const auto p = ValidateSbt(l, Course(), 0x10000u);
    REQUIRE(p.size() == 2u);
    CHECK(p[0] == "the hit stride 16400 exceeds maxShaderGroupStride, 16384 (VUID-vkCmdTraceRaysKHR-stride-04035)");
    CHECK(p[1] == "the callable stride 16400 exceeds maxShaderGroupStride, 16384 (VUID-vkCmdTraceRaysKHR-stride-04041)");
    l.miss.stride = 16400u;
    const auto q = ValidateSbt(l, Course(), 0x10000u);
    REQUIRE(q.size() == 3u);
    CHECK(q[0] == "the miss stride 16400 exceeds maxShaderGroupStride, 16384 (VUID-vkCmdTraceRaysKHR-stride-04029)");
    // One stride that breaks both rules is said twice, the multiple first: 16,408 is 8 past a multiple of 16.
    l.miss.stride = l.callable.stride = 16384u;
    l.hit.stride = 16408u;
    const auto both = ValidateSbt(l, Course(), 0x10000u);
    REQUIRE(both.size() == 2u);
    CHECK(both[0] == "the hit stride 16408 is not a multiple of shaderGroupHandleAlignment, 16 (VUID-vkCmdTraceRaysKHR-stride-03690)");
    CHECK(both[1] == "the hit stride 16408 exceeds maxShaderGroupStride, 16384 (VUID-vkCmdTraceRaysKHR-stride-04035)");
}

FRG_TEST("A region past the table's end is reported",
         "Measured (layer 1.4.357, renders/make.out), with the call let through: the hit region traced at twice the stride "
         "it was written at ran past the "
         "table's buffer, the layer "
         "reported VUID-VkStridedDeviceAddressRegionKHR-size-04631, and the second arrow ran the third hit group. A region "
         "that ends exactly at the table's end is inside it.",
         "offset + size > totalSize, for every region with records.")
{
    SbtLayout l = PlanSbt(Course(), 1, 3, 0);
    REQUIRE(l.totalSize == 160u);
    l.hit.stride = 64u;
    l.hit.size = 192u;
    const auto p = ValidateSbt(l, Course(), 0x10000u);
    REQUIRE(p.size() == 1u);
    CHECK(p[0] == "the hit region ends at byte 256, past the table's 160 (VUID-VkStridedDeviceAddressRegionKHR-size-04631)");
    l.hit.size = 96u;
    l.miss.size = 64u;
    const auto q = ValidateSbt(l, Course(), 0x10000u);
    CHECK(q.empty());
    l.raygen.size = l.raygen.stride = 192u;
    const auto r = ValidateSbt(l, Course(), 0x10000u);
    REQUIRE(r.size() == 1u);
    CHECK(r[0] == "the ray generation region ends at byte 192, past the table's 160 (VUID-VkStridedDeviceAddressRegionKHR-size-04631)");
}

FRG_TEST("A ray generation size different from its stride is reported, and so is no ray generation record",
         "Measured (layer 1.4.357, renders/make.out), with the call let through: a ray generation size twice its stride "
         "drew the right picture, and the "
         "layer reported "
         "VUID-vkCmdTraceRaysKHR-size-04023. A stride of 16 is legal on its own; only the size and the stride disagree. "
         "An empty ray generation region holds the one record every trace starts from.",
         "raygen.size != raygen.stride, said after the regions; raygen.size == 0, its own sentence instead.")
{
    SbtLayout l = PlanSbt(Course(), 1, 1, 0);
    l.raygen.stride = 16u;
    const auto p = ValidateSbt(l, Course(), 0x10000u);
    REQUIRE(p.size() == 1u);
    CHECK(p[0] == "the ray generation region's size 32 is not its stride 16 (VUID-vkCmdTraceRaysKHR-size-04023)");
    l.raygen.size = 0u;
    const auto q = ValidateSbt(l, Course(), 0x10000u);
    REQUIRE(q.size() == 1u);
    CHECK(q[0] == "the ray generation region is empty: a trace reads its one record from it");
}

FRG_TEST("Limits never read are said, and only that",
         "Limits are all 0 until QuerySbtLimits reads them. With a handle size of 0 nothing else can be judged: every "
         "record would be 0 bytes.",
         "handleSize == 0: return that one sentence before anything else.")
{
    const auto p = ValidateSbt(PlanSbt(SbtLimits{}, 1, 1, 0), SbtLimits{}, 0x10010u);
    REQUIRE(p.size() == 1u);
    CHECK(p[0] == "shaderGroupHandleSize is 0: the limits were never read");
}

FRG_TEST("Every problem is said, the regions in order, then ray generation's size",
         "A layout with four faults says six things: the table off the alignment once for each of its three regions, "
         "then the hit stride, the hit region's end and the ray generation size. One change, the table's address, fixes "
         "the three address sentences at once.",
         "Collect every sentence; return none early but the unread limits.")
{
    SbtLayout l = PlanSbt(Course(), 1, 1, 0);
    l.raygen.stride = 16u;
    l.hit.stride = 40u;
    l.hit.size = 400u;
    const auto p = ValidateSbt(l, Course(), 0x10010u);
    REQUIRE(p.size() == 6u);
    CHECK(p[0].find("the ray generation region starts 16 bytes past") == 0u);
    CHECK(p[1].find("the miss region starts 16 bytes past") == 0u);
    CHECK(p[2].find("the hit region starts 16 bytes past") == 0u);
    CHECK(p[3].find("the hit stride 40 is not a multiple") == 0u);
    CHECK(p[4].find("the hit region ends at byte 464, past the table's 96") == 0u);
    CHECK(p[5].find("the ray generation region's size 32 is not its stride 16") == 0u);
}

FRG_TEST("Filling writes each group's handle into its record",
         "Record k of a region is at its offset plus k times its stride, and holds the handle of the group named for it. "
         "The bytes between records are left as they were.",
         "memcpy handleSize bytes a record, from the handle at group index times handleSize.")
{
    const SbtLimits d = Course();
    const SbtLayout l = PlanSbt(d, 1, 2, 1, 8u);
    const std::vector<std::byte> handles = FourHandles();
    std::vector<std::byte> table(l.totalSize);
    const uint32_t miss[] = {1}, hit[] = {3, 2}, callable[] = {2};
    REQUIRE(FillSbt(table, l, d, handles, 0, miss, hit, callable));
    CHECK(table[l.raygen.offset] == std::byte(1));
    CHECK(table[l.raygen.offset + 31u] == std::byte(1));
    CHECK(table[l.raygen.offset + 32u] == std::byte(0));
    CHECK(table[l.miss.offset] == std::byte(17));
    CHECK(table[l.hit.offset] == std::byte(49));
    CHECK(table[l.hit.offset + 31u] == std::byte(49));
    CHECK(table[l.hit.offset + 32u] == std::byte(0));
    CHECK(table[l.hit.offset + l.hit.stride] == std::byte(33));
    CHECK(table[l.hit.offset + l.hit.stride + 31u] == std::byte(33));
    CHECK(table[l.callable.offset] == std::byte(33));
    CHECK(table[l.callable.offset + 31u] == std::byte(33));
    CHECK(table[l.callable.offset + 32u] == std::byte(0));
}

FRG_TEST("Filling refuses what it cannot write, and writes nothing",
         "A group past the handles is a handle that does not exist; more groups than a region's records would write into "
         "the next region; a stride shorter than a handle writes each handle over the one before (measured: this GPU drew "
         "right anyway, which says nothing of another); a table too small is written past its end.",
         "Check every record of every region first; only then copy.")
{
    const SbtLimits d = Course();
    const SbtLayout l = PlanSbt(d, 1, 2, 0);
    const std::vector<std::byte> handles = FourHandles();
    const uint32_t miss[] = {1}, hit[] = {3, 2};
    std::vector<std::byte> t(l.totalSize);
    const uint32_t badHit[] = {3, 4};
    CHECK_FALSE(FillSbt(t, l, d, handles, 0, miss, badHit, {}));
    CHECK_FALSE(FillSbt(t, l, d, handles, 4, miss, hit, {}));
    const uint32_t threeHits[] = {1, 2, 3};
    CHECK_FALSE(FillSbt(t, l, d, handles, 0, miss, threeHits, {}));
    const uint32_t twoMiss[] = {1, 2};
    CHECK_FALSE(FillSbt(t, l, d, handles, 0, twoMiss, hit, {}));
    const uint32_t oneCallable[] = {1};
    CHECK_FALSE(FillSbt(t, l, d, handles, 0, miss, hit, oneCallable));
    SbtLayout close = l;
    close.hit.stride = 16u;
    CHECK_FALSE(FillSbt(t, close, d, handles, 0, miss, hit, {}));
    const uint32_t oneHit[] = {2};
    CHECK(FillSbt(t, close, d, handles, 0, miss, oneHit, {}));
    std::vector<std::byte> u(l.totalSize);
    std::vector<std::byte> small(l.totalSize - 1u);
    CHECK_FALSE(FillSbt(small, l, d, handles, 0, miss, hit, {}));
    CHECK_FALSE(FillSbt(u, l, SbtLimits{}, handles, 0, miss, hit, {}));
    SbtLayout tiny = l;
    tiny.raygen.size = 16u;
    CHECK_FALSE(FillSbt(u, tiny, d, handles, 0, miss, hit, {}));
    CHECK(AllZero(small));
    CHECK(AllZero(u));
    std::vector<std::byte> v(l.totalSize);
    CHECK_FALSE(FillSbt(v, l, d, handles, 0, miss, badHit, {}));
    CHECK(AllZero(v));
}

FRG_TEST("A region for the trace is the table's address plus its offset, and an empty one is all zero",
         "vkCmdTraceRaysKHR takes four VkStridedDeviceAddressRegionKHR, each a device address, a stride and a size. An "
         "unused region's address is zero, in the specification's words; a stride or size left over from the plan is "
         "zero too.",
         "{tableAddress + offset, stride, size}; {0, 0, 0} when the size is 0.")
{
    const SbtLayout l = PlanSbt(Course(), 1, 3, 0);
    const VkStridedDeviceAddressRegionKHR hit = StridedRegion(l.hit, 0x10000u);
    CHECK(hit.deviceAddress == 0x10040u);
    CHECK(hit.stride == 32u);
    CHECK(hit.size == 96u);
    const VkStridedDeviceAddressRegionKHR gen = StridedRegion(l.raygen, 0x10000u);
    CHECK(gen.deviceAddress == 0x10000u);
    CHECK(gen.size == gen.stride);
    const VkStridedDeviceAddressRegionKHR none = StridedRegion(l.callable, 0x10000u);
    CHECK(none.deviceAddress == 0u);
    CHECK(none.stride == 0u);
    CHECK(none.size == 0u);
}

// ------------------------------------------------------------------ the table on the GPU, judged by the hit groups that ran

namespace {
// A device that can trace rays: the three extensions and their features, device addresses on.
struct RtFeatures
{
    VkPhysicalDeviceAccelerationStructureFeaturesKHR as{};
    VkPhysicalDeviceRayTracingPipelineFeaturesKHR rt{};
    RtFeatures()
    {
        as.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR; as.accelerationStructure = VK_TRUE;
        rt.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR; rt.rayTracingPipeline = VK_TRUE;
    }
};
// Whether any device offers the three extensions a ray tracing pipeline needs, asked with plain Vulkan.
bool SbtPipelinesOffered()
{
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO; info.pApplicationInfo = &app;
    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&info, nullptr, &instance) != VK_SUCCESS) return false;
    uint32_t n = 0u;
    vkEnumeratePhysicalDevices(instance, &n, nullptr);
    std::vector<VkPhysicalDevice> devices(n);
    vkEnumeratePhysicalDevices(instance, &n, devices.data());
    bool any = false;
    for (VkPhysicalDevice d : devices)
    {
        uint32_t e = 0u;
        vkEnumerateDeviceExtensionProperties(d, nullptr, &e, nullptr);
        std::vector<VkExtensionProperties> exts(e);
        vkEnumerateDeviceExtensionProperties(d, nullptr, &e, exts.data());
        int found = 0;
        for (const auto& x : exts)
            for (const char* want : {VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME,
                                     VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME})
                found += std::strcmp(x.extensionName, want) == 0;
        any = any || found == 3;
    }
    vkDestroyInstance(instance, nullptr);
    return any;
}
std::unique_ptr<FRG::Test::Kit> SbtKit(RtFeatures& f)
{
    return FRG::Test::MakeKit([&](DeviceBuilder& b) {
        b.SetComputeRequired(true).SetBufferDeviceAddress(true)
         .AddRequiredExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME).AddRequiredExtension(VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME)
         .AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME).AddExtensionStruct(&f.as).AddExtensionStruct(&f.rt);
    }, true);
}
} // namespace

FRG_TEST("The limits are the device's own",
         "Every alignment the table keeps comes from the device: on the course's GPU a handle of 32 bytes, strides a "
         "multiple of 16, regions 32. Limits made up instead are right on one GPU and wrong on the next.",
         "QuerySbtLimits: VkPhysicalDeviceRayTracingPipelinePropertiesKHR in the pNext of VkPhysicalDeviceProperties2, "
         "each of the four fields copied.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(SbtPipelinesOffered(), "the GPU lacks VK_KHR_acceleration_structure, VK_KHR_ray_tracing_pipeline or VK_KHR_deferred_host_operations");
    RtFeatures f;
    auto kit = SbtKit(f);
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rp{};
    rp.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR;
    VkPhysicalDeviceProperties2 p2{};
    p2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2; p2.pNext = &rp;
    vkGetPhysicalDeviceProperties2(kit->gpu.device.PhysicalHandle(), &p2);
    const SbtLimits l = QuerySbtLimits(kit->gpu.device.PhysicalHandle());
    CHECK(l.handleSize == rp.shaderGroupHandleSize);
    CHECK(l.handleAlignment == rp.shaderGroupHandleAlignment);
    CHECK(l.baseAlignment == rp.shaderGroupBaseAlignment);
    CHECK(l.maxStride == rp.maxShaderGroupStride);
    CHECK(l.handleSize > 0u);
}

FRG_TEST("Each instance runs the hit group its record offset names",
         "The whole table at once, at its real address: three instances of one triangle, record offsets 0, 1 and 2, and "
         "three hit groups that each write their own number. Measured (layer 1.4.357, "
         "renders/make.out): every instance left at record 0 ran the first hit group, and the layer reported no error.",
         "A 1 where a 2 or a 3 belongs means the hit records are not where the plan put them, or the regions given to the "
         "trace are not the plan's: StridedRegion of each. 0 means no hit group ran at all. The test stops before the "
         "trace when ValidateSbt finds a problem or a region is not the plan's at the table's address: a region the "
         "plan did not make is not given to a GPU.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(SbtPipelinesOffered(), "the GPU lacks VK_KHR_acceleration_structure, VK_KHR_ray_tracing_pipeline or VK_KHR_deferred_host_operations");
    const FRG::Test::ValidationWatch watch;
    {
        RtFeatures f;
        auto kit = SbtKit(f);
        const Device& dev = kit->gpu.device;
        const VkDevice d = dev.Handle();
        auto P = [&](const char* n) { return vkGetDeviceProcAddr(d, n); };
        auto getSizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(P("vkGetAccelerationStructureBuildSizesKHR"));
        auto createAs = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(P("vkCreateAccelerationStructureKHR"));
        auto destroyAs = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(P("vkDestroyAccelerationStructureKHR"));
        auto buildAs = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(P("vkCmdBuildAccelerationStructuresKHR"));
        auto asAddress = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(P("vkGetAccelerationStructureDeviceAddressKHR"));
        auto groupHandles = reinterpret_cast<PFN_vkGetRayTracingShaderGroupHandlesKHR>(P("vkGetRayTracingShaderGroupHandlesKHR"));
        auto traceRays = reinterpret_cast<PFN_vkCmdTraceRaysKHR>(P("vkCmdTraceRaysKHR"));
        REQUIRE((getSizes && createAs && destroyAs && buildAs && asAddress && groupHandles && traceRays));
        const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        std::vector<Buffer> keep;
        keep.reserve(16);
        std::vector<VkAccelerationStructureKHR> structures;
        // Destroyed however the test ends, a REQUIRE included, before the device is.
        struct DestroyAll
        {
            std::vector<VkAccelerationStructureKHR>& all; VkDevice device; PFN_vkDestroyAccelerationStructureKHR destroy;
            ~DestroyAll() { for (VkAccelerationStructureKHR as : all) destroy(device, as, nullptr); }
        } destroyAll{structures, d, destroyAs};
        auto hostBuffer = [&](VkDeviceSize size, VkBufferUsageFlags usage, const void* data) -> Buffer& {
            keep.push_back(FRG::Test::MakeBuffer(*kit, size, usage, MemoryUsage::HostVisible));
            if (data) std::memcpy(keep.back().MappedData(), data, size_t(size));
            return keep.back();
        };
        auto build = [&](VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& g, uint32_t count) {
            VkAccelerationStructureBuildGeometryInfoKHR info{};
            info.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR; info.type = type;
            info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR; info.geometryCount = 1u; info.pGeometries = &g;
            VkAccelerationStructureBuildSizesInfoKHR sz{};
            sz.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
            getSizes(d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &count, &sz);
            Buffer& storage = hostBuffer(sz.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr);
            Buffer& scratch = hostBuffer(sz.buildScratchSize + 256u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr);
            VkAccelerationStructureCreateInfoKHR ci{};
            ci.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR; ci.buffer = storage.Handle(); ci.size = sz.accelerationStructureSize; ci.type = type;
            VkAccelerationStructureKHR as = VK_NULL_HANDLE;
            REQUIRE(createAs(d, &ci, nullptr, &as) == VK_SUCCESS);
            structures.push_back(as);
            info.dstAccelerationStructure = as;
            info.scratchData.deviceAddress = (*scratch.DeviceAddress() + 255u) & ~VkDeviceAddress(255u);
            const VkAccelerationStructureBuildRangeInfoKHR range{count, 0u, 0u, 0u};
            const auto* ranges = &range;
            FRG::Test::Run(*kit, [&](VkCommandBuffer c) {
                buildAs(c, 1u, &info, &ranges);
                VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
                mb.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR; mb.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
                vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, 0u, 1u, &mb, 0u, nullptr, 0u, nullptr);
            });
            VkAccelerationStructureDeviceAddressInfoKHR ai{};
            ai.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR; ai.accelerationStructure = as;
            return asAddress(d, &ai);
        };
        // One small triangle, and three instances of it across the view, at record offsets 0, 1 and 2.
        const float vertices[] = {-0.2f, -0.2f, 0.f, 0.2f, -0.2f, 0.f, 0.f, 0.2f, 0.f};
        const uint32_t indices[] = {0u, 1u, 2u};
        Buffer& vb = hostBuffer(sizeof vertices, input, vertices);
        Buffer& ib = hostBuffer(sizeof indices, input, indices);
        TriangleMeshDesc mesh;
        mesh.vertexAddress = *vb.DeviceAddress(); mesh.vertexCount = 3u; mesh.vertexStride = 12u; mesh.indexAddress = *ib.DeviceAddress(); mesh.indexCount = 3u;
        const BlasGeometry bg = DescribeTriangles(mesh);
        const VkDeviceAddress blas = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, bg.geometry, bg.range.primitiveCount);
        std::array<VkAccelerationStructureInstanceKHR, 3> records{};
        const float xs[3] = {-0.6f, 0.f, 0.6f};
        for (uint32_t k = 0; k < 3u; ++k)
        {
            AsInstanceDesc id;
            id.transform = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, xs[k], 0, 0, 1};
            id.blas = blas;
            id.sbtOffset = k;
            const auto made = MakeInstance(id);
            REQUIRE(made);
            records[k] = *made;
        }
        Buffer& instances = hostBuffer(sizeof records, input, records.data());
        VkAccelerationStructureGeometryKHR tg{};
        tg.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR; tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
        tg.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
        tg.geometry.instances.data.deviceAddress = *instances.DeviceAddress();
        (void)build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, 3u);
        // The pipeline: ray generation, miss, and three triangles hit groups, groups 0 to 4.
        std::vector<ShaderModule> modules;
        modules.reserve(5);
        const std::pair<std::span<const uint32_t>, ShaderStage> code[] = {
            {test123::k_trace_rgen, ShaderStage::RayGeneration}, {test123::k_nothing_rmiss, ShaderStage::Miss},
            {test123::k_first_rchit, ShaderStage::ClosestHit}, {test123::k_second_rchit, ShaderStage::ClosestHit},
            {test123::k_third_rchit, ShaderStage::ClosestHit}};
        for (const auto& [words, stage] : code)
        {
            auto m = ShaderModule::Create(dev, words, stage);
            REQUIRE(m);
            modules.push_back(std::move(m).Value());
        }
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR).Build(dev);
        REQUIRE(layout);
        RtPipelineBuilder rb;
        rb.AddGeneralGroup(rb.AddShader(modules[0].Handle(), ShaderStage::RayGeneration));
        rb.AddGeneralGroup(rb.AddShader(modules[1].Handle(), ShaderStage::Miss));
        for (size_t k = 2; k < 5; ++k) rb.AddTriangleHitGroup(rb.AddShader(modules[k].Handle(), ShaderStage::ClosestHit));
        rb.AddDescriptorSetLayout(layout->Handle());
        auto pipeline = rb.Build(dev);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        constexpr uint32_t W = 16u;
        Buffer out = FRG::Test::MakeBuffer(*kit, W * W * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
        auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(dev);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        DescriptorWriter().WriteAccelerationStructure(0u, structures.back()).WriteBuffer(1u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(dev, *set);
        // The table: planned from the device's limits, placed on the base alignment, checked there, filled, traced.
        const SbtLimits limits = QuerySbtLimits(dev.PhysicalHandle());
        const SbtLayout plan = PlanSbt(limits, 1u, 3u, 0u);
        std::vector<std::byte> handles(5u * limits.handleSize);
        REQUIRE(groupHandles(d, pipeline->Handle(), 0u, 5u, handles.size(), handles.data()) == VK_SUCCESS);
        Buffer& table = hostBuffer(plan.totalSize + limits.baseAlignment, VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr);
        const VkDeviceAddress raw = *table.DeviceAddress();
        const VkDeviceAddress at = AlignUp(raw, limits.baseAlignment);
        const std::vector<std::string> problems = ValidateSbt(plan, limits, at);
        for (const std::string& problem : problems) FAIL_CHECK(problem);
        REQUIRE_MESSAGE(problems.empty(), "the table breaks a rule of vkCmdTraceRaysKHR, so it is not traced");
        const uint32_t miss[] = {1u}, hit[] = {2u, 3u, 4u};
        const std::span<std::byte> bytes(static_cast<std::byte*>(table.MappedData()) + (at - raw), size_t(plan.totalSize));
        REQUIRE(FillSbt(bytes, plan, limits, handles, 0u, miss, hit, {}));
        const VkStridedDeviceAddressRegionKHR gen = StridedRegion(plan.raygen, at), mr = StridedRegion(plan.miss, at),
                                              hr = StridedRegion(plan.hit, at), none = StridedRegion(plan.callable, at);
        // Each region checked before the GPU reads it: with StridedRegion leaving the table's address out, the trace
        // would be given regions at 0x20 and 0x40. A region the plan did not make is not given to a GPU.
        auto planned = [&](const VkStridedDeviceAddressRegionKHR& r, const SbtRegion& p) {
            return r.deviceAddress == at + p.offset && r.stride == p.stride && r.size == p.size;
        };
        REQUIRE_MESSAGE(planned(gen, plan.raygen), "StridedRegion(plan.raygen, at) is not {at + offset, stride, size}");
        REQUIRE_MESSAGE(planned(mr, plan.miss), "StridedRegion(plan.miss, at) is not {at + offset, stride, size}");
        REQUIRE_MESSAGE(planned(hr, plan.hit), "StridedRegion(plan.hit, at) is not {at + offset, stride, size}");
        REQUIRE_MESSAGE((none.deviceAddress == 0u && none.stride == 0u && none.size == 0u),
                        "StridedRegion of the empty callable region is not all zero");
        FRG::Test::Run(*kit, [&](VkCommandBuffer c) {
            pipeline->Bind(c);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline->Layout(), 0u, 1u, &*set, 0u, nullptr);
            traceRays(c, &gen, &mr, &hr, &none, W, W, 1u);
            VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
            vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &mb, 0u, nullptr, 0u, nullptr);
        });
        std::vector<uint32_t> which(W * W);
        std::memcpy(which.data(), out.MappedData(), which.size() * 4u);
        // Row 7, columns 3, 7 and 12: the rays through the three triangles; the corner misses.
        const uint32_t left = which[7u * W + 3u], middle = which[7u * W + 7u], right = which[7u * W + 12u], corner = which[0];
        CHECK_MESSAGE(left == 1u, "the instance at record offset 0 ran " << left << ", not the first hit group's 1");
        CHECK_MESSAGE(middle == 2u, "the instance at record offset 1 ran " << middle << ", not the second hit group's 2");
        CHECK_MESSAGE(right == 3u, "the instance at record offset 2 ran " << right << ", not the third hit group's 3");
        CHECK_MESSAGE(corner == 9u, "the ray through the corner gave " << corner << ", not the miss shader's 9");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
