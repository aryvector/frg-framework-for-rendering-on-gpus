// Lesson 93's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 93 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/GpuDriven/DrawGeneration.cpp), which is linked first, so the
// answer's definitions are what runs. No GPU: the three functions are the CPU's.
// The page's small scene (Steps 1, 8, 9, 10): seven objects, object i of mesh i % 3, objects 6, 1, 0 and 4 visible.
// The tables' rows use the tests' scene (frg/tests/Test93DrawGeneration.cpp): 64 objects, Lesson 85's culling.
#include <GpuDriven/DrawGeneration.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

using namespace FRG::GpuDriven;

namespace
{
using Lines = std::vector<std::string>;

bool Same(const VkDrawIndirectCommand& c, uint32_t vertexCount, uint32_t instanceCount, uint32_t firstVertex, uint32_t firstInstance)
{
    return c.vertexCount == vertexCount && c.instanceCount == instanceCount && c.firstVertex == firstVertex && c.firstInstance == firstInstance;
}

const std::vector<MeshRange> kMeshes = {{0u, 3u}, {3u, 6u}, {9u, 6u}};
const std::vector<uint32_t> kSmallMeshOf = {0u, 1u, 2u, 0u, 1u, 2u, 0u};
const std::vector<uint32_t> kSmallVisible = {6u, 1u, 0u, 4u};

std::vector<uint32_t> MeshOf()   // the tests' 64 objects, object i of mesh i % 3
{
    std::vector<uint32_t> m(64u);
    for (uint32_t i = 0; i < 64u; ++i) m[i] = i % 3u;
    return m;
}

std::vector<uint32_t> Visible()   // the tests' culling: the circle of radius 0.15 touches -0.5 to 0.5
{
    std::vector<uint32_t> v;
    for (uint32_t i = 0; i < 64u; ++i)
    {
        const float x = -0.875f + 0.25f * float(i % 8u), y = -0.875f + 0.25f * float(i / 8u);
        const float nx = std::clamp(x, -0.5f, 0.5f), ny = std::clamp(y, -0.5f, 0.5f);
        if (std::sqrt((x - nx) * (x - nx) + (y - ny) * (y - ny)) <= 0.15f) v.push_back(i);
    }
    return v;
}
} // namespace

// Step 1's table: count, start, place for the small scene (arithmetic, then the answer agrees).
TRACE(byhand_step1)
{
    uint32_t count[3] = {}, start[3] = {};
    for (uint32_t o : kSmallVisible) ++count[kSmallMeshOf[o]];
    CHECK(count[0] == 2u && count[1] == 2u && count[2] == 0u);
    for (uint32_t m = 1; m < 3u; ++m) start[m] = start[m - 1] + count[m - 1];
    CHECK(start[0] == 0u && start[1] == 2u && start[2] == 4u);
    const GeneratedDraws d = GenerateInstancedDraws(kSmallVisible, kSmallMeshOf, kMeshes, EmptyMeshes::KeepSlot);
    CHECK(d.instances == std::vector<uint32_t>({6u, 0u, 1u, 4u}));
}

TRACE(step8)
{
    std::vector<MeshRange> meshes = {{0u, 3u}, {3u, 6u}, {9u, 6u}};   // triangle, quad, diamond: {firstVertex, vertexCount}
    std::vector<uint32_t> meshOf = {0u, 1u, 2u, 0u, 1u, 2u, 0u};      // object i is of mesh i % 3
    std::vector<uint32_t> visible = {6u, 1u, 0u, 4u};                 // the objects culling kept, in its order
    GeneratedDraws d = GenerateInstancedDraws(visible, meshOf, meshes, EmptyMeshes::KeepSlot);
    // d.commands: {3, 2, 0, 0}  {6, 2, 3, 2}  {6, 0, 9, 4}      each {vertexCount, instanceCount, firstVertex, firstInstance}
    // d.instances: 6 0 1 4
    CHECK(d.commands.size() == 3u && Same(d.commands[0], 3u, 2u, 0u, 0u) && Same(d.commands[1], 6u, 2u, 3u, 2u) &&
          Same(d.commands[2], 6u, 0u, 9u, 4u));
    CHECK(d.instances == std::vector<uint32_t>({6u, 0u, 1u, 4u}));
    WRONG("cursor_not_moved", d.instances == std::vector<uint32_t>({0u, 0u, 4u, 0u}));
    WRONG("order_of_visibility", d.instances == std::vector<uint32_t>({6u, 1u, 0u, 4u}));
    WRONG("compact_always", d.commands.size() == 2u);
    GeneratedDraws c = GenerateInstancedDraws(visible, meshOf, meshes, EmptyMeshes::Compact);
    // c.commands: {3, 2, 0, 0}  {6, 2, 3, 2}       c.instances: 6 0 1 4
    CHECK(c.commands.size() == 2u && Same(c.commands[0], 3u, 2u, 0u, 0u) && Same(c.commands[1], 6u, 2u, 3u, 2u));
    CHECK(c.instances == d.instances);
}

