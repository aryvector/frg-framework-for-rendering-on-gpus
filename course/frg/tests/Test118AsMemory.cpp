// Lesson 118 — AS memory management
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include "Test114Spirv.hpp"
#include <Devices/DeviceFunctions.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Core/Log.hpp>
#include <RayTracing/AccelerationInputs.hpp>
#include <RayTracing/AsMemory.hpp>
#include <Resources/Buffer.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;
using namespace FRG::RayTracing;

namespace
{
const std::vector<AsSizes> kThree{{320u, 1000u, 100u}, {1000u, 3000u, 300u}, {130u, 500u, 50u}};
using Lines = std::vector<std::string>;

/// The checks of an alignment of 0, one bit each when it holds: 1 the second scratch offset 1,000, 2 scratchBytes 4,500,
/// 4 that plan validated clean, 8 the odd sizes' second offset 1,001, 16 that plan validated clean. A plan or a check that
/// divides by the alignment 0 crashes here: the test framework reports "Divide by zero error" as this test's crash, and
/// the run ends there.
int ZeroAlignmentChecks()
{
    auto checks = [] {
        int held = 0;
        const AsMemoryPlan p = PlanAsMemory(kThree, 0u, BuildRecording::Batched);
        if (p.scratchOffsets.size() == 3u && p.scratchOffsets[1] == 1000u) held |= 1;
        if (p.scratchBytes == 4500u) held |= 2;
        if (ValidateAsPlan(p, kThree, 0u, BuildRecording::Batched).empty()) held |= 4;
        const std::vector<AsSizes> odd{{256u, 1001u, 0u}, {256u, 500u, 0u}};
        const AsMemoryPlan q = PlanAsMemory(odd, 0u, BuildRecording::Batched);
        if (q.scratchOffsets.size() == 2u && q.scratchOffsets[1] == 1001u) held |= 8;
        if (ValidateAsPlan(q, odd, 0u, BuildRecording::Batched).empty()) held |= 16;
        return held;
    };
    return checks();
}
} // namespace

