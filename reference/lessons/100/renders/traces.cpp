// Lesson 100's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 100 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Pipelines/DynamicState.cpp), which is linked first, so the answer's
// definitions are what runs.
// Steps 9 and 12 run on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357,
// through the engine's own Instance, Device, CommandPool and ImmediateSubmit. The pixels the page quotes are
// renders/make.out's (measure100.cpp); no trace draws.
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Pipelines/DynamicState.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

using namespace FRG::Commands;
using namespace FRG::Devices;
using namespace FRG::Pipelines;

namespace
{
[[noreturn]] void Stop(const char* what, const std::string& detail)
{
    std::printf("%s: %s\n", what, detail.c_str());
    std::exit(2);
}

// The course's GPU through the engine: one instance with validation, a device and a command pool. Never destroyed:
// the process ends after the traces.
struct Gpu
{
    Instance instance;
    Device device;
    std::optional<CommandPool> pool;
};
Gpu& G()
{
    static Gpu* g = [] {
        auto instance = InstanceBuilder().SetApplicationName("lesson 100 traces").SetValidation(true).Build();
        if (!instance) Stop("no instance", instance.GetError().Detail());
        auto device = DeviceBuilder().SetPresentRequired(false).Build(*instance);
        if (!device) Stop("no device", device.GetError().Detail());
        auto* p = new Gpu{std::move(instance).Value(), std::move(device).Value(), {}};
        CommandPoolDesc desc;
        desc.queueFamily = p->device.GraphicsQueue().FamilyIndex();
        auto pool = CommandPool::Create(p->device, desc);
        if (!pool) Stop("no pool", pool.GetError().Detail());
        p->pool.emplace(std::move(pool).Value());
        return p;
    }();
    return *g;
}

using Lines = std::vector<std::string>;
const std::string kMissing = " is dynamic in the bound pipeline and has no value set";
const std::string kStatic = " was set, but the bound pipeline has it static (VUID-vkCmdDraw-None-08608)";

// The determinant of the upper 3 x 3 of a column-major 4 x 4, worked out here, apart from the answer.
float Det(const std::array<float, 16>& m)
{
    return m[0] * (m[5] * m[10] - m[9] * m[6]) - m[4] * (m[1] * m[10] - m[9] * m[2]) + m[8] * (m[1] * m[6] - m[5] * m[2]);
}
std::array<float, 16> Scale(float x, float y, float z)   // as the tests' Scale: a translation that must not matter
{
    return {x, 0.0f, 0.0f, 0.0f, 0.0f, y, 0.0f, 0.0f, 0.0f, 0.0f, z, 0.0f, 5.0f, -3.0f, 2.0f, 1.0f};
}
uint32_t Version()   // the device's own apiVersion
{
    VkPhysicalDeviceProperties p;
    vkGetPhysicalDeviceProperties(G().device.PhysicalHandle(), &p);
    return p.apiVersion;
}
} // namespace

// ---- Step 9

TRACE(step9)
{
    Device& device = G().device;   //~
    DynamicStateSupport s = QueryDynamicState(device.PhysicalHandle());
                                   // s.core13: true: the device is Vulkan 1.4
                                   // s.extension3, s.polygonMode, s.topologyUnrestricted: true
    CHECK(s.core13 && VK_API_VERSION_MAJOR(Version()) == 1u && VK_API_VERSION_MINOR(Version()) == 4u);
    CHECK(s.extension3 && s.polygonMode && s.topologyUnrestricted);
    WRONG("unrestricted_never_read", s.extension3 && s.polygonMode && !s.topologyUnrestricted);
    WRONG("chained_without_it", s.core13 && s.extension3 && s.polygonMode && s.topologyUnrestricted);
}

