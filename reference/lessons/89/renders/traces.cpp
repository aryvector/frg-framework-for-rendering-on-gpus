// Lesson 89's traces, each with a check for every state its comments claim (frgtools/traces.py 89 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/MeshShading/MeshPipeline.cpp), which is linked first, so the
// answer's definitions are what runs.
// Step 7 runs on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357, through the
// engine's own Instance and Device. The SPIR-V words of Step 10's table are the tests' mesh shader
// (frg/tests/Test89Spirv.hpp), compiled for Vulkan 1.3.
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <MeshShading/MeshPipeline.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"
#include "C:/home/you/gpud-course/frg/tests/Test89Spirv.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <string>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::MeshShading;

namespace
{
[[noreturn]] void Stop(const char* what, const std::string& detail)
{
    std::printf("%s: %s\n", what, detail.c_str());
    std::exit(2);
}

// The course's GPU through the engine: one instance with validation and a device. Never destroyed: the process ends
// after the traces.
struct Gpu
{
    Instance instance;
    Device device;
};
Gpu& G()
{
    static Gpu* g = [] {
        auto instance = InstanceBuilder().SetApplicationName("lesson 89 traces").SetValidation(true).Build();
        if (!instance) Stop("no instance", instance.GetError().Detail());
        auto device = DeviceBuilder().SetPresentRequired(false).Build(*instance);
        if (!device) Stop("no device", device.GetError().Detail());
        return new Gpu{std::move(instance).Value(), std::move(device).Value()};
    }();
    return *g;
}

bool Is(const GroupCount& g, uint32_t x, uint32_t y, uint32_t z) { return g.x == x && g.y == y && g.z == z; }

// Limits as Step 9's trace sets them: x 3, y 65535, total 4194304 for the mesh stage; the task limits stay 0.
MeshLimits Three(uint32_t x = 3u, uint32_t y = 65535u, uint32_t total = 4194304u)
{
    MeshLimits l;
    l.maxMeshWorkGroupCount[0] = x;
    l.maxMeshWorkGroupCount[1] = y;
    l.maxMeshWorkGroupCount[2] = 65535u;
    l.maxMeshWorkGroupTotalCount = total;
    return l;
}

std::vector<uint32_t> Header(std::vector<uint32_t> instructions)
{
    std::vector<uint32_t> w = {0x07230203u, 0x00010600u, 0u, 20u, 0u};
    w.insert(w.end(), instructions.begin(), instructions.end());
    return w;
}
constexpr uint32_t Op(uint32_t words, uint32_t opcode) { return (words << 16) | opcode; }
} // namespace

// ---- Step 2: the launch's arithmetic (the figure, and make.out's cases 2 to 4)

TRACE(byhand_step2)
{
    uint32_t drawn = 0u, spare = 0u;
    for (uint32_t y = 0u; y < 2u; ++y)
        for (uint32_t x = 0u; x < 3u; ++x) (x + y * 3u < 5u ? drawn : spare) += 1u;
    CHECK(drawn == 5u && spare == 1u);                  // six groups, five meshlets; group (2, 1) is id 5
    CHECK(2u + 1u * 3u == 5u);
    CHECK((1000000u + 65536u - 1u) / 65536u == 16u);    // a million meshlets: 16 rows of an axis of 65536
}

// ---- Step 4: the output memory formula (make.out case 14)

TRACE(byhand_step4)
{
    CHECK(256u * 32u * 4u * 4u == 131072u && 131072u / 32768u == 4u);
}

// ---- Step 7

