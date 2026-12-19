// Lesson 55's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 55 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/src/Pipelines/Compute.cpp or GraphicsPipelineBuilder.cpp), which is linked
// first, so the answer's definitions are what runs. The byhand_ traces check the By-hand answers and the further cases.
// The GPU traces (Steps 10 to 13) run on this machine's lavapipe (llvmpipe, Vulkan 1.4.318) with validation layer
// 1.4.357, through the framework's own Instance and Device, made as the tests' MakeGpu makes them, and under a
// messenger that answers VK_TRUE, as the tests' StopReportedCalls does: a reported call stops in the layer.
// The SPIR-V arrays are the tests' own, copied word for word: k_fill_comp and k_special_comp from
// frg/tests/RawCompute.hpp, k_sized_fill_comp from frg/tests/Test55Spirv.hpp.
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Shaders/PipelineVariants.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Shaders/SpirvReflection.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Commands;
using namespace FRG::Core;
using namespace FRG::Descriptors;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Pipelines;
using namespace FRG::Resources;
using namespace FRG::Shaders;

// fill.comp:
//   #version 450
//   layout(local_size_x = 64) in;
//   layout(set = 0, binding = 0) buffer Out { uint v[]; } outBuf;
//   void main() { const uint i = gl_GlobalInvocationID.x; outBuf.v[i] = i * 7u + 1u; }
static constexpr uint32_t k_fill_comp[] = {
    0x07230203u, 0x00010600u, 0x0008000bu, 0x00000020u, 0x00000000u, 0x00020011u, 0x00000001u, 0x0006000bu,
    0x00000001u, 0x4c534c47u, 0x6474732eu, 0x3035342eu, 0x00000000u, 0x0003000eu, 0x00000000u, 0x00000001u,
    0x0007000fu, 0x00000005u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x0000000bu, 0x00000013u, 0x00060010u,
    0x00000004u, 0x00000011u, 0x00000040u, 0x00000001u, 0x00000001u, 0x00030003u, 0x00000002u, 0x000001c2u,
    0x00040005u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x00030005u, 0x00000008u, 0x00000069u, 0x00080005u,
    0x0000000bu, 0x475f6c67u, 0x61626f6cu, 0x766e496cu, 0x7461636fu, 0x496e6f69u, 0x00000044u, 0x00030005u,
    0x00000011u, 0x0074754fu, 0x00040006u, 0x00000011u, 0x00000000u, 0x00000076u, 0x00040005u, 0x00000013u,
    0x4274756fu, 0x00006675u, 0x00040047u, 0x0000000bu, 0x0000000bu, 0x0000001cu, 0x00040047u, 0x00000010u,
    0x00000006u, 0x00000004u, 0x00030047u, 0x00000011u, 0x00000002u, 0x00050048u, 0x00000011u, 0x00000000u,
    0x00000023u, 0x00000000u, 0x00040047u, 0x00000013u, 0x00000021u, 0x00000000u, 0x00040047u, 0x00000013u,
    0x00000022u, 0x00000000u, 0x00020013u, 0x00000002u, 0x00030021u, 0x00000003u, 0x00000002u, 0x00040015u,
    0x00000006u, 0x00000020u, 0x00000000u, 0x00040020u, 0x00000007u, 0x00000007u, 0x00000006u, 0x00040017u,
    0x00000009u, 0x00000006u, 0x00000003u, 0x00040020u, 0x0000000au, 0x00000001u, 0x00000009u, 0x0004003bu,
    0x0000000au, 0x0000000bu, 0x00000001u, 0x0004002bu, 0x00000006u, 0x0000000cu, 0x00000000u, 0x00040020u,
    0x0000000du, 0x00000001u, 0x00000006u, 0x0003001du, 0x00000010u, 0x00000006u, 0x0003001eu, 0x00000011u,
    0x00000010u, 0x00040020u, 0x00000012u, 0x0000000cu, 0x00000011u, 0x0004003bu, 0x00000012u, 0x00000013u,
    0x0000000cu, 0x00040015u, 0x00000014u, 0x00000020u, 0x00000001u, 0x0004002bu, 0x00000014u, 0x00000015u,
    0x00000000u, 0x0004002bu, 0x00000006u, 0x00000018u, 0x00000007u, 0x0004002bu, 0x00000006u, 0x0000001au,
    0x00000001u, 0x00040020u, 0x0000001cu, 0x0000000cu, 0x00000006u, 0x0004002bu, 0x00000006u, 0x0000001eu,
    0x00000040u, 0x0006002cu, 0x00000009u, 0x0000001fu, 0x0000001eu, 0x0000001au, 0x0000001au, 0x00050036u,
    0x00000002u, 0x00000004u, 0x00000000u, 0x00000003u, 0x000200f8u, 0x00000005u, 0x0004003bu, 0x00000007u,
    0x00000008u, 0x00000007u, 0x00050041u, 0x0000000du, 0x0000000eu, 0x0000000bu, 0x0000000cu, 0x0004003du,
    0x00000006u, 0x0000000fu, 0x0000000eu, 0x0003003eu, 0x00000008u, 0x0000000fu, 0x0004003du, 0x00000006u,
    0x00000016u, 0x00000008u, 0x0004003du, 0x00000006u, 0x00000017u, 0x00000008u, 0x00050084u, 0x00000006u,
    0x00000019u, 0x00000017u, 0x00000018u, 0x00050080u, 0x00000006u, 0x0000001bu, 0x00000019u, 0x0000001au,
    0x00060041u, 0x0000001cu, 0x0000001du, 0x00000013u, 0x00000015u, 0x00000016u, 0x0003003eu, 0x0000001du,
    0x0000001bu, 0x000100fdu, 0x00010038u,
};

