// Lesson 118's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 118 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/src/RayTracing/AsMemory.cpp), which is linked first, so the answer's definitions
// are what runs. Steps 8 and 9 need no GPU; their sizes are Step 2's, from renders/make.out. Step 10 runs on this
// machine's lavapipe (llvmpipe, LLVM 21.1.7, Vulkan 1.4.318) with the validation layer 1.4.357 and the tests' messenger
// (renders/GpuKit.hpp: frg/tests/GpuKit.hpp without doctest). What Step 10's wrong versions do is measured by
// renders/mutations.py (mutations.out, mutkeep/), the whole test run of each.
#include <Core/Log.hpp>
#include <Devices/DeviceFunctions.hpp>
#include <RayTracing/AccelerationInputs.hpp>
#include <RayTracing/AsBuild.hpp>
#include <RayTracing/AsMemory.hpp>
#include <Resources/Buffer.hpp>
#include "GpuKit.hpp"
#include "trace_support.hpp"

#include <array>
#include <memory>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::RayTracing;

namespace
{
using Lines = std::vector<std::string>;
bool Same(const std::vector<VkDeviceSize>& a, const std::vector<VkDeviceSize>& b) { return a == b; }
// The tests' three builds (Test118AsMemory.cpp, kThree): structure, build scratch, update scratch.
const std::vector<AsSizes> kThree{{320u, 1000u, 100u}, {1000u, 3000u, 300u}, {130u, 500u, 50u}};
struct AsFeatures
{
    VkPhysicalDeviceAccelerationStructureFeaturesKHR as{};
    AsFeatures()
    {
        as.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR;
        as.accelerationStructure = VK_TRUE;
    }
};
} // namespace

// ---- Step 1: the two rules, with Step 2's sizes

TRACE(byhand_step1)
{
    // Step 1's table: the arrow ends at 320, so the square goes at 512, the next multiple of 256; 512 + 208 = 720, so
    // the triangle at 768; 768 + 152 = 920 bytes in all. Packed end to end: 0, 320, 528, 680 in all (make.out case 2).
    const std::vector<AsSizes> three{{320u, 41368u, 0u}, {208u, 41256u, 0u}, {152u, 41184u, 0u}};
    const AsMemoryPlan p = PlanAsMemory(three, 8u, BuildRecording::Batched);
    CHECK(Same(p.structureOffsets, {0u, 512u, 768u}) && p.storageBytes == 920u);
    CHECK(320u + 208u == 528u && 528u + 152u == 680u);
    CHECK(920u - 680u == 240u);
}

// ---- Step 8: the plan

TRACE(step8)
{
    std::vector<AsSizes> three = {{320u, 41368u, 0u}, {208u, 41256u, 0u}, {152u, 41184u, 0u}};   // Step 2's sizes
    AsMemoryPlan a = PlanAsMemory(three, 8u, BuildRecording::Batched);
        // a.structureOffsets 0, 512, 768        a.storageBytes 920: 768 + 152
        // a.scratchOffsets 0, 41368, 82624      a.scratchBytes 123808: 82624 + 41184
    CHECK(Same(a.structureOffsets, {0u, 512u, 768u}) && a.storageBytes == 920u);
    CHECK(Same(a.scratchOffsets, {0u, 41368u, 82624u}) && a.scratchBytes == 123808u);
    AsMemoryPlan b = PlanAsMemory(three, 8u, BuildRecording::OneAtATime);
        // b.structureOffsets 0, 512, 768        b.storageBytes 920
        // b.scratchOffsets 0, 0, 0              b.scratchBytes 41368, the largest
    CHECK(Same(b.structureOffsets, {0u, 512u, 768u}) && b.storageBytes == 920u);
    CHECK(Same(b.scratchOffsets, {0u, 0u, 0u}) && b.scratchBytes == 41368u);
}