TEST_SUITE("L118") {

FRG_TEST("Structures start at multiples of 256",
         "The specification: a structure's 'offset must be a multiple of 256 bytes'. 320 bytes end at 320, so the next "
         "starts at 512, not 320: packed end to end, the layer reported VUID-VkAccelerationStructureCreateInfoKHR-offset-03734 "
         "(Lesson 118, Step 3).",
         "Round each offset up to kAsOffsetAlignment.")
{
    const AsMemoryPlan p = PlanAsMemory(kThree, 8u, BuildRecording::Batched);
    REQUIRE(p.structureOffsets.size() == 3u);
    CHECK(p.structureOffsets[0] == 0u);
    CHECK(p.structureOffsets[1] == 512u);
    CHECK(p.structureOffsets[2] == 1536u);
}

FRG_TEST("The storage buffer ends where the last structure does",
         "1,536 + 130 = 1,666 bytes. Ending short of the last structure would put its end past the buffer.",
         "storageBytes = last offset + last size.")
{
    CHECK(PlanAsMemory(kThree, 8u, BuildRecording::Batched).storageBytes == 1666u);
    CHECK(PlanAsMemory(kThree, 8u, BuildRecording::OneAtATime).storageBytes == 1666u);
}

FRG_TEST("Batched builds get scratch regions of their own",
         "In one build command, no two scratch regions may overlap (VUID-vkCmdBuildAccelerationStructuresKHR-scratchData-03704): "
         "shared, the process was killed before the build command finished (Lesson 118, Step 4). With alignment 8: 0, 1,000 and "
         "4,000, 4,500 in all.",
         "Each region after the last, at the next multiple of scratchAlignment.")
{
    const AsMemoryPlan p = PlanAsMemory(kThree, 8u, BuildRecording::Batched);
    REQUIRE(p.scratchOffsets.size() == 3u);
    CHECK(p.scratchOffsets[0] == 0u);
    CHECK(p.scratchOffsets[1] == 1000u);
    CHECK(p.scratchOffsets[2] == 4000u);
    CHECK(p.scratchBytes == 4500u);
}

FRG_TEST("Scratch regions follow the device's alignment",
         "With a scratch alignment of 128, the second region cannot start at 1,000: it starts at 1,024, the third at 4,096.",
         "Align each scratch offset, not only the first.")
{
    const AsMemoryPlan p = PlanAsMemory(kThree, 128u, BuildRecording::Batched);
    REQUIRE(p.scratchOffsets.size() == 3u);
    CHECK(p.scratchOffsets[1] == 1024u);
    CHECK(p.scratchOffsets[2] == 4096u);
    CHECK(p.scratchBytes == 4596u);
}

FRG_TEST("Builds one at a time share one scratch region",
         "Separated by barriers, each build is finished before the next starts, so all can use offset 0 and the buffer need "
         "only hold the largest: 3,000 bytes.",
         "Not batched: every offset 0, scratchBytes the maximum.")
{
    const AsMemoryPlan p = PlanAsMemory(kThree, 8u, BuildRecording::OneAtATime);
    REQUIRE(p.scratchOffsets.size() == 3u);
    for (VkDeviceSize o : p.scratchOffsets) CHECK(o == 0u);
    CHECK(p.scratchBytes == 3000u);
}

FRG_TEST("An alignment of 0 is taken as 1",
         "No device reports 0, since the limit is a power of two; a caller that forgot to read it must not divide by zero.",
         "Round up only when the alignment is not 0, in the plan and in its check.")
{
    const int held = ZeroAlignmentChecks();
    CHECK_MESSAGE((held & 1) != 0, "batched, alignment 0: the second scratch offset is not 1000");
    CHECK_MESSAGE((held & 2) != 0, "batched, alignment 0: scratchBytes is not 4500");
    CHECK_MESSAGE((held & 4) != 0, "the plan made with alignment 0 did not validate clean with alignment 0");
    CHECK_MESSAGE((held & 8) != 0, "sizes 1001 and 500, alignment 0: the second scratch offset is not 1001");
    CHECK_MESSAGE((held & 16) != 0, "that plan did not validate clean with alignment 0");
}

FRG_TEST("A correct plan validates clean, batched or not",
         "Both plans follow the rules for how they will be used.",
         "Nothing to report.")
{
    CHECK(ValidateAsPlan(PlanAsMemory(kThree, 8u, BuildRecording::Batched), kThree, 8u, BuildRecording::Batched).empty());
    CHECK(ValidateAsPlan(PlanAsMemory(kThree, 8u, BuildRecording::OneAtATime), kThree, 8u, BuildRecording::OneAtATime).empty());
}

FRG_TEST("A shared-scratch plan used for a batched build is reported",
         "The bug the lesson measures: the one-at-a-time plan, recorded as one command. Every pair of regions shares bytes, "
         "and each sentence says which.",
         "When batched, report each pair of scratch regions that share a byte.")
{
    CHECK(ValidateAsPlan(PlanAsMemory(kThree, 8u, BuildRecording::OneAtATime), kThree, 8u, BuildRecording::Batched) ==
          Lines{"scratch regions 0 and 1 both use bytes 0 to 1000 in one build command",
                "scratch regions 0 and 2 both use bytes 0 to 500 in one build command",
                "scratch regions 1 and 2 both use bytes 0 to 500 in one build command"});
}

FRG_TEST("A structure at an offset that is not a multiple of 256 is reported",
         "Packed end to end, the second structure at 320 breaks VUID-VkAccelerationStructureCreateInfoKHR-offset-03734, and "
         "overlaps nothing.",
         "Check every structure offset against kAsOffsetAlignment.")
{
    AsMemoryPlan p = PlanAsMemory(kThree, 8u, BuildRecording::Batched);
    p.structureOffsets[1] = 320u;
    CHECK(ValidateAsPlan(p, kThree, 8u, BuildRecording::Batched) == Lines{"structure 1 is at 320, not a multiple of 256"});
}

FRG_TEST("Overlapping structures and a buffer too small are reported",
         "Two structures in the same bytes overwrite each other's trees; a storage buffer shorter than the last structure puts "
         "it past the end. Each sentence names the bytes.",
         "Check each pair for shared bytes, and each end against storageBytes.")
{
    AsMemoryPlan a = PlanAsMemory(kThree, 8u, BuildRecording::Batched);
    a.structureOffsets[1] = 256u;
    CHECK(ValidateAsPlan(a, kThree, 8u, BuildRecording::Batched) == Lines{"structures 0 and 1 both use bytes 256 to 320"});
    AsMemoryPlan b = PlanAsMemory(kThree, 8u, BuildRecording::Batched);
    b.storageBytes = 1600u;
    CHECK(ValidateAsPlan(b, kThree, 8u, BuildRecording::Batched) ==
          Lines{"structure 2, bytes 1536 to 1666, runs past the storage buffer's 1600"});
}

FRG_TEST("Scratch too small, or misaligned, is reported",
         "A region shorter than its build's scratch size lets the build write past it; a region off the alignment breaks "
         "VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03710, which the layer reports. One at a time as much as "
         "batched: the shared region must hold the largest build and start on the alignment.",
         "Each region's end within scratchBytes, and its offset a multiple of the alignment, however the builds are recorded.")
{
    AsMemoryPlan p = PlanAsMemory(kThree, 8u, BuildRecording::Batched);
    p.scratchBytes = 4400u;
    CHECK(ValidateAsPlan(p, kThree, 8u, BuildRecording::Batched) ==
          Lines{"scratch 2, bytes 4000 to 4500, runs past the scratch buffer's 4400"});
    const AsMemoryPlan q = PlanAsMemory(kThree, 8u, BuildRecording::Batched);
    CHECK(ValidateAsPlan(q, kThree, 128u, BuildRecording::Batched) ==
          Lines{"scratch 1 is at 1000, not a multiple of 128", "scratch 2 is at 4000, not a multiple of 128"});
    AsMemoryPlan r = PlanAsMemory(kThree, 8u, BuildRecording::OneAtATime);
    r.scratchBytes = 2000u;
    CHECK(ValidateAsPlan(r, kThree, 8u, BuildRecording::OneAtATime) ==
          Lines{"scratch 1, bytes 0 to 3000, runs past the scratch buffer's 2000"});
    AsMemoryPlan m = PlanAsMemory(kThree, 8u, BuildRecording::OneAtATime);
    REQUIRE(m.scratchOffsets.size() == 3u);
    m.scratchOffsets[2] = 4u;
    CHECK(ValidateAsPlan(m, kThree, 8u, BuildRecording::OneAtATime) == Lines{"scratch 2 is at 4, not a multiple of 8"});
}

FRG_TEST("Ranges that only meet share no byte",
         "Structure 0 ending at 256 and structure 1 starting at 256 touch, and both can be used: only a shared byte is a "
         "problem.",
         "Two ranges share bytes when the larger start is below the smaller end.")
{
    const std::vector<AsSizes> two{{256u, 64u, 0u}, {256u, 64u, 0u}};
    AsMemoryPlan p = PlanAsMemory(two, 8u, BuildRecording::Batched);
    REQUIRE(p.structureOffsets.size() == 2u);
    REQUIRE(p.scratchOffsets.size() == 2u);
    CHECK(p.structureOffsets[1] == 256u);
    CHECK(p.scratchOffsets[1] == 64u);
    CHECK(ValidateAsPlan(p, two, 8u, BuildRecording::Batched).empty());
}

FRG_TEST("Every problem is said, each build's first, then the pairs",
         "A plan with four faults says four things, in an order that does not change from run to run.",
         "Check every build in order, then every pair i before j; never stop at the first.")
{
    AsMemoryPlan p = PlanAsMemory(kThree, 8u, BuildRecording::OneAtATime);
    p.structureOffsets[1] = 300u;
    p.storageBytes = 1600u;
    CHECK(ValidateAsPlan(p, kThree, 8u, BuildRecording::Batched) ==
          Lines{"structure 1 is at 300, not a multiple of 256", "structure 2, bytes 1536 to 1666, runs past the storage buffer's 1600",
                "structures 0 and 1 both use bytes 300 to 320", "scratch regions 0 and 1 both use bytes 0 to 1000 in one build command",
                "scratch regions 0 and 2 both use bytes 0 to 500 in one build command",
                "scratch regions 1 and 2 both use bytes 0 to 500 in one build command"});
}

FRG_TEST("A plan that does not cover every build is reported, and nothing else",
         "Offsets for two builds checked against three would read past the lists, and offsets for four would say nothing "
         "meant: the only thing to say is that they do not match.",
         "Compare both lists' sizes with the builds' first, and stop there when they differ.")
{
    AsMemoryPlan p = PlanAsMemory(kThree, 8u, BuildRecording::Batched);
    p.structureOffsets.pop_back();
    CHECK(ValidateAsPlan(p, kThree, 8u, BuildRecording::Batched) == Lines{"the plan has 2 structure offsets and 3 scratch offsets for 3 builds"});
    AsMemoryPlan q = PlanAsMemory(kThree, 8u, BuildRecording::Batched);
    q.structureOffsets[1] = 320u;
    q.scratchOffsets.push_back(0u);
    CHECK(ValidateAsPlan(q, kThree, 8u, BuildRecording::Batched) == Lines{"the plan has 3 structure offsets and 4 scratch offsets for 3 builds"});
}

FRG_TEST("No builds, no memory",
         "An empty scene plans nothing and validates clean.",
         "Empty in, empty out.")
{
    const AsMemoryPlan p = PlanAsMemory({}, 8u, BuildRecording::Batched);
    CHECK(p.structureOffsets.empty());
    CHECK(p.storageBytes == 0u);
    CHECK(p.scratchBytes == 0u);
    CHECK(ValidateAsPlan(p, {}, 8u, BuildRecording::Batched).empty());
}

// ------------------------------------------------------------------ the plan on the GPU: three structures, one buffer, one command

namespace {
struct RqFeatures
{
    VkPhysicalDeviceAccelerationStructureFeaturesKHR as{};
    VkPhysicalDeviceRayQueryFeaturesKHR rq{};
    RqFeatures()
    {
        as.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR; as.accelerationStructure = VK_TRUE;
        rq.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR; rq.rayQuery = VK_TRUE;
    }
};
// Whether any device offers the three extensions a ray query needs, asked with plain Vulkan.
bool RayQueriesOffered()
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
            for (const char* want : {VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, VK_KHR_RAY_QUERY_EXTENSION_NAME,
                                     VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME})
                found += std::strcmp(x.extensionName, want) == 0;
        any = any || found == 3;
    }
    vkDestroyInstance(instance, nullptr);
    return any;
}
std::array<float, 16> Move(float x, float y)
{
    return {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, x, y, 0.f, 1.f};
}
} // namespace