TRACE(step7)
{
    Device& device = G().device;                                                 //~
    MeshSupport s = QueryMeshSupport(device.PhysicalHandle());
    // s.extension, s.meshShader, s.taskShader: all true
    // s.limits.maxMeshWorkGroupCount 65536, 65536, 65536; maxMeshWorkGroupTotalCount 4194304
    // s.limits.maxTaskWorkGroupCount 65536, 65536, 65536; maxTaskWorkGroupTotalCount 4194304
    // s.limits.maxMeshOutputVertices 256, maxMeshOutputPrimitives 256
    CHECK(s.extension && s.meshShader && s.taskShader);
    CHECK(s.limits.maxMeshWorkGroupCount[0] == 65536u && s.limits.maxMeshWorkGroupCount[1] == 65536u && s.limits.maxMeshWorkGroupCount[2] == 65536u && s.limits.maxMeshWorkGroupTotalCount == 4194304u);
    CHECK(s.limits.maxTaskWorkGroupCount[0] == 65536u && s.limits.maxTaskWorkGroupCount[1] == 65536u && s.limits.maxTaskWorkGroupCount[2] == 65536u && s.limits.maxTaskWorkGroupTotalCount == 4194304u);
    CHECK(s.limits.maxMeshOutputVertices == 256u && s.limits.maxMeshOutputPrimitives == 256u);
    WRONG("never_found", !s.extension && !s.meshShader && !s.taskShader && s.limits.maxMeshWorkGroupCount[0] == 0u);
    WRONG("total_not_read", s.extension && s.limits.maxMeshWorkGroupTotalCount == 0u &&
                            s.limits.maxTaskWorkGroupTotalCount == 4194304u);
    WRONG("no_stype", s.extension && !s.meshShader && !s.taskShader && s.limits.maxMeshWorkGroupCount[0] == 65536u);
    WRONG("task_from_mesh", s.taskShader);
    WRONG("mesh_from_task", s.limits.maxMeshWorkGroupCount[0] == 65536u);
}

// ---- Step 8

TRACE(step8)
{
    MeshPipelineStages s;                                    // task, mesh, fragment, vertex: all false
    s.mesh = true;
    s.fragment = true;                                       // a mesh and a fragment shader
    std::vector<std::string> p = ValidateMeshStages(s);     // p: empty
    CHECK(p.empty());
    VkShaderStageFlags f = PushConstantStages(s);           // f: MESH | FRAGMENT
    CHECK(f == (VK_SHADER_STAGE_MESH_BIT_EXT | VK_SHADER_STAGE_FRAGMENT_BIT));
    s.vertex = true;
    p = ValidateMeshStages(s);                              // p: one problem, the 02095 sentence
    CHECK(p.size() == 1u && p[0] == "a vertex shader beside a task or mesh shader (VUID-VkGraphicsPipelineCreateInfo-pStages-02095)");
    f = PushConstantStages(s);                              // f: still MESH | FRAGMENT
    CHECK(f == (VK_SHADER_STAGE_MESH_BIT_EXT | VK_SHADER_STAGE_FRAGMENT_BIT));
    WRONG("vertex_added", (f & VK_SHADER_STAGE_VERTEX_BIT) != 0u);
}

TRACE(byhand_step8)
{
    MeshPipelineStages tf;   // task and fragment
    tf.task = tf.fragment = true;
    const std::vector<std::string> a = ValidateMeshStages(tf);
    CHECK(a.size() == 1u && a[0] == "no mesh shader and no vertex shader (VUID-VkGraphicsPipelineCreateInfo-stage-02096)");
    WRONG("task_counts", ValidateMeshStages(tf).empty());
    MeshPipelineStages tfv = tf;   // task, fragment and vertex: 02095 only (the vertex shader makes the vertices)
    tfv.vertex = true;
    const std::vector<std::string> b = ValidateMeshStages(tfv);
    CHECK(b.size() == 1u && b[0].find("pStages-02095") != std::string::npos);
    WRONG("vertex_beside_mesh_only", ValidateMeshStages(tfv).empty());
    MeshPipelineStages fo;   // a fragment shader alone
    fo.fragment = true;
    CHECK(ValidateMeshStages(fo).size() == 1u && ValidateMeshStages(fo)[0].find("stage-02096") != std::string::npos);
    CHECK(PushConstantStages(fo) == VK_SHADER_STAGE_FRAGMENT_BIT && PushConstantStages(tf) == (VK_SHADER_STAGE_TASK_BIT_EXT | VK_SHADER_STAGE_FRAGMENT_BIT));
    MeshPipelineStages vf;   // a classic pipeline
    vf.vertex = vf.fragment = true;
    CHECK(ValidateMeshStages(vf).empty() && PushConstantStages(vf) == VK_SHADER_STAGE_FRAGMENT_BIT);
    MeshPipelineStages m;    // a mesh shader alone
    m.mesh = true;
    CHECK(ValidateMeshStages(m).empty() && PushConstantStages(m) == VK_SHADER_STAGE_MESH_BIT_EXT);
    WRONG("fragment_required", ValidateMeshStages(m).size() == 1u);
    MeshPipelineStages all;  // task, mesh, fragment
    all.task = all.mesh = all.fragment = true;
    CHECK(ValidateMeshStages(all).empty());
    CHECK(PushConstantStages(all) == (VK_SHADER_STAGE_TASK_BIT_EXT | VK_SHADER_STAGE_MESH_BIT_EXT | VK_SHADER_STAGE_FRAGMENT_BIT));
    WRONG("task_left_out", PushConstantStages(all) == (VK_SHADER_STAGE_MESH_BIT_EXT | VK_SHADER_STAGE_FRAGMENT_BIT));
    all.vertex = true;       // all four: 02095, and still no VERTEX bit
    CHECK(ValidateMeshStages(all).size() == 1u && (PushConstantStages(all) & VK_SHADER_STAGE_VERTEX_BIT) == 0u);
}

