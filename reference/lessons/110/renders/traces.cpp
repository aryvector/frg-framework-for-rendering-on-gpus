// Lesson 110's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 110 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Profiling/CommandTally.cpp), which is linked first, so the answer's
// definitions are what runs. Nothing here needs a GPU: the counts of the real recordings are renders/make.out's.
#include <Profiling/CommandTally.hpp>
#include "trace_support.hpp"

#include <cstdint>
#include <vector>

using namespace FRG::Profiling;

namespace
{
bool Is(const RecordedCmd& c, CmdOp op, uint32_t arg) { return c.op == op && c.arg == arg; }
bool Same(const std::vector<RecordedCmd>& a, const std::vector<RecordedCmd>& b)
{
    if (a.size() != b.size()) return false;
    for (size_t k = 0; k < a.size(); ++k)
        if (!Is(a[k], b[k].op, b[k].arg)) return false;
    return true;
}
std::vector<uint32_t> Objects(const std::vector<ObjectDraw>& v)
{
    std::vector<uint32_t> o;
    for (const ObjectDraw& d : v) o.push_back(d.object);
    return o;
}
// The tests' 12 objects (Test110CommandTally.cpp, Scene()): object i of material i % 3 and mesh (i / 3) % 2.
std::vector<ObjectDraw> Twelve()
{
    std::vector<ObjectDraw> v;
    for (uint32_t i = 0; i < 12u; ++i) v.push_back({i, i % 3u, (i / 3u) % 2u});
    return v;
}
// The tests' 200 objects of the stable-sort test: object i of material (i * 7) % 2, all of mesh 0.
std::vector<ObjectDraw> TwoHundred()
{
    std::vector<ObjectDraw> v;
    for (uint32_t i = 0; i < 200u; ++i) v.push_back({i, (i * 7u) % 2u, 0u});
    return v;
}
// Neighbours of one material whose object numbers do not increase.
size_t OutOfOrder(const std::vector<ObjectDraw>& s)
{
    size_t n = 0u;
    for (size_t k = 1; k < s.size(); ++k)
        if (s[k].material == s[k - 1].material && !(s[k - 1].object < s[k].object)) ++n;
    return n;
}
// Lesson 93's scene as the test "The lesson's scene" builds it: 64 objects on an 8 by 8 grid, 32 visible.
std::vector<ObjectDraw> Lesson93Visible()
{
    std::vector<ObjectDraw> visible;
    for (uint32_t i = 0; i < 64u; ++i)
    {
        const float x = -0.875f + 0.25f * float(i % 8u), y = -0.875f + 0.25f * float(i / 8u);
        const float nx = x < -0.5f ? -0.5f : x > 0.5f ? 0.5f : x, ny = y < -0.5f ? -0.5f : y > 0.5f ? 0.5f : y;
        if ((x - nx) * (x - nx) + (y - ny) * (y - ny) <= 0.15f * 0.15f) visible.push_back({i, i % 3u, i % 3u});
    }
    return visible;
}
} // namespace

// ---- Step 1: one small frame, both ways (the table), and the same two materials with 300 objects

TRACE(byhand_step1)
{
    const std::vector<ObjectDraw> three{{0u, 0u, 0u}, {1u, 0u, 0u}, {2u, 1u, 1u}};
    const std::vector<RecordedCmd> cpu = RecordCpuDriven(three, 4u);
    CHECK(Same(cpu, {{CmdOp::BindPipeline, 0u}, {CmdOp::BindDescriptors, 0u}, {CmdOp::PushConstants, 4u}, {CmdOp::Draw, 1u},
                     {CmdOp::PushConstants, 4u}, {CmdOp::Draw, 1u}, {CmdOp::BindPipeline, 1u}, {CmdOp::BindDescriptors, 1u},
                     {CmdOp::PushConstants, 4u}, {CmdOp::Draw, 1u}}));
    CHECK(cpu.size() == 10u);
    const std::vector<RecordedCmd> gpu = RecordGpuDriven(2u, 1u);
    CHECK(Same(gpu, {{CmdOp::BindPipeline, UINT32_MAX}, {CmdOp::BindDescriptors, UINT32_MAX}, {CmdOp::Dispatch, 1u},
                     {CmdOp::BindPipeline, 0u}, {CmdOp::BindDescriptors, 0u}, {CmdOp::DrawIndirect, 1u},
                     {CmdOp::BindPipeline, 1u}, {CmdOp::BindDescriptors, 1u}, {CmdOp::DrawIndirect, 1u}}));
    CHECK(gpu.size() == 9u);
    std::vector<ObjectDraw> many;   // 300 objects of the same two materials, 150 each, sorted
    for (uint32_t i = 0; i < 300u; ++i) many.push_back({i, i % 2u, i % 2u});
    CHECK(RecordCpuDriven(SortForState(many), 4u).size() == 604u);
    CHECK(RecordGpuDriven(2u, 1u).size() == 9u);
}

