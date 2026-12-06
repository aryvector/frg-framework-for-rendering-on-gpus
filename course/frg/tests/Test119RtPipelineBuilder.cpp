// Lesson 119 — The ray tracing pipeline builder
#include "GpuKit.hpp"
#include "Test119Spirv.hpp"
#include <RayTracing/AccelerationInputs.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/RtPipelineBuilder.hpp>
#include <cstring>
#include <array>
#include <optional>
#include <set>
#include "TestSupport.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Descriptors;
using namespace FRG::RayTracing;

namespace
{
VkShaderModule Fake(uintptr_t n) { return reinterpret_cast<VkShaderModule>(n); }
// An assertion where none is expected fails the test it fired in. Without a handler, FRG_ASSERT aborts, and the whole
// run stops there: a stage kind your IsRayTracingStage leaves out would end every test after it.
struct NoAssertions final
{
    std::vector<std::string> fired;
    NoAssertions() { SetAssertHandler([this](const AssertionInfo& info) { fired.push_back(info.message); }); }
    ~NoAssertions()
    {
        SetAssertHandler(nullptr);
        CHECK_MESSAGE(fired.empty(), "an assertion fired where none was expected: " << (fired.empty() ? std::string() : fired.front()));
    }
    NoAssertions(const NoAssertions&) = delete;
    NoAssertions& operator=(const NoAssertions&) = delete;
};
// the usual trio: ray generation, miss, closest hit
RtPipelineBuilder Trio()
{
    RtPipelineBuilder b;
    const uint32_t rg = b.AddShader(Fake(1), ShaderStage::RayGeneration), ms = b.AddShader(Fake(2), ShaderStage::Miss), ch = b.AddShader(Fake(3), ShaderStage::ClosestHit);
    b.AddGeneralGroup(rg); b.AddGeneralGroup(ms); b.AddTriangleHitGroup(ch);
    return b;
}
} // namespace