// special.comp:
//   #version 450
//   layout(local_size_x = 64) in;
//   layout(constant_id = 0) const uint K = 1u;
//   layout(push_constant) uniform Push { uint add; } pc;
//   layout(set = 0, binding = 0) buffer Out { uint v[]; } outBuf;
//   void main() { const uint i = gl_GlobalInvocationID.x; outBuf.v[i] = i * K + pc.add; }
static constexpr uint32_t k_special_comp[] = {
    0x07230203u, 0x00010600u, 0x0008000bu, 0x00000026u, 0x00000000u, 0x00020011u, 0x00000001u, 0x0006000bu,
    0x00000001u, 0x4c534c47u, 0x6474732eu, 0x3035342eu, 0x00000000u, 0x0003000eu, 0x00000000u, 0x00000001u,
    0x0008000fu, 0x00000005u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x0000000bu, 0x00000013u, 0x0000001cu,
    0x00060010u, 0x00000004u, 0x00000011u, 0x00000040u, 0x00000001u, 0x00000001u, 0x00030003u, 0x00000002u,
    0x000001c2u, 0x00040005u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x00030005u, 0x00000008u, 0x00000069u,
    0x00080005u, 0x0000000bu, 0x475f6c67u, 0x61626f6cu, 0x766e496cu, 0x7461636fu, 0x496e6f69u, 0x00000044u,
    0x00030005u, 0x00000011u, 0x0074754fu, 0x00040006u, 0x00000011u, 0x00000000u, 0x00000076u, 0x00040005u,
    0x00000013u, 0x4274756fu, 0x00006675u, 0x00030005u, 0x00000018u, 0x0000004bu, 0x00040005u, 0x0000001au,
    0x68737550u, 0x00000000u, 0x00040006u, 0x0000001au, 0x00000000u, 0x00646461u, 0x00030005u, 0x0000001cu,
    0x00006370u, 0x00040047u, 0x0000000bu, 0x0000000bu, 0x0000001cu, 0x00040047u, 0x00000010u, 0x00000006u,
    0x00000004u, 0x00030047u, 0x00000011u, 0x00000002u, 0x00050048u, 0x00000011u, 0x00000000u, 0x00000023u,
    0x00000000u, 0x00040047u, 0x00000013u, 0x00000021u, 0x00000000u, 0x00040047u, 0x00000013u, 0x00000022u,
    0x00000000u, 0x00040047u, 0x00000018u, 0x00000001u, 0x00000000u, 0x00030047u, 0x0000001au, 0x00000002u,
    0x00050048u, 0x0000001au, 0x00000000u, 0x00000023u, 0x00000000u, 0x00020013u, 0x00000002u, 0x00030021u,
    0x00000003u, 0x00000002u, 0x00040015u, 0x00000006u, 0x00000020u, 0x00000000u, 0x00040020u, 0x00000007u,
    0x00000007u, 0x00000006u, 0x00040017u, 0x00000009u, 0x00000006u, 0x00000003u, 0x00040020u, 0x0000000au,
    0x00000001u, 0x00000009u, 0x0004003bu, 0x0000000au, 0x0000000bu, 0x00000001u, 0x0004002bu, 0x00000006u,
    0x0000000cu, 0x00000000u, 0x00040020u, 0x0000000du, 0x00000001u, 0x00000006u, 0x0003001du, 0x00000010u,
    0x00000006u, 0x0003001eu, 0x00000011u, 0x00000010u, 0x00040020u, 0x00000012u, 0x0000000cu, 0x00000011u,
    0x0004003bu, 0x00000012u, 0x00000013u, 0x0000000cu, 0x00040015u, 0x00000014u, 0x00000020u, 0x00000001u,
    0x0004002bu, 0x00000014u, 0x00000015u, 0x00000000u, 0x00040032u, 0x00000006u, 0x00000018u, 0x00000001u,
    0x0003001eu, 0x0000001au, 0x00000006u, 0x00040020u, 0x0000001bu, 0x00000009u, 0x0000001au, 0x0004003bu,
    0x0000001bu, 0x0000001cu, 0x00000009u, 0x00040020u, 0x0000001du, 0x00000009u, 0x00000006u, 0x00040020u,
    0x00000021u, 0x0000000cu, 0x00000006u, 0x0004002bu, 0x00000006u, 0x00000023u, 0x00000040u, 0x0004002bu,
    0x00000006u, 0x00000024u, 0x00000001u, 0x0006002cu, 0x00000009u, 0x00000025u, 0x00000023u, 0x00000024u,
    0x00000024u, 0x00050036u, 0x00000002u, 0x00000004u, 0x00000000u, 0x00000003u, 0x000200f8u, 0x00000005u,
    0x0004003bu, 0x00000007u, 0x00000008u, 0x00000007u, 0x00050041u, 0x0000000du, 0x0000000eu, 0x0000000bu,
    0x0000000cu, 0x0004003du, 0x00000006u, 0x0000000fu, 0x0000000eu, 0x0003003eu, 0x00000008u, 0x0000000fu,
    0x0004003du, 0x00000006u, 0x00000016u, 0x00000008u, 0x0004003du, 0x00000006u, 0x00000017u, 0x00000008u,
    0x00050084u, 0x00000006u, 0x00000019u, 0x00000017u, 0x00000018u, 0x00050041u, 0x0000001du, 0x0000001eu,
    0x0000001cu, 0x00000015u, 0x0004003du, 0x00000006u, 0x0000001fu, 0x0000001eu, 0x00050080u, 0x00000006u,
    0x00000020u, 0x00000019u, 0x0000001fu, 0x00060041u, 0x00000021u, 0x00000022u, 0x00000013u, 0x00000015u,
    0x00000016u, 0x0003003eu, 0x00000022u, 0x00000020u, 0x000100fdu, 0x00010038u,
};

