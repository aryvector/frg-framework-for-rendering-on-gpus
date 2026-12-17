// Lesson 119's traces, each with a check for every state its comments claim (frgtools/traces.py 119 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/RayTracing/RtPipelineBuilder.cpp), which is linked first, so the
// answer's definitions are what runs; the reference engine supplies the earlier lessons.
// Steps 8 to 12 need no GPU: FakeModule and FakeLayout are made-up handles that nothing gives to Vulkan. Step 13 runs on
// this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357, through the engine's own
// Instance and Device: `device` with the three ray tracing extensions and their features, as the GPU tests make it,
// and `plain` without them. The messenger is the engine's, given a callback that keeps every message: it returns
// VK_FALSE, so a call the layer reports goes on to the driver, as in an app. The shaders are the tests'
// (frg/tests/Test119Spirv.hpp).
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/RtPipelineBuilder.hpp>
#include <Shaders/ShaderModule.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"
#include "C:/home/you/gpud-course/frg/tests/Test119Spirv.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iterator>
#include <limits>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Descriptors;
using namespace FRG::Devices;
using namespace FRG::Pipelines;
using namespace FRG::RayTracing;
using namespace FRG::Shaders;

// ---- what Build asks of Vulkan, seen from outside: these definitions take the place of the loader's for the module
// calls, and forward through vkGetDeviceProcAddr (the layer's, then the driver's).
static int g_created = 0, g_destroyed = 0;
extern "C" VKAPI_ATTR VkResult VKAPI_CALL vkCreateShaderModule(VkDevice device, const VkShaderModuleCreateInfo* info,
                                                               const VkAllocationCallbacks* callbacks, VkShaderModule* module)
{
    ++g_created;
    const auto real = reinterpret_cast<PFN_vkCreateShaderModule>(vkGetDeviceProcAddr(device, "vkCreateShaderModule"));
    return real(device, info, callbacks, module);
}
extern "C" VKAPI_ATTR void VKAPI_CALL vkDestroyShaderModule(VkDevice device, VkShaderModule module, const VkAllocationCallbacks* callbacks)
{
    ++g_destroyed;
    const auto real = reinterpret_cast<PFN_vkDestroyShaderModule>(vkGetDeviceProcAddr(device, "vkDestroyShaderModule"));
    real(device, module, callbacks);
}