// ---- Step 9

TRACE(step9)
{
    MeshLimits l;                                    // every count and total 0: never read
    GroupCount g = SplitGroupCount(5u, l);           // g: {0, 0, 0}: an x limit of 0
    CHECK(Is(g, 0u, 0u, 0u));
    l.maxMeshWorkGroupCount[0] = 3u;                 // x: at most 3 groups a row
    l.maxMeshWorkGroupCount[1] = 65535u;             // y: at most 65535 rows
    l.maxMeshWorkGroupTotalCount = 4194304u;         // at most 4194304 groups in all
    g = SplitGroupCount(5u, l);                      // g: {3, 2, 1}: 2 rows of 3, one group spare
    CHECK(Is(g, 3u, 2u, 1u));
    WRONG("rows_on_x", Is(g, 2u, 3u, 1u));
    WRONG("not_rounded", Is(g, 5u, 1u, 1u));
    g = SplitGroupCount(3u, l);                      // g: {3, 1, 1}: exactly the x limit, one row
    CHECK(Is(g, 3u, 1u, 1u));
    WRONG("one_row_on_y", Is(g, 1u, 3u, 1u));
    g = SplitGroupCount(0u, l);                      // g: {0, 0, 0}: nothing to launch
    CHECK(Is(g, 0u, 0u, 0u));
    WRONG("zero_not_empty", Is(g, 0u, 1u, 1u));
}

TRACE(byhand_step9_table)
{
    CHECK(Is(SplitGroupCount(1000001u, Three(65535u)), 62501u, 16u, 1u));
    CHECK(62501u * 16u - 1000001u == 15u && 65535u * 16u - 1000001u == 48559u);
    WRONG("columns_the_limit", Is(SplitGroupCount(1000001u, Three(65535u)), 65535u, 16u, 1u));
    CHECK(Is(SplitGroupCount(10u, Three(3u, 3u)), 0u, 0u, 0u));             // 4 rows, y limit 3
    WRONG("y_unchecked", Is(SplitGroupCount(10u, Three(3u, 3u)), 3u, 4u, 1u));
    CHECK(Is(SplitGroupCount(9u, Three(3u, 3u)), 3u, 3u, 1u));              // 3 rows, y limit 3
    WRONG("y_or_equal", Is(SplitGroupCount(9u, Three(3u, 3u)), 0u, 0u, 0u));
    CHECK(Is(SplitGroupCount(10u, Three(3u, 65535u, 11u)), 0u, 0u, 0u));    // 3 by 4 is 12, total 11
    WRONG("total_unchecked", Is(SplitGroupCount(10u, Three(3u, 65535u, 11u)), 3u, 4u, 1u));
    CHECK(Is(SplitGroupCount(12u, Three(3u, 65535u, 12u)), 3u, 4u, 1u));    // 3 by 4 is 12, total 12
    WRONG("total_or_equal", Is(SplitGroupCount(12u, Three(3u, 65535u, 12u)), 0u, 0u, 0u));
    MeshLimits t = Three();                                                  // task limits: x 4, y 65535
    t.maxTaskWorkGroupCount[0] = 4u;
    t.maxTaskWorkGroupCount[1] = 65535u;
    t.maxTaskWorkGroupTotalCount = 4194304u;
    t.maxMeshWorkGroupCount[0] = 65535u;
    CHECK(Is(SplitGroupCount(10u, t, true), 4u, 3u, 1u) && Is(SplitGroupCount(10u, t, false), 10u, 1u, 1u));
    WRONG("mesh_always", Is(SplitGroupCount(10u, t, true), 10u, 1u, 1u));
    MeshLimits gpu;                                                          // the course's GPU's mesh limits
    for (int k = 0; k < 3; ++k) gpu.maxMeshWorkGroupCount[k] = 65536u;
    gpu.maxMeshWorkGroupTotalCount = 4194304u;
    CHECK(Is(SplitGroupCount(0xFFFFFFFFu, gpu), 0u, 0u, 0u));
    CHECK((uint64_t(0xFFFFFFFFu) + 65535u) / 65536u == 65536u && 65536ull * 65536ull > 4194304ull);   // 65536 by 65536
    CHECK(uint64_t(0xFFFFFFFFu) + 65536u - 1u > 0xFFFFFFFFull);              // the sum passes 32 bits
    CHECK(uint32_t(0xFFFFFFFFu + 65536u - 1u) == 65534u && 65534u / 65536u == 0u);   // wrapped: 65534, rows 0
}