// ---- Step 2: the counts behind make.out's first two cases, as the formula gives them

TRACE(byhand_step2)
{
    const std::vector<ObjectDraw> visible = Lesson93Visible();
    CHECK(visible.size() == 32u);
    const CommandTally cpu = Tally(RecordCpuDriven(SortForState(visible), 4u));
    CHECK(cpu.commands == 70u && cpu.commands == 3u * 2u + 32u * 2u);
    CHECK(cpu.pipelineBinds == 3u && cpu.descriptorBinds == 3u && cpu.pushConstantBytes == 128u && cpu.draws == 32u);
    const CommandTally gpu = Tally(RecordGpuDriven(3u, 1u));
    CHECK(gpu.commands == 12u && gpu.commands == 3u + 3u * 3u);
    CHECK(gpu.pipelineBinds == 4u && gpu.descriptorBinds == 4u && gpu.dispatches == 1u && gpu.indirectDraws == 3u);
    // Step 3: unsorted, 29 binds of each; Step 4: 3200 visible, sorted, 6 + 2 x 3200
    const CommandTally unsorted = Tally(RecordCpuDriven(visible, 4u));
    CHECK(unsorted.pipelineBinds == 29u && unsorted.descriptorBinds == 29u && unsorted.commands == 122u);
    CHECK(6u + 2u * 3200u == 6406u && 32u - 29u == 3u);
    // Step 3: neighbours of one material, in the order culling found them: 3 of the 31 pairs (28 differ)
    size_t samePairs = 0u;
    for (size_t k = 1; k < visible.size(); ++k)
        if (visible[k].material == visible[k - 1].material) ++samePairs;
    CHECK(visible.size() - 1u == 31u && samePairs == 3u);
}

// ---- Step 7

TRACE(step7)
{
    std::vector<RecordedCmd> cmds = {{CmdOp::BindPipeline, 1u}, {CmdOp::PushConstants, 16u},
                                     {CmdOp::PushConstants, 48u}, {CmdOp::Draw, 1u}, {CmdOp::Dispatch, 1u}};
    CommandTally t = Tally(cmds);   // t.commands 5: one for each command
                                    // t.pipelineBinds 1, t.pushConstantBytes 64 (16 + 48), t.draws 1, t.dispatches 1
                                    // t.descriptorBinds 0, t.indirectDraws 0
    CHECK(t.commands == 5u);
    CHECK(t.pipelineBinds == 1u && t.pushConstantBytes == 64u && t.draws == 1u && t.dispatches == 1u);
    CHECK(t.descriptorBinds == 0u && t.indirectDraws == 0u);
    WRONG("push_calls", t.pushConstantBytes == 2u);
}

// Step 7: the further cases and By hand.
TRACE(byhand_step7)
{
    const std::vector<RecordedCmd> indirect{{CmdOp::DrawIndirect, 2u}, {CmdOp::DrawIndirect, 2u}, {CmdOp::DrawIndirect, 2u}};
    const CommandTally i = Tally(indirect);
    CHECK(i.indirectDraws == 3u && i.commands == 3u && i.draws == 0u);
    WRONG("indirect_by_draws", i.indirectDraws == 6u);
    WRONG("no_indirect_case", i.indirectDraws == 0u && i.commands == 3u);
    const CommandTally none = Tally({});
    CHECK(none.commands == 0u && none.pipelineBinds == 0u && none.descriptorBinds == 0u && none.pushConstantBytes == 0u &&
          none.draws == 0u && none.dispatches == 0u && none.indirectDraws == 0u);
    // By hand: Step 2's CPU-driven recording, written out: per material a pipeline and a set, then a push of 4 bytes and
    // a draw for each of its objects (10, 11 and 11 visible, counted from Lesson 93's visible set)
    std::vector<RecordedCmd> step2;
    uint32_t counts[3] = {0u, 0u, 0u};
    for (const ObjectDraw& d : Lesson93Visible())
        ++counts[d.material];
    CHECK(counts[0] == 10u && counts[1] == 11u && counts[2] == 11u);
    for (uint32_t m = 0; m < 3u; ++m)
    {
        step2.push_back({CmdOp::BindPipeline, m});
        step2.push_back({CmdOp::BindDescriptors, m});
        for (uint32_t k = 0; k < counts[m]; ++k)
        {
            step2.push_back({CmdOp::PushConstants, 4u});
            step2.push_back({CmdOp::Draw, 1u});
        }
    }
    const CommandTally s = Tally(step2);
    CHECK(s.commands == 70u && s.pipelineBinds == 3u && s.descriptorBinds == 3u && s.pushConstantBytes == 128u &&
          s.draws == 32u && s.dispatches == 0u && s.indirectDraws == 0u);
}