TEST_SUITE("L119") {

FRG_TEST("Each stage gets its own Vulkan stage flag",
         "A miss shader registered with the ray generation flag is a different shader "
         "to the pipeline. The six kinds map to six flags.",
         "ToVulkan, from Lesson 21: the ray tracing stages are ShaderStage values like any other.")
{
    CHECK(ToVulkan(ShaderStage::RayGeneration) == VK_SHADER_STAGE_RAYGEN_BIT_KHR);
    CHECK(ToVulkan(ShaderStage::Miss) == VK_SHADER_STAGE_MISS_BIT_KHR);
    CHECK(ToVulkan(ShaderStage::ClosestHit) == VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR);
    CHECK(ToVulkan(ShaderStage::AnyHit) == VK_SHADER_STAGE_ANY_HIT_BIT_KHR);
    CHECK(ToVulkan(ShaderStage::Intersection) == VK_SHADER_STAGE_INTERSECTION_BIT_KHR);
    CHECK(ToVulkan(ShaderStage::Callable) == VK_SHADER_STAGE_CALLABLE_BIT_KHR);
    CHECK(IsRayTracingStage(ShaderStage::Callable));
    CHECK_FALSE(IsRayTracingStage(ShaderStage::Fragment));
}

FRG_TEST("Stages and groups are numbered in the order they are added",
         "Groups name stages by index, and Vulkan gives one handle per group in group order, "
         "which the shader binding table's records copy — so the numbers must be stable.",
         "Return the size of the list before adding.")
{
    const NoAssertions guard;
    RtPipelineBuilder b;
    CHECK(b.AddShader(Fake(1), ShaderStage::RayGeneration) == 0u);
    CHECK(b.AddShader(Fake(2), ShaderStage::Miss) == 1u);
    CHECK(b.AddGeneralGroup(0u) == 0u);
    CHECK(b.AddGeneralGroup(1u) == 1u);
    RtPipelineAssembly a;
    AssembleRayTracingPipeline(b.Desc(), {}, VK_NULL_HANDLE, a);
    REQUIRE(a.stages.size() == 2u);
    CHECK(a.stages[1].stage == VK_SHADER_STAGE_MISS_BIT_KHR);
    CHECK(a.stages[1].module == Fake(2));
}

FRG_TEST("A general group marks every other field unused",
         "The specification: for a general group, closestHitShader, anyHitShader and "
         "intersectionShader must be VK_SHADER_UNUSED_KHR (VUID 03475). Left at 0 "
         "they name stage 0 — the ray generation shader.",
         "Set all three to VK_SHADER_UNUSED_KHR.")
{
    const NoAssertions guard;
    const RtPipelineBuilder b = Trio();   // keep the builder alive: a reference into a temporary dangles
    REQUIRE(b.Desc().groups.size() == 3u);
    const auto& g = b.Desc().groups[1];
    CHECK(g.type == VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR);
    CHECK(g.generalShader == 1u);
    CHECK(g.closestHitShader == VK_SHADER_UNUSED_KHR);
    CHECK(g.anyHitShader == VK_SHADER_UNUSED_KHR);
    CHECK(g.intersectionShader == VK_SHADER_UNUSED_KHR);
}

FRG_TEST("A triangles hit group has no general or intersection stage",
         "VUID 03477: its intersectionShader must be VK_SHADER_UNUSED_KHR; and a hit "
         "group has no general stage.",
         "generalShader and intersectionShader unused; closest and any hit as given.")
{
    const NoAssertions guard;
    const RtPipelineBuilder b = Trio();
    REQUIRE(b.Desc().groups.size() == 3u);
    const auto& g = b.Desc().groups[2];
    CHECK(g.type == VK_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT_GROUP_KHR);
    CHECK(g.generalShader == VK_SHADER_UNUSED_KHR);
    CHECK(g.closestHitShader == 2u);
    CHECK(g.anyHitShader == VK_SHADER_UNUSED_KHR);
    CHECK(g.intersectionShader == VK_SHADER_UNUSED_KHR);
}

FRG_TEST("A procedural hit group names its intersection stage",
         "Procedural geometry has no triangles; the intersection shader decides where "
         "the ray hits it (VUID 03476).",
         "PROCEDURAL_HIT_GROUP, intersectionShader set, generalShader unused.")
{
    const NoAssertions guard;
    RtPipelineBuilder b;
    const uint32_t is = b.AddShader(Fake(1), ShaderStage::Intersection), ch = b.AddShader(Fake(2), ShaderStage::ClosestHit);
    b.AddProceduralHitGroup(is, ch);
    REQUIRE(b.Desc().groups.size() == 1u);
    const auto& g = b.Desc().groups[0];
    CHECK(g.type == VK_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT_GROUP_KHR);
    CHECK(g.intersectionShader == is);
    CHECK(g.closestHitShader == ch);
    CHECK(g.generalShader == VK_SHADER_UNUSED_KHR);
}

FRG_TEST("Every structure carries its sType",
         "A zero sType is not a stage or a group to the driver.",
         "Set sType on each stage and group.")
{
    const NoAssertions guard;
    const RtPipelineBuilder b = Trio();
    RtPipelineAssembly a;
    AssembleRayTracingPipeline(b.Desc(), {}, VK_NULL_HANDLE, a);
    for (const auto& s : a.stages) CHECK(s.sType == VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO);
    for (const auto& g : b.Desc().groups) CHECK(g.sType == VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR);
}

FRG_TEST("The usual trio validates clean",
         "Ray generation, miss and a triangles hit group with a closest hit.",
         "Nothing to report.")
{
    const NoAssertions guard;
    CHECK(Trio().Validate(31u).empty());
}

FRG_TEST("A general group around a hit stage is reported",
         "VUID 03474: a general group's stage must be ray generation, miss or callable.",
         "Check the kind of the general stage.")
{
    const NoAssertions guard;
    RtPipelineBuilder b;
    b.AddGeneralGroup(b.AddShader(Fake(1), ShaderStage::RayGeneration));
    b.AddGeneralGroup(b.AddShader(Fake(2), ShaderStage::ClosestHit));
    CHECK(b.Validate(31u) == std::vector<std::string>{"group 1: a general group's stage must be ray generation, miss or callable; stage 1 is a closest-hit stage"});
}

FRG_TEST("A hit group naming the wrong kind of stage is reported",
         "Its closest hit must be a closest-hit stage (VUID 03478), its any hit an "
         "any-hit stage — here the miss stage is given as the closest hit.",
         "Check each named stage's kind.")
{
    const NoAssertions guard;
    using V = std::vector<std::string>;
    RtPipelineBuilder b;
    b.AddGeneralGroup(b.AddShader(Fake(1), ShaderStage::RayGeneration));
    b.AddTriangleHitGroup(b.AddShader(Fake(2), ShaderStage::Miss));
    CHECK(b.Validate(31u) == V{"group 1: its closest hit, stage 1, is a miss stage"});
    RtPipelineBuilder c;                                    // the any-hit slot, given a closest-hit stage
    c.AddGeneralGroup(c.AddShader(Fake(1), ShaderStage::RayGeneration));
    const uint32_t hit = c.AddShader(Fake(2), ShaderStage::ClosestHit);
    c.AddTriangleHitGroup(hit, hit);
    CHECK(c.Validate(31u) == V{"group 1: its any hit, stage 1, is a closest-hit stage"});
    RtPipelineBuilder p;                                    // a procedural group: its intersection slot given an any hit
    p.AddGeneralGroup(p.AddShader(Fake(1), ShaderStage::RayGeneration));
    const uint32_t any = p.AddShader(Fake(2), ShaderStage::AnyHit);
    p.AddProceduralHitGroup(any);
    CHECK(p.Validate(31u) == V{"group 1: its intersection, stage 1, is an any-hit stage"});
}

FRG_TEST("A stage index out of range is reported",
         "Index 7 of three stages names nothing.",
         "Every used index below the stage count.")
{
    const NoAssertions guard;
    RtPipelineBuilder b = Trio();
    b.AddTriangleHitGroup(7u);
    b.AddGeneralGroup(3u);                                  // one past the last: there is no stage 3 of three
    CHECK(b.Validate(31u) == std::vector<std::string>{"group 3: stage 7 does not exist; there are 3", "group 4: stage 3 does not exist; there are 3"});
}

FRG_TEST("Recursion deeper than the device allows is reported",
         "VUID 03589: at most the device's maxRayRecursionDepth — 31 on the course's "
         "device; other devices allow as little as 1.",
         "Compare with the value passed in.")
{
    const NoAssertions guard;
    RtPipelineBuilder b = Trio();
    b.SetMaxRecursionDepth(2u);
    CHECK(b.Validate(31u).empty());
    CHECK(b.Validate(2u).empty());
    CHECK(b.Validate(1u) == std::vector<std::string>{"recursion depth 2 exceeds the device's 1"});
}

FRG_TEST("A pipeline without ray generation is reported",
         "Nothing can start a ray: vkCmdTraceRaysKHR needs a ray generation group.",
         "At least one general group whose stage is ray generation.")
{
    const NoAssertions guard;
    RtPipelineBuilder b;
    b.AddGeneralGroup(b.AddShader(Fake(1), ShaderStage::Miss));
    b.AddShader(Fake(2), ShaderStage::RayGeneration);       // a ray generation stage, but in no group
    CHECK(b.Validate(31u) == std::vector<std::string>{"no ray generation group: nothing can start a ray"});
}


FRG_TEST("A callable stage in a general group is fine",
         "Ray generation, miss and callable are the three general stages: a callable shader is called from another "
         "stage, through its own group.",
         "Accept a callable stage in a general group.")
{
    const NoAssertions guard;
    RtPipelineBuilder b = Trio();
    b.AddGeneralGroup(b.AddShader(Fake(4), ShaderStage::Callable));
    CHECK(b.Validate(31u).empty());
}

FRG_TEST("Flags add up, and a dynamic state is listed once",
         "Two AddFlags calls are two flags; the same dynamic state added twice is one, since Vulkan forbids a state "
         "listed twice (VUID-VkPipelineDynamicStateCreateInfo-pDynamicStates-01442).",
         "OR each flag in; add a dynamic state only when it is not there yet.")
{
    const NoAssertions guard;
    RtPipelineBuilder b = Trio();
    b.AddFlags(VK_PIPELINE_CREATE_RAY_TRACING_SKIP_AABBS_BIT_KHR).AddFlags(VK_PIPELINE_CREATE_RAY_TRACING_NO_NULL_MISS_SHADERS_BIT_KHR);
    b.AddDynamicState(VK_DYNAMIC_STATE_RAY_TRACING_PIPELINE_STACK_SIZE_KHR).AddDynamicState(VK_DYNAMIC_STATE_RAY_TRACING_PIPELINE_STACK_SIZE_KHR);
    CHECK(b.Desc().flags == (VK_PIPELINE_CREATE_RAY_TRACING_SKIP_AABBS_BIT_KHR | VK_PIPELINE_CREATE_RAY_TRACING_NO_NULL_MISS_SHADERS_BIT_KHR));
    CHECK(b.Desc().dynamicStates.size() == 1u);
}

FRG_TEST("A procedural hit group without an intersection stage is reported",
         "Procedural geometry has no triangles: only an intersection shader can say where a ray hits it.",
         "For a procedural group, an unused intersection is a problem of its own.")
{
    const NoAssertions guard;
    RtPipelineBuilder b;
    b.AddGeneralGroup(b.AddShader(Fake(1), ShaderStage::RayGeneration));
    b.AddProceduralHitGroup(VK_SHADER_UNUSED_KHR, b.AddShader(Fake(2), ShaderStage::ClosestHit));
    CHECK(b.Validate(31u) == std::vector<std::string>{"group 1: a procedural hit group needs an intersection stage"});
}

FRG_TEST("Every problem is said, the groups' in order, then the pipeline's",
         "A description with five faults says five things, in an order that does not change from run to run.",
         "Check every group, every slot, then the ray generation group and the recursion; never stop at the first.")
{
    const NoAssertions guard;
    RtPipelineBuilder b;
    const uint32_t ms = b.AddShader(Fake(1), ShaderStage::Miss), ch = b.AddShader(Fake(2), ShaderStage::ClosestHit);
    b.AddGeneralGroup(ch);
    b.AddTriangleHitGroup(ms, 5u);
    b.SetMaxRecursionDepth(4u);
    CHECK(b.Validate(3u) == std::vector<std::string>{
        "group 0: a general group's stage must be ray generation, miss or callable; stage 1 is a closest-hit stage",
        "group 1: its closest hit, stage 0, is a miss stage", "group 1: stage 5 does not exist; there are 2",
        "no ray generation group: nothing can start a ray", "recursion depth 4 exceeds the device's 3"});
}

FRG_TEST("Shaders come from a path, code or a module — and only ray tracing stages",
         "The stage from the extension (.rgen, .rmiss, .rchit ...), as for graphics; code keeps its SPIR-V and stage, "
         "a file its defines, for Build to make the module from. A vertex shader is not a ray tracing stage: a bug, "
         "and the index returned says nothing was added.",
         "One ShaderStageDesc per AddShader: the file and defines, the code's SPIR-V and stage, or the module, stage "
         "and entry point. FRG_ASSERT on a stage that is not a ray tracing one.")
{
    const NoAssertions guard;
    RtPipelineBuilder b;
    CHECK(b.AddShader("shaders/gen.rgen") == 0u);
    CHECK(b.AddShader("shaders/sky.rmiss") == 1u);
    ShaderCode code;
    code.stage = ShaderStage::ClosestHit;
    code.spirv = {0x07230203u, 0x00010600u, 0u, 1u, 0u};
    CHECK(b.AddShader(code) == 2u);
    CHECK(b.AddShader("shaders/lit.rchit", ShaderStage::ClosestHit, {{"SHADOWS", "1"}}) == 3u);
    REQUIRE(b.Desc().stages.size() == 4u);
    CHECK(b.Desc().stages[1].stage == ShaderStage::Miss);
    CHECK(b.Desc().stages[1].file == std::filesystem::path("shaders/sky.rmiss"));
    CHECK(b.Desc().stages[2].stage == ShaderStage::ClosestHit);
    CHECK(b.Desc().stages[2].spirv == code.spirv);
    REQUIRE(b.Desc().stages[3].defines.size() == 1u);
    CHECK((b.Desc().stages[3].defines[0].name == "SHADOWS" && b.Desc().stages[3].defines[0].value == "1"));
    FRG::Test::ExpectAssertions expect;
    CHECK(b.AddShader(Fake(9), ShaderStage::Vertex) == VK_SHADER_UNUSED_KHR);
    CHECK(expect.Count() == 1u);
    CHECK(b.Desc().stages.size() == 4u);
}

FRG_TEST("The entry point's name belongs to the builder, not to your string",
         "The old builder kept the pointer it was given, so AddStage(..., name.c_str()) with a temporary string "
         "left Vulkan reading freed memory. The name is now copied, and the assembly points at the copy.",
         "Store entry points as std::string in the description; point pName at it when assembling.")
{
    const NoAssertions guard;
    RtPipelineBuilder b;
    b.AddGeneralGroup(b.AddShader(Fake(1), ShaderStage::RayGeneration, std::string("trace") + "_main"));   // a temporary
    RtPipelineAssembly a;
    AssembleRayTracingPipeline(b.Desc(), {}, VK_NULL_HANDLE, a);
    REQUIRE(a.info.stageCount == 1u);
    CHECK(std::string(a.info.pStages[0].pName) == "trace_main");
    CHECK(a.info.pStages[0].pName == b.Desc().stages[0].entryPoint.c_str());
}

FRG_TEST("The ray tracing create-info carries stages, groups, recursion, layout and your structures",
         "A module given to Assemble replaces the stage's own — Build passes the ones it compiled; groups, recursion "
         "depth, dynamic states, flags and your structures land where Vulkan reads them.",
         "Fill the assembly's arrays, then the create-info pointing at them.")
{
    const NoAssertions guard;
    VkRayTracingPipelineInterfaceCreateInfoKHR iface{};  iface.sType = VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_INTERFACE_CREATE_INFO_KHR;
    RtPipelineBuilder b;
    const uint32_t gen = b.AddShader("gen.rgen"), hit = b.AddShader(Fake(7), ShaderStage::ClosestHit);
    b.AddGeneralGroup(gen); b.AddTriangleHitGroup(hit);
    b.SetMaxRecursionDepth(2u).AddDynamicState(VK_DYNAMIC_STATE_RAY_TRACING_PIPELINE_STACK_SIZE_KHR)
     .AddFlags(VK_PIPELINE_CREATE_RAY_TRACING_SKIP_AABBS_BIT_KHR).AddExtensionStruct(&iface);
    const VkShaderModule compiled[] = {Fake(5), VK_NULL_HANDLE};
    const auto layout = reinterpret_cast<VkPipelineLayout>(uintptr_t{0x1A});
    RtPipelineAssembly a;
    AssembleRayTracingPipeline(b.Desc(), compiled, layout, a);
    REQUIRE(a.info.stageCount == 2u);
    REQUIRE(a.info.groupCount == 2u);
    CHECK(a.info.pStages[0].module == Fake(5));         // the compiled module, for the file
    CHECK(a.info.pStages[1].module == Fake(7));         // the stage's own
    CHECK(a.info.pStages[1].stage == VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR);
    CHECK(a.info.pGroups[1].closestHitShader == hit);
    CHECK(a.info.maxPipelineRayRecursionDepth == 2u);
    CHECK(a.info.layout == layout);
    REQUIRE(a.info.pDynamicState != nullptr);
    CHECK(a.info.pDynamicState->pDynamicStates[0] == VK_DYNAMIC_STATE_RAY_TRACING_PIPELINE_STACK_SIZE_KHR);
    CHECK(a.info.flags == VK_PIPELINE_CREATE_RAY_TRACING_SKIP_AABBS_BIT_KHR);
    CHECK(a.info.pNext == &iface);
}

// ------------------------------------------------------------------ ray tracing pipelines on the GPU, judged by the rays they trace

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
bool RtPipelinesOffered()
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
std::unique_ptr<FRG::Test::Kit> RtKit(RtFeatures& f)
{
    return FRG::Test::MakeKit([&](DeviceBuilder& b) {
        b.SetComputeRequired(true).SetBufferDeviceAddress(true)
         .AddRequiredExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME).AddRequiredExtension(VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME)
         .AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME).AddExtensionStruct(&f.as).AddExtensionStruct(&f.rt);
    }, true);
}
VkPhysicalDeviceRayTracingPipelinePropertiesKHR RtProperties(const Device& device)
{
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rp{};
    rp.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR;
    VkPhysicalDeviceProperties2 p2{};
    p2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2; p2.pNext = &rp;
    vkGetPhysicalDeviceProperties2(device.PhysicalHandle(), &p2);
    return rp;
}
// The three stages as modules, kept alive while pipelines are built from them.
struct Stages
{
    std::optional<ShaderModule> gen, miss, hit;
    explicit Stages(const Device& d)
    {
        auto g = ShaderModule::Create(d, std::span<const uint32_t>(test90::k_trace_rgen), ShaderStage::RayGeneration);
        auto m = ShaderModule::Create(d, std::span<const uint32_t>(test90::k_trace_rmiss), ShaderStage::Miss);
        auto h = ShaderModule::Create(d, std::span<const uint32_t>(test90::k_trace_rchit), ShaderStage::ClosestHit);
        REQUIRE((g && m && h));
        gen.emplace(std::move(g).Value()); miss.emplace(std::move(m).Value()); hit.emplace(std::move(h).Value());
    }
};
// The create-info the builder would hand Vulkan, checked before Build: a wrong one, with no layout say, can crash the
// driver and end the whole run, where this REQUIRE fails one test. "The ray tracing create-info carries ..." says
// what is wrong with it.
void RequireAssembled(const RtPipelineBuilder& b, uint32_t stages, uint32_t groups)
{
    const auto probe = reinterpret_cast<VkPipelineLayout>(uintptr_t{0x1A});
    RtPipelineAssembly a;
    AssembleRayTracingPipeline(b.Desc(), {}, probe, a);
    REQUIRE_MESSAGE((a.info.layout == probe && a.info.stageCount == stages && a.info.groupCount == groups && a.info.pStages != nullptr &&
                     a.info.pGroups != nullptr),
                    "AssembleRayTracingPipeline's create-info is not right yet, so it is not handed to Vulkan");
}
} // namespace