// Step 9, By hand: the version word of this device, and 1.3's.
TRACE(byhand_step9)
{
    VkPhysicalDeviceProperties p;
    vkGetPhysicalDeviceProperties(G().device.PhysicalHandle(), &p);
    CHECK(VK_API_VERSION_MAJOR(p.apiVersion) == 1u && VK_API_VERSION_MINOR(p.apiVersion) == 4u &&
          VK_API_VERSION_PATCH(p.apiVersion) == 318u);
    CHECK(VK_MAKE_API_VERSION(0, 1, 4, 318) == (1u << 22) + (4u << 12) + 318u && (1u << 22) + (4u << 12) + 318u == 4211006u);
    CHECK(VK_API_VERSION_1_3 == (1u << 22) + (3u << 12) && VK_API_VERSION_1_3 == 4206592u);
    CHECK(VK_MAKE_API_VERSION(0, 1, 2, 999) < VK_API_VERSION_1_3);   // any 1.2 is below 1.3, whatever its patch
}

// ---- Step 10

TRACE(step10)
{
    std::array<float, 16> flip = {-1, 0, 0, 0,  0, 1, 0, 0,  0, 0, 1, 0,  5, -3, 2, 1};
                                             // flip: x times -1, then moved by (5, -3, 2); stored column by column
    CHECK(flip == Scale(-1.0f, 1.0f, 1.0f));
    bool mirrored = Mirrors(flip);           // mirrored: true: the determinant of its upper 3 x 3 is -1
    CHECK(mirrored && Det(flip) == -1.0f);
    VkFrontFace front = FrontFaceFor(VK_FRONT_FACE_COUNTER_CLOCKWISE, mirrored);
                                             // front: VK_FRONT_FACE_CLOCKWISE
    CHECK(front == VK_FRONT_FACE_CLOCKWISE);
}

// Step 10: the scaling's determinant, the further cases (each a test's), By hand.
TRACE(byhand_step10)
{
    CHECK(Det(Scale(2.0f, 3.0f, 4.0f)) == 24.0f && Det(Scale(-1.0f, 1.0f, 1.0f)) == -1.0f);   // x times y times z
    const std::array<float, 16> rotate{0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};   // 90 degrees about z
    const std::array<float, 16> swap{0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};      // x and y exchanged
    struct Row { std::array<float, 16> m; float det; bool mirrors; };
    const Row rows[] = {{Scale(1, 1, 1), 1.0f, false}, {Scale(1, 2, -0.5f), -1.0f, true}, {Scale(-1, -1, 1), 1.0f, false},
                        {Scale(-1, -1, -1), -1.0f, true}, {Scale(1, 1, 0), 0.0f, false}, {rotate, 1.0f, false},
                        {swap, -1.0f, true}};
    for (const Row& r : rows) CHECK(Det(r.m) == r.det && Mirrors(r.m) == r.mirrors);
    // By hand: the rotation read by rows: a b c = 0 -1 0, d e f = 1 0 0, g h i = 0 0 1
    CHECK(rotate[0] == 0 && rotate[4] == -1 && rotate[8] == 0 && rotate[1] == 1 && rotate[5] == 0 && rotate[9] == 0);
    CHECK(rotate[2] == 0 && rotate[6] == 0 && rotate[10] == 1);
    CHECK(0 * (0 * 1 - 0 * 0) - (-1) * (1 * 1 - 0 * 0) + 0 * (1 * 0 - 0 * 0) == 1);
    WRONG("one_column", Mirrors(rotate) && Mirrors(swap));   // row 0 read as m[0], m[1], m[2]: the rotation now mirrors
    WRONG("sign_of_x", !Mirrors(Scale(1, 2, -0.5f)) && !Mirrors(swap) && Mirrors(Scale(-1, -1, 1)));
    WRONG("at_or_below", Mirrors(Scale(1, 1, 0)));
    CHECK(FrontFaceFor(VK_FRONT_FACE_CLOCKWISE, true) == VK_FRONT_FACE_COUNTER_CLOCKWISE);
    CHECK(FrontFaceFor(VK_FRONT_FACE_CLOCKWISE, false) == VK_FRONT_FACE_CLOCKWISE);
    CHECK(FrontFaceFor(VK_FRONT_FACE_COUNTER_CLOCKWISE, false) == VK_FRONT_FACE_COUNTER_CLOCKWISE);
}