TRACE(byhand_step8)
{
    // The further cases, each a test's: the tests' three builds.
    const AsMemoryPlan p8 = PlanAsMemory(kThree, 8u, BuildRecording::Batched);
    CHECK(Same(p8.structureOffsets, {0u, 512u, 1536u}) && p8.storageBytes == 1666u);
    CHECK(Same(p8.scratchOffsets, {0u, 1000u, 4000u}) && p8.scratchBytes == 4500u);
    const AsMemoryPlan p128 = PlanAsMemory(kThree, 128u, BuildRecording::Batched);
    CHECK(Same(p128.structureOffsets, {0u, 512u, 1536u}) && p128.storageBytes == 1666u);
    CHECK(Same(p128.scratchOffsets, {0u, 1024u, 4096u}) && p128.scratchBytes == 4596u);
    const AsMemoryPlan one = PlanAsMemory(kThree, 8u, BuildRecording::OneAtATime);
    CHECK(Same(one.structureOffsets, {0u, 512u, 1536u}) && one.storageBytes == 1666u);
    CHECK(Same(one.scratchOffsets, {0u, 0u, 0u}) && one.scratchBytes == 3000u);
    const AsMemoryPlan p0 = PlanAsMemory(kThree, 0u, BuildRecording::Batched);
    CHECK(Same(p0.scratchOffsets, {0u, 1000u, 4000u}) && p0.scratchBytes == 4500u);
    const AsMemoryPlan none = PlanAsMemory({}, 8u, BuildRecording::Batched);
    CHECK(none.structureOffsets.empty() && none.scratchOffsets.empty() && none.storageBytes == 0u && none.scratchBytes == 0u);
    // By hand 1: two builds of 256 bytes of structure, 1,001 and 500 of scratch, alignment 0, batched.
    const std::vector<AsSizes> odd{{256u, 1001u, 0u}, {256u, 500u, 0u}};
    const AsMemoryPlan q = PlanAsMemory(odd, 0u, BuildRecording::Batched);
    CHECK(Same(q.structureOffsets, {0u, 256u}) && q.storageBytes == 512u);
    CHECK(Same(q.scratchOffsets, {0u, 1001u}) && q.scratchBytes == 1501u);
    // By hand 2: a version that adds each build's updateScratch: the first row's regions at 0, 104, 408, 458 in all.
    WRONG("counts_updates", Same(p8.scratchOffsets, {0u, 104u, 408u}) && p8.scratchBytes == 458u);
    // By hand 3: a version that rounds storageBytes up to 256 too: 1,792 where 1,666 is right.
    WRONG("storage_rounded", p8.storageBytes == 1792u);
    // By hand 4: a version that rounds the scratch place only while it is still 0: at 128, 0, 1000, 4000 and 4500.
    WRONG("aligned_once", Same(p128.scratchOffsets, {0u, 1000u, 4000u}) && p128.scratchBytes == 4500u);
}

// ---- Step 9: its check

TRACE(step9)
{
    std::vector<AsSizes> three = {{320u, 41368u, 0u}, {208u, 41256u, 0u}, {152u, 41184u, 0u}};   // Step 2's sizes
    AsMemoryPlan p = PlanAsMemory(three, 8u, BuildRecording::Batched);
    std::vector<std::string> said = ValidateAsPlan(p, three, 8u, BuildRecording::Batched);    // said: empty
    CHECK(said.empty());
    p.structureOffsets[1] = 320u;                                     // the square packed end to end, as in Step 3
    said = ValidateAsPlan(p, three, 8u, BuildRecording::Batched);
        // said: "structure 1 is at 320, not a multiple of 256"
    CHECK(said == Lines{"structure 1 is at 320, not a multiple of 256"});
    AsMemoryPlan shared = PlanAsMemory(three, 8u, BuildRecording::OneAtATime);
    said = ValidateAsPlan(shared, three, 8u, BuildRecording::OneAtATime);                    // said: empty
    CHECK(said.empty());
    said = ValidateAsPlan(shared, three, 8u, BuildRecording::Batched);                       // Step 4's mistake
        // said: "scratch regions 0 and 1 both use bytes 0 to 41256 in one build command"
        //       "scratch regions 0 and 2 both use bytes 0 to 41184 in one build command"
        //       "scratch regions 1 and 2 both use bytes 0 to 41184 in one build command"
    CHECK((said == Lines{"scratch regions 0 and 1 both use bytes 0 to 41256 in one build command",
                         "scratch regions 0 and 2 both use bytes 0 to 41184 in one build command",
                         "scratch regions 1 and 2 both use bytes 0 to 41184 in one build command"}));
}