// ---- Step 10

TRACE(step10)
{
    std::vector<uint32_t> spirv = {0x07230203u, 0x00010600u, 0u, 20u, 0u,   // the header: five words
                                   0x0006014Bu, 1u, 38u, 1u, 1u, 1u};       // 6 words, opcode 331; mode 38
    bool needs = NeedsMaintenance4(spirv);                                   // needs: true
    CHECK(needs);
    WRONG("from_word_0", !needs);
    spirv[7] = 17u;                                                          // the mode: 17
    needs = NeedsMaintenance4(spirv);                                        // needs: false
    CHECK(!needs);
    WRONG("mode_unchecked", needs);
}

TRACE(byhand_step10_words)
{
    const uint32_t* w = test89::k_meshlets_mesh;
    CHECK(w[0] == 0x07230203u);                                              // the magic number, word 0
    CHECK(w[33] == 0x0006014Bu && (w[33] >> 16) == 6u && (w[33] & 0xFFFFu) == 331u);
    CHECK(w[34] == 4u && w[35] == 38u && w[36] == 7u && w[37] == 7u && w[38] == 7u);
    CHECK((w[0] >> 16) == 0x0723u && (w[0] >> 16) == 1827u && (w[0] & 0xFFFFu) == 515u);
    const size_t n = std::size(test89::k_meshlets_mesh);
    CHECK(n < 1827u);
    const std::vector<uint32_t> mesh(std::begin(test89::k_meshlets_mesh), std::end(test89::k_meshlets_mesh));
    CHECK(NeedsMaintenance4(mesh));
    WRONG("from_word_0", !NeedsMaintenance4(mesh));
    WRONG("swapped", !NeedsMaintenance4(mesh));
    WRONG("localsize_too", NeedsMaintenance4(Header({Op(6u, 16u), 1u, 17u, 1u, 1u, 1u})));
}

TRACE(byhand_step10_table)
{
    CHECK(!NeedsMaintenance4(Header({Op(6u, 16u), 1u, 17u, 1u, 1u, 1u})));   // OpExecutionMode LocalSize
    CHECK(!NeedsMaintenance4(Header({Op(3u, 331u), 1u, 37u})));               // another mode
    CHECK(!NeedsMaintenance4(Header({Op(0u, 331u), 1u, 38u})));               // a length of 0
    CHECK(!NeedsMaintenance4(Header({Op(9u, 331u), 1u, 38u})));               // 9 claimed, 3 there
    WRONG("overrun", NeedsMaintenance4(Header({Op(9u, 331u), 1u, 38u})));
    CHECK(!NeedsMaintenance4({0x07230203u, 0u}));                             // shorter than a header
    CHECK(!NeedsMaintenance4(Header({Op(2u, 331u), 1u, 38u})));               // 2 words: the 38 is not its own
    WRONG("no_length_guard", NeedsMaintenance4(Header({Op(2u, 331u), 1u, 38u})));
    WRONG("mode_unchecked", NeedsMaintenance4(Header({Op(3u, 331u), 1u, 37u})));
}