// Step 8's table of further cases, each a test's: the tests' scene.
TRACE(byhand_step8_table)
{
    const GeneratedDraws scene = GenerateInstancedDraws(Visible(), MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    CHECK(scene.commands.size() == 3u && Same(scene.commands[0], 3u, 10u, 0u, 0u) && Same(scene.commands[1], 6u, 11u, 3u, 10u) &&
          Same(scene.commands[2], 6u, 11u, 9u, 21u) && scene.instances.size() == 32u);
    const GeneratedDraws keep = GenerateInstancedDraws({0u, 2u, 3u}, MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    CHECK(keep.commands.size() == 3u && Same(keep.commands[1], 6u, 0u, 3u, 2u));
    CHECK(keep.instances == std::vector<uint32_t>({0u, 3u, 2u}));
    const GeneratedDraws compact = GenerateInstancedDraws({0u, 2u, 3u}, MeshOf(), kMeshes, EmptyMeshes::Compact);
    CHECK(compact.commands.size() == 2u && Same(compact.commands[0], 3u, 2u, 0u, 0u) && Same(compact.commands[1], 6u, 1u, 9u, 2u));
    CHECK(compact.instances == keep.instances);
    const GeneratedDraws none = GenerateInstancedDraws({}, MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    CHECK(none.commands.size() == 3u && none.instances.empty());
    for (const VkDrawIndirectCommand& c : none.commands) CHECK(c.instanceCount == 0u && c.firstInstance == 0u);
    const GeneratedDraws noneCompact = GenerateInstancedDraws({}, MeshOf(), kMeshes, EmptyMeshes::Compact);
    CHECK(noneCompact.commands.empty() && noneCompact.instances.empty());
    const GeneratedDraws past = GenerateInstancedDraws({0u, 70u}, MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    CHECK(past.commands.empty() && past.instances.empty());
    std::vector<uint32_t> meshOf = MeshOf();
    meshOf[5] = 3u;
    const GeneratedDraws noMesh = GenerateInstancedDraws({0u, 5u}, meshOf, kMeshes, EmptyMeshes::KeepSlot);
    CHECK(noMesh.commands.empty() && noMesh.instances.empty());
}

// Step 8's By hand: the inclusive sum, worked by hand for the small scene (counts 2, 2, 0).
TRACE(byhand_step8_inclusive)
{
    uint32_t count[3] = {2u, 2u, 0u}, start[3] = {}, total = 0u;
    for (uint32_t m = 0; m < 3u; ++m)
    {
        total += count[m];
        start[m] = total;
    }
    CHECK(start[0] == 2u && start[1] == 4u && start[2] == 4u && total == 4u);
    CHECK(start[1] + count[1] - 1u == 5u);   // the quads' cursor writes slots 4 and 5 of a list of 4
}

TRACE(step9)
{
    std::vector<MeshRange> meshes = {{0u, 3u}, {3u, 6u}, {9u, 6u}};                               //~
    std::vector<uint32_t> meshOf = {0u, 1u, 2u, 0u, 1u, 2u, 0u};                                  //~
    std::vector<uint32_t> visible = {6u, 1u, 0u, 4u};                                             //~
    GeneratedDraws d = GenerateInstancedDraws(visible, meshOf, meshes, EmptyMeshes::KeepSlot);   // Step 8's: list 6 0 1 4
    CHECK(ValidateGeneratedDraws(d, visible, meshOf, meshes).empty());
    d.commands[1].firstInstance = 1u;   // the quads' range: slots 1 and 2, where it was 2 and 3
    std::vector<std::string> lines = ValidateGeneratedDraws(d, visible, meshOf, meshes);
    // lines[0]: "instance 1: in command 0's range and command 1's"
    // lines[1]: "instance 1: object 0 is mesh 0's, in command 1's range"
    // lines[2]: "instance 3: in no command's range"
    CHECK(lines == Lines({"instance 1: in command 0's range and command 1's", "instance 1: object 0 is mesh 0's, in command 1's range",
                          "instance 3: in no command's range"}));
    WRONG("gaps_none", lines.size() == 2u);
}

// Step 9's table: each row a test's input, or zero.out's.
TRACE(byhand_step9_table)
{
    const std::vector<uint32_t> vis = Visible();
    CHECK(ValidateGeneratedDraws(GenerateInstancedDraws(vis, MeshOf(), kMeshes, EmptyMeshes::KeepSlot), vis, MeshOf(), kMeshes).empty());
    CHECK(ValidateGeneratedDraws(GenerateInstancedDraws(vis, MeshOf(), kMeshes, EmptyMeshes::Compact), vis, MeshOf(), kMeshes).empty());
    // the inclusive sum's commands on the reference's own list
    GeneratedDraws inc = GenerateInstancedDraws(vis, MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    for (VkDrawIndirectCommand& c : inc.commands) c.firstInstance += c.instanceCount;
    const Lines incLines = ValidateGeneratedDraws(inc, vis, MeshOf(), kMeshes);
    CHECK(incLines.size() == 24u);
    CHECK(incLines[0] == "instance 10: object 10 is mesh 1's, in command 0's range");
    CHECK(incLines[21] == "command 2: instances 32 to 42, past the list's 32");
    CHECK(incLines[22] == "instances 0 to 9: in no command's range" && incLines[23] == "instance 20: in no command's range");
    // a firstVertex that is no mesh's; half the quad
    const std::vector<uint32_t> three = {0u, 1u, 2u};
    GeneratedDraws moved = GenerateInstancedDraws(three, MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    GeneratedDraws half = moved;
    moved.commands[2].firstVertex = 8u;
    CHECK(ValidateGeneratedDraws(moved, three, MeshOf(), kMeshes) ==
          Lines({"command 2: 6 vertices from 8 are no mesh's", "instance 2: in no command's range"}));
    half.commands[1].vertexCount = 3u;
    const Lines halfLines = ValidateGeneratedDraws(half, three, MeshOf(), kMeshes);
    CHECK(halfLines == Lines({"command 1: 3 vertices from 3 are no mesh's", "instance 1: in no command's range"}));
    WRONG("firstvertex_only", halfLines.empty());
    // an object past the objects; an object twice
    const std::vector<uint32_t> four = {0u, 1u, 3u, 4u};
    const GeneratedDraws base = GenerateInstancedDraws(four, MeshOf(), kMeshes, EmptyMeshes::Compact);
    CHECK(base.instances == std::vector<uint32_t>({0u, 3u, 1u, 4u}));
    GeneratedDraws past = base;
    past.instances[3] = 70u;
    CHECK(ValidateGeneratedDraws(past, four, MeshOf(), kMeshes) ==
          Lines({"instance 3: object 70, past the 64 objects", "object 4: visible, not in the list", "object 70: in the list, not visible"}));
    GeneratedDraws twice = base;
    twice.instances[1] = 0u;
    CHECK(ValidateGeneratedDraws(twice, four, MeshOf(), kMeshes) ==
          Lines({"object 0: in the list 2 times", "object 3: visible, not in the list"}));
    // three commands on slot 0
    GeneratedDraws stacked = GenerateInstancedDraws(three, MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    stacked.commands[1].firstInstance = stacked.commands[2].firstInstance = 0u;
    const Lines stackedLines = ValidateGeneratedDraws(stacked, three, MeshOf(), kMeshes);
    CHECK(stackedLines == Lines({"instance 0: in command 0's range and command 1's", "instance 0: object 0 is mesh 0's, in command 1's range",
                                 "instance 0: in command 0's range and command 2's", "instance 0: object 0 is mesh 0's, in command 2's range",
                                 "instances 1 to 2: in no command's range"}));
    WRONG("owner_overwritten", stackedLines.size() == 5u && stackedLines[2] == "instance 0: in command 1's range and command 2's");
    // zero.out's two: one slot past, and 0 instances from slot 40, on three triangles
    const std::vector<MeshRange> m3 = kMeshes;
    const std::vector<uint32_t> meshOf7 = {0u, 1u, 2u, 0u, 1u, 2u, 0u}, tri = {6u, 0u, 3u};
    GeneratedDraws one = GenerateInstancedDraws(tri, meshOf7, m3, EmptyMeshes::KeepSlot);
    one.commands[2].instanceCount = 1u;
    one.commands[2].firstInstance = 3u;
    CHECK(ValidateGeneratedDraws(one, tri, meshOf7, m3) == Lines({"command 2: instance 3, past the list's 3"}));
    GeneratedDraws zero = GenerateInstancedDraws(tri, meshOf7, m3, EmptyMeshes::KeepSlot);
    zero.commands[2].instanceCount = 0u;
    zero.commands[2].firstInstance = 40u;
    CHECK(ValidateGeneratedDraws(zero, tri, meshOf7, m3) == Lines({"command 2: instances 40 to 39, past the list's 3"}));
}

// Step 9's By hand: an end added in 32 bits wraps (arithmetic).
TRACE(byhand_step9_32bits)
{
    const uint32_t first = 4294967295u, count = 2u;
    CHECK(uint32_t(first + count) == 1u);
    CHECK(uint64_t(first) + count == 4294967297u);
}

TRACE(step10)
{
    std::vector<MeshRange> meshes = {{0u, 3u}, {3u, 6u}, {9u, 6u}};                                         //~
    std::vector<uint32_t> meshOf = {0u, 1u, 2u, 0u, 1u, 2u, 0u};                                            //~
    std::vector<uint32_t> visible = {6u, 1u, 0u, 4u};                                                       //~
    GeneratedDraws expected = GenerateInstancedDraws(visible, meshOf, meshes, EmptyMeshes::KeepSlot);   // list 6 0 1 4
    GeneratedDraws actual = expected;                        // the GPU's, read back: the same, so far
    std::swap(actual.instances[0], actual.instances[1]);     // actual's list: 0 6 1 4, the triangles the other way round
    std::vector<std::string> none = CompareGeneratedDraws(expected, actual);   // none: empty
    CHECK(none.empty());
    std::swap(actual.instances[1], actual.instances[2]);     // actual's list: 0 1 6 4, a triangle and a quad swapped
    std::vector<std::string> lines = CompareGeneratedDraws(expected, actual);
    // lines: "command 0: object 1 in the GPU's range, not the reference's"
    //        "command 0: object 6 in the reference's range, not the GPU's"
    //        "command 1: object 1 in the reference's range, not the GPU's"
    //        "command 1: object 6 in the GPU's range, not the reference's"
    CHECK(lines == Lines({"command 0: object 1 in the GPU's range, not the reference's",
                          "command 0: object 6 in the reference's range, not the GPU's",
                          "command 1: object 1 in the reference's range, not the GPU's",
                          "command 1: object 6 in the GPU's range, not the reference's"}));
    CHECK(std::is_permutation(actual.instances.begin(), actual.instances.end(), expected.instances.begin()));
    CHECK(actual.instances != expected.instances);
}

// Step 10's table: each row a test's input.
TRACE(byhand_step10_table)
{
    const GeneratedDraws expected = GenerateInstancedDraws(Visible(), MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    GeneratedDraws fewer = expected;
    fewer.commands.pop_back();
    fewer.commands[1].vertexCount = 3u;
    CHECK(CompareGeneratedDraws(expected, fewer) == Lines({"the GPU wrote 2 commands, the reference 3", "command 1: vertexCount 3, the reference 6"}));
    // the inclusive sum's commands, the GPU's list of 64 as that shader filled it
    GeneratedDraws inc = expected;
    inc.instances.assign(64u, ~0u);
    for (VkDrawIndirectCommand& c : inc.commands)
    {
        std::copy(expected.instances.begin() + c.firstInstance, expected.instances.begin() + c.firstInstance + c.instanceCount,
                  inc.instances.begin() + c.firstInstance + c.instanceCount);
        c.firstInstance += c.instanceCount;
    }
    const Lines incLines = CompareGeneratedDraws(expected, inc);
    CHECK(incLines == Lines({"command 0: firstInstance 10, the reference 0", "command 1: firstInstance 21, the reference 10",
                             "command 2: firstInstance 32, the reference 21"}));
    WRONG("differing_range_read", incLines.size() > 3u);
    // a list cut to 30, either way
    GeneratedDraws cut = expected;
    cut.instances.resize(30u);
    CHECK(CompareGeneratedDraws(expected, cut) == Lines({"command 2: instances 21 to 31, past the GPU's list of 30"}));
    CHECK(CompareGeneratedDraws(cut, expected) == Lines({"command 2: instances 21 to 31, past the reference's list of 30"}));
    // both lists cut to 30: a line for each, the GPU's first
    CHECK(CompareGeneratedDraws(cut, cut) == Lines({"command 2: instances 21 to 31, past the GPU's list of 30",
                                                    "command 2: instances 21 to 31, past the reference's list of 30"}));
    // the GPU's list padded to 64: no line
    GeneratedDraws padded = expected;
    padded.instances.resize(64u, ~0u);
    CHECK(CompareGeneratedDraws(expected, padded).empty());
    // object 12 three times in the triangles' range
    GeneratedDraws thrice = expected;
    thrice.instances[1] = thrice.instances[2] = thrice.instances[0];
    const Lines thriceLines = CompareGeneratedDraws(expected, thrice);
    CHECK(thriceLines == Lines({"command 0: object 12 in the GPU's range, not the reference's",
                                "command 0: object 12 in the GPU's range, not the reference's",
                                "command 0: object 18 in the reference's range, not the GPU's",
                                "command 0: object 21 in the reference's range, not the GPU's"}));
    WRONG("once_per_object", thriceLines.size() == 3u);
}
