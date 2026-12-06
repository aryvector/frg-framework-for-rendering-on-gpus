/**
 * @file    Test93DrawGeneration.cpp
 * @brief   Lesson 93. One instanced draw per mesh, generated from the visible objects; such draws checked, and a GPU's
 *          compared with the reference.
 */
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include "Test93Spirv.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <GpuDriven/DrawGeneration.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;
using namespace FRG::GpuDriven;

TEST_SUITE("L93")
{

namespace
{
// Lesson 93's scene: a triangle, a quad and a diamond in one pool; 64 objects on an 8 x 8 grid, object i of mesh i % 3.
const std::vector<MeshRange> kMeshes = {{0u, 3u}, {3u, 6u}, {9u, 6u}};

std::vector<uint32_t> MeshOf()
{
    std::vector<uint32_t> m(64u);
    for (uint32_t i = 0; i < 64u; ++i) m[i] = i % 3u;
    return m;
}

// Lesson 85's test, as the lesson's shader makes it: the bounds, a circle of radius 0.15, touch the region -0.5 to 0.5.
std::vector<uint32_t> Visible()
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

bool Same(const VkDrawIndirectCommand& c, uint32_t vertexCount, uint32_t instanceCount, uint32_t firstVertex, uint32_t firstInstance)
{
    return c.vertexCount == vertexCount && c.instanceCount == instanceCount && c.firstVertex == firstVertex && c.firstInstance == firstInstance;
}

using Lines = std::vector<std::string>;
} // namespace

FRG_TEST("One mesh: one command, every visible object an instance, in the order given",
         "Objects 0, 3 and 6 all of the triangle: one instanced draw of three, its range the whole list.",
         "Count, prefix sum, place: instanceCount the count, firstInstance 0, the objects in the order given.")
{
    const GeneratedDraws d = GenerateInstancedDraws({6u, 0u, 3u}, MeshOf(), kMeshes, EmptyMeshes::Compact);
    REQUIRE(d.commands.size() == 1u);
    CHECK(Same(d.commands[0], 3u, 3u, 0u, 0u));
    CHECK(d.instances == std::vector<uint32_t>({6u, 0u, 3u}));
}

FRG_TEST("The scene's firstInstance is the counts before each mesh's: 0, 10, 21",
         "Lesson 93, Step 2: 10 triangles, 11 quads and 11 diamonds visible, and the GPU's commands started their ranges "
         "at 0, 10 and 21. The counts up to and with each mesh's would start them at 10, 21 and 32.",
         "first[m] is the running total before mesh m's count is added to it.")
{
    const GeneratedDraws d = GenerateInstancedDraws(Visible(), MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    REQUIRE(d.commands.size() == 3u);
    CHECK(Same(d.commands[0], 3u, 10u, 0u, 0u));
    CHECK(Same(d.commands[1], 6u, 11u, 3u, 10u));
    CHECK(Same(d.commands[2], 6u, 11u, 9u, 21u));
    CHECK(d.instances.size() == 32u);
}

FRG_TEST("Each object is placed in its own mesh's range, in the order given",
         "Lesson 93, Step 2: the GPU's list held, range by range, exactly these objects in this order, the order its "
         "atomics placed them in on the course's GPU.",
         "A cursor per mesh starting at its firstInstance; each object into its mesh's cursor, which then moves on.")
{
    const GeneratedDraws d = GenerateInstancedDraws(Visible(), MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    CHECK(d.instances == std::vector<uint32_t>({12u, 18u, 21u, 27u, 30u, 33u, 36u, 42u, 45u, 51u,
                                                10u, 13u, 19u, 22u, 25u, 28u, 34u, 37u, 43u, 46u, 52u,
                                                11u, 17u, 20u, 26u, 29u, 35u, 38u, 41u, 44u, 50u, 53u}));
}

FRG_TEST("KeepSlot keeps an empty mesh's command; Compact leaves it out, and the others are unchanged",
         "Objects 0, 2 and 3 are triangles and a diamond; no quad. KeepSlot: three commands, the quad's with instanceCount "
         "0 at firstInstance 2. Compact: two commands, the same two ranges.",
         "With Compact, skip the command of a mesh whose count is 0; the prefix sum is the same either way.")
{
    const GeneratedDraws keep = GenerateInstancedDraws({0u, 2u, 3u}, MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    REQUIRE(keep.commands.size() == 3u);
    CHECK(Same(keep.commands[0], 3u, 2u, 0u, 0u));
    CHECK(Same(keep.commands[1], 6u, 0u, 3u, 2u));
    CHECK(Same(keep.commands[2], 6u, 1u, 9u, 2u));
    const GeneratedDraws compact = GenerateInstancedDraws({0u, 2u, 3u}, MeshOf(), kMeshes, EmptyMeshes::Compact);
    REQUIRE(compact.commands.size() == 2u);
    CHECK(Same(compact.commands[0], 3u, 2u, 0u, 0u));
    CHECK(Same(compact.commands[1], 6u, 1u, 9u, 2u));
    CHECK(keep.instances == std::vector<uint32_t>({0u, 3u, 2u}));
    CHECK(compact.instances == keep.instances);
}

FRG_TEST("Nothing visible: a command of 0 per mesh, or none, and an empty list",
         "A frame with everything culled still draws: KeepSlot's three commands each draw nothing; Compact has none.",
         "The counts all 0, so every firstInstance 0 and the list's length 0.")
{
    const GeneratedDraws keep = GenerateInstancedDraws({}, MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    REQUIRE(keep.commands.size() == 3u);
    for (const VkDrawIndirectCommand& c : keep.commands) CHECK((c.instanceCount == 0u && c.firstInstance == 0u));
    CHECK(keep.instances.empty());
    const GeneratedDraws compact = GenerateInstancedDraws({}, MeshOf(), kMeshes, EmptyMeshes::Compact);
    CHECK(compact.commands.empty());
    CHECK(compact.instances.empty());
}

FRG_TEST("A visible object with no mesh: nothing generated",
         "Object 70 of 64, or an object whose mesh is 3 of 3: counting it would index past the counts.",
         "Check every visible object before counting any; one without a mesh: return an empty GeneratedDraws.")
{
    CHECK(GenerateInstancedDraws({0u, 70u}, MeshOf(), kMeshes, EmptyMeshes::KeepSlot).commands.empty());
    std::vector<uint32_t> meshOf = MeshOf();
    meshOf[5] = 3u;
    const GeneratedDraws d = GenerateInstancedDraws({0u, 5u}, meshOf, kMeshes, EmptyMeshes::KeepSlot);
    CHECK(d.commands.empty());
    CHECK(d.instances.empty());
}

FRG_TEST("The reference's draws validate cleanly, kept or compacted",
         "The rules hold for any scene: the ranges tile the list, each holds its mesh's objects, each visible object once.",
         "Nothing reported for a correct generation.")
{
    const std::vector<uint32_t> vis = Visible();
    for (const EmptyMeshes mode : {EmptyMeshes::KeepSlot, EmptyMeshes::Compact})
        CHECK(ValidateGeneratedDraws(GenerateInstancedDraws(vis, MeshOf(), kMeshes, mode), vis, MeshOf(), kMeshes).empty());
    CHECK(ValidateGeneratedDraws(GenerateInstancedDraws({0u, 2u, 3u}, MeshOf(), kMeshes, EmptyMeshes::KeepSlot), {0u, 2u, 3u},
                                 MeshOf(), kMeshes)
              .empty());
}

FRG_TEST("The inclusive sum's draws: a range past the list, slots in no range, objects not drawn",
         "Lesson 93, Step 3's commands, started at 10, 21 and 32, on the reference's own list of the 32 visible: each "
         "range holds the next mesh's objects, the diamonds' runs past the end, and the slots before 10 and at 20 are "
         "no command's.",
         "Each range against the list's length; the slots no range holds, in runs; the list against the visible objects.")
{
    const std::vector<uint32_t> vis = Visible();
    GeneratedDraws d = GenerateInstancedDraws(vis, MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    for (VkDrawIndirectCommand& c : d.commands) c.firstInstance += c.instanceCount;   // 10, 21, 32
    CHECK(ValidateGeneratedDraws(d, vis, MeshOf(), kMeshes) ==
          Lines({"instance 10: object 10 is mesh 1's, in command 0's range",
                 "instance 11: object 13 is mesh 1's, in command 0's range",
                 "instance 12: object 19 is mesh 1's, in command 0's range",
                 "instance 13: object 22 is mesh 1's, in command 0's range",
                 "instance 14: object 25 is mesh 1's, in command 0's range",
                 "instance 15: object 28 is mesh 1's, in command 0's range",
                 "instance 16: object 34 is mesh 1's, in command 0's range",
                 "instance 17: object 37 is mesh 1's, in command 0's range",
                 "instance 18: object 43 is mesh 1's, in command 0's range",
                 "instance 19: object 46 is mesh 1's, in command 0's range",
                 "instance 21: object 11 is mesh 2's, in command 1's range",
                 "instance 22: object 17 is mesh 2's, in command 1's range",
                 "instance 23: object 20 is mesh 2's, in command 1's range",
                 "instance 24: object 26 is mesh 2's, in command 1's range",
                 "instance 25: object 29 is mesh 2's, in command 1's range",
                 "instance 26: object 35 is mesh 2's, in command 1's range",
                 "instance 27: object 38 is mesh 2's, in command 1's range",
                 "instance 28: object 41 is mesh 2's, in command 1's range",
                 "instance 29: object 44 is mesh 2's, in command 1's range",
                 "instance 30: object 50 is mesh 2's, in command 1's range",
                 "instance 31: object 53 is mesh 2's, in command 1's range",
                 "command 2: instances 32 to 42, past the list's 32",
                 "instances 0 to 9: in no command's range",
                 "instance 20: in no command's range"}));
}

FRG_TEST("A vertex range that is no mesh's is reported, and its command read no further",
         "A command whose firstVertex is 8, not 9: the quad's last vertex and the diamond's first five, a shape that "
         "is no mesh's. And the quad's command with vertexCount 3: half the quad, as Lesson 83, Step 2 drew it, its "
         "firstVertex a mesh's. Which mesh's objects such a range should hold cannot be said, so it is not checked.",
         "Find the mesh with this firstVertex and this vertexCount, both; none: report, and go to the next command.")
{
    const std::vector<uint32_t> vis = {0u, 1u, 2u};
    GeneratedDraws d = GenerateInstancedDraws(vis, MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    REQUIRE(d.commands.size() == 3u);
    GeneratedDraws half = d;
    d.commands[2].firstVertex = 8u;
    CHECK(ValidateGeneratedDraws(d, vis, MeshOf(), kMeshes) ==
          Lines({"command 2: 6 vertices from 8 are no mesh's", "instance 2: in no command's range"}));
    half.commands[1].vertexCount = 3u;   // the quad's first vertex, three vertices: half the quad
    CHECK(ValidateGeneratedDraws(half, vis, MeshOf(), kMeshes) ==
          Lines({"command 1: 3 vertices from 3 are no mesh's", "instance 1: in no command's range"}));
}

FRG_TEST("Overlapping ranges, an object past the objects, and the list against the visible objects are reported",
         "Two commands reading one slot draw one object twice and another never, and however many read it, the slot's "
         "first owner is the one to name; an id past the objects reads past the per-object data; a list that lost one "
         "object and holds another twice draws the wrong scene.",
         "Each slot's owner, kept once set; each object's id against meshOfObject; by object, the list's count less the "
         "visible count.")
{
    const std::vector<uint32_t> vis = {0u, 1u, 3u, 4u};   // triangles 0 and 3, quads 1 and 4
    GeneratedDraws d = GenerateInstancedDraws(vis, MeshOf(), kMeshes, EmptyMeshes::Compact);
    REQUIRE(d.instances == std::vector<uint32_t>({0u, 3u, 1u, 4u}));
    GeneratedDraws overlap = d;
    overlap.commands[1].firstInstance = 1u;   // the quads read slots 1 and 2: slot 1 twice, slot 3 never
    CHECK(ValidateGeneratedDraws(overlap, vis, MeshOf(), kMeshes) ==
          Lines({"instance 1: in command 0's range and command 1's", "instance 1: object 3 is mesh 0's, in command 1's range",
                 "instance 3: in no command's range"}));
    GeneratedDraws past = d;
    past.instances[3] = 70u;
    CHECK(ValidateGeneratedDraws(past, vis, MeshOf(), kMeshes) ==
          Lines({"instance 3: object 70, past the 64 objects", "object 4: visible, not in the list", "object 70: in the list, not visible"}));
    GeneratedDraws twice = d;
    twice.instances[1] = 0u;   // object 0 twice, object 3 lost
    CHECK(ValidateGeneratedDraws(twice, vis, MeshOf(), kMeshes) ==
          Lines({"object 0: in the list 2 times", "object 3: visible, not in the list"}));
    const std::vector<uint32_t> one = {0u, 1u, 2u};   // one object of each mesh
    GeneratedDraws stacked = GenerateInstancedDraws(one, MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    REQUIRE(stacked.commands.size() == 3u);
    stacked.commands[1].firstInstance = stacked.commands[2].firstInstance = 0u;   // all three commands read slot 0
    CHECK(ValidateGeneratedDraws(stacked, one, MeshOf(), kMeshes) ==
          Lines({"instance 0: in command 0's range and command 1's", "instance 0: object 0 is mesh 0's, in command 1's range",
                 "instance 0: in command 0's range and command 2's", "instance 0: object 0 is mesh 0's, in command 2's range",
                 "instances 1 to 2: in no command's range"}));
}

FRG_TEST("The same draws with each range in another order: no difference",
         "Lesson 93, Step 2: the GPU places objects with atomics, in an order Vulkan does not promise. A comparison that "
         "fails on a correct GPU teaches its readers to ignore it.",
         "Each range's objects compared by count, not by place.")
{
    const GeneratedDraws expected = GenerateInstancedDraws(Visible(), MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    REQUIRE(expected.commands.size() == 3u);
    REQUIRE(expected.instances.size() == 32u);
    GeneratedDraws actual = expected;
    for (const VkDrawIndirectCommand& c : actual.commands)
        REQUIRE(uint64_t(c.firstInstance) + c.instanceCount <= actual.instances.size());
    for (const VkDrawIndirectCommand& c : actual.commands)
        std::reverse(actual.instances.begin() + c.firstInstance, actual.instances.begin() + c.firstInstance + c.instanceCount);
    REQUIRE(actual.instances != expected.instances);
    CHECK(CompareGeneratedDraws(expected, actual).empty());
    actual.instances.resize(64u, ~0u);   // the GPU's buffer has room past the ranges: that room is not compared
    CHECK(CompareGeneratedDraws(expected, actual).empty());
}

FRG_TEST("Commands that differ are reported field by field, and so is their number",
         "Lesson 93, Step 3: the inclusive sum's commands differ from the reference's in firstInstance only, each by its "
         "own count, and its list holds each mesh's objects at the shifted slots, as the GPU's did. A GPU that wrote two "
         "commands of three is reported first, then the two it has.",
         "The numbers of commands; for each command both have, each of the four fields; a differing command's range skipped.")
{
    const GeneratedDraws expected = GenerateInstancedDraws(Visible(), MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    REQUIRE(expected.commands.size() == 3u);
    REQUIRE(expected.instances.size() == 32u);
    GeneratedDraws actual = expected;
    actual.instances.assign(64u, ~0u);   // the GPU's list of 64, as the inclusive sum filled it: slots 10 to 42
    for (VkDrawIndirectCommand& c : actual.commands)
    {
        const VkDrawIndirectCommand& e = c;
        std::copy(expected.instances.begin() + e.firstInstance, expected.instances.begin() + e.firstInstance + e.instanceCount,
                  actual.instances.begin() + e.firstInstance + e.instanceCount);
        c.firstInstance += c.instanceCount;   // 10, 21, 32
    }
    CHECK(CompareGeneratedDraws(expected, actual) ==
          Lines({"command 0: firstInstance 10, the reference 0", "command 1: firstInstance 21, the reference 10",
                 "command 2: firstInstance 32, the reference 21"}));
    GeneratedDraws fewer = expected;
    fewer.commands.pop_back();
    fewer.commands[1].vertexCount = 3u;
    CHECK(CompareGeneratedDraws(expected, fewer) == Lines({"the GPU wrote 2 commands, the reference 3", "command 1: vertexCount 3, the reference 6"}));
}

FRG_TEST("An object in another mesh's range is reported in both ranges, and once for each time it is out of place",
         "Swapping object 12, a triangle, with object 10, a quad, keeps every count and every command: compared as one set "
         "for the whole list, nothing would differ, and the triangle would be drawn as a quad. And a range holding one "
         "object three times draws it twice too often: two lines, not one.",
         "The objects compared range by range: each object, once for each time the GPU's range holds it more often or "
         "less often than the reference's.")
{
    const GeneratedDraws expected = GenerateInstancedDraws(Visible(), MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    REQUIRE(expected.commands.size() == 3u);
    REQUIRE(expected.instances.size() == 32u);
    GeneratedDraws actual = expected;
    std::swap(actual.instances[0], actual.instances[10]);   // object 12 into the quads' range, object 10 into the triangles'
    CHECK(CompareGeneratedDraws(expected, actual) ==
          Lines({"command 0: object 10 in the GPU's range, not the reference's", "command 0: object 12 in the reference's range, not the GPU's",
                 "command 1: object 10 in the reference's range, not the GPU's", "command 1: object 12 in the GPU's range, not the reference's"}));
    GeneratedDraws thrice = expected;
    thrice.instances[1] = thrice.instances[2] = thrice.instances[0];   // object 12 three times; objects 18 and 21 lost
    CHECK(CompareGeneratedDraws(expected, thrice) ==
          Lines({"command 0: object 12 in the GPU's range, not the reference's", "command 0: object 12 in the GPU's range, not the reference's",
                 "command 0: object 18 in the reference's range, not the GPU's", "command 0: object 21 in the reference's range, not the GPU's"}));
}

FRG_TEST("A range past either list is reported, not read",
         "Commands that agree can still point past a list that is too short: a GPU list read back at the wrong length, "
         "or a reference made from other inputs. Reading past it would read memory that is not the list.",
         "The range's end against both lists' lengths before any object is read.")
{
    const GeneratedDraws expected = GenerateInstancedDraws(Visible(), MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
    REQUIRE(expected.instances.size() == 32u);
    GeneratedDraws actual = expected;
    actual.instances = std::vector<uint32_t>(expected.instances.begin(), expected.instances.begin() + 30);   // 30 exactly
    CHECK(CompareGeneratedDraws(expected, actual) == Lines({"command 2: instances 21 to 31, past the GPU's list of 30"}));
    CHECK(CompareGeneratedDraws(actual, expected) == Lines({"command 2: instances 21 to 31, past the reference's list of 30"}));
}

FRG_TEST("On the GPU: the generator's draws agree with the reference; the inclusive sum's differ in every firstInstance",
         "Lesson 93's shader, run on the GPU: its commands and its list, read back, compared with GenerateInstancedDraws "
         "of the same visible objects. The same shader with the inclusive sum drew the same picture (Step 3); the "
         "comparison sees what the picture cannot.",
         "Read back the three commands and the 64 slots of the list; KeepSlot, since the shader writes a command per mesh.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        const GeneratedDraws expected = GenerateInstancedDraws(Visible(), MeshOf(), kMeshes, EmptyMeshes::KeepSlot);
        auto kit = FRG::Test::MakeKit();
        Device& device = kit->gpu.device;
        auto layout = DescriptorSetLayoutBuilder()
                          .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(2u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .Build(device);
        REQUIRE(layout);
        for (const bool inclusive : {false, true})
        {
            Buffer commands = FRG::Test::MakeBuffer(*kit, 3u * 16u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
            Buffer count = FRG::Test::MakeBuffer(*kit, 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
            Buffer list = FRG::Test::MakeBuffer(*kit, 64u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
            std::memset(list.MappedData(), 0xFF, 64u * 4u);
            auto sets = DescriptorAllocatorBuilder().SetSetsPerPool(1u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3u).Build(device);
            REQUIRE(sets);
            auto set = sets->Allocate(*layout);
            REQUIRE(set);
            DescriptorWriter()
                .WriteBuffer(0u, commands.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
                .WriteBuffer(1u, count.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
                .WriteBuffer(2u, list.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
                .Update(device, *set);
            {
                const FRG::Test::RawCompute generate(device.Handle(), inclusive ? std::span<const uint32_t>(test93::k_inclusive_comp)
                                                                           : std::span<const uint32_t>(test93::k_generate_comp),
                                                layout->Handle());
                generate.Dispatch(*kit, *set, 1u);
            }
            GeneratedDraws actual;
            actual.commands.resize(3u);
            std::memcpy(actual.commands.data(), commands.MappedData(), 3u * 16u);
            actual.instances = FRG::Test::Words(list, 64u);
            CHECK(FRG::Test::Words(count, 1u)[0] == 3u);
            const Lines differences = CompareGeneratedDraws(expected, actual);
            if (!inclusive)
                CHECK_MESSAGE(differences.empty(), (differences.empty() ? std::string() : differences[0]));
            else
                CHECK(differences == Lines({"command 0: firstInstance 10, the reference 0", "command 1: firstInstance 21, the reference 10",
                                            "command 2: firstInstance 32, the reference 21"}));
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