namespace
{
using V = std::vector<std::string>;
VkShaderModule FakeModule(uintptr_t n) { return reinterpret_cast<VkShaderModule>(n); }
VkPipelineLayout FakeLayout(uintptr_t n) { return reinterpret_cast<VkPipelineLayout>(n); }
constexpr uint32_t U = VK_SHADER_UNUSED_KHR;

// One group as the page's comments describe it: its sType, its type and its four stage fields.
bool Is(const VkRayTracingShaderGroupCreateInfoKHR& g, VkRayTracingShaderGroupTypeKHR type, uint32_t general,
        uint32_t closest, uint32_t any, uint32_t intersection)
{
    return g.sType == VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR && g.type == type &&
           g.generalShader == general && g.closestHitShader == closest && g.anyHitShader == any &&
           g.intersectionShader == intersection;
}
constexpr auto GENERAL = VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR;
constexpr auto TRIANGLES = VK_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT_GROUP_KHR;
constexpr auto PROCEDURAL = VK_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT_GROUP_KHR;

[[noreturn]] void Stop(const char* what, const std::string& detail)
{
    std::printf("%s: %s\n", what, detail.c_str());
    std::exit(2);
}

// The course's GPU through the engine: one instance with validation; `device`, made with the three ray tracing
// extensions and their features (as the GPU tests' RtKit makes it), and `plain`, made without them. Never destroyed:
// the process ends after the traces.
struct Gpu
{
    Instance instance;
    Device device;
    Device plain;
};
std::vector<std::string>& Said()   // every message the layer gave, in order
{
    static std::vector<std::string> said;
    return said;
}
Gpu& G()
{
    static VkPhysicalDeviceAccelerationStructureFeaturesKHR as{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
    static VkPhysicalDeviceRayTracingPipelineFeaturesKHR rt{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR};
    static Gpu* g = [] {
        as.accelerationStructure = VK_TRUE;
        rt.rayTracingPipeline = VK_TRUE;
        auto instance = InstanceBuilder()
                            .SetApplicationName("lesson 119 traces")
                            .SetValidation(true)
                            .SetDebugCallback([](MessageSeverity, const char* m) { Said().push_back(m ? m : ""); })
                            .Build();
        if (!instance) Stop("no instance", instance.GetError().Detail());
        auto device = DeviceBuilder()
                          .SetPresentRequired(false)
                          .SetComputeRequired(true)
                          .SetBufferDeviceAddress(true)
                          .AddRequiredExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
                          .AddRequiredExtension(VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME)
                          .AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
                          .AddExtensionStruct(&as)
                          .AddExtensionStruct(&rt)
                          .Build(*instance);
        if (!device) Stop("no ray tracing device", device.GetError().Detail());
        auto plain = DeviceBuilder().SetPresentRequired(false).Build(*instance);
        if (!plain) Stop("no plain device", plain.GetError().Detail());
        return new Gpu{std::move(instance).Value(), std::move(device).Value(), std::move(plain).Value()};
    }();
    return *g;
}

// A builder with the usual trio: ray generation, miss and closest hit, in three groups (the tests' Trio()).
RtPipelineBuilder Trio()
{
    RtPipelineBuilder b;
    const uint32_t rg = b.AddShader(FakeModule(1), ShaderStage::RayGeneration);
    const uint32_t ms = b.AddShader(FakeModule(2), ShaderStage::Miss);
    const uint32_t ch = b.AddShader(FakeModule(3), ShaderStage::ClosestHit);
    b.AddGeneralGroup(rg);
    b.AddGeneralGroup(ms);
    b.AddTriangleHitGroup(ch);
    return b;
}
} // namespace

// ---------------------------------------------------------------- Step 8: stages
TRACE(step8)
{
    ShaderCode code;                                                       //~
    code.stage = ShaderStage::ClosestHit;                                  //~
    code.spirv = {0x07230203u, 0x00010600u, 0u, 1u, 0u};                   //~
    int assertions = 0;
    SetAssertHandler([&](const AssertionInfo&) { ++assertions; });
    RtPipelineBuilder rt;
    uint32_t gen = rt.AddShader("shaders/gen.rgen");                       // gen 0: RayGeneration, the file as given
    CHECK(gen == 0u && rt.Desc().stages[0].stage == ShaderStage::RayGeneration);
    CHECK(rt.Desc().stages[0].file == std::filesystem::path("shaders/gen.rgen") && rt.Desc().stages[0].spirv.empty());
    WRONG("index_off_by_one", gen == 1u);
    uint32_t sky = rt.AddShader(FakeModule(2), ShaderStage::Miss, "sky");  // sky 1: Miss, module 2, entry point "sky"
    CHECK(sky == 1u && rt.Desc().stages[1].stage == ShaderStage::Miss && rt.Desc().stages[1].module == FakeModule(2));
    CHECK(rt.Desc().stages[1].entryPoint == "sky");
    WRONG("index_off_by_one", sky == 2u);
    uint32_t lit = rt.AddShader(code);                                     // lit 2: ClosestHit, a copy of code's 5 words
    CHECK(lit == 2u && rt.Desc().stages[2].stage == ShaderStage::ClosestHit && rt.Desc().stages[2].spirv == code.spirv);
    CHECK(code.spirv.size() == 5u);
    uint32_t vs = rt.AddShader(FakeModule(9), ShaderStage::Vertex);        // assertions 1; vs is VK_SHADER_UNUSED_KHR
    CHECK(assertions == 1 && vs == VK_SHADER_UNUSED_KHR);
                                                                           // rt still has 3 stages
    CHECK(rt.Desc().stages.size() == 3u);
    SetAssertHandler(nullptr);
}

// The table's four calls on the same rt, in order; and By hand 1 and 2.
TRACE(byhand_step8)
{
    ShaderCode code;
    code.stage = ShaderStage::ClosestHit;
    code.spirv = {0x07230203u, 0x00010600u, 0u, 1u, 0u};
    int assertions = 0;
    std::string last;
    SetAssertHandler([&](const AssertionInfo& info) { ++assertions; last = info.message; });
    RtPipelineBuilder rt;
    const uint32_t gen = rt.AddShader("shaders/gen.rgen");
    rt.AddShader(FakeModule(2), ShaderStage::Miss, "sky");
    rt.AddShader(code);
    rt.AddShader(FakeModule(9), ShaderStage::Vertex);
    const uint32_t r3 = rt.AddShader("shaders/lit.rchit", ShaderStage::ClosestHit, {{"SHADOWS", "1"}});
    CHECK(r3 == 3u && rt.Desc().stages[3].stage == ShaderStage::ClosestHit);
    CHECK(rt.Desc().stages[3].file == std::filesystem::path("shaders/lit.rchit") && rt.Desc().stages[3].defines.size() == 1u);
    CHECK(rt.Desc().stages[3].defines[0].name == "SHADOWS" && rt.Desc().stages[3].defines[0].value == "1");
    const uint32_t r4 = rt.AddShader("shaders/sky.rmiss.spv");
    CHECK(r4 == 4u && rt.Desc().stages[4].stage == ShaderStage::Miss);
    const uint32_t r5 = rt.AddShader(FakeModule(4), ShaderStage::Callable);
    CHECK(r5 == 5u && rt.Desc().stages[5].stage == ShaderStage::Callable && rt.Desc().stages[5].entryPoint == "main");
    CHECK(assertions == 1);
    WRONG("no_callable", r5 == VK_SHADER_UNUSED_KHR && assertions == 2);   // By hand 2: the callable stage refused
    const uint32_t r6 = rt.AddShader("common.glsl");
    CHECK(r6 == VK_SHADER_UNUSED_KHR && assertions == 2 && rt.Desc().stages.size() == 6u);
    CHECK(last == "common.glsl: the extension names no shader stage: give the stage");
    // By hand 1: AddStage returns the count after the append
    rt.AddGeneralGroup(gen);
    WRONG("index_off_by_one", rt.Desc().groups[0].generalShader == 1u && rt.Desc().stages[1].stage == ShaderStage::Miss);
    CHECK(rt.Desc().groups[0].generalShader == 0u && rt.Desc().stages[0].stage == ShaderStage::RayGeneration);
    SetAssertHandler(nullptr);
}

// ---------------------------------------------------------------- Step 9: groups
TRACE(step9)
{
    RtPipelineBuilder rt;
    uint32_t gen = rt.AddShader(FakeModule(1), ShaderStage::RayGeneration);   // stage 0
    CHECK(gen == 0u);
    uint32_t sky = rt.AddShader(FakeModule(2), ShaderStage::Miss);            // stage 1
    CHECK(sky == 1u);
    uint32_t lit = rt.AddShader(FakeModule(3), ShaderStage::ClosestHit);      // stage 2
    CHECK(lit == 2u);
    uint32_t g0 = rt.AddGeneralGroup(gen);       // g0 0: GENERAL, generalShader 0, the other three unused
    CHECK(g0 == 0u && Is(rt.Desc().groups[0], GENERAL, 0u, U, U, U));
    uint32_t g1 = rt.AddGeneralGroup(sky);       // g1 1: GENERAL, generalShader 1, the other three unused
    CHECK(g1 == 1u && Is(rt.Desc().groups[1], GENERAL, 1u, U, U, U));
    WRONG("group_zeroed", rt.Desc().groups[1].closestHitShader == 0u);   // By hand 1: 0, stage 0, ray generation
    uint32_t g2 = rt.AddTriangleHitGroup(lit);   // g2 2: TRIANGLES_HIT_GROUP, closestHitShader 2, the other three unused
    CHECK(g2 == 2u && Is(rt.Desc().groups[2], TRIANGLES, U, 2u, U, U));
}

// The table's three calls on the same rt, in order; VK_SHADER_UNUSED_KHR's value.
TRACE(byhand_step9)
{
    CHECK(VK_SHADER_UNUSED_KHR == 4294967295u && VK_SHADER_UNUSED_KHR == std::numeric_limits<uint32_t>::max());
    RtPipelineBuilder rt;
    rt.AddShader(FakeModule(1), ShaderStage::RayGeneration);
    const uint32_t sky = rt.AddShader(FakeModule(2), ShaderStage::Miss);
    const uint32_t lit = rt.AddShader(FakeModule(3), ShaderStage::ClosestHit);
    rt.AddGeneralGroup(0u);
    rt.AddGeneralGroup(sky);
    rt.AddTriangleHitGroup(lit);
    CHECK(rt.AddTriangleHitGroup(lit, lit) == 3u && Is(rt.Desc().groups[3], TRIANGLES, U, 2u, 2u, U));
    CHECK(rt.AddProceduralHitGroup(sky, lit) == 4u && Is(rt.Desc().groups[4], PROCEDURAL, U, 2u, U, 1u));
    CHECK(rt.AddGeneralGroup(7u) == 5u && Is(rt.Desc().groups[5], GENERAL, 7u, U, U, U));
    CHECK(rt.Desc().groups.size() == 6u && rt.Desc().stages.size() == 3u);
}

// ---------------------------------------------------------------- Step 10: the setters
TRACE(step10)
{
    RtPipelineBuilder rt;
    rt.SetMaxRecursionDepth(2);                                            // maxRecursionDepth 2
    CHECK(rt.Desc().maxRecursionDepth == 2u);
    rt.AddFlags(VK_PIPELINE_CREATE_RAY_TRACING_SKIP_AABBS_BIT_KHR);         // flags: SKIP_AABBS
    CHECK(rt.Desc().flags == VK_PIPELINE_CREATE_RAY_TRACING_SKIP_AABBS_BIT_KHR);
    rt.AddFlags(VK_PIPELINE_CREATE_RAY_TRACING_NO_NULL_MISS_SHADERS_BIT_KHR);  // flags: SKIP_AABBS and NO_NULL_MISS_SHADERS
    CHECK(rt.Desc().flags == (VK_PIPELINE_CREATE_RAY_TRACING_SKIP_AABBS_BIT_KHR | VK_PIPELINE_CREATE_RAY_TRACING_NO_NULL_MISS_SHADERS_BIT_KHR));
    rt.AddDynamicState(VK_DYNAMIC_STATE_RAY_TRACING_PIPELINE_STACK_SIZE_KHR)
      .AddDynamicState(VK_DYNAMIC_STATE_RAY_TRACING_PIPELINE_STACK_SIZE_KHR);  // dynamicStates: the one state, once
    CHECK(rt.Desc().dynamicStates.size() == 1u && rt.Desc().dynamicStates[0] == VK_DYNAMIC_STATE_RAY_TRACING_PIPELINE_STACK_SIZE_KHR);
}

// The contract's "a later call replacing an earlier one", the appends, and AppendExtensionStruct's refusals.
TRACE(byhand_step10)
{
    int assertions = 0;
    SetAssertHandler([&](const AssertionInfo&) { ++assertions; });
    RtPipelineBuilder rt;
    RtPipelineBuilder& same = rt.SetLayout(FakeLayout(1)).SetLayout(FakeLayout(2)).SetDebugName("a").SetDebugName("paths");
    CHECK(&same == &rt && rt.Desc().layout == FakeLayout(2) && rt.Desc().debugName == "paths");
    rt.SetCache(reinterpret_cast<VkPipelineCache>(uintptr_t{0x5678})).SetMaxRecursionDepth(3).SetMaxRecursionDepth(1);
    CHECK(rt.Desc().cache == reinterpret_cast<VkPipelineCache>(uintptr_t{0x5678}) && rt.Desc().maxRecursionDepth == 1u);
    const auto s0 = reinterpret_cast<VkDescriptorSetLayout>(uintptr_t{0x10});
    const auto s1 = reinterpret_cast<VkDescriptorSetLayout>(uintptr_t{0x11});
    rt.AddDescriptorSetLayout(s0).AddDescriptorSetLayout(s1);
    CHECK((rt.Desc().setLayouts == std::vector<VkDescriptorSetLayout>{s0, s1}));
    rt.AddPushConstantRange(VK_SHADER_STAGE_RAYGEN_BIT_KHR, 8u, 16u);
    CHECK(rt.Desc().pushConstants.size() == 1u && rt.Desc().pushConstants[0].stageFlags == VK_SHADER_STAGE_RAYGEN_BIT_KHR);
    CHECK(rt.Desc().pushConstants[0].offset == 8u && rt.Desc().pushConstants[0].size == 16u);
    VkRayTracingPipelineInterfaceCreateInfoKHR iface{VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_INTERFACE_CREATE_INFO_KHR};
    rt.AddExtensionStruct(&iface);
    CHECK(rt.Desc().extensionStructs.size() == 1u && assertions == 0);
    rt.AddExtensionStruct(&iface).AddExtensionStruct(nullptr);           // the same one twice, then a null one
    CHECK(rt.Desc().extensionStructs.size() == 1u && assertions == 2);
    SetAssertHandler(nullptr);
}

// ---------------------------------------------------------------- Step 11: the create-info
TRACE(step11)
{
    RtPipelineBuilder rt;
    uint32_t gen = rt.AddShader("gen.rgen");                              // stage 0: a file, no module yet
    CHECK(gen == 0u && rt.Desc().stages[0].module == VK_NULL_HANDLE);
    uint32_t lit = rt.AddShader(FakeModule(7), ShaderStage::ClosestHit);  // stage 1: module 7, yours
    CHECK(lit == 1u && rt.Desc().stages[1].module == FakeModule(7));
    rt.AddGeneralGroup(gen);
    rt.AddTriangleHitGroup(lit);
    rt.SetMaxRecursionDepth(2);
    const VkShaderModule made[] = {FakeModule(5), VK_NULL_HANDLE};       // as from Build: 5 for stage 0, none for stage 1
    RtPipelineAssembly assembly;
    AssembleRayTracingPipeline(rt.Desc(), made, FakeLayout(0x1A), assembly);
        // assembly.info: stageCount 2, pStages assembly.stages.data(); groupCount 2, pGroups assembly.groups.data()
        // pStages[0]: RAYGEN_BIT, module 5, pName the description's "main"; pStages[1]: CLOSEST_HIT_BIT, module 7, its own
        // maxPipelineRayRecursionDepth 2, layout 0x1A, basePipelineIndex -1
        // pDynamicState null: no dynamic states; pNext null: no structures of yours
    CHECK(assembly.info.sType == VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_CREATE_INFO_KHR);
    CHECK(assembly.info.stageCount == 2u && assembly.info.pStages == assembly.stages.data() && assembly.stages.size() == 2u);
    CHECK(assembly.info.groupCount == 2u && assembly.info.pGroups == assembly.groups.data() && assembly.groups.size() == 2u);
    CHECK(assembly.info.pGroups[1].closestHitShader == 1u && assembly.info.pGroups[0].generalShader == 0u);
    CHECK(assembly.info.pStages[0].sType == VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO && assembly.info.pStages[1].sType == VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO);
    CHECK(assembly.info.pStages[0].stage == VK_SHADER_STAGE_RAYGEN_BIT_KHR && assembly.info.pStages[0].module == FakeModule(5));
    CHECK(assembly.info.pStages[0].pName == rt.Desc().stages[0].entryPoint.c_str() && std::string(assembly.info.pStages[0].pName) == "main");
    CHECK(assembly.info.pStages[1].stage == VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR && assembly.info.pStages[1].module == FakeModule(7));
    CHECK(assembly.info.maxPipelineRayRecursionDepth == 2u && assembly.info.layout == FakeLayout(0x1A) && assembly.info.basePipelineIndex == -1);
    CHECK(assembly.info.pDynamicState == nullptr && assembly.info.pNext == nullptr);
    WRONG("module_null_taken", assembly.info.pStages[1].module == VK_NULL_HANDLE);   // By hand 2
}

// The table's three rows, each on a fresh copy of the trace's description; By hand 1.
TRACE(byhand_step11)
{
    auto make = [] {
        RtPipelineBuilder rt;
        const uint32_t gen = rt.AddShader("gen.rgen");
        const uint32_t lit = rt.AddShader(FakeModule(7), ShaderStage::ClosestHit);
        rt.AddGeneralGroup(gen);
        rt.AddTriangleHitGroup(lit);
        rt.SetMaxRecursionDepth(2);
        return rt;
    };
    const VkShaderModule made[] = {FakeModule(5), VK_NULL_HANDLE};
    {
        RtPipelineBuilder rt = make();
        rt.AddDynamicState(VK_DYNAMIC_STATE_RAY_TRACING_PIPELINE_STACK_SIZE_KHR);
        RtPipelineAssembly a;
        AssembleRayTracingPipeline(rt.Desc(), made, FakeLayout(0x1A), a);
        CHECK(a.info.pDynamicState == &a.dynamic && a.dynamic.dynamicStateCount == 1u);
        CHECK(a.dynamic.sType == VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO);
        CHECK(a.info.pDynamicState->pDynamicStates[0] == VK_DYNAMIC_STATE_RAY_TRACING_PIPELINE_STACK_SIZE_KHR);
    }
    {
        VkRayTracingPipelineInterfaceCreateInfoKHR iface{VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_INTERFACE_CREATE_INFO_KHR};
        RtPipelineBuilder rt = make();
        rt.AddExtensionStruct(&iface);
        RtPipelineAssembly a;
        AssembleRayTracingPipeline(rt.Desc(), made, FakeLayout(0x1A), a);
        CHECK(a.info.pNext == &iface);
    }
    {
        RtPipelineBuilder rt = make();
        RtPipelineAssembly a;
        AssembleRayTracingPipeline(rt.Desc(), {}, FakeLayout(0x1A), a);
        CHECK(a.info.pStages[0].module == VK_NULL_HANDLE && a.info.pStages[1].module == FakeModule(7));
    }
    {
        RtPipelineBuilder rt = make();
        const VkShaderModule two[] = {VK_NULL_HANDLE, FakeModule(5)};   // By hand 1: null for the file, 5 for stage 1
        RtPipelineAssembly a;
        AssembleRayTracingPipeline(rt.Desc(), two, FakeLayout(0x1A), a);
        CHECK(a.info.pStages[0].module == VK_NULL_HANDLE && a.info.pStages[1].module == FakeModule(5));
    }
}

// ---------------------------------------------------------------- Step 12: the check
TRACE(step12)
{
    RtPipelineBuilder rt;
    uint32_t sky = rt.AddShader(FakeModule(1), ShaderStage::Miss);         // stage 0
    CHECK(sky == 0u);
    uint32_t lit = rt.AddShader(FakeModule(2), ShaderStage::ClosestHit);   // stage 1
    CHECK(lit == 1u);
    rt.AddGeneralGroup(lit);             // group 0: a closest hit in a general group
    rt.AddTriangleHitGroup(sky, 5);      // group 1: a miss stage as its closest hit; an any hit, stage 5 of 2
    CHECK(Is(rt.Desc().groups[0], GENERAL, 1u, U, U, U) && Is(rt.Desc().groups[1], TRIANGLES, U, 0u, 5u, U));
    rt.SetMaxRecursionDepth(4);
    std::vector<std::string> problems = rt.Validate(3);
        // problems, in this order:
        //   "group 0: a general group's stage must be ray generation, miss or callable; stage 1 is a closest-hit stage"
        //   "group 1: its closest hit, stage 0, is a miss stage"
        //   "group 1: stage 5 does not exist; there are 2"
        //   "no ray generation group: nothing can start a ray"
        //   "recursion depth 4 exceeds the device's 3"
    CHECK((problems == V{"group 0: a general group's stage must be ray generation, miss or callable; stage 1 is a closest-hit stage",
                        "group 1: its closest hit, stage 0, is a miss stage", "group 1: stage 5 does not exist; there are 2",
                        "no ray generation group: nothing can start a ray", "recursion depth 4 exceeds the device's 3"}));
    WRONG("first_only", (problems == V{   // By hand 1: three sentences, group 1's two lost
                                      "group 0: a general group's stage must be ray generation, miss or callable; stage 1 is a closest-hit stage",
                                      "no ray generation group: nothing can start a ray", "recursion depth 4 exceeds the device's 3"}));
}

// The table's rows, each with a ray generation group first; and the ray generation stage in no group.
TRACE(byhand_step12)
{
    SetAssertHandler([](const AssertionInfo&) {});   // the no_callable build asserts on the callable stage: keep running
    {
        RtPipelineBuilder b = Trio();
        b.SetMaxRecursionDepth(2u);
        CHECK(b.Validate(2u).empty());
        CHECK(b.Validate(1u) == V{"recursion depth 2 exceeds the device's 1"});
    }
    {
        RtPipelineBuilder b = Trio();
        b.AddGeneralGroup(b.AddShader(FakeModule(4), ShaderStage::Callable));
        CHECK(b.Validate(31u).empty());
    }
    {
        RtPipelineBuilder b;
        b.AddGeneralGroup(b.AddShader(FakeModule(1), ShaderStage::RayGeneration));
        const uint32_t hit = b.AddShader(FakeModule(2), ShaderStage::ClosestHit);
        b.AddTriangleHitGroup(hit, hit);
        CHECK(b.Validate(31u) == V{"group 1: its any hit, stage 1, is a closest-hit stage"});
    }
    {
        RtPipelineBuilder b;
        b.AddGeneralGroup(b.AddShader(FakeModule(1), ShaderStage::RayGeneration));
        b.AddProceduralHitGroup(b.AddShader(FakeModule(2), ShaderStage::AnyHit));
        CHECK(b.Validate(31u) == V{"group 1: its intersection, stage 1, is an any-hit stage"});
        WRONG("one_article", b.Validate(31u) == V{"group 1: its intersection, stage 1, is a any-hit stage"});   // By hand 2
    }
    {
        RtPipelineBuilder b;
        b.AddGeneralGroup(b.AddShader(FakeModule(1), ShaderStage::RayGeneration));
        b.AddProceduralHitGroup(VK_SHADER_UNUSED_KHR, b.AddShader(FakeModule(2), ShaderStage::ClosestHit));
        CHECK(b.Validate(31u) == V{"group 1: a procedural hit group needs an intersection stage"});
    }
    {
        RtPipelineBuilder b;
        b.AddGeneralGroup(b.AddShader(FakeModule(1), ShaderStage::RayGeneration));
        const uint32_t sky = b.AddShader(FakeModule(2), ShaderStage::Miss);
        b.AddProceduralHitGroup(sky, VK_SHADER_UNUSED_KHR, sky);   // the any hit and the intersection both a miss stage
        CHECK((b.Validate(31u) == V{"group 1: its any hit, stage 1, is a miss stage",
                                    "group 1: its intersection, stage 1, is a miss stage"}));
    }
    {
        RtPipelineBuilder b = Trio();
        b.AddGeneralGroup(3u);
        CHECK(b.Validate(31u) == V{"group 3: stage 3 does not exist; there are 3"});
    }
    {
        RtPipelineBuilder b;
        b.AddGeneralGroup(b.AddShader(FakeModule(1), ShaderStage::Miss));
        b.AddShader(FakeModule(2), ShaderStage::RayGeneration);             // a ray generation stage in no group
        CHECK(b.Validate(31u) == V{"no ray generation group: nothing can start a ray"});
    }
    SetAssertHandler(nullptr);
}

// ---------------------------------------------------------------- Step 13: Build, on the GPU
TRACE(step13)
{
    const Device& device = G().device;                                     //~
    ShaderCode gen;                                                        //~
    gen.stage = ShaderStage::RayGeneration;                                //~
    gen.spirv.assign(std::begin(test90::k_trace_rgen), std::end(test90::k_trace_rgen));   //~
    auto miss = ShaderModule::Create(device, std::span<const uint32_t>(test90::k_trace_rmiss), ShaderStage::Miss);   //~
    auto hit = ShaderModule::Create(device, std::span<const uint32_t>(test90::k_trace_rchit), ShaderStage::ClosestHit);   //~
    auto set = DescriptorSetLayoutBuilder()                                //~
                   .AddBinding(0u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)   //~
                   .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR)   //~
                   .Build(device);                                         //~
    if (!miss || !hit || !set) Stop("no modules or set layout", "");      //~
    const VkShaderModule missModule = miss->Handle();                      //~
    const VkShaderModule hitModule = hit->Handle();                        //~
    const VkDescriptorSetLayout sceneLayout = set->Handle();               //~
    RtPipelineBuilder rt;
    rt.AddGeneralGroup(rt.AddShader(gen));
    rt.AddGeneralGroup(rt.AddShader(missModule, ShaderStage::Miss));
    rt.AddTriangleHitGroup(rt.AddShader(hitModule, ShaderStage::ClosestHit));
    rt.AddDescriptorSetLayout(sceneLayout);
    const int created = g_created, destroyed = g_destroyed;               //~
    Result<Pipeline> traced = rt.Build(device);   // a pipeline, BindPoint() RAY_TRACING_KHR, a pipeline layout Build made
                                                  // one module made from gen's words, and destroyed before Build returned
    CHECK(traced.HasValue() && traced->Handle() != VK_NULL_HANDLE && traced->BindPoint() == VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR);
    CHECK(traced.HasValue() && traced->Layout() != VK_NULL_HANDLE);
    CHECK(g_created - created == 1 && g_destroyed - destroyed == 1);
    rt.SetMaxRecursionDepth(32);
    Result<Pipeline> deep = rt.Build(device);     // an error, InvalidArgument: "the ray tracing pipeline description is
                                                  //   not valid:", then "  recursion depth 32 exceeds the device's 31"
    CHECK(!deep.HasValue() && deep.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(!deep.HasValue() && deep.GetError().Detail() == "the ray tracing pipeline description is not valid:\n  recursion depth 32 exceeds the device's 31");
    CHECK(!deep.HasValue() && !deep.GetError().Frames().empty() && deep.GetError().Frames().back().what == "Could not build the ray tracing pipeline");
    WRONG("no_validate", deep.HasValue() && deep->Handle() != VK_NULL_HANDLE);   // By hand 1: in an app, a pipeline
}

// The table's rows run here (the description refused is the trace's), and By hand 2.
TRACE(byhand_step13)
{
    const Device& device = G().device;
    auto miss = ShaderModule::Create(device, std::span<const uint32_t>(test90::k_trace_rmiss), ShaderStage::Miss);
    auto hit = ShaderModule::Create(device, std::span<const uint32_t>(test90::k_trace_rchit), ShaderStage::ClosestHit);
    if (!miss || !hit) Stop("no modules", "");
    {
        // the limit: 31 on this GPU
        VkPhysicalDeviceRayTracingPipelinePropertiesKHR rp{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR};
        VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
        p2.pNext = &rp;
        vkGetPhysicalDeviceProperties2(device.PhysicalHandle(), &p2);
        CHECK(rp.maxRayRecursionDepth == 31u && rp.shaderGroupHandleSize == 32u);
    }
    {
        // a device without VK_KHR_ray_tracing_pipeline, given a description Validate would refuse: ExtensionMissing
        RtPipelineBuilder rt;
        rt.AddGeneralGroup(rt.AddShader(miss->Handle(), ShaderStage::ClosestHit));
        rt.SetMaxRecursionDepth(32);
        Result<Pipeline> p = rt.Build(G().plain);
        CHECK(!p.HasValue() && p.GetError().Code() == ErrorCode::ExtensionMissing);
        CHECK(!p.HasValue() && p.GetError().Detail() == "vkCreateRayTracingPipelinesKHR is not available: enable VK_KHR_ray_tracing_pipeline");
        CHECK(!p.HasValue() && !p.GetError().Frames().empty() && p.GetError().Frames().back().what == "Could not build the ray tracing pipeline");
    }
    {
        // a stage's file that does not exist: LoadShaderCode's FileNotFound, with the context added
        RtPipelineBuilder rt;
        rt.AddGeneralGroup(rt.AddShader("frg_trace119_missing.rgen"));
        rt.AddGeneralGroup(rt.AddShader(miss->Handle(), ShaderStage::Miss));
        rt.AddTriangleHitGroup(rt.AddShader(hit->Handle(), ShaderStage::ClosestHit));
        Result<Pipeline> p = rt.Build(device);
        CHECK(!p.HasValue() && p.GetError().Code() == ErrorCode::FileNotFound);
        CHECK(!p.HasValue() && !p.GetError().Frames().empty() && p.GetError().Frames().back().what == "Could not build the ray tracing pipeline");
    }
}