TRACE(byhand_step9)
{
    // The further cases, each a test's: the tests' three builds, planned batched at 8 or one at a time, then changed.
    auto batched = [] { return PlanAsMemory(kThree, 8u, BuildRecording::Batched); };
    auto turns = [] { return PlanAsMemory(kThree, 8u, BuildRecording::OneAtATime); };
    AsMemoryPlan c1 = batched();
    c1.structureOffsets.pop_back();
    CHECK(ValidateAsPlan(c1, kThree, 8u, BuildRecording::Batched) ==
          Lines{"the plan has 2 structure offsets and 3 scratch offsets for 3 builds"});
    AsMemoryPlan c2 = batched();
    c2.structureOffsets[1] = 320u;
    c2.scratchOffsets.push_back(0u);
    const Lines c2said = ValidateAsPlan(c2, kThree, 8u, BuildRecording::Batched);
    CHECK(c2said == Lines{"the plan has 3 structure offsets and 4 scratch offsets for 3 builds"});
    AsMemoryPlan o = batched();
    o.structureOffsets[1] = 256u;
    const Lines osaid = ValidateAsPlan(o, kThree, 8u, BuildRecording::Batched);
    CHECK(osaid == Lines{"structures 0 and 1 both use bytes 256 to 320"});
    AsMemoryPlan s = batched();
    s.storageBytes = 1600u;
    CHECK(ValidateAsPlan(s, kThree, 8u, BuildRecording::Batched) == Lines{"structure 2, bytes 1536 to 1666, runs past the storage buffer's 1600"});
    AsMemoryPlan e = batched();
    e.scratchBytes = 4400u;
    CHECK(ValidateAsPlan(e, kThree, 8u, BuildRecording::Batched) == Lines{"scratch 2, bytes 4000 to 4500, runs past the scratch buffer's 4400"});
    CHECK((ValidateAsPlan(batched(), kThree, 128u, BuildRecording::Batched) ==
          Lines{"scratch 1 is at 1000, not a multiple of 128", "scratch 2 is at 4000, not a multiple of 128"}));
    AsMemoryPlan r = turns();
    r.scratchBytes = 2000u;
    const Lines rsaid = ValidateAsPlan(r, kThree, 8u, BuildRecording::OneAtATime);
    CHECK(rsaid == Lines{"scratch 1, bytes 0 to 3000, runs past the scratch buffer's 2000"});
    AsMemoryPlan m = turns();
    m.scratchOffsets[2] = 4u;
    CHECK(ValidateAsPlan(m, kThree, 8u, BuildRecording::OneAtATime) == Lines{"scratch 2 is at 4, not a multiple of 8"});
    const std::vector<AsSizes> two{{256u, 64u, 0u}, {256u, 64u, 0u}};
    const AsMemoryPlan meet = PlanAsMemory(two, 8u, BuildRecording::Batched);
    CHECK(Same(meet.structureOffsets, {0u, 256u}) && Same(meet.scratchOffsets, {0u, 64u}));
    const Lines meetsaid = ValidateAsPlan(meet, two, 8u, BuildRecording::Batched);
    CHECK(meetsaid.empty());
    AsMemoryPlan all = turns();
    all.structureOffsets[1] = 300u;
    all.storageBytes = 1600u;
    CHECK((ValidateAsPlan(all, kThree, 8u, BuildRecording::Batched) ==
          Lines{"structure 1 is at 300, not a multiple of 256", "structure 2, bytes 1536 to 1666, runs past the storage buffer's 1600",
                "structures 0 and 1 both use bytes 300 to 320", "scratch regions 0 and 1 both use bytes 0 to 1000 in one build command",
                "scratch regions 0 and 2 both use bytes 0 to 500 in one build command",
                "scratch regions 1 and 2 both use bytes 0 to 500 in one build command"}));
    const AsMemoryPlan z = PlanAsMemory(kThree, 0u, BuildRecording::Batched);
    CHECK(ValidateAsPlan(z, kThree, 0u, BuildRecording::Batched).empty());
    CHECK(ValidateAsPlan(PlanAsMemory({}, 8u, BuildRecording::Batched), {}, 8u, BuildRecording::Batched).empty());
    // By hand 2: a version that asks from <= to for the structures: the meeting pair is reported, with no bytes between.
    WRONG("overlap_le", meetsaid == Lines{"structures 0 and 1 both use bytes 256 to 256"});
    // By hand 3: a version that takes the smaller start for from: every pair of structures reported.
    WRONG("from_min", (osaid == Lines{"structures 0 and 1 both use bytes 0 to 320", "structures 0 and 2 both use bytes 0 to 320",
                                     "structures 1 and 2 both use bytes 256 to 1256"}));
    // By hand 4: a version that stops at the counts only when a list is too short: c2 says the counts, then goes on.
    WRONG("count_goes_on", (c2said == Lines{"the plan has 3 structure offsets and 4 scratch offsets for 3 builds",
                                            "structure 1 is at 320, not a multiple of 256"}));
    // By hand 5: a version that asks for the scratch end only when batched: the seventh row says nothing.
    WRONG("end_batched_only", rsaid.empty());
}

// ---- Step 10: building in one call, on this machine's lavapipe