// sized_fill.comp:
//   #version 450
//   layout(local_size_x_id = 0) in;
//   layout(set = 0, binding = 0) buffer Out { uint v[]; } outBuf;
//   void main() { const uint i = gl_GlobalInvocationID.x; outBuf.v[i] = i * 7u + 1u; }
static constexpr uint32_t k_sized_fill_comp[] = {
    0x07230203u, 0x00010600u, 0x0008000bu, 0x00000021u, 0x00000000u, 0x00020011u, 0x00000001u, 0x0006000bu,
    0x00000001u, 0x4c534c47u, 0x6474732eu, 0x3035342eu, 0x00000000u, 0x0003000eu, 0x00000000u, 0x00000001u,
    0x0007000fu, 0x00000005u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x0000000du, 0x00000015u, 0x0006014bu,
    0x00000004u, 0x00000026u, 0x00000007u, 0x00000008u, 0x00000008u, 0x00030003u, 0x00000002u, 0x000001c2u,
    0x00040005u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x00030005u, 0x0000000au, 0x00000069u, 0x00080005u,
    0x0000000du, 0x475f6c67u, 0x61626f6cu, 0x766e496cu, 0x7461636fu, 0x496e6f69u, 0x00000044u, 0x00030005u,
    0x00000013u, 0x0074754fu, 0x00040006u, 0x00000013u, 0x00000000u, 0x00000076u, 0x00040005u, 0x00000015u,
    0x4274756fu, 0x00006675u, 0x00040047u, 0x00000007u, 0x00000001u, 0x00000000u, 0x00040047u, 0x0000000du,
    0x0000000bu, 0x0000001cu, 0x00040047u, 0x00000012u, 0x00000006u, 0x00000004u, 0x00030047u, 0x00000013u,
    0x00000002u, 0x00050048u, 0x00000013u, 0x00000000u, 0x00000023u, 0x00000000u, 0x00040047u, 0x00000015u,
    0x00000021u, 0x00000000u, 0x00040047u, 0x00000015u, 0x00000022u, 0x00000000u, 0x00040047u, 0x0000001fu,
    0x00000001u, 0x00000000u, 0x00020013u, 0x00000002u, 0x00030021u, 0x00000003u, 0x00000002u, 0x00040015u,
    0x00000006u, 0x00000020u, 0x00000000u, 0x00040032u, 0x00000006u, 0x00000007u, 0x00000001u, 0x0004002bu,
    0x00000006u, 0x00000008u, 0x00000001u, 0x00040020u, 0x00000009u, 0x00000007u, 0x00000006u, 0x00040017u,
    0x0000000bu, 0x00000006u, 0x00000003u, 0x00040020u, 0x0000000cu, 0x00000001u, 0x0000000bu, 0x0004003bu,
    0x0000000cu, 0x0000000du, 0x00000001u, 0x0004002bu, 0x00000006u, 0x0000000eu, 0x00000000u, 0x00040020u,
    0x0000000fu, 0x00000001u, 0x00000006u, 0x0003001du, 0x00000012u, 0x00000006u, 0x0003001eu, 0x00000013u,
    0x00000012u, 0x00040020u, 0x00000014u, 0x0000000cu, 0x00000013u, 0x0004003bu, 0x00000014u, 0x00000015u,
    0x0000000cu, 0x00040015u, 0x00000016u, 0x00000020u, 0x00000001u, 0x0004002bu, 0x00000016u, 0x00000017u,
    0x00000000u, 0x0004002bu, 0x00000006u, 0x0000001au, 0x00000007u, 0x00040020u, 0x0000001du, 0x0000000cu,
    0x00000006u, 0x00040032u, 0x00000006u, 0x0000001fu, 0x00000001u, 0x00060033u, 0x0000000bu, 0x00000020u,
    0x0000001fu, 0x00000008u, 0x00000008u, 0x00050036u, 0x00000002u, 0x00000004u, 0x00000000u, 0x00000003u,
    0x000200f8u, 0x00000005u, 0x0004003bu, 0x00000009u, 0x0000000au, 0x00000007u, 0x00050041u, 0x0000000fu,
    0x00000010u, 0x0000000du, 0x0000000eu, 0x0004003du, 0x00000006u, 0x00000011u, 0x00000010u, 0x0003003eu,
    0x0000000au, 0x00000011u, 0x0004003du, 0x00000006u, 0x00000018u, 0x0000000au, 0x0004003du, 0x00000006u,
    0x00000019u, 0x0000000au, 0x00050084u, 0x00000006u, 0x0000001bu, 0x00000019u, 0x0000001au, 0x00050080u,
    0x00000006u, 0x0000001cu, 0x0000001bu, 0x00000008u, 0x00060041u, 0x0000001du, 0x0000001eu, 0x00000015u,
    0x00000017u, 0x00000018u, 0x0003003eu, 0x0000001eu, 0x0000001cu, 0x000100fdu, 0x00010038u,
};

// =====================================================================================================================
// Step 9: DispatchFor
TRACE(step9)
{
    DispatchSize local{64u, 1u, 1u};                              // a group of 64 on x, 1 on y and z
    CHECK(local.x == 64u && local.y == 1u && local.z == 1u);
    DispatchSize a = DispatchFor({1000u, 1u, 1u}, local);         // x 16, y 1, z 1: 15 groups, one more for the 40 left
    CHECK(a.x == 16u && a.y == 1u && a.z == 1u && 1000u / 64u == 15u && 1000u % 64u == 40u);
    WRONG("round_down", a.x == 15u);
    WRONG("textbook", a.x == 16u);
    DispatchSize b = DispatchFor({1024u, 1u, 1u}, local);         // x 16: exactly 16 groups, nothing left over
    CHECK(b.x == 16u && 1024u % 64u == 0u);
    DispatchSize c = DispatchFor({4294967295u, 1u, 1u}, local);   // x 67108864, never Step 4's 0
    CHECK(c.x == 67108864u);
    WRONG("textbook", c.x == 0u);
    DispatchSize d = DispatchFor({256u, 256u, 1u}, {0u, 8u, 1u}); // x 0, y 32, z 1: no work a group, no groups
    CHECK(d.x == 0u && d.y == 32u && d.z == 1u);
    WRONG("y_by_x", d.y == 0u);
    WRONG("zero_is_one", d.x == 1u);
}
TRACE(byhand_step9)
{
    // the further cases, the tests' own
    DispatchSize g = DispatchFor({250u, 250u, 1u}, {8u, 8u, 1u});
    CHECK(g.x == 32u && g.y == 32u);
    g = DispatchFor({256u, 256u, 1u}, {8u, 8u, 1u});
    CHECK(g.x == 32u && g.y == 32u);
    g = DispatchFor({1u, 1u, 1u}, {8u, 8u, 1u});
    CHECK(g.x == 1u && g.y == 1u);
    CHECK(4294967296ull - 63u == 4294967233ull && 0xFFFFFFC1u == 4294967233u);
    CHECK(DispatchFor({4294967233u, 1u, 1u}, {64u, 1u, 1u}).x == 67108864u);
    CHECK(uint32_t(4294967233u + 63u) == 0u && uint32_t(4294967232u + 63u) != 0u);   // the first count to wrap
    CHECK(DispatchFor({4294967295u, 1u, 1u}, {1u, 1u, 1u}).x == 4294967295u);
    CHECK(DispatchFor({1u, 4294967295u, 1u}, {1u, 64u, 1u}).y == 67108864u);
    CHECK(DispatchFor({1u, 1u, 4294967295u}, {1u, 1u, 64u}).z == 67108864u);
    CHECK(DispatchFor({256u, 256u, 5u}, {8u, 8u, 0u}).z == 0u);
    // Step 4's arithmetic: the sum wraps to 62
    CHECK(uint32_t(4294967295u + 63u) == 62u && 62u / 64u == 0u);
}