// ---- Step 8

TRACE(step8)
{
    std::vector<ObjectDraw> v = {{10u, 4u, 2u}, {11u, 4u, 3u}, {12u, 7u, 2u}};   // object, material, mesh
    std::vector<RecordedCmd> c = RecordCpuDriven(v, 16u);
        // c: BindPipeline 4, BindDescriptors 4, PushConstants 16, Draw 1,   object 10: material 4 bound
        //    PushConstants 16, Draw 1,                                       object 11: material 4 is bound already
        //    BindPipeline 7, BindDescriptors 7, PushConstants 16, Draw 1    object 12: material 7 bound
    CHECK(Same(c, {{CmdOp::BindPipeline, 4u}, {CmdOp::BindDescriptors, 4u}, {CmdOp::PushConstants, 16u}, {CmdOp::Draw, 1u},
                   {CmdOp::PushConstants, 16u}, {CmdOp::Draw, 1u}, {CmdOp::BindPipeline, 7u}, {CmdOp::BindDescriptors, 7u},
                   {CmdOp::PushConstants, 16u}, {CmdOp::Draw, 1u}}));
}

TRACE(step8_sort)
{
    std::vector<ObjectDraw> four = {{7u, 1u, 0u}, {3u, 0u, 0u}, {9u, 1u, 0u}, {2u, 1u, 0u}};
    std::vector<ObjectDraw> s = SortForState(four);   // s: objects 3, 7, 9, 2: material 0's, then material 1's in the
                                                      //    order given; four is unchanged
    CHECK(Objects(s) == (std::vector<uint32_t>{3u, 7u, 9u, 2u}));
    CHECK(Objects(four) == (std::vector<uint32_t>{7u, 3u, 9u, 2u}));
}

// Step 8: the further cases and By hand.
TRACE(byhand_step8)
{
    // two objects of material 5: one bind of each kind
    const CommandTally five = Tally(RecordCpuDriven({{0u, 5u, 0u}, {1u, 5u, 1u}}, 64u));
    CHECK(five.pipelineBinds == 1u && five.descriptorBinds == 1u);
    // a first object of material 0 binds
    const std::vector<RecordedCmd> zero = RecordCpuDriven({{0u, 0u, 0u}}, 4u);
    CHECK(zero.size() == 4u && Is(zero[0], CmdOp::BindPipeline, 0u) && Is(zero[1], CmdOp::BindDescriptors, 0u));
    // the tests' 12, unsorted and sorted
    CHECK(Tally(RecordCpuDriven(Twelve(), 64u)).pipelineBinds == 12u);
    const std::vector<ObjectDraw> sorted12 = SortForState(Twelve());
    CHECK(Tally(RecordCpuDriven(sorted12, 64u)).pipelineBinds == 3u);
    CHECK(Tally(RecordCpuDriven(sorted12, 64u)).draws == 12u);
    // By hand 1: a bound that starts at 0 with no flag: the sorted 12 bind twice, the first four objects (material 0) never
    CHECK(sorted12[0].material == 0u && sorted12[3].material == 0u && sorted12[4].material == 1u);
    WRONG("no_flag", Tally(RecordCpuDriven(sorted12, 64u)).pipelineBinds == 2u);
    WRONG("no_flag", RecordCpuDriven(sorted12, 64u)[0].op == CmdOp::PushConstants);
    // material, then mesh: objects 3, 1, 0, 2 and two binds
    const std::vector<ObjectDraw> mm = SortForState({{0u, 1u, 0u}, {1u, 0u, 1u}, {2u, 1u, 1u}, {3u, 0u, 0u}});
    CHECK(Objects(mm) == (std::vector<uint32_t>{3u, 1u, 0u, 2u}));
    CHECK(Tally(RecordCpuDriven(mm, 0u)).pipelineBinds == 2u);
    // By hand 3: mesh first: objects 3, 0, 1, 2, materials 0 1 0 1, four binds
    WRONG("mesh_first", Objects(mm) == (std::vector<uint32_t>{3u, 0u, 1u, 2u}));
    WRONG("mesh_first", Tally(RecordCpuDriven(mm, 0u)).pipelineBinds == 4u);
    // the 200: each material's objects in increasing number
    const std::vector<ObjectDraw> many = SortForState(TwoHundred());
    CHECK(many.size() == 200u && OutOfOrder(many) == 0u);
    // By hand 2: std::sort here keeps the four in order too, and not the 200
    const std::vector<ObjectDraw> four = SortForState({{7u, 1u, 0u}, {3u, 0u, 0u}, {9u, 1u, 0u}, {2u, 1u, 0u}});
    CHECK(Objects(four) == (std::vector<uint32_t>{3u, 7u, 9u, 2u}));
    WRONG("unstable", Objects(four) == (std::vector<uint32_t>{3u, 7u, 9u, 2u}));
    WRONG("unstable", OutOfOrder(many) > 0u);
}