TRACE(step10)
{
    AsFeatures f;                                                                                       //~
    auto kit = FRG::Test::MakeKit([&](DeviceBuilder& b) {                                               //~
        b.SetComputeRequired(true).SetBufferDeviceAddress(true)                                          //~
         .AddRequiredExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)                             //~
         .AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME).AddExtensionStruct(&f.as); //~
    }, true, true);                                                                                     //~
    const Device& device = kit->gpu.device;                                                             //~
    MemoryAllocator& allocator = *kit->allocator;                                                       //~
    CommandPool& pool = *kit->pool;                                                                     //~
    const FRG::Test::ValidationWatch watch;                                                             //~
    const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT; //~
    const std::vector<float> verts{-0.2f, -0.2f, 0.f, 0.2f, -0.2f, 0.f, -0.2f, 0.2f, 0.f, 0.2f, 0.2f, 0.f}; //~
    const std::vector<uint32_t> idx{0u, 1u, 2u, 1u, 3u, 2u};                                            //~
    auto vb = HostBuffer(device, *kit->ownBlocks, std::span<const float>(verts), input);                //~
    auto ib = HostBuffer(device, *kit->ownBlocks, std::span<const uint32_t>(idx), input);               //~
    CHECK(vb && ib);
    TriangleMeshDesc mesh;                                                                              //~
    mesh.vertexAddress = *vb->DeviceAddress(); mesh.vertexCount = 4u; mesh.vertexStride = 12u;          //~
    mesh.indexAddress = *ib->DeviceAddress(); mesh.indexCount = 6u;                                     //~
    const DeviceFunctions functions = DeviceFunctions::Load(device.Handle());  // the extension's functions loaded
    CHECK(functions.Require("vkCmdBuildAccelerationStructuresKHR"));
    const BlasGeometry square = DescribeTriangles(mesh);   // a square of 4 vertices and 6 indices: 2 triangles
    CHECK(square.range.primitiveCount == 2u);
    auto blas = BuildBottomLevel(device, allocator, pool, functions, std::span(&square, 1u), "square");
        // blas: a bottom level, built and waited for: Size() 208, Address() not 0
    CHECK(blas.HasValue());
    CHECK(blas->Type() == VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR && blas->Size() == 208u && blas->Address() != 0u);
    CHECK(blas->Handle() != VK_NULL_HANDLE);
    AsInstanceDesc one;
    one.transform = {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f};   // as built
    one.blas = blas->Address();                                                    // the square's address
    const auto record = MakeInstance(one);                                         // Lesson 114: one record of 64 bytes
    CHECK(record.has_value() && sizeof(*record) == 64u);
    auto tlas = BuildTopLevel(device, allocator, pool, functions, std::span(&*record, 1u), "scene");
        // tlas: a top level of 1 instance, built and waited for; Address() not 0
    CHECK(tlas.HasValue());
    CHECK(tlas->Type() == VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR && tlas->Address() != 0u);
    const VkAccelerationStructureKHR handle = tlas->Handle();                      //~
    AccelerationStructure scene = std::move(tlas).Value();
        // scene: the top level; the object left in tlas holds VK_NULL_HANDLE and 0
    CHECK(scene.Handle() == handle && handle != VK_NULL_HANDLE && scene.Address() != 0u);
    CHECK(tlas->Handle() == VK_NULL_HANDLE && tlas->Address() == 0u);
    CHECK(watch.New() == 0u);
}

TRACE(step10_refused)
{
    auto kit = FRG::Test::MakeKit();                                               //~
    const Device& plain = kit->gpu.device;                                         //~
    MemoryAllocator& allocator = *kit->allocator;                                  //~
    CommandPool& pool = *kit->pool;                                                //~
    auto sink = std::make_shared<MemorySink>();                                    //~
    Log::AddSink(sink);                                                            //~
    const DeviceFunctions none = DeviceFunctions::Load(plain.Handle());    // a device made without the extension
    CHECK(!none.Require("vkCmdBuildAccelerationStructuresKHR"));
    auto a = BuildBottomLevel(plain, allocator, pool, none, {});           // a: NotSupported, logged
    auto b = BuildTopLevel(plain, allocator, pool, none, {});              // b: InvalidArgument, logged: asked first
    Log::ClearSinks();                                                             //~
    CHECK(!a.HasValue() && a.GetError().Code() == ErrorCode::NotSupported);
    CHECK(!b.HasValue() && b.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(sink->Records().size() == 2u);
    CHECK(sink->Records()[0].category == "AccelerationStructure" && sink->Records()[1].category == "AccelerationStructure");
}