FRG_TEST("On the GPU: three structures in one buffer, built in one command, as the plan places them",
         "Lesson 118's scene: an arrow, a square and a triangle, their bottom levels in one storage buffer at PlanAsMemory's "
         "offsets, all three built in one vkCmdBuildAccelerationStructuresKHR with the plan's scratch regions, then traced "
         "by ray query. Each must be hit where its instance is, with no validation error.",
         "An offset error from the layer means a structure is not at a multiple of 256. If the test stops before it "
         "builds, ValidateAsPlan or the test's own check found structures or scratch regions that share bytes: verbose "
         "mode shows which. Both are PlanAsMemory's.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(RayQueriesOffered(), "the GPU lacks VK_KHR_acceleration_structure, VK_KHR_ray_query or VK_KHR_deferred_host_operations");
    const FRG::Test::ValidationWatch watch;
    {
        RqFeatures f;
        auto kit = FRG::Test::MakeKit([&](DeviceBuilder& b) {
            b.SetComputeRequired(true).SetBufferDeviceAddress(true)
             .AddRequiredExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME).AddRequiredExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME)
             .AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME).AddExtensionStruct(&f.as).AddExtensionStruct(&f.rq);
        }, true);
        const VkDevice d = kit->gpu.device.Handle();
        auto P = [&](const char* n) { return vkGetDeviceProcAddr(d, n); };
        auto getSizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(P("vkGetAccelerationStructureBuildSizesKHR"));
        auto createAs = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(P("vkCreateAccelerationStructureKHR"));
        auto destroyAs = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(P("vkDestroyAccelerationStructureKHR"));
        auto buildAs = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(P("vkCmdBuildAccelerationStructuresKHR"));
        auto asAddress = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(P("vkGetAccelerationStructureDeviceAddressKHR"));
        REQUIRE((getSizes && createAs && destroyAs && buildAs && asAddress));
        VkPhysicalDeviceAccelerationStructurePropertiesKHR ap{};
        ap.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR;
        VkPhysicalDeviceProperties2 p2{};
        p2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2; p2.pNext = &ap;
        vkGetPhysicalDeviceProperties2(kit->gpu.device.PhysicalHandle(), &p2);
        const VkDeviceSize align = ap.minAccelerationStructureScratchOffsetAlignment;
        const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        std::vector<Buffer> keep;
        keep.reserve(16);
        auto hostBuffer = [&](VkDeviceSize size, VkBufferUsageFlags usage, const void* data) -> Buffer& {
            keep.push_back(FRG::Test::MakeBuffer(*kit, size, usage, MemoryUsage::HostVisible));
            if (data) std::memcpy(keep.back().MappedData(), data, size_t(size));
            return keep.back();
        };
        auto barrier = [](VkCommandBuffer c) {
            VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
            mb.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR; mb.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
            vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                 VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0u, 1u, &mb, 0u, nullptr, 0u, nullptr);
        };

        // The three meshes, their geometries and sizes.
        const std::vector<float> verts[3] = {
            {-0.25f, -0.18f, 0.f, 0.30f, 0.f, 0.f, -0.25f, 0.18f, 0.f, -0.25f, -0.06f, 0.f, -0.25f, 0.06f, 0.f, -0.45f, -0.06f, 0.f, -0.45f, 0.06f, 0.f},
            {-0.2f, -0.2f, 0.f, 0.2f, -0.2f, 0.f, -0.2f, 0.2f, 0.f, 0.2f, 0.2f, 0.f},
            {-0.25f, -0.2f, 0.f, 0.25f, -0.2f, 0.f, 0.f, 0.25f, 0.f}};
        const std::vector<uint32_t> idx[3] = {{0u, 1u, 2u, 3u, 4u, 5u, 5u, 4u, 6u}, {0u, 1u, 2u, 1u, 3u, 2u}, {0u, 1u, 2u}};
        BlasGeometry g[3];
        VkAccelerationStructureBuildGeometryInfoKHR infos[3]{};
        std::vector<AsSizes> sizes;
        for (int k = 0; k < 3; ++k)
        {
            Buffer& vb = hostBuffer(verts[k].size() * 4u, input, verts[k].data());
            Buffer& ib = hostBuffer(idx[k].size() * 4u, input, idx[k].data());
            TriangleMeshDesc mesh;
            mesh.vertexAddress = *vb.DeviceAddress(); mesh.vertexCount = uint32_t(verts[k].size() / 3u); mesh.vertexStride = 12u;
            mesh.indexAddress = *ib.DeviceAddress(); mesh.indexCount = uint32_t(idx[k].size());
            g[k] = DescribeTriangles(mesh);
            infos[k].sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
            infos[k].type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
            infos[k].mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
            infos[k].geometryCount = 1u;
            infos[k].pGeometries = &g[k].geometry;
            VkAccelerationStructureBuildSizesInfoKHR sz{};
            sz.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
            getSizes(d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &infos[k], &g[k].range.primitiveCount, &sz);
            sizes.push_back({sz.accelerationStructureSize, sz.buildScratchSize, sz.updateScratchSize});
        }
        const AsMemoryPlan plan = PlanAsMemory(sizes, align, BuildRecording::Batched);
        REQUIRE(ValidateAsPlan(plan, sizes, align, BuildRecording::Batched).empty());
        // The test's own check before anything is built, whatever ValidateAsPlan said: scratch regions that share bytes in
        // one build command killed the measuring process (Lesson 118, Step 4), and these tests share one process.
        REQUIRE(plan.structureOffsets.size() == 3u);
        REQUIRE(plan.scratchOffsets.size() == 3u);
        for (size_t i = 0; i < 3u; ++i)
        {
            REQUIRE_MESSAGE(plan.structureOffsets[i] + sizes[i].structure <= plan.storageBytes, "structure " << i << " runs past storageBytes");
            REQUIRE_MESSAGE(plan.scratchOffsets[i] + sizes[i].buildScratch <= plan.scratchBytes, "scratch " << i << " runs past scratchBytes");
            for (size_t j = i + 1u; j < 3u; ++j)
            {
                REQUIRE_MESSAGE((plan.structureOffsets[i] + sizes[i].structure <= plan.structureOffsets[j] ||
                                 plan.structureOffsets[j] + sizes[j].structure <= plan.structureOffsets[i]),
                                "structures " << i << " and " << j << " share bytes: not built");
                REQUIRE_MESSAGE((plan.scratchOffsets[i] + sizes[i].buildScratch <= plan.scratchOffsets[j] ||
                                 plan.scratchOffsets[j] + sizes[j].buildScratch <= plan.scratchOffsets[i]),
                                "scratch regions " << i << " and " << j << " share bytes in one build command: not built");
            }
        }

        // One storage buffer, one scratch buffer, the three structures at the plan's offsets, one build command.
        Buffer& storage = hostBuffer(plan.storageBytes, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr);
        Buffer& scratch = hostBuffer(plan.scratchBytes + align, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr);
        const VkDeviceAddress scratchBase = AlignUp(*scratch.DeviceAddress(), align);
        std::vector<VkAccelerationStructureKHR> structures;
        for (int k = 0; k < 3; ++k)
        {
            VkAccelerationStructureCreateInfoKHR ci{};
            ci.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR; ci.buffer = storage.Handle();
            ci.offset = plan.structureOffsets[size_t(k)]; ci.size = sizes[size_t(k)].structure; ci.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
            VkAccelerationStructureKHR as = VK_NULL_HANDLE;
            REQUIRE(createAs(d, &ci, nullptr, &as) == VK_SUCCESS);
            structures.push_back(as);
            infos[k].dstAccelerationStructure = as;
            infos[k].scratchData.deviceAddress = scratchBase + plan.scratchOffsets[size_t(k)];
        }
        const VkAccelerationStructureBuildRangeInfoKHR* ranges[3] = {&g[0].range, &g[1].range, &g[2].range};
        FRG::Test::Run(*kit, [&](VkCommandBuffer c) { buildAs(c, 3u, infos, ranges); barrier(c); });

        // A top level of one instance of each, and the trace.
        std::array<VkAccelerationStructureInstanceKHR, 3> instances{};
        const std::array<std::array<float, 16>, 3> places = {Move(-0.5f, 0.45f), Move(0.5f, 0.45f), Move(0.f, -0.45f)};
        for (uint32_t k = 0; k < 3u; ++k)
        {
            VkAccelerationStructureDeviceAddressInfoKHR ai{};
            ai.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR; ai.accelerationStructure = structures[k];
            AsInstanceDesc id; id.transform = places[k]; id.customIndex = k; id.blas = asAddress(d, &ai);
            const auto made = MakeInstance(id);
            REQUIRE(made);
            instances[k] = *made;
        }
        Buffer& ibuf = hostBuffer(sizeof instances, input, instances.data());
        VkAccelerationStructureGeometryKHR tg{};
        tg.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR; tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
        tg.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
        tg.geometry.instances.data.deviceAddress = *ibuf.DeviceAddress();
        VkAccelerationStructureBuildGeometryInfoKHR top{};
        top.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR; top.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
        top.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR; top.geometryCount = 1u; top.pGeometries = &tg;
        const uint32_t three = 3u;
        VkAccelerationStructureBuildSizesInfoKHR tsz{};
        tsz.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
        getSizes(d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &top, &three, &tsz);
        Buffer& tstorage = hostBuffer(tsz.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr);
        Buffer& tscratch = hostBuffer(tsz.buildScratchSize + align, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr);
        VkAccelerationStructureCreateInfoKHR tci{};
        tci.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR; tci.buffer = tstorage.Handle(); tci.size = tsz.accelerationStructureSize;
        tci.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
        VkAccelerationStructureKHR tlas = VK_NULL_HANDLE;
        REQUIRE(createAs(d, &tci, nullptr, &tlas) == VK_SUCCESS);
        structures.push_back(tlas);
        top.dstAccelerationStructure = tlas;
        top.scratchData.deviceAddress = AlignUp(*tscratch.DeviceAddress(), align);
        const VkAccelerationStructureBuildRangeInfoKHR topRange{3u, 0u, 0u, 0u};
        const auto* topRanges = &topRange;
        FRG::Test::Run(*kit, [&](VkCommandBuffer c) { buildAs(c, 1u, &top, &topRanges); barrier(c); });

        Buffer out = FRG::Test::MakeBuffer(*kit, 64u * 64u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible);
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        REQUIRE(layout);
        auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(kit->gpu.device);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        DescriptorWriter().WriteAccelerationStructure(0u, tlas)
            .WriteBuffer(1u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit->gpu.device, *set);
        {
            const FRG::Test::RawCompute trace(d, std::span<const uint32_t>(test114::k_trace_comp), layout->Handle());
            trace.Dispatch(*kit, *set, 64u);
        }
        const std::vector<uint32_t> hit = FRG::Test::Words(out, 64u * 64u);
        auto at = [&](uint32_t x, uint32_t y) { return int(hit[y * 64u + x]) - 1; };
        CHECK_MESSAGE(at(11u, 17u) == 0, "pixel (11, 17), on the arrow, upper left: " << at(11u, 17u));
        CHECK_MESSAGE(at(47u, 17u) == 1, "pixel (47, 17), on the square, upper right: " << at(47u, 17u));
        CHECK_MESSAGE(at(31u, 48u) == 2, "pixel (31, 48), on the triangle, below: " << at(31u, 48u));
        CHECK_MESSAGE(at(31u, 31u) == -1, "pixel (31, 31), the centre, where nothing is: " << at(31u, 31u));
        for (VkAccelerationStructureKHR as : structures) destroyAs(d, as, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("BuildBottomLevel and BuildTopLevel make a scene a ray query hits where its instances are",
         "Every ray-traced app from here on builds its structures; the ceremony (sizes, buffers, scratch alignment, "
         "barriers, the wait) is the same each time, and the scene is the app's.",
         "Build: sizes, a storage buffer and the structure in it, scratch aligned up, then barrier, build, barrier in one "
         "ImmediateSubmit; the address last. BuildTopLevel puts the instances at a 16-byte-aligned address first.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(RayQueriesOffered(), "the GPU lacks VK_KHR_acceleration_structure, VK_KHR_ray_query or VK_KHR_deferred_host_operations");
    const FRG::Test::ValidationWatch watch;
    {
        RqFeatures f;
        auto kit = FRG::Test::MakeKit([&](DeviceBuilder& b) {
            b.SetComputeRequired(true).SetBufferDeviceAddress(true)
             .AddRequiredExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME).AddRequiredExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME)
             .AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME).AddExtensionStruct(&f.as).AddExtensionStruct(&f.rq);
        }, true, true);
        const DeviceFunctions functions = DeviceFunctions::Load(kit->gpu.device.Handle());
        const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        const std::vector<float> verts[2] = {{-0.2f, -0.2f, 0.f, 0.2f, -0.2f, 0.f, -0.2f, 0.2f, 0.f, 0.2f, 0.2f, 0.f},
                                             {-0.25f, -0.2f, 0.f, 0.25f, -0.2f, 0.f, 0.f, 0.25f, 0.f}};
        const std::vector<uint32_t> idx[2] = {{0u, 1u, 2u, 1u, 3u, 2u}, {0u, 1u, 2u}};
        std::vector<Buffer> inputs;
        std::vector<AccelerationStructure> blases;
        for (int k = 0; k < 2; ++k)
        {
            auto vb = HostBuffer(kit->gpu.device, *kit->ownBlocks, std::span<const float>(verts[k]), input);
            auto ib = HostBuffer(kit->gpu.device, *kit->ownBlocks, std::span<const uint32_t>(idx[k]), input);
            REQUIRE((vb && ib));
            TriangleMeshDesc mesh;
            mesh.vertexAddress = *vb->DeviceAddress(); mesh.vertexCount = uint32_t(verts[k].size() / 3u); mesh.vertexStride = 12u;
            mesh.indexAddress = *ib->DeviceAddress(); mesh.indexCount = uint32_t(idx[k].size());
            inputs.push_back(std::move(vb).Value());
            inputs.push_back(std::move(ib).Value());
            const BlasGeometry g = DescribeTriangles(mesh);
            auto blas = BuildBottomLevel(kit->gpu.device, *kit->allocator, *kit->pool, functions, std::span<const BlasGeometry>(&g, 1u), "shape");
            REQUIRE_MESSAGE(blas, "BuildBottomLevel failed: " << (blas ? "" : blas.GetError().Detail()));
            CHECK(blas->Handle() != VK_NULL_HANDLE);
            CHECK(blas->Address() != 0u);
            CHECK(blas->Type() == VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR);
            blases.push_back(std::move(blas).Value());
        }
        // The square twice (left and right), the triangle once (below); custom index = which.
        const std::array<std::array<float, 16>, 3> places = {Move(-0.5f, 0.45f), Move(0.5f, 0.45f), Move(0.f, -0.45f)};
        std::vector<VkAccelerationStructureInstanceKHR> instances;
        for (uint32_t k = 0; k < 3u; ++k)
        {
            AsInstanceDesc id; id.transform = places[k]; id.customIndex = k; id.blas = blases[k < 2u ? 0u : 1u].Address();
            const auto made = MakeInstance(id);
            REQUIRE(made);
            instances.push_back(*made);
        }
        auto tlas = BuildTopLevel(kit->gpu.device, *kit->allocator, *kit->pool, functions, instances, "scene");
        REQUIRE_MESSAGE(tlas, "BuildTopLevel failed: " << (tlas ? "" : tlas.GetError().Detail()));
        CHECK(tlas->Type() == VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR);
        AccelerationStructure moved = std::move(tlas).Value();                    // moving keeps it, once
        Buffer out = FRG::Test::MakeBuffer(*kit, 64u * 64u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible);
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        REQUIRE(layout);
        auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(kit->gpu.device);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        DescriptorWriter().WriteAccelerationStructure(0u, moved.Handle())
            .WriteBuffer(1u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit->gpu.device, *set);
        {
            const FRG::Test::RawCompute trace(kit->gpu.device.Handle(), std::span<const uint32_t>(test114::k_trace_comp), layout->Handle());
            trace.Dispatch(*kit, *set, 64u);
        }
        const std::vector<uint32_t> hit = FRG::Test::Words(out, 64u * 64u);
        auto at = [&](uint32_t x, uint32_t y) { return int(hit[y * 64u + x]) - 1; };
        CHECK_MESSAGE(at(15u, 17u) == 0, "pixel (15, 17), the left square: " << at(15u, 17u));
        CHECK_MESSAGE(at(47u, 17u) == 1, "pixel (47, 17), the right square: " << at(47u, 17u));
        CHECK_MESSAGE(at(31u, 48u) == 2, "pixel (31, 48), the triangle: " << at(31u, 48u));
        CHECK_MESSAGE(at(31u, 31u) == -1, "pixel (31, 31), where nothing is: " << at(31u, 31u));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A build without the extension, or without instances, is refused, and says why",
         "A device made without VK_KHR_acceleration_structure has no build functions: calling through a null pointer "
         "would crash; an empty top level is a mistake the caller can be told about.",
         "Ask functions.Require(\"vkCmdBuildAccelerationStructuresKHR\") first: NotSupported. No instances: InvalidArgument.")
{
    FRG_REQUIRE_GPU();
    auto kit = FRG::Test::MakeKit();
    const DeviceFunctions none = DeviceFunctions::Load(kit->gpu.device.Handle());
    auto sink = std::make_shared<MemorySink>();
    Log::AddSink(sink);
    auto refused = BuildTopLevel(kit->gpu.device, *kit->allocator, *kit->pool, none, {});
    auto noFunctions = BuildBottomLevel(kit->gpu.device, *kit->allocator, *kit->pool, none, {});
    Log::ClearSinks();
    REQUIRE_FALSE(refused.HasValue());
    CHECK(refused.GetError().Code() == ErrorCode::InvalidArgument);
    REQUIRE_FALSE(noFunctions.HasValue());
    CHECK(noFunctions.GetError().Code() == ErrorCode::NotSupported);
    CHECK(sink->Records().size() == 2u);
}

} // TEST_SUITE