// ---- Step 9

TRACE(step9)
{
    std::vector<RecordedCmd> c = RecordGpuDriven(3u, 1u);
        // c: BindPipeline UINT32_MAX, BindDescriptors UINT32_MAX, Dispatch 1,   the culling pass
        //    BindPipeline 0, BindDescriptors 0, DrawIndirect 1,                 material 0
        //    BindPipeline 1, BindDescriptors 1, DrawIndirect 1,                 material 1
        //    BindPipeline 2, BindDescriptors 2, DrawIndirect 1                  material 2
    CHECK(Same(c, {{CmdOp::BindPipeline, UINT32_MAX}, {CmdOp::BindDescriptors, UINT32_MAX}, {CmdOp::Dispatch, 1u},
                   {CmdOp::BindPipeline, 0u}, {CmdOp::BindDescriptors, 0u}, {CmdOp::DrawIndirect, 1u},
                   {CmdOp::BindPipeline, 1u}, {CmdOp::BindDescriptors, 1u}, {CmdOp::DrawIndirect, 1u},
                   {CmdOp::BindPipeline, 2u}, {CmdOp::BindDescriptors, 2u}, {CmdOp::DrawIndirect, 1u}}));
    WRONG("culling_arg_0", Is(c[0], CmdOp::BindPipeline, 0u) && Is(c[1], CmdOp::BindDescriptors, 0u));
    CommandTally t = Tally(c);   // t.commands 12: Step 2's GPU-driven count
    CHECK(t.commands == 12u);
}

// Step 9: the further cases and By hand.
TRACE(byhand_step9)
{
    const std::vector<RecordedCmd> two = RecordGpuDriven(3u, 2u);
    CHECK(two.size() == 12u);
    for (const RecordedCmd& c : two)
        if (c.op == CmdOp::DrawIndirect) CHECK(c.arg == 2u);
    const CommandTally t = Tally(two);
    CHECK(t.pipelineBinds == 4u && t.descriptorBinds == 4u && t.dispatches == 1u && t.indirectDraws == 3u && t.draws == 0u);
    const std::vector<RecordedCmd> none = RecordGpuDriven(0u, 1u);
    CHECK(none.size() == 3u && Is(none[2], CmdOp::Dispatch, 1u));
    // By hand: five materials, 3 + 3 x 5
    CHECK(RecordGpuDriven(5u, 1u).size() == 18u && RecordGpuDriven(5u, 7u).size() == 18u);
    // By hand: one indirect draw of one draw for each mesh
    WRONG("draws_per_mesh", two.size() == 15u && t.indirectDraws == 6u);
    // the tests' comparison: 30 and 2406 CPU-driven, sorted; 12 GPU-driven
    std::vector<ObjectDraw> big;
    for (uint32_t i = 0; i < 1200u; ++i) big.push_back({i, i % 3u, (i / 3u) % 2u});
    CHECK(Tally(RecordCpuDriven(SortForState(Twelve()), 64u)).commands == 30u);
    CHECK(Tally(RecordCpuDriven(SortForState(big), 64u)).commands == 2406u);
}