// =====================================================================================================================
// The GPU: an instance and a device as the tests make them, a messenger that answers VK_TRUE, FRG's log kept, an
// allocator, a command pool, a set layout of one storage buffer and a set holding a buffer of 256 words.
static std::vector<std::string> g_reports;
static VKAPI_ATTR VkBool32 VKAPI_CALL Keep(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                           const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    g_reports.push_back(data->pMessageIdName ? data->pMessageIdName : "");
    if (*::trace::Variant()) std::printf("  report: %s\n", g_reports.back().c_str());
    return VK_TRUE;
}
static bool Reported(const char* id)
{
    return std::any_of(g_reports.begin(), g_reports.end(), [&](const std::string& r) { return r.find(id) != std::string::npos; });
}
struct Kit
{
    Instance instance;
    std::optional<Device> device;
    VkDebugUtilsMessengerEXT keep{VK_NULL_HANDLE};
    std::optional<MemoryAllocator> allocator;
    std::optional<CommandPool> pool;
    std::optional<DescriptorSetLayout> setLayout;
    std::optional<DescriptorAllocator> sets;
    std::optional<Buffer> out;
    VkDescriptorSet set{VK_NULL_HANDLE};
    ~Kit()
    {
        out.reset(); sets.reset(); setLayout.reset(); pool.reset(); allocator.reset();
        device.reset();         // the device first, while the messenger still hears what its destruction reports
        const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance.Handle(), "vkDestroyDebugUtilsMessengerEXT"));
        if (keep && destroy) destroy(instance.Handle(), keep, nullptr);
    }
};
static std::unique_ptr<Kit> MakeKit(bool maintenance4 = false)
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 55 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    static VkPhysicalDeviceVulkan13Features want{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    want.maintenance4 = VK_TRUE;
    if (maintenance4) builder.AddExtensionStruct(&want);
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    std::unique_ptr<Kit> kit(new Kit{std::move(instance).Value()});
    kit->device.emplace(std::move(device).Value());
    VkDebugUtilsMessengerCreateInfoEXT mi{};
    mi.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    mi.pfnUserCallback = Keep;
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(kit->instance.Handle(), "vkCreateDebugUtilsMessengerEXT"));
    if (create) create(kit->instance.Handle(), &mi, nullptr, &kit->keep);
    const Device& d = *kit->device;
    auto allocator = AllocatorBuilder().Build(d);
    if (!allocator) { std::printf("no allocator\n"); std::exit(2); }
    kit->allocator.emplace(std::move(allocator).Value());
    CommandPoolDesc desc;
    desc.queueFamily = d.GraphicsQueue().FamilyIndex();
    auto pool = CommandPool::Create(d, desc);
    if (!pool) { std::printf("no command pool\n"); std::exit(2); }
    kit->pool.emplace(std::move(pool).Value());
    auto l = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(d);
    auto a = DescriptorAllocator::Create(d);
    if (!l || !a) { std::printf("no set layout or allocator\n"); std::exit(2); }
    kit->setLayout.emplace(std::move(l).Value());
    kit->sets.emplace(std::move(a).Value());
    auto s = kit->sets->Allocate(*kit->setLayout);
    if (!s) { std::printf("no set\n"); std::exit(2); }
    kit->set = *s;
    auto b = BufferBuilder().SetSize(256u * 4u).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(MemoryUsage::HostCached)
                 .Build(d, *kit->allocator);
    if (!b) { std::printf("no buffer\n"); std::exit(2); }
    kit->out.emplace(std::move(b).Value());
    DescriptorWriter().WriteBuffer(0u, kit->out->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(d, kit->set);
    g_reports.clear();
    return kit;
}
static Kit& TheKit() { static std::unique_ptr<Kit> k = MakeKit(); return *k; }
// 4 groups of 64 of the pipeline over the kit's set, submitted and waited for; the 256 words read back
static std::vector<uint32_t> RunOn(Kit& kit, const Pipeline& p, uint32_t push = 0u, bool pushIt = false)
{
    std::memset(kit.out->MappedData(), 0, 256u * 4u);
    auto ran = ImmediateSubmit(*kit.device, *kit.pool, [&](VkCommandBuffer cb) {
        p.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, p.Layout(), 0u, 1u, &kit.set, 0u, nullptr);
        if (pushIt) vkCmdPushConstants(cb, p.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, 4u, &push);
        vkCmdDispatch(cb, 4u, 1u, 1u);
        VkMemoryBarrier mb{};
        mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &mb, 0u, nullptr, 0u, nullptr);
    });
    if (!ran) std::printf("  the commands did not run: %s\n", ran.GetError().Detail().c_str());
    std::vector<uint32_t> words(256u);
    std::memcpy(words.data(), kit.out->MappedData(), 256u * 4u);
    return words;
}
static std::vector<uint32_t> RunFour(const Pipeline& p) { return RunOn(TheKit(), p); }
static bool IsFill(const std::vector<uint32_t>& w)
{
    for (uint32_t i = 0; i < 256u; ++i) if (w[i] != i * 7u + 1u) return false;
    return true;
}
static bool AllZero(const std::vector<uint32_t>& w)
{
    return std::all_of(w.begin(), w.end(), [](uint32_t v) { return v == 0u; });
}
static std::shared_ptr<MemorySink> g_sink;
static void Listen() { Log::ClearSinks(); g_sink = std::make_shared<MemorySink>(); Log::AddSink(g_sink); }
static size_t Count(LogLevel level)
{
    const auto r = g_sink->Records();
    return size_t(std::count_if(r.begin(), r.end(), [&](const LogRecord& x) { return x.level == level; }));
}
static size_t CountIn(LogLevel level, const char* category)
{
    const auto r = g_sink->Records();
    return size_t(std::count_if(r.begin(), r.end(), [&](const LogRecord& x) { return x.level == level && x.category == category; }));
}
static bool InfoBegins(const std::string& begins, const char* category = "ComputePipeline")
{
    for (const auto& r : g_sink->Records())
        if (r.level == LogLevel::Info && r.category == category && r.message.rfind(begins, 0) == 0u &&
            r.message.size() > begins.size() + 5u && r.message.compare(r.message.size() - 4u, 4u, " ms)") == 0)
        {
            const std::string time = r.message.substr(begins.size() + 2u, r.message.size() - begins.size() - 6u);   // " (" .. " ms)"
            const size_t dot = time.find('.');
            return r.message.compare(begins.size(), 2u, " (") == 0 && dot != std::string::npos && dot + 2u == time.size();
        }
    return false;
}

