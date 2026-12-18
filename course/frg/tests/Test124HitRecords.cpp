// Lesson 124 · Hit records for a scene
#include "GpuKit.hpp"
#include "Test124Spirv.hpp"
#include "TestSupport.hpp"
#include <RayTracing/AccelerationInputs.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <RayTracing/HitRecordPlan.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/RtPipelineBuilder.hpp>
#include <Shaders/ShaderModule.hpp>

#include <array>
#include <cstring>
#include <random>
#include <set>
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
std::vector<InstanceHitRequest> Scene(std::initializer_list<uint32_t> geometryCounts)
{
    std::vector<InstanceHitRequest> v;
    for (uint32_t g : geometryCounts) v.push_back(InstanceHitRequest{g, kUniqueBlock});
    return v;
}
} // namespace

TEST_SUITE("L124") {

FRG_TEST("One geometry and one ray type is one record an instance",
         "With one geometry and one ray type, geometryIndex × sbtRecordStride + sbtRecordOffset is always 0: each "
         "instance's offset is its record, as in Lesson 123.",
         "Each instance's block is geometryCount × rayTypes records, starting where the one before ended.")
{
    const auto plan = PlanHitRecords(Scene({1, 1, 1}), 1u);
    CHECK(plan.rayTypes == 1u);
    CHECK(plan.instanceOffsets == std::vector<uint32_t>{0u, 1u, 2u});
    CHECK(plan.recordCount == 3u);
}

FRG_TEST("An instance's block is its geometries times the ray types",
         "Geometry g of an instance uses records offset + g × rayTypes to offset + g × rayTypes + rayTypes - 1, one a ray "
         "type. Three instances with 2, 1 and 3 geometries and two ray types need 4, 2 and 6 records: offsets 0, 4 and 6, "
         "twelve records in all.",
         "Move the offset on by the instance before's geometryCount × rayTypes: not by one, and not by this instance's.")
{
    const auto plan = PlanHitRecords(Scene({2, 1, 3}), 2u);
    CHECK(plan.rayTypes == 2u);
    CHECK(plan.instanceOffsets == std::vector<uint32_t>{0u, 4u, 6u});
    CHECK(plan.recordCount == 12u);
}

FRG_TEST("RecordFor is the specification's rule with the plan's terms",
         "instanceShaderBindingTableRecordOffset + geometryIndex × sbtRecordStride + sbtRecordOffset. In the scene "
         "above, instance 2's geometry 1 for ray type 1 is 6 + 1 × 2 + 1 = 9. An instance the plan does not have has "
         "no record.",
         "HitRecordIndex(plan.instanceOffsets[instance], geometry, plan.rayTypes, rayType); kNoRecord past the offsets.")
{
    const auto plan = PlanHitRecords(Scene({2, 1, 3}), 2u);
    CHECK(RecordFor(plan, 2u, 1u, 1u) == 9u);
    CHECK(RecordFor(plan, 0u, 1u, 0u) == 2u);
    CHECK(RecordFor(plan, 1u, 0u, 1u) == 5u);
    CHECK(RecordFor(plan, 3u, 0u, 0u) == kNoRecord);
}

FRG_TEST("Every instance, geometry and ray type has a record of its own, inside the table",
         "The property the plan exists for, over three hundred random scenes: no two (instance, geometry, ray type) share "
         "a record, and every record is below recordCount: a record past it is read past the hit region, which the "
         "specification forbids.",
         "Blocks must not overlap: each starts where the one before ended.")
{
    std::mt19937 rng(95u);
    for (int s = 0; s < 300; ++s)
    {
        std::vector<InstanceHitRequest> scene(1u + rng() % 12u);
        for (auto& r : scene) r.geometryCount = 1u + rng() % 5u;
        const uint32_t rayTypes = 1u + rng() % 4u;
        const auto plan = PlanHitRecords(scene, rayTypes);
        std::set<uint32_t> seen;
        uint32_t expected = 0u;
        for (uint32_t i = 0; i < scene.size(); ++i)
            for (uint32_t g = 0; g < scene[i].geometryCount; ++g)
                for (uint32_t r = 0; r < rayTypes; ++r)
                {
                    const uint32_t record = RecordFor(plan, i, g, r);
                    CHECK(record < plan.recordCount);
                    CHECK(seen.insert(record).second);
                    ++expected;
                }
        CHECK(plan.recordCount == expected);
        CHECK(ValidateHitPlan(plan, scene).empty());
    }
}

FRG_TEST("Instances with the same share key use one block",
         "Copies of one mesh with the same materials need no records of their own: sharing a key gives them the first "
         "copy's offset, and the table counts the block once. Measured: a block of its own for each of three arrows drew "
         "the same colours on every arrow, 227 red and 49 green pixels, from 12 records as one shared block did from 4.",
         "Keep each key's offset the first time it is seen; a later instance with that key takes it and adds no records.")
{
    const std::vector<InstanceHitRequest> scene = {{2u, 7u}, {1u, kUniqueBlock}, {2u, 7u}, {2u, 7u}};
    const auto plan = PlanHitRecords(scene, 2u);
    CHECK(plan.instanceOffsets == std::vector<uint32_t>{0u, 4u, 0u, 0u});
    CHECK(plan.recordCount == 6u);
    CHECK(ValidateHitPlan(plan, scene).empty());
}

FRG_TEST("Sharing a block needs the same number of geometries, and the same offset",
         "An instance with three geometries sharing a two-geometry block would read its third geometry's records from "
         "whatever block comes next. A sharer at another offset, in a plan made by hand, does not share at all: "
         "HitGroupsFor writes the key's block once, at its first instance's offset, and the sharer reads records never "
         "written.",
         "Keep each key's geometry count and offset from its first instance; say an instance whose count or offset differs.")
{
    const std::vector<InstanceHitRequest> scene = {{2u, 7u}, {1u, kUniqueBlock}, {1u, 7u}};
    const auto p = ValidateHitPlan(PlanHitRecords(scene, 2u), scene);
    REQUIRE(p.size() == 1u);
    CHECK(p[0] == "instance 2 shares key 7 with 2 geometries but has 1");
    const std::vector<InstanceHitRequest> two = {{2u, 7u}, {2u, 7u}};
    const HitRecordPlan apart{2u, {0u, 4u}, 8u};                // the second copy's own block: [0, 4) and [4, 8)
    const auto q = ValidateHitPlan(apart, two);
    REQUIRE(q.size() == 1u);
    CHECK(q[0] == "instance 1 shares key 7 at offset 4, not the key's 0");
}

FRG_TEST("No ray types, or more than fifteen, is reported",
         "\"Only the 4 least-significant bits are used\" of sbtRecordOffset and sbtRecordStride, and every trace passes "
         "the plan's ray types as its stride. Measured: sbtRecordStride 16 counted as 0, every shaft running the head's "
         "record; sbtRecordOffset 16 ran ray type 0's records; sbtRecordStride 18 counted as 2; layer 1.4.357 reported no "
         "error to the measuring program. Fifteen ray types are allowed.",
         "rayTypes == 0, and rayTypes > kMaxRayTypes (15), each its own sentence.")
{
    const auto scene = Scene({2});
    CHECK(ValidateHitPlan(PlanHitRecords(scene, 15u), scene).empty());
    const auto p = ValidateHitPlan(PlanHitRecords(scene, 16u), scene);
    REQUIRE(p.size() == 1u);
    CHECK(p[0] == "16 ray types: only 4 bits of sbtRecordOffset and sbtRecordStride are used, so the stride 16 would be read as 0");
    const auto r = ValidateHitPlan(PlanHitRecords(scene, 17u), scene);
    REQUIRE(r.size() == 1u);
    CHECK(r[0] == "17 ray types: only 4 bits of sbtRecordOffset and sbtRecordStride are used, so the stride 17 would be read as 1");
    const auto q = ValidateHitPlan(PlanHitRecords(scene, 0u), scene);
    REQUIRE(q.size() == 1u);
    CHECK(q[0] == "rayTypes is 0: every trace needs at least one ray type");
}

FRG_TEST("The hardware wraps what the plan must not: ray type 16 is ray type 0, and a stride of 16 is 0",
         "HardwareHitRecordIndex is given: it keeps 4 bits of stride and offset, as the instruction does, and 24 of the "
         "instance's offset. It is the silent failure the check exists to prevent, as measured: with a stride of 16, "
         "geometry 1 reads geometry 0's record.",
         "Nothing to write: this test documents why the rule matters.")
{
    CHECK(HardwareHitRecordIndex(0u, 0u, 2u, 16u) == HardwareHitRecordIndex(0u, 0u, 2u, 0u));
    CHECK(HardwareHitRecordIndex(0u, 1u, 16u, 0u) == HardwareHitRecordIndex(0u, 0u, 16u, 0u));
    CHECK(HardwareHitRecordIndex(0u, 1u, 18u, 0u) == 2u);
    CHECK(HardwareHitRecordIndex(4u, 1u, 2u, 1u) == HitRecordIndex(4u, 1u, 2u, 1u));
    CHECK(HardwareHitRecordIndex(1u << 24, 0u, 1u, 0u) == 0u);
}

FRG_TEST("An offset wider than 24 bits is reported",
         "instanceShaderBindingTableRecordOffset is a 24-bit field of the instance record: a larger offset loses its "
         "high bits and points at another block. The largest that fits, 16777215, is allowed.",
         "offset > kMaxInstanceRecordOffset.")
{
    const auto scene = Scene({1, 1});
    const HitRecordPlan plan{1u, {(1u << 24) - 1u, 1u << 24}, (1u << 24) + 1u};
    const auto p = ValidateHitPlan(plan, scene);
    REQUIRE(p.size() == 1u);
    CHECK(p[0] == "instance 1: offset 16777216 does not fit the 24-bit instanceShaderBindingTableRecordOffset");
}

FRG_TEST("Overlapping blocks are reported",
         "Measured: offsets planned for one ray type, 0, 2 and 4, in a table of two ray types' blocks: the second "
         "arrow's head and shaft ran each other's hit groups, and layer 1.4.357 reported no error to the "
         "measuring program. Blocks that only touch are fine.",
         "For each earlier instance not sharing the key: [begin, end) of the two blocks intersect.")
{
    const auto scene = Scene({2, 2, 2});
    const HitRecordPlan plan{2u, {0u, 2u, 8u}, 12u};             // [0, 4), [2, 6), [8, 12)
    const auto p = ValidateHitPlan(plan, scene);
    REQUIRE(p.size() == 1u);
    CHECK(p[0] == "instances 0 and 1: their records overlap");
    const HitRecordPlan touching{2u, {0u, 4u, 8u}, 12u};
    CHECK(ValidateHitPlan(touching, scene).empty());
}

FRG_TEST("A block that runs past the table is reported",
         "\"All data accessed must be less than pHitShaderBindingTable->size bytes from the base address\": a record past "
         "recordCount is past the hit region. A block that ends at recordCount is inside. A block of 2^31 geometries and "
         "two ray types ends at 2^32: worked out in 32 bits, its end would be 0 and it would seem to fit.",
         "begin + geometryCount × rayTypes > recordCount, in 64 bits; the records named from the first to the last.")
{
    const auto scene = Scene({2, 3});
    const HitRecordPlan plan{2u, {0u, 4u}, 9u};
    const auto p = ValidateHitPlan(plan, scene);
    REQUIRE(p.size() == 1u);
    CHECK(p[0] == "instance 1: records 4 to 9 run past the table's 9 records");
    const HitRecordPlan fits{2u, {0u, 4u}, 10u};
    CHECK(ValidateHitPlan(fits, scene).empty());
    const auto huge = Scene({0x80000000u});
    const HitRecordPlan wraps{2u, {0u}, 4u};                    // 2^31 x 2 = 2^32 records: 0 in 32 bits
    const auto q = ValidateHitPlan(wraps, huge);
    REQUIRE(q.size() == 1u);
    CHECK(q[0] == "instance 0: records 0 to 4294967295 run past the table's 4 records");
}

FRG_TEST("An instance with no geometries is reported",
         "A bottom level holds at least one geometry: a count of 0 is a mistake further up, and its empty block gives the "
         "instance the next one's offset.",
         "geometryCount == 0.")
{
    const auto scene = Scene({1, 0, 1});
    const auto p = ValidateHitPlan(PlanHitRecords(scene, 1u), scene);
    REQUIRE(p.size() == 1u);
    CHECK(p[0] == "instance 1 has no geometries");
}

FRG_TEST("A plan for another scene is said, and only that",
         "A plan with fewer offsets than instances cannot be judged instance by instance: there is no offset to judge.",
         "instanceOffsets.size() != instances.size(): that sentence, and return.")
{
    const auto plan = PlanHitRecords(Scene({1, 1}), 1u);
    const auto p = ValidateHitPlan(plan, Scene({1, 1, 0}));
    REQUIRE(p.size() == 1u);
    CHECK(p[0] == "the plan has 2 offsets for 3 instances");
}

FRG_TEST("Every problem is said, the ray types first, then each instance's in order",
         "A plan with six faults says six things, and they are fixed at once. An instance with no geometries has an empty "
         "block, which overlaps nothing.",
         "Collect every sentence; return early only for a plan of the wrong number of offsets.")
{
    const std::vector<InstanceHitRequest> scene = {{2u, 5u}, {0u, kUniqueBlock}, {3u, 5u}, {1u, kUniqueBlock}};
    const HitRecordPlan plan{17u, {0u, 1u, 0u, 20u}, 50u};     // 17 records a geometry: [0, 34), [1, 1), [0, 51), [20, 37)
    const auto p = ValidateHitPlan(plan, scene);
    REQUIRE(p.size() == 6u);
    CHECK(p[0].find("17 ray types") == 0u);
    CHECK(p[1] == "instance 1 has no geometries");
    CHECK(p[2] == "instance 2: records 0 to 50 run past the table's 50 records");
    CHECK(p[3] == "instance 2 shares key 5 with 2 geometries but has 3");
    CHECK(p[4] == "instances 0 and 3: their records overlap");
    CHECK(p[5] == "instances 2 and 3: their records overlap");
}

FRG_TEST("HitGroupsFor fills every record from groupOf, a shared block once",
         "The hit list FillSbt (Lesson 123) needs: a group index a record, in record order. Here ray type 0 uses a group "
         "a geometry and ray type 1 one shared group; the third instance shares the first one's block, so it is not asked.",
         "For each instance, geometry and ray type, groups[RecordFor(...)] = groupOf(...); a shared block from its first "
         "instance only.")
{
    const std::vector<InstanceHitRequest> scene = {{2u, 4u}, {1u, kUniqueBlock}, {2u, 4u}};
    const auto plan = PlanHitRecords(scene, 2u);
    std::vector<uint32_t> asked;
    const auto groups = HitGroupsFor(plan, scene, [&](uint32_t i, uint32_t g, uint32_t r) {
        asked.push_back(i);
        return r == 1u ? 9u : 10u * i + g;
    });
    CHECK(groups == std::vector<uint32_t>{0u, 9u, 1u, 9u, 10u, 9u});
    CHECK(asked == std::vector<uint32_t>{0u, 0u, 0u, 0u, 1u, 1u});
    // A plan made by hand whose second instance's record, 1, is past its one record: that record is not written.
    const HitRecordPlan past{1u, {0u, 1u}, 1u};
    CHECK(HitGroupsFor(past, Scene({1, 1}), [](uint32_t, uint32_t, uint32_t) { return 5u; }) == std::vector<uint32_t>{5u});
}

// ------------------------------------------------------------------ the plan on the GPU, judged by the hit groups that ran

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
bool HitPipelinesOffered()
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
std::unique_ptr<FRG::Test::Kit> HitKit(RtFeatures& f)
{
    return FRG::Test::MakeKit([&](DeviceBuilder& b) {
        b.SetComputeRequired(true).SetBufferDeviceAddress(true)
         .AddRequiredExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME).AddRequiredExtension(VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME)
         .AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME).AddExtensionStruct(&f.as).AddExtensionStruct(&f.rt);
    }, true);
}
} // namespace