// ---- Step 11

TRACE(step11)
{
    std::array<VkDynamicState, 2> two = {VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE};
    DynamicStateTracker t;                   // t.CheckDraw(): "no pipeline is bound"
    CHECK(t.CheckDraw() == (Lines{"no pipeline is bound"}));
    t.BindPipeline(two);                     // t.CheckDraw(): two lines, the cull mode's (07840) and the front face's (07841)
    CHECK(t.CheckDraw() == (Lines{"VK_DYNAMIC_STATE_CULL_MODE" + kMissing + " (VUID-vkCmdDraw-None-07840)",
                                  "VK_DYNAMIC_STATE_FRONT_FACE" + kMissing + " (VUID-vkCmdDraw-None-07841)"}));
    t.Set(VK_DYNAMIC_STATE_CULL_MODE);       // t.CheckDraw(): one line, the front face's
    CHECK(t.CheckDraw() == (Lines{"VK_DYNAMIC_STATE_FRONT_FACE" + kMissing + " (VUID-vkCmdDraw-None-07841)"}));
    t.Set(VK_DYNAMIC_STATE_FRONT_FACE);      // t.CheckDraw(): empty
    CHECK(t.CheckDraw().empty());
    t.BindPipeline({});                      // a pipeline with every state static: t.CheckDraw(): empty
    CHECK(t.CheckDraw().empty());
    t.BindPipeline(two);                     // t.CheckDraw(): the same two lines as after the first bind
    CHECK(t.CheckDraw().size() == 2u && t.CheckDraw()[0].find("07840") != std::string::npos &&
          t.CheckDraw()[1].find("07841") != std::string::npos);
    WRONG("static_never_invalidates", t.CheckDraw().empty());
}

TRACE(step11_static)
{
    DynamicStateTracker s;
    s.BindPipeline({});                      // every state static
    s.Set(VK_DYNAMIC_STATE_CULL_MODE);       // s.CheckDraw(): one line:
    // "VK_DYNAMIC_STATE_CULL_MODE was set, but the bound pipeline has it static (VUID-vkCmdDraw-None-08608)"
    CHECK(s.CheckDraw() == (Lines{"VK_DYNAMIC_STATE_CULL_MODE" + kStatic}));
}