FRG_TEST("A ray tracing pipeline is built with the groups asked for",
         "Groups are what the shader binding table points at: ray generation, miss and hit, each a handle the GPU looks up "
         "per ray. A group missing or out of order is a ray that runs the wrong shader.",
         "Fewer or repeated handles mean the groups did not reach vkCreateRayTracingPipelinesKHR in the order added: each "
         "Add...Group appends one VkRayTracingShaderGroupCreateInfoKHR. A bind point other than ray tracing means Build "
         "never set it.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(RtPipelinesOffered(), "the GPU lacks VK_KHR_acceleration_structure, VK_KHR_ray_tracing_pipeline or VK_KHR_deferred_host_operations");
    const NoAssertions guard;
    const FRG::Test::ValidationWatch watch;
    {
        RtFeatures f;
        auto kit = RtKit(f);
        const Stages st(kit->gpu.device);
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR).Build(kit->gpu.device);
        REQUIRE(layout);
        RtPipelineBuilder rb;
        rb.AddGeneralGroup(rb.AddShader(st.gen->Handle(), ShaderStage::RayGeneration));
        rb.AddGeneralGroup(rb.AddShader(st.miss->Handle(), ShaderStage::Miss));
        rb.AddTriangleHitGroup(rb.AddShader(st.hit->Handle(), ShaderStage::ClosestHit));
        rb.AddDescriptorSetLayout(layout->Handle());
        RequireAssembled(rb, 3u, 3u);
        auto pipeline = rb.Build(kit->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        CHECK(pipeline->BindPoint() == VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR);
        const uint32_t size = RtProperties(kit->gpu.device).shaderGroupHandleSize;
        auto handles = reinterpret_cast<PFN_vkGetRayTracingShaderGroupHandlesKHR>(vkGetDeviceProcAddr(kit->gpu.device.Handle(), "vkGetRayTracingShaderGroupHandlesKHR"));
        REQUIRE(handles);
        std::vector<std::byte> bytes(3u * size);
        REQUIRE(handles(kit->gpu.device.Handle(), pipeline->Handle(), 0u, 3u, bytes.size(), bytes.data()) == VK_SUCCESS);
        std::set<std::vector<std::byte>> distinct;
        for (uint32_t g = 0; g < 3u; ++g) distinct.insert(std::vector<std::byte>(bytes.begin() + g * size, bytes.begin() + (g + 1) * size));
        CHECK_MESSAGE(distinct.size() == 3u, "three groups gave " << distinct.size() << " distinct handles");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Traced rays hit the triangle where it is, and miss everywhere else",
         "The whole pipeline at once: acceleration structures, groups, a shader binding table, a trace. A hit shown as a miss "
         "or the reverse is the most common first ray tracing bug - and no error reports it.",
         "Blue everywhere means the hit group never ran: the closest-hit shader is not in a triangle hit group, or the hit "
         "region of the table points elsewhere. Red everywhere means the miss group is wrong. Nothing written means the ray "
         "generation group is not group 0, where its region starts.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(RtPipelinesOffered(), "the GPU lacks VK_KHR_acceleration_structure, VK_KHR_ray_tracing_pipeline or VK_KHR_deferred_host_operations");
    const NoAssertions guard;
    const FRG::Test::ValidationWatch watch;
    {
        RtFeatures f;
        auto kit = RtKit(f);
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
        std::vector<VkAccelerationStructureKHR> structures;
        auto hostBuffer = [&](VkDeviceSize size, VkBufferUsageFlags usage, const void* data) -> Buffer& {
            keep.push_back(FRG::Test::MakeBuffer(*kit, size, usage, MemoryUsage::HostVisible));
            if (data) std::memcpy(keep.back().MappedData(), data, size_t(size));
            return keep.back();
        };
        keep.reserve(16);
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
        // One triangle in the middle of the view, then an instance of it.
        const float vertices[] = {-0.5f, -0.5f, 0.f, 0.5f, -0.5f, 0.f, 0.f, 0.5f, 0.f};
        const uint32_t indices[] = {0u, 1u, 2u};
        Buffer& vb = hostBuffer(sizeof vertices, input, vertices);
        Buffer& ib = hostBuffer(sizeof indices, input, indices);
        TriangleMeshDesc mesh;
        mesh.vertexAddress = *vb.DeviceAddress(); mesh.vertexCount = 3u; mesh.vertexStride = 12u; mesh.indexAddress = *ib.DeviceAddress(); mesh.indexCount = 3u;
        const BlasGeometry bg = DescribeTriangles(mesh);
        AsInstanceDesc id;
        id.transform = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
        id.blas = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, bg.geometry, bg.range.primitiveCount);
        id.mask = 0xFFu;
        const auto instance = MakeInstance(id);
        REQUIRE(instance);
        Buffer& instances = hostBuffer(sizeof(VkAccelerationStructureInstanceKHR), input, &*instance);
        VkAccelerationStructureGeometryKHR tg{};
        tg.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR; tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
        tg.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
        tg.geometry.instances.data.deviceAddress = *instances.DeviceAddress();
        (void)build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, 1u);
        // The pipeline.
        const Stages st(dev);
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR).Build(dev);
        REQUIRE(layout);
        RtPipelineBuilder rb;
        rb.AddGeneralGroup(rb.AddShader(st.gen->Handle(), ShaderStage::RayGeneration));
        rb.AddGeneralGroup(rb.AddShader(st.miss->Handle(), ShaderStage::Miss));
        rb.AddTriangleHitGroup(rb.AddShader(st.hit->Handle(), ShaderStage::ClosestHit));
        rb.AddDescriptorSetLayout(layout->Handle());
        RequireAssembled(rb, 3u, 3u);
        auto pipeline = rb.Build(dev);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        constexpr uint32_t W = 16u;
        Buffer out = FRG::Test::MakeBuffer(*kit, W * W * 16u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
        // Pools sized for this layout: the default description holds no acceleration structures, and the allocator counts.
        auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(dev);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        DescriptorWriter().WriteAccelerationStructure(0u, structures.back()).WriteBuffer(1u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(dev, *set);
        // A minimal shader binding table, laid out as Lesson 119's measurements lay it out: one record a region, each region
        // at the base alignment.
        const auto rp = RtProperties(dev);
        const VkDeviceSize hs = rp.shaderGroupHandleSize;
        const VkDeviceSize stride = (hs + rp.shaderGroupHandleAlignment - 1u) / rp.shaderGroupHandleAlignment * rp.shaderGroupHandleAlignment;
        const VkDeviceSize region = (stride + rp.shaderGroupBaseAlignment - 1u) / rp.shaderGroupBaseAlignment * rp.shaderGroupBaseAlignment;
        std::vector<std::byte> handles(3u * hs);
        REQUIRE(groupHandles(d, pipeline->Handle(), 0u, 3u, handles.size(), handles.data()) == VK_SUCCESS);
        Buffer& table = hostBuffer(3u * region + rp.shaderGroupBaseAlignment, VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr);
        const VkDeviceAddress raw = *table.DeviceAddress();
        const VkDeviceAddress base = (raw + rp.shaderGroupBaseAlignment - 1u) & ~VkDeviceAddress(rp.shaderGroupBaseAlignment - 1u);
        auto* bytes = static_cast<std::byte*>(table.MappedData()) + (base - raw);
        for (uint32_t g = 0; g < 3u; ++g) std::memcpy(bytes + g * region, handles.data() + g * hs, size_t(hs));
        const VkStridedDeviceAddressRegionKHR gen{base, region, region}, miss{base + region, stride, stride}, hit{base + 2u * region, stride, stride}, none{};
        FRG::Test::Run(*kit, [&](VkCommandBuffer c) {
            pipeline->Bind(c);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline->Layout(), 0u, 1u, &*set, 0u, nullptr);
            traceRays(c, &gen, &miss, &hit, &none, W, W, 1u);
            VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
            vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &mb, 0u, nullptr, 0u, nullptr);
        });
        std::vector<float> px(W * W * 4u);
        std::memcpy(px.data(), out.MappedData(), px.size() * 4u);
        auto rgb = [&](uint32_t x, uint32_t y) { const float* q = &px[(y * W + x) * 4u]; return std::array<float, 3>{q[0], q[1], q[2]}; };
        const auto centre = rgb(W / 2u, W / 2u), corner = rgb(0u, 0u);
        CHECK_MESSAGE((centre[0] == 1.f && centre[2] == 0.f), "the ray through the triangle's middle gave (" << centre[0] << ", " << centre[1] << ", " << centre[2] << "), not the hit shader's red");
        CHECK_MESSAGE((corner[0] == 0.f && corner[2] == 1.f), "the ray through the corner gave (" << corner[0] << ", " << corner[1] << ", " << corner[2] << "), not the miss shader's blue");
        for (VkAccelerationStructureKHR as : structures) destroyAs(d, as, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Stages given as SPIR-V or as a file are made into modules for the pipeline",
         "Build makes a module for each stage that came as code or as a file, and keeps it until the create call has "
         "read it; a stage given as a module of yours is used as it is.",
         "A failed Build means a stage's code or file did not become a module, or the module was destroyed before "
         "vkCreateRayTracingPipelinesKHR read it: keep the modules in a vector until Build returns.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(RtPipelinesOffered(), "the GPU lacks VK_KHR_acceleration_structure, VK_KHR_ray_tracing_pipeline or VK_KHR_deferred_host_operations");
    const NoAssertions guard;
    const FRG::Test::ValidationWatch watch;
    {
        RtFeatures f;
        auto kit = RtKit(f);
        const Device& dev = kit->gpu.device;
        const Stages st(dev);
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR).Build(dev);
        REQUIRE(layout);
        // The ray generation stage as SPIR-V in memory; the miss stage as a .spv file; the closest hit as a module.
        ShaderCode gen;
        gen.stage = ShaderStage::RayGeneration;
        gen.spirv.assign(std::begin(test90::k_trace_rgen), std::end(test90::k_trace_rgen));
        const std::filesystem::path file = std::filesystem::temp_directory_path() / "frg_test119_sky.rmiss.spv";
        {
            std::ofstream out(file, std::ios::binary);
            out.write(reinterpret_cast<const char*>(test90::k_trace_rmiss), sizeof test90::k_trace_rmiss);
            REQUIRE(out.good());
        }
        RtPipelineBuilder rb;
        rb.AddGeneralGroup(rb.AddShader(gen));
        rb.AddGeneralGroup(rb.AddShader(file));
        rb.AddTriangleHitGroup(rb.AddShader(st.hit->Handle(), ShaderStage::ClosestHit));
        rb.AddDescriptorSetLayout(layout->Handle());
        RequireAssembled(rb, 3u, 3u);
        auto pipeline = rb.Build(dev);
        std::filesystem::remove(file);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        CHECK(pipeline->Handle() != VK_NULL_HANDLE);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Build refuses a pipeline the device cannot build",
         "A recursion depth beyond the device's limit, or a hit shader in a general group, is invalid Vulkan that the "
         "create call need not refuse: Lesson 119 measured a pipeline built, with success, at recursion 32 of 31 when the "
         "validation layer let the call through to the driver. Refusing "
         "first, with the rule named, is the difference between an error message and a pipeline that is not what it says.",
         "A pipeline built here means Build skipped its own checks: compare the recursion depth with the device's "
         "maxRayRecursionDepth, and each group's shaders with the stages its type allows, before creating anything.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(RtPipelinesOffered(), "the GPU lacks VK_KHR_acceleration_structure, VK_KHR_ray_tracing_pipeline or VK_KHR_deferred_host_operations");
    const NoAssertions guard;
    const FRG::Test::ValidationWatch watch;
    {
        RtFeatures f;
        auto kit = RtKit(f);
        const Stages st(kit->gpu.device);
        const uint32_t limit = RtProperties(kit->gpu.device).maxRayRecursionDepth;
        // The shaders' set layout given, as an app would: if Build lets a pipeline through, it is otherwise well formed.
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR).Build(kit->gpu.device);
        REQUIRE(layout);
        RtPipelineBuilder deep;
        deep.AddGeneralGroup(deep.AddShader(st.gen->Handle(), ShaderStage::RayGeneration));
        deep.AddGeneralGroup(deep.AddShader(st.miss->Handle(), ShaderStage::Miss));
        deep.AddTriangleHitGroup(deep.AddShader(st.hit->Handle(), ShaderStage::ClosestHit));
        deep.SetMaxRecursionDepth(limit + 1u).AddDescriptorSetLayout(layout->Handle());
        RequireAssembled(deep, 3u, 3u);
        CHECK_MESSAGE(!deep.Build(kit->gpu.device), "a pipeline was built with recursion depth " << limit + 1u << ", above the device's " << limit);
        RtPipelineBuilder misplaced;
        misplaced.AddGeneralGroup(misplaced.AddShader(st.gen->Handle(), ShaderStage::RayGeneration));
        misplaced.AddGeneralGroup(misplaced.AddShader(st.hit->Handle(), ShaderStage::ClosestHit));   // a hit shader in a general group
        misplaced.AddDescriptorSetLayout(layout->Handle());
        RequireAssembled(misplaced, 2u, 2u);
        CHECK_MESSAGE(!misplaced.Build(kit->gpu.device), "a pipeline was built with a closest-hit shader in a general group");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ found by the object-layer guard: every public function tested

FRG_TEST("The remaining ray tracing setters land in the description",
         "A shared layout, a cache, push constants for a frame number, a name for a capture - one setter each.",
         "A default where the value was set means the setter did not store it.")
{
    const VkPipelineLayout layout = reinterpret_cast<VkPipelineLayout>(uintptr_t(0x1234));
    const VkPipelineCache cache = reinterpret_cast<VkPipelineCache>(uintptr_t(0x5678));
    RtPipelineBuilder b;
    b.AddPushConstantRange(VK_SHADER_STAGE_RAYGEN_BIT_KHR, 0u, 8u).SetLayout(layout).SetCache(cache).SetDebugName("paths");
    REQUIRE(b.Desc().pushConstants.size() == 1u);
    CHECK((b.Desc().pushConstants[0].stageFlags == VK_SHADER_STAGE_RAYGEN_BIT_KHR && b.Desc().pushConstants[0].size == 8u));
    CHECK(b.Desc().layout == layout);
    CHECK(b.Desc().cache == cache);
    CHECK(b.Desc().debugName == "paths");
}

} // TEST_SUITE