FRG_TEST("Each geometry and each ray type runs its own hit group, a shared block for the copies",
         "The whole plan on the GPU: a bottom level of two geometries, two copies of it sharing one block, a third "
         "instance of its own, and two rays through every pixel, ray types 0 and 1. Measured: a trace that left the ray "
         "types out ran ray type 1's record for the second geometry, and layer 1.4.357 reported no error to the "
         "measuring program.",
         "Each pixel holds 10 × the first ray's group number plus the second's. 13 where 12 belongs, or 40 where 34: "
         "RecordFor's stride is not the plan's rayTypes, so groups were written where the trace, which passes a stride "
         "of 2, does not read them. 20, 40 or 60: RecordFor leaves the ray type out, so ray type 1's records were never "
         "written. The copies wrong: the shared block's offset. A 0 for a ray: it read a record no hit group was "
         "written to. 99 at a triangle: both rays missed. The test stops before the trace if either check finds a "
         "problem, or a region is not the plan's at the table's address.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(HitPipelinesOffered(), "the GPU lacks VK_KHR_acceleration_structure, VK_KHR_ray_tracing_pipeline or VK_KHR_deferred_host_operations");
    const FRG::Test::ValidationWatch watch;
    {
        RtFeatures f;
        auto kit = HitKit(f);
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
        keep.reserve(24);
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
        // A structure of the geometries given, counts[k] primitives in geometry k: their positions are the geometry indices.
        auto build = [&](VkAccelerationStructureTypeKHR type, const std::vector<VkAccelerationStructureGeometryKHR>& geometries,
                         const std::vector<uint32_t>& counts) {
            VkAccelerationStructureBuildGeometryInfoKHR info{};
            info.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR; info.type = type;
            info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
            info.geometryCount = uint32_t(geometries.size()); info.pGeometries = geometries.data();
            VkAccelerationStructureBuildSizesInfoKHR sz{};
            sz.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
            getSizes(d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, counts.data(), &sz);
            Buffer& storage = hostBuffer(sz.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr);
            Buffer& scratch = hostBuffer(sz.buildScratchSize + 256u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr);
            VkAccelerationStructureCreateInfoKHR ci{};
            ci.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR; ci.buffer = storage.Handle(); ci.size = sz.accelerationStructureSize; ci.type = type;
            VkAccelerationStructureKHR as = VK_NULL_HANDLE;
            REQUIRE(createAs(d, &ci, nullptr, &as) == VK_SUCCESS);
            structures.push_back(as);
            info.dstAccelerationStructure = as;
            info.scratchData.deviceAddress = (*scratch.DeviceAddress() + 255u) & ~VkDeviceAddress(255u);
            std::vector<VkAccelerationStructureBuildRangeInfoKHR> ranges;
            for (uint32_t c : counts) ranges.push_back({c, 0u, 0u, 0u});
            const auto* r = ranges.data();
            FRG::Test::Run(*kit, [&](VkCommandBuffer c) {
                buildAs(c, 1u, &info, &r);
                VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
                mb.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR; mb.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
                vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, 0u, 1u, &mb, 0u, nullptr, 0u, nullptr);
            });
            VkAccelerationStructureDeviceAddressInfoKHR ai{};
            ai.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR; ai.accelerationStructure = as;
            return asAddress(d, &ai);
        };
        // A triangle about (x, 0), 0.4 across, as one geometry.
        auto triangle = [&](float x) {
            const float v[] = {x - 0.2f, -0.2f, 0.f, x + 0.2f, -0.2f, 0.f, x, 0.2f, 0.f};
            const uint32_t idx[] = {0u, 1u, 2u};
            Buffer& vb = hostBuffer(sizeof v, input, v);
            Buffer& ib = hostBuffer(sizeof idx, input, idx);
            TriangleMeshDesc mesh;
            mesh.vertexAddress = *vb.DeviceAddress(); mesh.vertexCount = 3u; mesh.vertexStride = 12u;
            mesh.indexAddress = *ib.DeviceAddress(); mesh.indexCount = 3u;
            return DescribeTriangles(mesh).geometry;
        };
        // The pair: geometry 0 at x -0.3, geometry 1 at x 0.3. The single: one geometry at x 0.
        const VkDeviceAddress pair = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, {triangle(-0.3f), triangle(0.3f)}, {1u, 1u});
        const VkDeviceAddress single = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, {triangle(0.f)}, {1u});
        // Instances: the pair at y 0.5 and again at y -0.5, sharing one block; the single at y 0, its own.
        const std::vector<InstanceHitRequest> scene = {{2u, 7u}, {2u, 7u}, {1u, kUniqueBlock}};
        const HitRecordPlan plan = PlanHitRecords(scene, 2u);
        const std::vector<std::string> planProblems = ValidateHitPlan(plan, scene);
        for (const std::string& problem : planProblems) FAIL_CHECK(problem);
        REQUIRE_MESSAGE(planProblems.empty(), "the plan breaks a rule, so it is not traced");
        std::array<VkAccelerationStructureInstanceKHR, 3> records{};
        const float ys[3] = {0.5f, -0.5f, 0.f};
        for (uint32_t k = 0; k < 3u; ++k)
        {
            AsInstanceDesc id;
            id.transform = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, ys[k], 0, 1};
            id.blas = k < 2u ? pair : single;
            id.sbtOffset = plan.instanceOffsets[k];
            const auto made = MakeInstance(id);
            REQUIRE(made);
            records[k] = *made;
        }
        Buffer& instances = hostBuffer(sizeof records, input, records.data());
        VkAccelerationStructureGeometryKHR tg{};
        tg.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR; tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
        tg.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
        tg.geometry.instances.data.deviceAddress = *instances.DeviceAddress();
        (void)build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, {tg}, {3u});
        // The pipeline: ray generation, miss, and six triangles hit groups, groups 2 to 7, writing 1 to 6.
        std::vector<ShaderModule> modules;
        modules.reserve(8);
        const std::pair<std::span<const uint32_t>, ShaderStage> code[] = {
            {test124::k_trace_rgen, ShaderStage::RayGeneration}, {test124::k_nothing_rmiss, ShaderStage::Miss},
            {test124::k_hit1_rchit, ShaderStage::ClosestHit}, {test124::k_hit2_rchit, ShaderStage::ClosestHit},
            {test124::k_hit3_rchit, ShaderStage::ClosestHit}, {test124::k_hit4_rchit, ShaderStage::ClosestHit},
            {test124::k_hit5_rchit, ShaderStage::ClosestHit}, {test124::k_hit6_rchit, ShaderStage::ClosestHit}};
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
        for (size_t k = 2; k < 8; ++k) rb.AddTriangleHitGroup(rb.AddShader(modules[k].Handle(), ShaderStage::ClosestHit));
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
        // The hit list from the plan: the pair's geometry g for ray type r runs group 2 + 2g + r; the single's, 6 + r.
        const std::vector<uint32_t> hit = HitGroupsFor(plan, scene, [](uint32_t i, uint32_t g, uint32_t r) {
            return i == 2u ? 6u + r : 2u + 2u * g + r;
        });
        REQUIRE(hit.size() == plan.recordCount);
        const SbtLimits limits = QuerySbtLimits(dev.PhysicalHandle());
        const SbtLayout sbt = PlanSbt(limits, 1u, plan.recordCount, 0u);
        std::vector<std::byte> handles(8u * limits.handleSize);
        REQUIRE(groupHandles(d, pipeline->Handle(), 0u, 8u, handles.size(), handles.data()) == VK_SUCCESS);
        Buffer& table = hostBuffer(sbt.totalSize + limits.baseAlignment, VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr);
        const VkDeviceAddress raw = *table.DeviceAddress();
        const VkDeviceAddress at = AlignUp(raw, limits.baseAlignment);
        const std::vector<std::string> sbtProblems = ValidateSbt(sbt, limits, at);
        for (const std::string& problem : sbtProblems) FAIL_CHECK(problem);
        REQUIRE_MESSAGE(sbtProblems.empty(), "the table breaks a rule of vkCmdTraceRaysKHR, so it is not traced");
        const uint32_t miss[] = {1u};
        const std::span<std::byte> bytes(static_cast<std::byte*>(table.MappedData()) + (at - raw), size_t(sbt.totalSize));
        REQUIRE(FillSbt(bytes, sbt, limits, handles, 0u, miss, hit, {}));
        const VkStridedDeviceAddressRegionKHR gen = StridedRegion(sbt.raygen, at), mr = StridedRegion(sbt.miss, at),
                                              hr = StridedRegion(sbt.hit, at), none = StridedRegion(sbt.callable, at);
        // Each region checked before the GPU reads it: in Lesson 123's test, a region without the table's address
        // crashed the whole run on lavapipe (measured during Lesson 123's review; the output was not kept).
        auto planned = [&](const VkStridedDeviceAddressRegionKHR& r, const SbtRegion& p) {
            return r.deviceAddress == at + p.offset && r.stride == p.stride && r.size == p.size;
        };
        REQUIRE_MESSAGE(planned(gen, sbt.raygen), "StridedRegion(sbt.raygen, at) is not {at + offset, stride, size}");
        REQUIRE_MESSAGE(planned(mr, sbt.miss), "StridedRegion(sbt.miss, at) is not {at + offset, stride, size}");
        REQUIRE_MESSAGE(planned(hr, sbt.hit), "StridedRegion(sbt.hit, at) is not {at + offset, stride, size}");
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
        // Launch rows run down, world y up only as the ray's origin: row 12 is y 0.5625, row 3 is y -0.5625, row 7 y -0.0625.
        auto at2 = [&](uint32_t x, uint32_t y) { return which[y * W + x]; };
        CHECK_MESSAGE(at2(5u, 12u) == 12u, "the first copy's geometry 0 gave " << at2(5u, 12u) << ", not 12: groups 1 and 2");
        CHECK_MESSAGE(at2(10u, 12u) == 34u, "the first copy's geometry 1 gave " << at2(10u, 12u) << ", not 34: groups 3 and 4");
        CHECK_MESSAGE(at2(5u, 3u) == 12u, "the second copy's geometry 0 gave " << at2(5u, 3u) << ", not 12: the shared block");
        CHECK_MESSAGE(at2(10u, 3u) == 34u, "the second copy's geometry 1 gave " << at2(10u, 3u) << ", not 34: the shared block");
        CHECK_MESSAGE(at2(7u, 7u) == 56u, "the single instance gave " << at2(7u, 7u) << ", not 56: its own block at offset 4");
        CHECK_MESSAGE(at2(0u, 0u) == 99u, "the corner gave " << at2(0u, 0u) << ", not the miss shader's 99");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