// =====================================================================================================================
// Step 10: QueryComputeLimits
TRACE(step10)
{
    const Device& device = *TheKit().device;   //~
    ComputeLimits limits = QueryComputeLimits(device.PhysicalHandle());
    CHECK(limits.maxWorkGroupCount[0] == 65535u && limits.maxWorkGroupCount[1] == 65535u && limits.maxWorkGroupCount[2] == 65535u);
    CHECK(limits.maxWorkGroupSize[0] == 1024u && limits.maxWorkGroupSize[1] == 1024u && limits.maxWorkGroupSize[2] == 1024u);
    CHECK(limits.maxWorkGroupInvocations == 1024u && limits.maxSharedMemorySize == 32768u);
        // maxWorkGroupCount 65535, 65535, 65535; maxWorkGroupSize 1024, 1024, 1024;
        // maxWorkGroupInvocations 1024; maxSharedMemorySize 32768: Step 5's numbers
    WRONG("count_from_size", limits.maxWorkGroupCount[0] == 1024u);
    WRONG("axis0_for_all", limits.maxWorkGroupCount[2] == 65535u && limits.maxWorkGroupSize[2] == 1024u && limits.maxWorkGroupInvocations == 1024u);
    WRONG("invocations_lost", limits.maxWorkGroupInvocations == 0u);
}
TRACE(byhand_step10)
{
    // the device's own numbers, read directly: each field of the answer's is the same axis of the same limit
    const Device& device = *TheKit().device;
    VkPhysicalDeviceProperties p{};
    vkGetPhysicalDeviceProperties(device.PhysicalHandle(), &p);
    ComputeLimits limits = QueryComputeLimits(device.PhysicalHandle());
    for (int i = 0; i < 3; ++i)
        CHECK(limits.maxWorkGroupCount[i] == p.limits.maxComputeWorkGroupCount[i] && limits.maxWorkGroupSize[i] == p.limits.maxComputeWorkGroupSize[i]);
    CHECK(limits.maxWorkGroupInvocations == p.limits.maxComputeWorkGroupInvocations && limits.maxSharedMemorySize == p.limits.maxComputeSharedMemorySize);
    // ComputeLimits starts at 0 in every field
    ComputeLimits zero;
    CHECK(zero.maxWorkGroupCount[0] == 0u && zero.maxWorkGroupSize[2] == 0u && zero.maxWorkGroupInvocations == 0u && zero.maxSharedMemorySize == 0u);
}

// =====================================================================================================================
// Step 11: ValidateDispatch and SharedMemoryFits, on the course's GPU's limits
TRACE(step11)
{
    const ComputeLimits limits = QueryComputeLimits(TheKit().device->PhysicalHandle());   //~
    std::vector<std::string> fits = ValidateDispatch({16u, 1u, 1u}, {64u, 1u, 1u}, limits);   // empty: Step 3's dispatch
    CHECK(fits.empty());
    std::vector<std::string> edge = ValidateDispatch({65535u, 65535u, 65535u}, {1024u, 1u, 1u}, limits);
        // empty: at a limit fits
    CHECK(edge.empty());
    WRONG("at_limit_refused", edge.size() == 3u && edge[0].rfind("group count x 65535", 0) == 0u && edge[2].rfind("group count z 65535", 0) == 0u);
    std::vector<std::string> big = ValidateDispatch({1u, 1u, 1u}, {1025u, 1u, 1u}, limits);
        // big[0] "local size x 1025 is more than maxComputeWorkGroupSize[0], 1024 (VUID-RuntimeSpirv-x-06429)"
        // big[1] "local size 1025 x 1 x 1 is 1025 invocations, more than maxComputeWorkGroupInvocations, 1024 (VUID-RuntimeSpirv-x-06432)"
    CHECK(big.size() == 2u && big[0] == "local size x 1025 is more than maxComputeWorkGroupSize[0], 1024 (VUID-RuntimeSpirv-x-06429)" &&
          big[1] == "local size 1025 x 1 x 1 is 1025 invocations, more than maxComputeWorkGroupInvocations, 1024 (VUID-RuntimeSpirv-x-06432)");
    std::vector<std::string> three = ValidateDispatch({70000u, 70000u, 1u}, {32u, 64u, 1u}, limits);
        // three[0] "group count x 70000 is more than maxComputeWorkGroupCount[0], 65535 (VUID-vkCmdDispatch-groupCountX-00386)"
        // three[1] "group count y 70000 is more than maxComputeWorkGroupCount[1], 65535 (VUID-vkCmdDispatch-groupCountY-00387)"
        // three[2] "local size 32 x 64 x 1 is 2048 invocations, more than maxComputeWorkGroupInvocations, 1024 (VUID-RuntimeSpirv-x-06432)"
    CHECK(three.size() == 3u &&
          three[0] == "group count x 70000 is more than maxComputeWorkGroupCount[0], 65535 (VUID-vkCmdDispatch-groupCountX-00386)" &&
          three[1] == "group count y 70000 is more than maxComputeWorkGroupCount[1], 65535 (VUID-vkCmdDispatch-groupCountY-00387)" &&
          three[2] == "local size 32 x 64 x 1 is 2048 invocations, more than maxComputeWorkGroupInvocations, 1024 (VUID-RuntimeSpirv-x-06432)");
    WRONG("first_only", three.size() == 2u && three[0].rfind("group count x", 0) == 0u && three[1].rfind("group count y", 0) == 0u);
    bool atLimit = SharedMemoryFits(32768u, limits);              // true
    CHECK(atLimit);
    WRONG("shared_lt", !atLimit);
    bool over = SharedMemoryFits(32772u, limits);                 // false: Step 6's 32772 bytes
    CHECK(!over);
}
static ComputeLimits Typical()
{
    ComputeLimits l;
    l.maxWorkGroupCount[0] = l.maxWorkGroupCount[1] = l.maxWorkGroupCount[2] = 65535u;
    l.maxWorkGroupSize[0] = 1024u; l.maxWorkGroupSize[1] = 1024u; l.maxWorkGroupSize[2] = 64u;
    l.maxWorkGroupInvocations = 1024u;
    l.maxSharedMemorySize = 32768u;
    return l;
}
static bool Is(const std::vector<std::string>& m, const char* one) { return m.size() == 1u && m[0] == one; }
TRACE(byhand_step11)
{
    const ComputeLimits t = Typical();
    CHECK(ValidateDispatch({1u, 1u, 1u}, {16u, 1u, 64u}, t).empty());
    CHECK(Is(ValidateDispatch({1u, 1u, 1u}, {1u, 1u, 65u}, t), "local size z 65 is more than maxComputeWorkGroupSize[2], 64 (VUID-RuntimeSpirv-z-06431)"));
    CHECK(Is(ValidateDispatch({1u, 65536u, 1u}, {1u, 1u, 1u}, t), "group count y 65536 is more than maxComputeWorkGroupCount[1], 65535 (VUID-vkCmdDispatch-groupCountY-00387)"));
    ComputeLimits uneven = t;
    uneven.maxWorkGroupCount[1] = 100u;
    uneven.maxWorkGroupCount[2] = 10u;
    const auto x200 = ValidateDispatch({200u, 1u, 1u}, {1u, 1u, 1u}, uneven);
    const auto y200 = ValidateDispatch({1u, 200u, 1u}, {1u, 1u, 1u}, uneven);
    const auto z11 = ValidateDispatch({1u, 1u, 11u}, {1u, 1u, 1u}, uneven);
    CHECK(x200.empty());
    CHECK(Is(y200, "group count y 200 is more than maxComputeWorkGroupCount[1], 100 (VUID-vkCmdDispatch-groupCountY-00387)"));
    CHECK(Is(z11, "group count z 11 is more than maxComputeWorkGroupCount[2], 10 (VUID-vkCmdDispatch-groupCountZ-00388)"));
    WRONG("count_against_x", x200.empty() && y200.empty() && z11.empty());
    ComputeLimits l256 = t;
    l256.maxWorkGroupInvocations = 256u;
    CHECK(Is(ValidateDispatch({1u, 1u, 1u}, {32u, 32u, 1u}, l256), "local size 32 x 32 x 1 is 1024 invocations, more than maxComputeWorkGroupInvocations, 256 (VUID-RuntimeSpirv-x-06432)"));
    CHECK(ValidateDispatch({1u, 1u, 1u}, {32u, 32u, 1u}, t).empty());
    ComputeLimits wide = t;
    wide.maxWorkGroupSize[0] = wide.maxWorkGroupSize[1] = wide.maxWorkGroupSize[2] = 0xFFFFFFFFu;
    const auto huge = ValidateDispatch({1u, 1u, 1u}, {65536u, 65536u, 1u}, wide);
    CHECK(huge.size() == 1u && huge[0].find("is 4294967296 invocations") != std::string::npos);
    WRONG("product_32", huge.empty());
    CHECK(uint32_t(65536u * 65536u) == 0u);
    CHECK(SharedMemoryFits(16384u, t) && SharedMemoryFits(32768u, t) && !SharedMemoryFits(32769u, t) && !SharedMemoryFits(49152u, t));
    // the tests' three violations: counts x and y, then the product, against 64 invocations
    ComputeLimits l64 = t;
    l64.maxWorkGroupInvocations = 64u;
    const auto m = ValidateDispatch({70000u, 70000u, 1u}, {32u, 32u, 1u}, l64);
    CHECK(m.size() == 3u && m[0].rfind("group count x", 0) == 0u && m[1].rfind("group count y", 0) == 0u && m[2].rfind("local size 32 x 32 x 1", 0) == 0u);
}

