/**
 * @file    Test89MeshPipeline.cpp
 * @brief   Lesson 89. A pipeline with no vertex stage: what the device offers, the rules of the stages, push constants,
 *          a launch spread within the limits, the SPIR-V that needs maintenance4; and a mesh pipeline that draws.
 */
#include "TestSupport.hpp"
#include "GpuCanvas.hpp"
#include "Test89Spirv.hpp"
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <MeshShading/MeshPipeline.hpp>

#include <array>
#include <chrono>
#include <cstring>
#include <future>
#include <memory>
#include <span>
#include <string>
#include <thread>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;
using namespace FRG::MeshShading;

TEST_SUITE("L89")
{

namespace
{
MeshPipelineStages Stages(bool task, bool mesh, bool fragment, bool vertex = false)
{
    MeshPipelineStages s;
    s.task = task;
    s.mesh = mesh;
    s.fragment = fragment;
    s.vertex = vertex;
    return s;
}

bool Has(const std::vector<std::string>& problems, const std::string& text)
{
    for (const std::string& p : problems)
        if (p.find(text) != std::string::npos) return true;
    return false;
}

/// Limits with a small x, so five groups take two rows, as a million would on a real device.
MeshLimits Small(uint32_t x, uint32_t y = 65535u, uint32_t total = 1u << 22)
{
    MeshLimits l;
    for (int k = 0; k < 3; ++k) l.maxMeshWorkGroupCount[k] = l.maxTaskWorkGroupCount[k] = 65535u;
    l.maxMeshWorkGroupTotalCount = l.maxTaskWorkGroupTotalCount = 1u << 22;
    l.maxMeshWorkGroupCount[0] = x;
    l.maxMeshWorkGroupCount[1] = y;
    l.maxMeshWorkGroupTotalCount = total;
    return l;
}

/// A SPIR-V header followed by instructions. Measured from glslang's own output (Lesson 89, Step 4): for Vulkan 1.3 it
/// writes OpExecutionModeId (331) with LocalSizeId (38); for 1.2, OpExecutionMode (16) with LocalSize (17).
std::vector<uint32_t> Module(std::vector<uint32_t> instructions)
{
    std::vector<uint32_t> w = {0x07230203u, 0x00010600u, 0u, 20u, 0u};
    w.insert(w.end(), instructions.begin(), instructions.end());
    return w;
}
constexpr uint32_t Op(uint32_t wordCount, uint32_t opcode) { return (wordCount << 16) | opcode; }
} // namespace

FRG_TEST("The support is what Vulkan reports for it",
         "Lesson 89 measured the course's GPU with VK_EXT_mesh_shader, its two features, and launches of up to 65536 "
         "groups on each axis, 4194304 in all.",
         "The extension asked for by name; the features and the properties in the pNext of vkGetPhysicalDeviceFeatures2 "
         "and vkGetPhysicalDeviceProperties2, only with it.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        const VkPhysicalDevice p = gpu.device.PhysicalHandle();
        uint32_t n = 0u;
        vkEnumerateDeviceExtensionProperties(p, nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> ext(n);
        vkEnumerateDeviceExtensionProperties(p, nullptr, &n, ext.data());
        bool has = false;
        for (const VkExtensionProperties& e : ext) has = has || std::strcmp(e.extensionName, VK_EXT_MESH_SHADER_EXTENSION_NAME) == 0;
        const MeshSupport s = QueryMeshSupport(p);
        CHECK(s.extension == has);
        if (has)
        {
            VkPhysicalDeviceMeshShaderFeaturesEXT f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
            VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f};
            vkGetPhysicalDeviceFeatures2(p, &f2);
            CHECK(s.meshShader == (f.meshShader == VK_TRUE));
            CHECK(s.taskShader == (f.taskShader == VK_TRUE));
            VkPhysicalDeviceMeshShaderPropertiesEXT m{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_PROPERTIES_EXT};
            VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &m};
            vkGetPhysicalDeviceProperties2(p, &p2);
            for (int k = 0; k < 3; ++k)
            {
                CHECK(s.limits.maxMeshWorkGroupCount[k] == m.maxMeshWorkGroupCount[k]);
                CHECK(s.limits.maxTaskWorkGroupCount[k] == m.maxTaskWorkGroupCount[k]);
            }
            CHECK(s.limits.maxMeshWorkGroupTotalCount == m.maxMeshWorkGroupTotalCount);
            CHECK(s.limits.maxTaskWorkGroupTotalCount == m.maxTaskWorkGroupTotalCount);
            CHECK(s.limits.maxMeshOutputVertices == m.maxMeshOutputVertices);
            CHECK(s.limits.maxMeshOutputPrimitives == m.maxMeshOutputPrimitives);
        }
        else
        {
            CHECK_FALSE((s.meshShader || s.taskShader));
            CHECK(s.limits.maxMeshWorkGroupCount[0] == 0u);
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A mesh shader is enough; task and fragment shaders are optional",
         "A launch can start the mesh groups itself, and a depth-only pass needs no fragment shader. Lesson 89 measured "
         "mesh and fragment alone drawing all five meshlets.",
         "Nothing to report for mesh; mesh and fragment; task, mesh and fragment.")
{
    CHECK(ValidateMeshStages(Stages(false, true, false)).empty());
    CHECK(ValidateMeshStages(Stages(false, true, true)).empty());
    CHECK(ValidateMeshStages(Stages(true, true, true)).empty());
}

FRG_TEST("A vertex shader beside a task or mesh shader is reported",
         "Lesson 89 measured a vertex stage beside the mesh shader: layer 1.4.357 reported 02095 and two more; let "
         "through, the course's GPU drew, and with the tests' callback the pipeline is refused.",
         "\"a vertex shader beside a task or mesh shader (VUID-VkGraphicsPipelineCreateInfo-pStages-02095)\".")
{
    const std::vector<std::string> a = ValidateMeshStages(Stages(false, true, true, true));
    REQUIRE(a.size() == 1u);
    CHECK(a[0] == "a vertex shader beside a task or mesh shader (VUID-VkGraphicsPipelineCreateInfo-pStages-02095)");
    CHECK(Has(ValidateMeshStages(Stages(true, false, true, true)), "pStages-02095"));
    CHECK(ValidateMeshStages(Stages(false, false, true, true)).empty());   // a classic pipeline
}

FRG_TEST("No mesh shader and no vertex shader is reported, a task shader alone included",
         "Lesson 89 measured a task shader and a fragment shader alone: the layer reported 02096; let through, the "
         "course's GPU crashed, and with the tests' callback the pipeline is refused.",
         "\"no mesh shader and no vertex shader (VUID-VkGraphicsPipelineCreateInfo-stage-02096)\".")
{
    const std::vector<std::string> a = ValidateMeshStages(Stages(true, false, true));
    REQUIRE(a.size() == 1u);
    CHECK(a[0] == "no mesh shader and no vertex shader (VUID-VkGraphicsPipelineCreateInfo-stage-02096)");
    CHECK(Has(ValidateMeshStages(Stages(false, false, true)), "stage-02096"));
}

FRG_TEST("Push constants cover the stages that are present, and never VERTEX",
         "Lesson 89 measured a range for VERTEX while the mesh shader read it: 07987 at the pipeline and, with the call let "
         "through, two more at the push. A converted classic pipeline keeps that range.",
         "TASK, MESH and FRAGMENT, each when present.")
{
    CHECK(PushConstantStages(Stages(true, true, true)) ==
          (VK_SHADER_STAGE_TASK_BIT_EXT | VK_SHADER_STAGE_MESH_BIT_EXT | VK_SHADER_STAGE_FRAGMENT_BIT));
    CHECK(PushConstantStages(Stages(false, true, false)) == VK_SHADER_STAGE_MESH_BIT_EXT);
    CHECK(PushConstantStages(Stages(false, true, true, true)) == (VK_SHADER_STAGE_MESH_BIT_EXT | VK_SHADER_STAGE_FRAGMENT_BIT));
    CHECK((PushConstantStages(Stages(true, true, true, true)) & VK_SHADER_STAGE_VERTEX_BIT) == 0u);
}

FRG_TEST("A count that fits in x is one row",
         "Lesson 89 measured a launch of 5 by 1 drawing the five meshlets. Nothing to spread.",
         "{groups, 1, 1} when groups is no more than the x limit.")
{
    const GroupCount g = SplitGroupCount(5u, Small(65535u));
    CHECK(g.x == 5u);
    CHECK(g.y == 1u);
    CHECK(g.z == 1u);
    const GroupCount e = SplitGroupCount(3u, Small(3u));
    CHECK((e.x == 3u && e.y == 1u));
}

FRG_TEST("A count past the x limit spreads over rows, less than a row more than asked",
         "Five groups with an x limit of 3: 3 by 2, six groups, one more than asked. Lesson 89 measured that launch: with "
         "the early exit five meshlets, without it a sixth.",
         "rows: groups over the x limit, rounded up; columns: groups over the rows, rounded up.")
{
    const GroupCount g = SplitGroupCount(5u, Small(3u));
    CHECK(g.x == 3u);
    CHECK(g.y == 2u);
    CHECK(g.z == 1u);
    const GroupCount h = SplitGroupCount(1000001u, Small(65535u));
    CHECK(h.y == 16u);
    CHECK(h.x == 62501u);   // 16 rows of 62501: 1000016, 15 more than asked, not 16 rows of 65535
    CHECK(uint64_t(h.x) * h.y >= 1000001u);
    CHECK(uint64_t(h.x) * h.y - 1000001u < h.y);
}

FRG_TEST("With a task shader the task limits are used",
         "vkCmdDrawMeshTasksEXT launches task groups when the pipeline has a task shader: their limits apply then, the "
         "mesh limits when not (VUIDs 07322 to 07329).",
         "maxTaskWorkGroupCount and maxTaskWorkGroupTotalCount when taskShader is true.")
{
    MeshLimits l = Small(65535u);
    l.maxTaskWorkGroupCount[0] = 4u;
    const GroupCount t = SplitGroupCount(10u, l, true);
    CHECK(t.x == 4u);
    CHECK(t.y == 3u);
    const GroupCount m = SplitGroupCount(10u, l, false);
    CHECK(m.x == 10u);
    CHECK(m.y == 1u);
}

FRG_TEST("Zero groups, or more than one launch can hold, give nothing; exactly at a limit is one launch",
         "Lesson 89 measured a launch of 65537 past the limit: the layer reported it; let through, only the early exit kept "
         "the draw right, and with the tests' callback the draw is stopped. Better no launch, and the caller splits the "
         "work. Exactly at a limit is still one launch.",
         "{0, 0, 0} for 0 groups, more rows than the y limit, or more groups than the total; at a limit, the launch.")
{
    const GroupCount z = SplitGroupCount(0u, Small(3u));
    CHECK((z.x == 0u && z.y == 0u && z.z == 0u));
    const GroupCount y = SplitGroupCount(10u, Small(3u, 3u));   // 4 rows, y limit 3
    CHECK((y.x == 0u && y.y == 0u && y.z == 0u));
    const GroupCount t = SplitGroupCount(10u, Small(3u, 65535u, 11u));   // 3 by 4 = 12, total 11
    CHECK((t.x == 0u && t.y == 0u && t.z == 0u));
    const GroupCount atY = SplitGroupCount(9u, Small(3u, 3u));   // 3 rows, y limit 3: it fits
    CHECK_MESSAGE((atY.x == 3u && atY.y == 3u && atY.z == 1u), "3 rows with a y limit of 3 is within it");
    const GroupCount atTotal = SplitGroupCount(12u, Small(3u, 65535u, 12u));   // 3 by 4 = 12, total 12: it fits
    CHECK_MESSAGE((atTotal.x == 3u && atTotal.y == 4u && atTotal.z == 1u), "12 groups with a total of 12 is within it");
}

FRG_TEST("LocalSizeId is detected, LocalSize is not",
         "Lesson 89 measured the same mesh shader compiled for Vulkan 1.3 with LocalSizeId, and for 1.2 without; with it, "
         "on a device made without maintenance4, the layer reported 06434.",
         "Opcode 331 with mode 38; the GPU test's mesh shader, compiled for 1.3, has it.")
{
    CHECK(NeedsMaintenance4(Module({Op(6u, 331u), 1u, 38u, 1u, 1u, 1u})));
    CHECK_FALSE(NeedsMaintenance4(Module({Op(6u, 16u), 1u, 17u, 1u, 1u, 1u})));
    CHECK_FALSE(NeedsMaintenance4(Module({Op(3u, 331u), 1u, 37u})));   // another mode
    const std::vector<uint32_t> mesh(std::begin(test89::k_meshlets_mesh), std::end(test89::k_meshlets_mesh));
    CHECK(NeedsMaintenance4(mesh));
}

FRG_TEST("A malformed stream stops rather than looping or overrunning",
         "A word count of 0 would never move on; one past the end would read past it; an OpExecutionModeId of two words "
         "has no mode, and its third word is the next instruction's. The calls run on a thread of their own, so a walk "
         "that never moves on fails this test after 10 seconds instead of hanging every test after it.",
         "Stop, false, at a count of 0 or one past the end; read the mode only when the instruction has 3 words.")
{
    auto done = std::make_shared<std::promise<std::array<bool, 4>>>();
    std::future<std::array<bool, 4>> reply = done->get_future();
    std::thread([done] {
        done->set_value({NeedsMaintenance4(Module({Op(0u, 331u), 1u, 38u})),
                         NeedsMaintenance4(Module({Op(9u, 331u), 1u, 38u})),   // claims 9 words, 3 are there
                         NeedsMaintenance4({0x07230203u, 0u}),                  // shorter than a header
                         NeedsMaintenance4(Module({Op(2u, 331u), 1u, 38u}))});  // 2 words; the 38 is the next one's
    }).detach();
    REQUIRE_MESSAGE(reply.wait_for(std::chrono::seconds(10)) == std::future_status::ready,
                    "NeedsMaintenance4 had not returned after 10 seconds: a word count of 0 never moves on");
    const std::array<bool, 4> r = reply.get();
    CHECK_MESSAGE(!r[0], "a word count of 0: stop, false");
    CHECK_MESSAGE(!r[1], "a count that runs past the end: stop, false");
    CHECK_MESSAGE(!r[2], "a stream shorter than its header: false");
    CHECK_MESSAGE(!r[3], "an OpExecutionModeId of 2 words has no mode word: its third word is not its own");
}

FRG_TEST("On the GPU: a mesh pipeline draws five meshlets from a 3 x 2 launch",
         "Everything at once: the device made with the support, the stages checked, push constants for the mesh stage, "
         "maintenance4 because the SPIR-V needs it, and a launch spread over two rows. Lesson 89 measured the same five "
         "meshlets, and a sixth without the early exit.",
         "The extension and its meshShader feature added to the builder; a Vulkan 1.3 features structure with "
         "maintenance4; GraphicsPipelineBuilder with the mesh and fragment SPIR-V; SplitGroupCount(5) with an x limit "
         "of 3; vkCmdDrawMeshTasksEXT from vkGetDeviceProcAddr.")
{
    FRG_REQUIRE_GPU();
    MeshSupport support;
    {
        FRG::Test::Gpu probe = FRG::Test::MakeGpu();
        support = QueryMeshSupport(probe.device.PhysicalHandle());
    }
    FRG_REQUIRE_GPU_SUPPORT(support.extension && support.meshShader, "the GPU lacks VK_EXT_mesh_shader or its meshShader feature");
    const FRG::Test::ValidationWatch watch;
    {
        const std::vector<uint32_t> mesh(std::begin(test89::k_meshlets_mesh), std::end(test89::k_meshlets_mesh));
        static VkPhysicalDeviceMeshShaderFeaturesEXT features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
        features.meshShader = VK_TRUE;
        static VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        v13.maintenance4 = NeedsMaintenance4(mesh) ? VK_TRUE : VK_FALSE;
        FRG::Test::CanvasOptions o;
        o.tweak = [](DeviceBuilder& b) {
            b.AddRequiredExtension(VK_EXT_MESH_SHADER_EXTENSION_NAME).AddExtensionStruct(&features).AddExtensionStruct(&v13);
        };
        auto canvas = FRG::Test::MakeCanvas(o);
        const MeshPipelineStages stages = Stages(false, true, true);
        REQUIRE(ValidateMeshStages(stages).empty());
        auto pipeline = GraphicsPipelineBuilder()
                            .AddShader(std::span<const uint32_t>(mesh), ShaderStage::Mesh)
                            .AddShader(std::span<const uint32_t>(test89::k_meshlet_frag), ShaderStage::Fragment)
                            .AddPushConstantRange(PushConstantStages(stages), 0u, 4u)
                            .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM)
                            .SetCullMode(CullMode::None)
                            .Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const auto draw = reinterpret_cast<PFN_vkCmdDrawMeshTasksEXT>(
            vkGetDeviceProcAddr(canvas->gpu.device.Handle(), "vkCmdDrawMeshTasksEXT"));
        REQUIRE(draw != nullptr);
        MeshLimits pretend = QueryMeshSupport(canvas->gpu.device.PhysicalHandle()).limits;
        pretend.maxMeshWorkGroupCount[0] = 3u;
        const GroupCount groups = SplitGroupCount(5u, pretend);
        REQUIRE((groups.x == 3u && groups.y == 2u && groups.z == 1u));
        const uint32_t meshlets = 5u;
        const std::vector<uint32_t> px = FRG::Test::Draw(*canvas, *pipeline, [&](VkCommandBuffer cb) {
            vkCmdPushConstants(cb, pipeline->Layout(), PushConstantStages(stages), 0u, 4u, &meshlets);
            draw(cb, groups.x, groups.y, groups.z);
        });
        uint32_t count[8] = {};
        for (const uint32_t p : px)
            if ((p & 0xFFu) >= 1u && (p & 0xFFu) <= 7u) ++count[p & 0xFFu];
        for (uint32_t id = 1; id <= 5u; ++id) CHECK_MESSAGE(count[id] > 0u, "meshlet " << id - 1u << " drew no pixel");
        CHECK_MESSAGE(count[6] == 0u, "a sixth meshlet drew " << count[6] << " pixels: the group past five did not stop");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// Last in the lesson: without its guards, SplitGroupCount divides by 0 here, an integer division by zero that ends
// this test as a crash (TestEngine: CRASHED, "Divide by zero error").
FRG_TEST("Limits never read, or a count near 2^32, give nothing rather than a division by 0",
         "MeshLimits starts at 0: an x limit of 0 is a device without mesh shaders, and groups over it divides by 0. Near "
         "2^32 groups, groups + the x limit - 1 passes 32 bits; wrapped, the rows come out 0 and the columns divide by "
         "them. A division by 0 crashes the test, so if this test crashed, that is where to look.",
         "count[0] of 0: {0, 0, 0} before anything divides by it; rows and columns worked out in 64 bits.")
{
    const GroupCount n = SplitGroupCount(10u, MeshLimits{});   // a device without mesh shaders
    CHECK_MESSAGE((n.x == 0u && n.y == 0u && n.z == 0u), "an x limit of 0: no launch");
    MeshLimits gpu;   // the course's GPU's mesh limits (Lesson 89, Step 2)
    for (int k = 0; k < 3; ++k) gpu.maxMeshWorkGroupCount[k] = 65536u;
    gpu.maxMeshWorkGroupTotalCount = 4194304u;
    const GroupCount big = SplitGroupCount(0xFFFFFFFFu, gpu);
    CHECK_MESSAGE((big.x == 0u && big.y == 0u && big.z == 0u), "4294967295 groups: more than one launch can hold");
}

} // TEST_SUITE