// Step 11: the further cases (each a test's but the ninth state's), By hand.
TRACE(byhand_step11)
{
    const std::array<VkDynamicState, 2> two{VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE};
    // set before the bind
    DynamicStateTracker before;
    before.Set(VK_DYNAMIC_STATE_CULL_MODE);
    before.Set(VK_DYNAMIC_STATE_FRONT_FACE);
    before.BindPipeline(two);
    CHECK(before.CheckDraw().empty());
    WRONG("everything_invalidated", before.CheckDraw().size() == 2u);
    // a pipeline between that fixes only the front face
    DynamicStateTracker between;
    between.BindPipeline(two);
    between.Set(VK_DYNAMIC_STATE_CULL_MODE);
    between.Set(VK_DYNAMIC_STATE_FRONT_FACE);
    const std::array<VkDynamicState, 1> cullOnly{VK_DYNAMIC_STATE_CULL_MODE};
    between.BindPipeline(cullOnly);
    between.BindPipeline(two);
    CHECK(between.CheckDraw() == (Lines{"VK_DYNAMIC_STATE_FRONT_FACE" + kMissing + " (VUID-vkCmdDraw-None-07841)"}));
    WRONG("everything_invalidated", between.CheckDraw().size() == 2u);
    // the cull mode set twice against a pipeline that fixes it; then a new bind
    DynamicStateTracker twice;
    twice.BindPipeline({});
    twice.Set(VK_DYNAMIC_STATE_CULL_MODE);
    twice.Set(VK_DYNAMIC_STATE_CULL_MODE);
    CHECK(twice.CheckDraw() == (Lines{"VK_DYNAMIC_STATE_CULL_MODE" + kStatic}));
    WRONG("since_bind_not_once", twice.CheckDraw() == (Lines{"VK_DYNAMIC_STATE_CULL_MODE" + kStatic,
                                                             "VK_DYNAMIC_STATE_CULL_MODE" + kStatic}));
    twice.BindPipeline({});
    CHECK(twice.CheckDraw().empty());
    // the six of Step 12, none set
    DynamicStateTracker six;
    six.BindPipeline(DrawStateDynamics());
    CHECK(six.CheckDraw() == (Lines{"VK_DYNAMIC_STATE_CULL_MODE" + kMissing + " (VUID-vkCmdDraw-None-07840)",
                                    "VK_DYNAMIC_STATE_FRONT_FACE" + kMissing + " (VUID-vkCmdDraw-None-07841)",
                                    "VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY" + kMissing + " (VUID-vkCmdDraw-None-07842)",
                                    "VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE" + kMissing + " (VUID-vkCmdDraw-None-07843)",
                                    "VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE" + kMissing + " (VUID-vkCmdDraw-None-07844)",
                                    "VK_DYNAMIC_STATE_DEPTH_COMPARE_OP" + kMissing + " (VUID-vkCmdDraw-None-07845)"}));
    // the viewport and the scissor
    DynamicStateTracker vs;
    const std::array<VkDynamicState, 2> viewport{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    vs.BindPipeline(viewport);
    CHECK(vs.CheckDraw() == (Lines{"VK_DYNAMIC_STATE_VIEWPORT" + kMissing + " (VUID-vkCmdDraw-None-07831)",
                                   "VK_DYNAMIC_STATE_SCISSOR" + kMissing + " (VUID-vkCmdDraw-None-07832)"}));
    // a ninth state: the line width, number 2, no VUID
    DynamicStateTracker line;
    const std::array<VkDynamicState, 1> width{VK_DYNAMIC_STATE_LINE_WIDTH};
    line.BindPipeline(width);
    CHECK(int(VK_DYNAMIC_STATE_LINE_WIDTH) == 2 && line.CheckDraw() == (Lines{"dynamic state 2" + kMissing}));
    // By hand: no pipeline bound, the cull mode set
    DynamicStateTracker none;
    none.Set(VK_DYNAMIC_STATE_CULL_MODE);
    CHECK(none.CheckDraw() == (Lines{"no pipeline is bound"}));
    WRONG("no_pipeline_then_rest", none.CheckDraw() == (Lines{"no pipeline is bound", "VK_DYNAMIC_STATE_CULL_MODE" + kStatic}));
    // By hand: a missing value and a wrong set at once
    DynamicStateTracker both;
    both.BindPipeline(cullOnly);
    both.Set(VK_DYNAMIC_STATE_FRONT_FACE);
    CHECK(both.CheckDraw() == (Lines{"VK_DYNAMIC_STATE_CULL_MODE" + kMissing + " (VUID-vkCmdDraw-None-07840)",
                                     "VK_DYNAMIC_STATE_FRONT_FACE" + kStatic}));
    WRONG("static_lines_first", both.CheckDraw() == (Lines{"VK_DYNAMIC_STATE_FRONT_FACE" + kStatic,
                                                           "VK_DYNAMIC_STATE_CULL_MODE" + kMissing + " (VUID-vkCmdDraw-None-07840)"}));
}

// ---- Step 12

TRACE(step12)
{
    Device& device = G().device;                                                       //~
    DynamicStateTracker tracker;
    tracker.BindPipeline(DrawStateDynamics());   // tracker.CheckDraw(): six lines, 07840 to 07845
    CHECK(tracker.CheckDraw() == (Lines{"VK_DYNAMIC_STATE_CULL_MODE" + kMissing + " (VUID-vkCmdDraw-None-07840)",
                                        "VK_DYNAMIC_STATE_FRONT_FACE" + kMissing + " (VUID-vkCmdDraw-None-07841)",
                                        "VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY" + kMissing + " (VUID-vkCmdDraw-None-07842)",
                                        "VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE" + kMissing + " (VUID-vkCmdDraw-None-07843)",
                                        "VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE" + kMissing + " (VUID-vkCmdDraw-None-07844)",
                                        "VK_DYNAMIC_STATE_DEPTH_COMPARE_OP" + kMissing + " (VUID-vkCmdDraw-None-07845)"}));
    DrawState state;                             // state: cull BACK, front CCW, triangle list, depth test and write on, LESS
    CHECK(state.cullMode == VK_CULL_MODE_BACK_BIT && state.frontFace == VK_FRONT_FACE_COUNTER_CLOCKWISE &&
          state.topology == VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST && state.depthTest && state.depthWrite &&
          state.depthCompare == VK_COMPARE_OP_LESS && !state.stencil);
    state.frontFace = FrontFaceFor(VK_FRONT_FACE_COUNTER_CLOCKWISE, true);   // state.frontFace: CW, for a mirror
    CHECK(state.frontFace == VK_FRONT_FACE_CLOCKWISE);
    auto ran = ImmediateSubmit(device, *G().pool, [&](VkCommandBuffer cmd) {           //~
    RecordDrawState(cmd, state, &tracker);       // tracker.CheckDraw(): empty
    });                                                                                //~
    CHECK(bool(ran));
    CHECK(tracker.CheckDraw().empty());
    WRONG("tracker_not_told", tracker.CheckDraw().size() == 6u);
}

// Step 12: the further cases and By hand, recorded on the GPU as the trace's.
TRACE(byhand_step12)
{
    const auto six = DrawStateDynamics();
    CHECK((six == std::array<VkDynamicState, 6>{VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE,
                                                VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY, VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE,
                                                VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE, VK_DYNAMIC_STATE_DEPTH_COMPARE_OP}));
    CHECK(int(VK_DYNAMIC_STATE_STENCIL_TEST_ENABLE) == 1000267010 && int(VK_DYNAMIC_STATE_STENCIL_OP) == 1000267011 &&
          int(VK_DYNAMIC_STATE_STENCIL_COMPARE_MASK) == 6 && int(VK_DYNAMIC_STATE_STENCIL_WRITE_MASK) == 7 &&
          int(VK_DYNAMIC_STATE_STENCIL_REFERENCE) == 8);
    DrawState stenciled;
    stenciled.stencil = StencilState{};
    // a pipeline with the eleven dynamic: the six and the stencil's five
    std::vector<VkDynamicState> eleven(six.begin(), six.end());
    for (const VkDynamicState s : StencilStateDynamics()) eleven.push_back(s);
    DynamicStateTracker all, sixOnly, none;
    all.BindPipeline(eleven);
    sixOnly.BindPipeline(six);
    none.BindPipeline(six);
    auto ran = ImmediateSubmit(G().device, *G().pool, [&](VkCommandBuffer cmd) {
        RecordDrawState(cmd, stenciled, &all);
        RecordDrawState(cmd, stenciled, &sixOnly);
        RecordDrawState(cmd, DrawState{}, nullptr);   // no tracker: the same commands, nothing noted
    });
    CHECK(bool(ran));
    CHECK(all.CheckDraw().empty());
    WRONG("stencil_never_recorded", all.CheckDraw() == (Lines{"dynamic state 1000267010" + kMissing, "dynamic state 1000267011" + kMissing,
                                                             "dynamic state 6" + kMissing, "dynamic state 7" + kMissing,
                                                             "dynamic state 8" + kMissing}));
    // By hand: the stencil recorded against a pipeline that lists only the six
    CHECK(sixOnly.CheckDraw() == (Lines{"dynamic state 1000267010" + kStatic, "dynamic state 1000267011" + kStatic,
                                        "dynamic state 6" + kStatic, "dynamic state 7" + kStatic, "dynamic state 8" + kStatic}));
    CHECK(none.CheckDraw().size() == 6u);
}