// =====================================================================================================================
// Step 12: the setters, on the course's GPU (a real module, set layout and cache)
static constexpr VkPipelineShaderStageCreateFlags kBoth =
    VK_PIPELINE_SHADER_STAGE_CREATE_ALLOW_VARYING_SUBGROUP_SIZE_BIT | VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT;
static Specialization Three()
{
    Specialization s;
    s.entries = {{0u, 0u, 4u}};
    s.data = {3u};
    return s;
}
TRACE(step12)
{
    Kit& kit = TheKit();   //~
    const Device& device = *kit.device;   //~
    std::span<const uint32_t> fill(k_fill_comp);   //~
    auto made = ShaderModule::Create(device, fill, ShaderStage::Compute);   //~
    if (!made) { std::printf("no module\n"); std::exit(2); }   //~
    const ShaderModule& module = *made;   //~
    const Specialization three = Three();   //~
    const DescriptorSetLayout& setLayout = *kit.setLayout;   //~
    auto reflectedResult = ReflectSpirv(std::span<const uint32_t>(k_special_comp));   //~
    if (!reflectedResult) { std::printf("no reflection\n"); std::exit(2); }   //~
    const ReflectionResult reflected = *reflectedResult;   //~
    auto cacheResult = PipelineCache::Create(device);   //~
    if (!cacheResult) { std::printf("no cache\n"); std::exit(2); }   //~
    const PipelineCache& cache = *cacheResult;   //~
    CHECK(fill.size() == 211u && reflected.pushConstantSize == 4u);
    ComputePipelineBuilder b;            // b.Desc().shader: stage Compute, no file, no words, no module
    CHECK(b.Desc().shader.stage == ShaderStage::Compute && b.Desc().shader.file.empty() && b.Desc().shader.spirv.empty() && b.Desc().shader.module == VK_NULL_HANDLE);
    b.SetShader(fill);                   // shader: stage Compute, spirv 211 words
    CHECK(b.Desc().shader.stage == ShaderStage::Compute && b.Desc().shader.spirv.size() == 211u && std::equal(fill.begin(), fill.end(), b.Desc().shader.spirv.begin()));
    WRONG("no_stage", b.Desc().shader.stage == ShaderStage::Vertex);
    b.SetSpecialization(three);          // shader.specialization: &three
    CHECK(b.Desc().shader.specialization == &three);
    b.SetShader(module);                 // shader: module module.Handle(); spirv empty, specialization null again
    CHECK(b.Desc().shader.module == module.Handle() && module.Handle() != VK_NULL_HANDLE && b.Desc().shader.spirv.empty() && b.Desc().shader.specialization == nullptr);
    b.AddStageFlags(VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT);   // shader.flags: that bit
    CHECK(b.Desc().shader.flags == VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT);
    b.AddDescriptorSetLayout(setLayout); // setLayouts: setLayout.Handle(), set 0
    CHECK(b.Desc().setLayouts.size() == 1u && b.Desc().setLayouts[0] == setLayout.Handle());
    b.AddLayoutFromReflection(reflected);   // pushConstants: one range, VK_SHADER_STAGE_COMPUTE_BIT, offset 0, 4 bytes
    CHECK(b.Desc().pushConstants.size() == 1u && b.Desc().pushConstants[0].stageFlags == VK_SHADER_STAGE_COMPUTE_BIT &&
          b.Desc().pushConstants[0].offset == 0u && b.Desc().pushConstants[0].size == 4u);
    b.SetDebugName("blur").SetCache(cache);  // debugName "blur", cache cache.Handle(): the calls chain
    CHECK(b.Desc().debugName == "blur" && b.Desc().cache == cache.Handle() && cache.Handle() != VK_NULL_HANDLE);
    b.Reset();                           // a default ComputePipelineDesc: stage Compute, nothing else set
    CHECK(b.Desc().shader.stage == ShaderStage::Compute && b.Desc().shader.module == VK_NULL_HANDLE && b.Desc().shader.spirv.empty() &&
          b.Desc().shader.flags == 0u && b.Desc().shader.specialization == nullptr && b.Desc().setLayouts.empty() &&
          b.Desc().pushConstants.empty() && b.Desc().layout == VK_NULL_HANDLE && b.Desc().cache == VK_NULL_HANDLE && b.Desc().debugName.empty());
}
TRACE(byhand_step12)
{
    Kit& kit = TheKit();
    const Device& device = *kit.device;
    std::span<const uint32_t> fill(k_fill_comp);
    auto module = ShaderModule::Create(device, fill, ShaderStage::Compute);
    if (!module) { std::printf("no module\n"); std::exit(2); }
    // a module, then words: the module gone
    ComputePipelineBuilder b;
    b.SetShader(*module);
    b.SetShader(fill);
    CHECK(b.Desc().shader.module == VK_NULL_HANDLE && b.Desc().shader.spirv.size() == 211u);
    WRONG("words_keep", b.Desc().shader.module == module->Handle() && b.Desc().shader.spirv.size() == 211u);
    // a file, then a module: the file gone
    b.SetShader(std::filesystem::path("cull.comp"));
    b.SetShader(*module);
    CHECK(b.Desc().shader.file.empty() && b.Desc().shader.module == module->Handle());
    // a ShaderCode: its words kept, no module
    ShaderCode code;
    code.stage = ShaderStage::Compute;
    code.spirv.assign(std::begin(k_special_comp), std::end(k_special_comp));
    b.SetShader(code);
    CHECK(b.Desc().shader.spirv == code.spirv && b.Desc().shader.module == VK_NULL_HANDLE);
    // entry point, specialization and flags set before SetShader do not survive it
    const Specialization one = Three();
    b.SetEntryPoint("other").SetSpecialization(one).AddStageFlags(VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT);
    b.SetShader(fill);
    CHECK(b.Desc().shader.entryPoint == "main" && b.Desc().shader.specialization == nullptr && b.Desc().shader.flags == 0u);
    // the two flags: both kept, in the description and in the create info's stage
    ComputePipelineBuilder f;
    f.AddStageFlags(VK_PIPELINE_SHADER_STAGE_CREATE_ALLOW_VARYING_SUBGROUP_SIZE_BIT).AddStageFlags(VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT);
    const VkComputePipelineCreateInfo info = MakeComputePipelineCreateInfo(f.Desc(), module->Handle(), VK_NULL_HANDLE);
    CHECK(f.Desc().shader.flags == kBoth && info.stage.flags == kBoth);
    WRONG("flags_assign", f.Desc().shader.flags == VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT);
    // fill.comp has no push block: no range
    auto plain = ReflectSpirv(fill);
    CHECK(plain && plain->pushConstantSize == 0u);
    ComputePipelineBuilder r;
    r.AddLayoutFromReflection(*plain);
    CHECK(r.Desc().pushConstants.empty());
    WRONG("empty_range", r.Desc().pushConstants.size() == 1u && r.Desc().pushConstants[0].size == 0u);
    g_reports.clear();
    auto rp = r.SetShader(fill).AddDescriptorSetLayout(*kit.setLayout).Build(device);
    CHECK(rp && g_reports.empty());
    WRONG("empty_range", !rp && rp.GetError().Code() == ErrorCode::VulkanCallFailed &&
                         rp.GetError().Detail().find("vkCreatePipelineLayout") != std::string::npos &&
                         Reported("VUID-VkPushConstantRange-size-00296"));
    if (*::trace::Variant() && !rp) std::printf("  a 0-byte range built: %s\n", rp.GetError().ToString().c_str());
    g_reports.clear();
    // a fresh ShaderStageDesc is of stage Vertex
    CHECK(ShaderStageDesc{}.stage == ShaderStage::Vertex);
    ComputePipelineBuilder v;
    v.SetShader(fill);
    WRONG("no_stage", v.Desc().shader.stage == ShaderStage::Vertex);
}

