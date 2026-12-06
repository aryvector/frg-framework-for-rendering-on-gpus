/**
 * @file    Test110CommandTally.cpp
 * @brief   Lesson 110. What a frame records, CPU-driven and GPU-driven, counted: the binds sorting saves, and the few
 *          commands that do not grow with the scene.
 */
#include "TestSupport.hpp"
#include <Profiling/CommandTally.hpp>

#include <algorithm>
#include <vector>

using namespace FRG::Profiling;

namespace
{
// 12 visible objects, 3 materials, 2 meshes, arriving in the order culling found them.
std::vector<ObjectDraw> Scene()
{
    std::vector<ObjectDraw> v;
    for (uint32_t i = 0; i < 12u; ++i) v.push_back({i, i % 3u, (i / 3u) % 2u});
    return v;
}
const char* OpName(CmdOp op)
{
    switch (op)
    {
        case CmdOp::BindPipeline: return "BindPipeline";
        case CmdOp::BindDescriptors: return "BindDescriptors";
        case CmdOp::PushConstants: return "PushConstants";
        case CmdOp::Draw: return "Draw";
        case CmdOp::Dispatch: return "Dispatch";
        case CmdOp::DrawIndirect: return "DrawIndirect";
    }
    return "?";
}
} // namespace

TEST_SUITE("L110") {

FRG_TEST("Every object is a draw on the CPU-driven path",
         "Twelve visible objects, twelve draws and twelve pushes of constants: the "
         "per-object cost that grows with the scene.",
         "One PushConstants and one Draw per object.")
{
    const CommandTally t = Tally(RecordCpuDriven(Scene(), 64u));
    CHECK(t.draws == 12u);
    CHECK(t.pushConstantBytes == 12u * 64u);
}

FRG_TEST("A bind is skipped when the same material is already bound",
         "Two objects in a row with material 5 need one pipeline bind, not two. "
         "Binding anyway is correct, and is the work skipping saves; sorting is what makes skipping pay.",
         "Remember what is bound; bind only on a change.")
{
    const std::vector<ObjectDraw> same{{0u, 5u, 0u}, {1u, 5u, 1u}};
    const CommandTally t = Tally(RecordCpuDriven(same, 64u));
    CHECK(t.pipelineBinds == 1u);
    CHECK(t.descriptorBinds == 1u);
}

FRG_TEST("Each object records its material's binds, then its push, then a draw of one instance",
         "Three objects, of materials 4, 4 and 7: material 4's pipeline and set, a push and a draw of one instance, a "
         "push and a draw, then material 7's pipeline and set, a push and a draw. Binding the object's mesh or number "
         "instead of its material, drawing 0 instances, or drawing before the push counts the same and records "
         "something else.",
         "BindPipeline and BindDescriptors with the material, then PushConstants of pushBytes, then Draw with 1.")
{
    const std::vector<ObjectDraw> v{{10u, 4u, 2u}, {11u, 4u, 3u}, {12u, 7u, 2u}};
    const std::vector<RecordedCmd> c = RecordCpuDriven(v, 16u);
    const std::vector<RecordedCmd> want{{CmdOp::BindPipeline, 4u}, {CmdOp::BindDescriptors, 4u}, {CmdOp::PushConstants, 16u},
                                        {CmdOp::Draw, 1u},         {CmdOp::PushConstants, 16u},  {CmdOp::Draw, 1u},
                                        {CmdOp::BindPipeline, 7u}, {CmdOp::BindDescriptors, 7u}, {CmdOp::PushConstants, 16u},
                                        {CmdOp::Draw, 1u}};
    REQUIRE(c.size() == want.size());
    for (size_t k = 0; k < want.size(); ++k)
        CHECK_MESSAGE((c[k].op == want[k].op && c[k].arg == want[k].arg),
                      "command " << k << ": " << OpName(c[k].op) << " " << c[k].arg << ", wanted " << OpName(want[k].op) << " "
                                 << want[k].arg);
}

FRG_TEST("Unsorted, materials alternate and every object rebinds",
         "Culling finds objects in scene order, and here the material changes on "
         "every one: twelve pipeline binds for three materials.",
         "Nothing to do but count: this is the cost sorting removes.")
{
    CHECK(Tally(RecordCpuDriven(Scene(), 64u)).pipelineBinds == 12u);
}

FRG_TEST("Sorted by material, each material binds once",
         "Grouped, the same twelve objects need three pipeline binds and three set "
         "binds; the draws and pushes are unchanged. Measured on Lesson 93's scene "
         "(Step 3): 29 binds of each unsorted, 3 sorted, and the same picture.",
         "SortForState groups by material, then mesh.")
{
    const CommandTally t = Tally(RecordCpuDriven(SortForState(Scene()), 64u));
    CHECK(t.pipelineBinds == 3u);
    CHECK(t.descriptorBinds == 3u);
    CHECK(t.draws == 12u);
}

FRG_TEST("Sorting keeps equal objects in their original order",
         "Two objects with the same material and mesh must stay in the order culling "
         "found them. When the visible set changes from frame to frame, an unstable sort "
         "may put such objects in another order, and anything that depends on draw "
         "order, blending or equal-depth ties, flickers.",
         "A stable sort, keyed by material then mesh.")
{
    const std::vector<ObjectDraw> v{{7u, 1u, 0u}, {3u, 0u, 0u}, {9u, 1u, 0u}, {2u, 1u, 0u}};
    const auto s = SortForState(v);
    REQUIRE(s.size() == 4u);
    CHECK(s[0].object == 3u);
    CHECK(s[1].object == 7u);
    CHECK(s[2].object == 9u);
    CHECK(s[3].object == 2u);
    // And a frame's worth: 200 objects of two materials, found in an order no sort keeps by accident.
    std::vector<ObjectDraw> many;
    for (uint32_t i = 0; i < 200u; ++i) many.push_back({i, (i * 7u) % 2u, 0u});
    const auto sorted = SortForState(many);
    for (size_t k = 1; k < sorted.size(); ++k)
        if (sorted[k].material == sorted[k - 1].material) CHECK(sorted[k - 1].object < sorted[k].object);
}

FRG_TEST("Material comes before mesh in the sort",
         "A change of material records two binds; a change of mesh within a material "
         "records none. Sorted mesh-first, materials interleave again and the binds "
         "come back.",
         "Compare material first; mesh only breaks ties.")
{
    const std::vector<ObjectDraw> v{{0u, 1u, 0u}, {1u, 0u, 1u}, {2u, 1u, 1u}, {3u, 0u, 0u}};
    const auto s = SortForState(v);
    REQUIRE(s.size() == 4u);
    CHECK(Tally(RecordCpuDriven(s, 0u)).pipelineBinds == 2u);
    CHECK(s[0].material == 0u);
    CHECK(s[0].mesh == 0u);
}

FRG_TEST("The GPU-driven path records the same few commands for any number of objects",
         "The culling pass's pipeline and set and its dispatch, then for each material a bind, a set and an indirect "
         "draw. Twelve objects or twelve thousand, the CPU records the same thing.",
         "RecordGpuDriven depends only on the material and mesh counts.")
{
    const CommandTally t = Tally(RecordGpuDriven(3u, 2u));
    CHECK(t.dispatches == 1u);
    CHECK(t.indirectDraws == 3u);
    CHECK(t.pipelineBinds == 4u);         // the culling pipeline, then one for each material
    CHECK(t.descriptorBinds == 4u);       // the culling pass's set, then each material's
    CHECK(t.draws == 0u);
}

FRG_TEST("The culling pass binds its own pipeline and set before it dispatches",
         "The dispatch writes the commands through its set: with no pipeline bound, or without the set its shader uses, "
         "it breaks a rule of the specification (VUID-vkCmdDispatch-None-08606, VUID-vkCmdDispatch-None-08600). "
         "Lesson 110, Step 2 counted a real recording: 12 commands for three materials.",
         "BindPipeline and BindDescriptors with arg UINT32_MAX, then Dispatch; then each material's three commands.")
{
    const std::vector<RecordedCmd> c = RecordGpuDriven(3u, 1u);
    REQUIRE(c.size() == 12u);
    CHECK((c[0].op == CmdOp::BindPipeline && c[0].arg == UINT32_MAX));
    CHECK((c[1].op == CmdOp::BindDescriptors && c[1].arg == UINT32_MAX));
    CHECK((c[2].op == CmdOp::Dispatch && c[2].arg == 1u));
    for (uint32_t m = 0; m < 3u; ++m)
    {
        CHECK((c[3u + 3u * m].op == CmdOp::BindPipeline && c[3u + 3u * m].arg == m));
        CHECK((c[4u + 3u * m].op == CmdOp::BindDescriptors && c[4u + 3u * m].arg == m));
        CHECK((c[5u + 3u * m].op == CmdOp::DrawIndirect && c[5u + 3u * m].arg == 1u));
    }
}

FRG_TEST("The lesson's scene: 70 commands CPU-driven, 12 GPU-driven",
         "Lesson 93's scene, 32 visible objects of three materials, sorted; 4 bytes pushed for each. A real recording of "
         "it, counted command by command (Lesson 110, Step 2): 70 commands one way, 12 the other.",
         "The model counts what a recording makes; nothing new to write.")
{
    std::vector<ObjectDraw> visible;
    for (uint32_t i = 0; i < 64u; ++i)
    {
        const float x = -0.875f + 0.25f * float(i % 8u), y = -0.875f + 0.25f * float(i / 8u);
        const float nx = std::min(std::max(x, -0.5f), 0.5f), ny = std::min(std::max(y, -0.5f), 0.5f);
        if ((x - nx) * (x - nx) + (y - ny) * (y - ny) <= 0.15f * 0.15f) visible.push_back({i, i % 3u, i % 3u});
    }
    REQUIRE(visible.size() == 32u);
    const CommandTally cpu = Tally(RecordCpuDriven(SortForState(visible), 4u));
    CHECK(cpu.commands == 70u);
    CHECK(cpu.pipelineBinds == 3u);
    CHECK(cpu.pushConstantBytes == 128u);
    CHECK(Tally(RecordCpuDriven(visible, 4u)).pipelineBinds == 29u);   // unsorted, in the order culling found them
    CHECK(Tally(RecordGpuDriven(3u, 1u)).commands == 12u);
}

FRG_TEST("Each indirect draw says how many draws it makes",
         "An indirect call holds as many draws as the GPU will make from it, one for each mesh its material draws. "
         "The tally counts the call once; the arg says what the GPU makes of it.",
         "DrawIndirect's arg is the mesh count.")
{
    for (const auto& c : RecordGpuDriven(3u, 2u))
        if (c.op == CmdOp::DrawIndirect) CHECK(c.arg == 2u);
}

FRG_TEST("The tally counts every command",
         "commands is the total the lesson compares: every bind, push, draw and dispatch.",
         "Increment commands for each entry, and the kind's own counter.")
{
    const std::vector<RecordedCmd> c{{CmdOp::BindPipeline, 1u}, {CmdOp::PushConstants, 16u}, {CmdOp::PushConstants, 48u},
                                     {CmdOp::Draw, 1u}, {CmdOp::Dispatch, 1u}};
    const CommandTally t = Tally(c);
    CHECK(t.commands == 5u);
    CHECK(t.pushConstantBytes == 64u);
    CHECK(t.pipelineBinds == 1u);
}

FRG_TEST("The CPU-driven path grows with the scene; the GPU-driven path does not",
         "At 12 visible objects the CPU-driven frame, sorted, records 30 commands; at "
         "1,200 it records 2,406. The GPU-driven frame records 12 either way: the "
         "culling pass's bind, set and dispatch, then a bind, a set and an indirect "
         "draw for each material.",
         "Nothing new: this is the comparison the lesson measures.")
{
    std::vector<ObjectDraw> big;
    for (uint32_t i = 0; i < 1200u; ++i) big.push_back({i, i % 3u, (i / 3u) % 2u});
    CHECK(Tally(RecordCpuDriven(SortForState(Scene()), 64u)).commands == 30u);
    CHECK(Tally(RecordCpuDriven(SortForState(big), 64u)).commands == 2406u);
    CHECK(Tally(RecordGpuDriven(3u, 2u)).commands == 12u);
}

} // TEST_SUITE