// =====================================================================================================================
// Step 13: Build
TRACE(step13)
{
    Listen();   //~
    const Device& device = *TheKit().device;   //~
    const DescriptorSetLayout& setLayout = *TheKit().setLayout;   //~
    std::span<const uint32_t> fill(k_fill_comp);   //~
    g_reports.clear();   //~
    auto pipeline = ComputePipelineBuilder().SetShader(fill).AddDescriptorSetLayout(setLayout).Build(device);
        // a Pipeline: BindPoint() VK_PIPELINE_BIND_POINT_COMPUTE, Layout() a pipeline layout Build made
        // Info, category ComputePipeline: "Compute pipeline built: SPIR-V, 211 words (" then the time and " ms)"
    CHECK(bool(pipeline));
    if (!pipeline) return;   //~
    CHECK(pipeline->BindPoint() == VK_PIPELINE_BIND_POINT_COMPUTE && pipeline->Layout() != VK_NULL_HANDLE && pipeline->Handle() != VK_NULL_HANDLE);
    CHECK(InfoBegins("Compute pipeline built: SPIR-V, 211 words"));
    WRONG("graphics_bind_point", pipeline->BindPoint() == VK_PIPELINE_BIND_POINT_GRAPHICS);
    std::vector<uint32_t> words = RunFour(*pipeline);   // words[i] is i * 7 + 1, for all 256: what fill.comp writes
    CHECK(IsFill(words) && g_reports.empty());
    WRONG("graphics_bind_point", AllZero(words) && Reported("VUID-vkCmdBindPipeline-pipelineBindPoint-00779") &&
                                 Reported("VUID-vkCmdDispatch-None-08606"));
    WRONG("no_cache", IsFill(words));
    g_sink->Clear();   //~
    auto none = ComputePipelineBuilder().AddDescriptorSetLayout(setLayout).Build(device);
        // an error: InvalidArgument, "the compute pipeline has no shader: SetShader with a file, SPIR-V or a module",
        // with the context "Could not build the compute pipeline"; one Error record
    CHECK(!none && none.GetError().Code() == ErrorCode::InvalidArgument &&
          none.GetError().Detail() == "the compute pipeline has no shader: SetShader with a file, SPIR-V or a module" &&
          none.GetError().Frames().size() == 1u && none.GetError().Frames()[0].what == "Could not build the compute pipeline" &&
          Count(LogLevel::Error) == 1u);
}
TRACE(byhand_step13)
{
    Listen();
    Kit& kit = TheKit();
    const Device& device = *kit.device;
    std::span<const uint32_t> fill(k_fill_comp);
    g_reports.clear();
    // each way of giving the shader; the module given builds another pipeline after
    auto module = ShaderModule::Create(device, fill, ShaderStage::Compute);
    if (!module) { std::printf("no module\n"); std::exit(2); }
    ShaderCode code;
    code.stage = ShaderStage::Compute;
    code.spirv.assign(fill.begin(), fill.end());
    { std::ofstream("fill.spv", std::ios::binary).write(reinterpret_cast<const char*>(k_fill_comp), sizeof k_fill_comp); }
    for (int form = 0; form < 4; ++form)
    {
        g_sink->Clear();
        ComputePipelineBuilder b;
        if (form == 0) b.SetShader(code);
        if (form == 1) b.SetShader(*module);
        if (form == 2) b.SetShader(module->Handle());
        if (form == 3) b.SetShader(std::filesystem::path("fill.spv"));
        auto p = b.AddDescriptorSetLayout(*kit.setLayout).Build(device);
        CHECK(p && IsFill(RunOn(kit, *p)));
        if (form == 0) CHECK(InfoBegins("Compute pipeline built: SPIR-V, 211 words"));
        if (form == 1 || form == 2) CHECK(InfoBegins("Compute pipeline built: a shader module"));
        if (form == 3) CHECK(InfoBegins("Compute pipeline built: fill.spv"));
    }
    auto again = ComputePipelineBuilder().SetShader(*module).AddDescriptorSetLayout(*kit.setLayout).Build(device);
    CHECK(again && IsFill(RunOn(kit, *again)));
    std::filesystem::remove("fill.spv");
    // a layout of yours, built twice, then destroyed by you
    VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    const VkDescriptorSetLayout sl = kit.setLayout->Handle();
    li.setLayoutCount = 1u;
    li.pSetLayouts = &sl;
    VkPipelineLayout mine = VK_NULL_HANDLE;
    const VkResult made = vkCreatePipelineLayout(device.Handle(), &li, nullptr, &mine);
    CHECK(made == VK_SUCCESS);
    g_reports.clear();
    bool second = false, secondRan = false, secondCallFailed = false;
    for (int round = 0; round < 2; ++round)
    {
        auto p = ComputePipelineBuilder().SetShader(fill).SetLayout(mine).Build(device);
        if (round == 0) CHECK(p && p->Layout() == mine && IsFill(RunOn(kit, *p)));
        if (round == 1) { second = bool(p); secondRan = p && IsFill(RunOn(kit, *p)); }
        if (round == 1 && !p) std::printf("  the second Build: %s\n", p.GetError().ToString().c_str());
        if (round == 1 && !p) secondCallFailed = p.GetError().Code() == ErrorCode::VulkanCallFailed &&
                                                 p.GetError().Detail().find("vkCreateComputePipelines") != std::string::npos;
    }
    CHECK(second && secondRan && g_reports.empty());
    WRONG("your_layout_destroyed", !second && secondCallFailed && Reported("VUID-VkComputePipelineCreateInfo-layout-parameter"));
    if (*::trace::Variant()) for (const auto& r : g_reports) std::printf("  reported: %s\n", r.c_str());
    g_reports.clear();   // what your own destroy reports, alone
    vkDestroyPipelineLayout(device.Handle(), mine, nullptr);
    CHECK(g_reports.empty());
    WRONG("your_layout_destroyed", Reported("VUID-vkDestroyPipelineLayout-pipelineLayout-parameter"));
    // a specialization constant and a push constant: i * 3 + 100
    g_reports.clear();
    const Specialization three = Three();
    auto special = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(k_special_comp)).SetSpecialization(three)
                       .AddDescriptorSetLayout(*kit.setLayout).AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 4u).Build(device);
    CHECK(special);
    const auto sw = RunOn(kit, *special, 100u, true);
    CHECK(sw[10] == 130u && sw[255] == 865u && g_reports.empty());
    WRONG("no_specialization", sw[10] == 110u);
    // Step 7's local_size_x_id shader on a device made without maintenance4 switched on: the module is refused
    g_sink->Clear();
    g_reports.clear();
    Specialization size;
    size.entries = {{0u, 0u, 4u}};
    size.data = {32u};
    auto sized = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(k_sized_fill_comp)).SetSpecialization(size)
                     .AddDescriptorSetLayout(*kit.setLayout).Build(device);
    CHECK(!sized && sized.GetError().Code() == ErrorCode::VulkanCallFailed && sized.GetError().Vk() == VK_ERROR_VALIDATION_FAILED_EXT &&
          sized.GetError().Detail().find("vkCreateShaderModule") != std::string::npos && Reported("LocalSizeId-06434") &&
          sized.GetError().Frames().size() == 1u && sized.GetError().Frames()[0].what == "Could not build the compute pipeline" &&
          Count(LogLevel::Error) == 2u && CountIn(LogLevel::Error, "Shader") == 1u && CountIn(LogLevel::Error, "Validation") == 1u);
    if (!sized) std::printf("  the local_size_x_id shader without maintenance4: %s\n", sized.GetError().ToString().c_str());
    for (const auto& r : g_sink->Records()) if (r.level == LogLevel::Error) std::printf("  Error record, category %s\n", r.category.c_str());
    g_reports.clear();
    // the "Need a reminder?" box: a number to one decimal, and std::optional
    char text[16];
    std::snprintf(text, sizeof text, " (%.1f ms)", 0.24);
    CHECK(std::string(text) == " (0.2 ms)");
    std::optional<std::string> kept;
    const bool emptyFirst = !kept.has_value();
    std::string s = "fill.spv";
    kept.emplace(std::move(s));
    CHECK(emptyFirst && kept.has_value() && *kept == "fill.spv");
}
// The same shader on a device with maintenance4: four groups of 32 write the first 128 words
TRACE(byhand_step13_m4)
{
    auto kit = MakeKit(true);
    Specialization size;
    size.entries = {{0u, 0u, 4u}};
    size.data = {32u};
    auto p = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(k_sized_fill_comp)).SetSpecialization(size)
                 .AddDescriptorSetLayout(*kit->setLayout).Build(*kit->device);
    CHECK(p);
    if (!p) return;
    const auto w = RunOn(*kit, *p);
    uint32_t right = 0u, after = 0u;
    for (uint32_t i = 0; i < 256u; ++i) (i < 128u ? right : after) += i < 128u ? (w[i] == i * 7u + 1u) : (w[i] != 0u);
    CHECK(right == 128u && after == 0u && g_reports.empty());
}
// A module made here and never destroyed: reported when the device is destroyed (the tests' MakeGpu kit, its own)
TRACE(byhand_step13_leak)
{
    g_reports.clear();
    {
        auto kit = MakeKit();
        auto p = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(k_fill_comp)).AddDescriptorSetLayout(*kit->setLayout).Build(*kit->device);
        CHECK(p && g_reports.empty());
        WRONG("module_kept", g_reports.empty());   // nothing at once: the layer is quiet until the device goes
    }   // the pipeline, then the kit and its device, destroyed
    CHECK(!Reported("05137"));
    WRONG("module_kept", Reported("vkDestroyDevice-device-05137"));
    g_reports.clear();
}
