// Lesson 83's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 83 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Colour, Lesson 22's strips,
// Lesson 55's DispatchFor, Lesson 82's checks, CpuRandom and the shapes, FlippedViewport), and work the shaders'
// arithmetic as the answer's shaders and the READMEs give it (zoning.comp's KindOf, house.vert's pixel, census.vert's
// bars, city.vert's building). What the apps do with each mistake is measured by renders/appvariants.py, not here: the
// byhand_ traces check the arithmetic of the By-hand answers and the @question numbers.
#include <Commands/IndirectCommands.hpp>
#include <Common/Colour.hpp>
#include <Common/CpuRandom.hpp>
#include <Common/Shapes.hpp>
#include <Common/Vertices.hpp>
#include <Pipelines/Compute.hpp>
#include <Rasterizer/Clipping.hpp>
#include <Rasterizer/PrimitiveAssembly.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

using namespace FRG::Commands;
using namespace FRG::Common;
using namespace FRG::Pipelines;
using namespace FRG::Rasterizer;

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static long Stored(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// The line of renders/features.out (vulkaninfo on this machine's lavapipe, features.py) that starts with key.
static std::string FeaturesLine(const std::string& key)
{
    std::ifstream in(FRGP_REPO "/reference/lessons/83/renders/features.out");
    for (std::string line; std::getline(in, line);)
        if (line.rfind(key, 0) == 0) return line;
    return "";
}
// The sample counts a vulkaninfo line names, as flags.
static VkSampleCountFlags CountsIn(const std::string& line)
{
    VkSampleCountFlags flags = 0;
    for (uint32_t bit = 1; bit <= 64u; bit <<= 1)
        if (line.find("SAMPLE_COUNT_" + std::to_string(bit) + "_BIT") != std::string::npos) flags |= bit;
    return flags;
}

// The README's Hash and KindOf (Apps/83a/README.md, "The zoning pass"), the same lines in C++.
static uint32_t Hash(uint32_t x)
{
    uint32_t state = x * 747796405u + 2891336453u;
    uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}
static float Ring(uint32_t plot) { return std::max(std::fabs(float(plot % 12u) - 5.5f), std::fabs(float(plot / 12u) - 5.5f)); }
static float HashOf(uint32_t plot, uint32_t seed) { return float(Hash(seed * 4096u + plot) >> 8u) / 16777216.0f; }
static uint32_t KindOf(uint32_t plot, uint32_t seed)
{
    float ring = Ring(plot);
    float h = HashOf(plot, seed);
    if (ring < 1.0f) return 3u;
    if (ring < 2.5f) return h < 0.8f ? 2u : 3u;
    if (ring < 4.5f) return h < 0.6f ? 0u : (h < 0.8f ? 1u : 3u);
    return h < 0.3f ? 1u : (h < 0.45f ? 0u : 3u);
}
static std::array<uint32_t, 3> CountKinds(uint32_t from, uint32_t to)
{
    std::array<uint32_t, 3> c{};
    for (uint32_t p = from; p < to; ++p)
        if (KindOf(p, 83u) != 3u) c[KindOf(p, 83u)] += 1u;
    return c;
}

// App B's table as Skyline.cpp's MakeCity makes it for seed 83 (Apps/83b/README.md, "The table of buildings").
static std::vector<glm::vec4> City()
{
    std::vector<glm::vec4> place{{0.f, 0.f, 600.f, 0.f}};
    CpuRandom random(83u);
    for (uint32_t row = 0; row < 8u; ++row)
        for (uint32_t column = 0; column < 8u; ++column)
        {
            const float x = (float(column) - 3.5f) * 12.f, z = (float(row) - 3.5f) * 12.f;
            const float width = random.Range(6.f, 9.f);
            const float centre = std::exp(-(x * x + z * z) / 900.f);
            const float height = (8.f + 52.f * centre) * random.Range(0.6f, 1.2f);
            (void)random.Below(6u);
            place.push_back({x, z, width, height});
        }
    return place;
}

// =====================================================================================================================
// Step 8: the grass
TRACE(step8)
{
    Colour grass = Colour::FromHex(0x7BA05B);    // grass: r 0.482, g 0.627, b 0.357: each byte over 255
    CHECK(Near(grass.r, 0.482f, 0.0005f) && Near(grass.g, 0.627f, 0.0005f) && Near(grass.b, 0.357f, 0.0005f));
    VkClearValue clear = grass.AsClearValue();   // clear.color.float32: 0.482, 0.627, 0.357, 1: stored as 123, 160, 91
    CHECK(clear.color.float32[0] == grass.r && clear.color.float32[1] == grass.g && clear.color.float32[2] == grass.b);
    CHECK(clear.color.float32[3] == 1.0f);
    CHECK(Stored(clear.color.float32[0]) == 123 && Stored(clear.color.float32[1]) == 160 && Stored(clear.color.float32[2]) == 91);
}

// =====================================================================================================================
// Step 9: the cottage's first two strips
TRACE(step9)
{
    std::vector<uint32_t> indices = {0, 1, 2, 3, 0xFFFF, 4, 5, 6, 7, 8, 9};  // the shadow, a restart, the roof
    CHECK(indices.size() == 11u && indices[4] == RestartIndex(VK_INDEX_TYPE_UINT16));
    std::vector<IndexRun> runs = SplitAtRestart(indices, VK_INDEX_TYPE_UINT16);  // {0, 4} and {5, 6}: two strips
    CHECK(runs.size() == 2u && runs[0].first == 0u && runs[0].count == 4u && runs[1].first == 5u && runs[1].count == 6u);
    uint32_t roof = PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 6);  // 4: the roof's six vertices make 4 triangles
    CHECK(roof == 4u);
    std::optional<uint32_t> third = ProvokingVertexOf(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 6, 2);  // 2: triangle 2 takes vertex 2's
    CHECK(third.has_value() && *third == 2u);
}

// The table and the By-hand answers: the ridge provokes the south face; the tower's strip; the pool's sizes.
TRACE(byhand_step9)
{
    // The roof: triangles 0 and 1 (the north face) provoked by vertices 0 and 1, 2 and 3 (the south face) by 2 and 3,
    // the ridge; vertices 4 and 5 provoke nothing.
    for (uint32_t t = 0; t < 4u; ++t)
        CHECK(*ProvokingVertexOf(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 6, t) == t);
    CHECK(!ProvokingVertexOf(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 6, 4).has_value());
    // The last-vertex rule (run a15): triangle 1 of the north face would take vertex 3, a ridge vertex.
    CHECK(*ProvokingVertexOf(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 6, 1, ProvokingVertex::Last) == 3u);
    // The tower: a strip of five vertices is 3 triangles, provoked by 0, 1, 2 (north, east, south: the apex is 2).
    CHECK(PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 5) == 3u);
    CHECK(*ProvokingVertexOf(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 5, 1) == 1u);
    CHECK(*ProvokingVertexOf(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 5, 2) == 2u);
    CHECK(PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 3) == 1u);
    // The pool: 14 + 14 + 12 vertices of 20 bytes; 16 + 16 + 14 indices of 2 bytes, 2 restarts a house.
    CHECK(sizeof(Vertex2DColour) == 20u && (14 + 14 + 12) * sizeof(Vertex2DColour) == 800u);
    CHECK((16 + 16 + 14) * sizeof(uint16_t) == 92u && 3 * 2 == 6);
    // The cottage's indices as the README's table makes them: three runs of 4, 6 and 4.
    std::vector<uint32_t> cottage = {0, 1, 2, 3, 0xFFFF, 4, 5, 6, 7, 8, 9, 0xFFFF, 10, 11, 12, 13};
    CHECK(cottage.size() == 16u && SplitAtRestart(cottage, VK_INDEX_TYPE_UINT16).size() == 3u);
}

// =====================================================================================================================
// Step 10: the barns' command, and the checks
TRACE(step10)
{
    VkDrawIndexedIndirectCommand barn{16, 0, 16, 14, 144};  // 16 indices from index 16, each plus 14; 0 instances; list from 144
    CHECK(barn.indexCount == 16u && barn.instanceCount == 0u && barn.firstIndex == 16u && barn.vertexOffset == 14 && barn.firstInstance == 144u);
    IndirectLimits limits{false, true, 0xFFFFFFFF};         // this device: no multiDrawIndirect, first instances, a count up to 2^32 - 1
    CHECK(!limits.multiDrawIndirect && limits.drawIndirectFirstInstance);   // App A's device: it does not ask for multiDrawIndirect
    CHECK(FeaturesLine("drawIndirectFirstInstance") == "drawIndirectFirstInstance = true");
    CHECK(FeaturesLine("maxDrawIndirectCount") == "maxDrawIndirectCount = " + std::to_string(limits.maxDrawIndirectCount));
    VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;          // the one usage ValidateIndirectDraw looks at
    std::vector<std::string> one = ValidateIndirectDraw(60, usage, 20, 1, 20, 20, limits);   // empty: one command at byte 20 of 60
    CHECK(one.empty());
    CHECK(ValidateIndirectDraw(60, usage, 40, 1, 20, 20, limits).empty() && ValidateIndirectDraw(60, usage, 0, 1, 20, 20, limits).empty());
    std::vector<std::string> all = ValidateIndirectDraw(60, usage, 0, 3, 20, 20, limits);    // one problem: "3 draws without the multiDrawIndirect feature (VUID-vkCmdDrawIndexedIndirect-drawCount-02718)"
    CHECK(all.size() == 1u && all[0] == "3 draws without the multiDrawIndirect feature (VUID-vkCmdDrawIndexedIndirect-drawCount-02718)");
}

// The table of commands from two running sums, and the By-hand answers of a11 and a20.
TRACE(byhand_step10)
{
    const uint32_t indexCounts[3] = {16, 16, 14}, vertexCounts[3] = {14, 14, 12};
    uint32_t firstIndex = 0; int32_t vertexOffset = 0;
    std::vector<VkDrawIndexedIndirectCommand> commands;
    for (uint32_t k = 0; k < 3u; ++k)
    {
        commands.push_back({indexCounts[k], 0u, firstIndex, vertexOffset, k * 144u});
        firstIndex += indexCounts[k]; vertexOffset += int32_t(vertexCounts[k]);
    }
    CHECK(commands[0].firstIndex == 0u && commands[0].vertexOffset == 0 && commands[0].firstInstance == 0u);
    CHECK(commands[1].firstIndex == 16u && commands[1].vertexOffset == 14 && commands[1].firstInstance == 144u);
    CHECK(commands[2].indexCount == 14u && commands[2].firstIndex == 32u && commands[2].vertexOffset == 28 && commands[2].firstInstance == 288u);
    // a11: the buffer without the indirect usage.
    auto noIndirect = ValidateIndirectDraw(60, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, 20, 1, 20, 20, IndirectLimits{false, true, 1});
    CHECK(noIndirect.size() == 1u && noIndirect[0] == "the buffer was made without VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT (VUID-vkCmdDrawIndexedIndirect-buffer-02709)");
    // a20: without drawIndirectFirstInstance, commands 1 and 2.
    std::vector<VkDrawIndirectCommand> firsts;
    for (const auto& c : commands) firsts.push_back({c.indexCount, c.instanceCount, 0u, c.firstInstance});
    std::vector<uint32_t> bad = FirstInstanceViolations(firsts, IndirectLimits{false, false, 1});
    CHECK(bad.size() == 2u && bad[0] == 1u && bad[1] == 2u);
    CHECK(FirstInstanceViolations(firsts, IndirectLimits{false, true, 1}).empty());
}

// =====================================================================================================================
// Step 11: one invocation, and the whole pass, on the CPU
TRACE(step11)
{
    uint32_t plot = 100;                                     // invocation 100: plot 100, column 4, row 8
    CHECK(plot % 12u == 4u && plot / 12u == 8u);
    uint32_t kind = KindOf(plot, 83);                        // 0, a cottage: ring 2.5, the village, and its hash 0.190 is below 0.6
    CHECK(kind == 0u && Ring(plot) == 2.5f && Near(HashOf(plot, 83u), 0.190f, 0.0005f));
    std::array<uint32_t, 3> counts{};                        // the three instanceCounts as Step 12's fills leave them: 0, 0, 0
    CHECK(counts[0] == 0u && counts[1] == 0u && counts[2] == 0u);
    for (uint32_t p = 0; p < 144; ++p)
        if (KindOf(p, 83) != 3) counts[KindOf(p, 83)] += 1;  // what the pass adds: 49, 32 and 11
    CHECK(counts[0] == 49u && counts[1] == 32u && counts[2] == 11u);
    uint32_t slot = 4;                                       // one barn's atomicAdd returned 4: four barns were counted before it
    uint32_t entry = 144 + slot;                             // 148: the barns' firstInstance plus the slot
    CHECK(entry == 148u);
}

// The four questions and the By-hand answers.
TRACE(byhand_step11)
{
    DispatchSize groups = DispatchFor({144, 1, 1}, {64, 1, 1});
    CHECK(groups.x * 64u - 144u == 48u);                                         // question 1: 48
    CHECK(Ring(52u) == 1.5f && KindOf(52u, 83u) == 2u && Near(HashOf(52u, 83u), 0.266f, 0.0005f));   // question 2: 1.5, a tower
    CHECK(288u + 10u == 298u && CountKinds(0, 144)[2] == 11u);                   // question 3: 298, the last of 11 slots
    auto past = CountKinds(144, 192);
    CHECK(past[1] == 10u && past[0] == 5u && past[2] == 0u);                     // question 4: 10 barns, 5 cottages
    CHECK(49u + past[0] == 54u && 32u + past[1] == 42u);
    CHECK(Ring(150u) == 6.5f && KindOf(150u, 83u) == 1u && Near(HashOf(150u, 83u), 0.005f, 0.0005f));   // invocation 150
    // a14: three groups each zone plots 0 to 63.
    auto first64 = CountKinds(0, 64);
    CHECK(first64[0] * 3u > 49u && first64[1] * 3u < 32u && first64[2] * 3u > 11u);
}

// =====================================================================================================================
// Step 12: the groups and a count's offset
TRACE(step12)
{
    DispatchSize groups = DispatchFor({144, 1, 1}, {64, 1, 1});                   // {3, 1, 1}: 192 invocations for 144 plots
    CHECK(groups.x == 3u && groups.y == 1u && groups.z == 1u && groups.x * 64u == 192u);
    size_t third = 2 * 20 + offsetof(VkDrawIndexedIndirectCommand, instanceCount);  // 44: command 2's instanceCount
    CHECK(third == 44u && sizeof(VkDrawIndexedIndirectCommand) == 20u);
}

// a12 (rounded down: 2 groups, plots 128 to 143 never zoned) and a03 (counts doubled after two frames).
TRACE(byhand_step12)
{
    CHECK(144u / 64u == 2u && 2u * 64u == 128u);
    auto lost = CountKinds(128, 144);
    CHECK(lost[0] == 2u && lost[1] == 7u && lost[2] == 0u);
    CHECK(2u * 49u == 98u && 2u * 32u == 64u && 2u * 11u == 22u && 3u * 98u == 294u && 3u * 64u == 192u && 3u * 22u == 66u);
}

// =====================================================================================================================
// Step 13: one vertex of plot 100's cottage
TRACE(step13)
{
    uint32_t plot = 100;                                                            // plots[gl_InstanceIndex] for one cottage
    glm::vec2 corner(0.15f, 0.2f);                                                  // the cottage's roof's first vertex
    glm::vec2 pixel = 16.0f + (glm::vec2(plot % 12, plot / 12) + corner) * 32.0f;  // (148.8, 278.4): column 4, row 8
    CHECK(Near(pixel.x, 148.8f, 0.001f) && Near(pixel.y, 278.4f, 0.001f));
    glm::vec2 clip = pixel / 256.0f - 1.0f;                                         // (-0.419, 0.0875): gl_Position's x and y
    CHECK(Near(clip.x, -0.419f, 0.0005f) && Near(clip.y, 0.0875f, 0.00001f));
}

// The three questions.
TRACE(byhand_step13)
{
    CHECK(144u + 3u == 147u);
    uint32_t plot = 52u;
    glm::vec2 apex = 16.0f + (glm::vec2(plot % 12, plot / 12) + glm::vec2(0.5f, 0.5f)) * 32.0f;
    CHECK(apex.x == 160.0f && apex.y == 160.0f && KindOf(plot, 83u) == 2u);
    CHECK(apex.x / 256.0f - 1.0f == -0.375f);
    // The west face (0.2, 0.8), (0.2, 0.2), (0.5, 0.5) of plot 52 covers pixel (153, 160): x from 150.4, y 150.4 to 169.6.
    CHECK(16.0f + 4.2f * 32.0f < 153.0f && 153.0f < 160.0f);
}

// =====================================================================================================================
// Step 14: the cottages' bar
TRACE(step14)
{
    float height = 3.0f * 49;                                // 147: the cottages' bar, 3 pixels a house
    CHECK(height == 147.0f);
    glm::vec2 topLeft(420.0f + 32.0f * 0, 400.0f - height);  // (420, 253): it stands on row 400, so its top is 400 - 147
    CHECK(topLeft.x == 420.0f && topLeft.y == 253.0f);
}

// The By-hand answer: the barns' bar is rows 304 to 399; (464, 305) inside its top house, (464, 302) above it.
TRACE(byhand_step14)
{
    float top = 400.0f - 3.0f * 32;
    CHECK(top == 304.0f && 305.0f >= top && 305.0f < top + 3.0f && 302.0f < top);
    CHECK(420.0f + 32.0f * 1 <= 464.0f && 464.0f < 420.0f + 32.0f * 1 + 24.0f);
}

// =====================================================================================================================
// Step 15: the sky
TRACE(step15)
{
    Colour sky = Colour::FromHex(0x1E2A44);    // sky: r 0.118, g 0.165, b 0.267
    CHECK(Near(sky.r, 0.118f, 0.0005f) && Near(sky.g, 0.165f, 0.0005f) && Near(sky.b, 0.267f, 0.0005f));
    VkClearValue clear = sky.AsClearValue();   // stored as 30, 42, 68
    CHECK(Stored(clear.color.float32[0]) == 30 && Stored(clear.color.float32[1]) == 42 && Stored(clear.color.float32[2]) == 68);
}

// =====================================================================================================================
// Step 16: the sample counts this GPU has (renders/features.out), and the depth's clear value
TRACE(step16)
{
    VkSampleCountFlags colour = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;   // framebufferColorSampleCounts here: 1 or 4
    CHECK(colour == CountsIn(FeaturesLine("framebufferColorSampleCounts: count = 2")));
    VkSampleCountFlags depth = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;    // framebufferDepthSampleCounts: 1 or 4
    CHECK(depth == CountsIn(FeaturesLine("framebufferDepthSampleCounts: count = 2")));
    VkSampleCountFlags both = colour & depth;                                     // 1 or 4: a rendering of the two can use 4
    CHECK(both == (VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT) && (both & VK_SAMPLE_COUNT_4_BIT) != 0);
    VkClearValue farPlane{};
    farPlane.depthStencil = {1.0f, 0};                                            // depth 1: anything drawn is nearer
    CHECK(farPlane.depthStencil.depth == 1.0f && farPlane.depthStencil.stencil == 0u);
}

// =====================================================================================================================
// Step 17: building 1, by numbers
TRACE(step17)
{
    Mesh cube = MakeCube(1.0f);                                         // 24 vertices, 36 indices: the box is one, moved up by a half
    CHECK(cube.vertices.size() == 24u && cube.indices.size() == 36u);
    Mesh ground = MakePlane(1.0f);                                      // 4 vertices, 6 indices
    CHECK(ground.vertices.size() == 4u && ground.indices.size() == 6u);
    CpuRandom random(83);                                               // the seed: the same city every run
    float x = (0 - 3.5f) * 12.0f;                                       // -42: column 0
    float z = (0 - 3.5f) * 12.0f;                                       // -42: row 0
    CHECK(x == -42.0f && z == -42.0f);
    float width = random.Range(6.0f, 9.0f);                             // 8.499: the first number
    CHECK(Near(width, 8.499f, 0.0005f));
    float centre = std::exp(-(x * x + z * z) / 900.0f);                 // 0.0198: far from the middle
    CHECK(Near(centre, 0.0198f, 0.00005f));
    float height = (8.0f + 52.0f * centre) * random.Range(0.6f, 1.2f);  // 8.718: the second number, 0.965
    CHECK(Near(height, 8.718f, 0.0005f) && Near(height / (8.0f + 52.0f * centre), 0.965f, 0.0005f));
    uint32_t wall = random.Below(6);                                    // 2: the third number, kWalls[2], 6F7F95
    CHECK(wall == 2u);
}

// The pool's sizes, and building 36.
TRACE(byhand_step17)
{
    Mesh cube = MakeCube(1.f), plane = MakePlane(1.f);
    // ground; box (a cube); setback (two cubes); spire (a cube and four triangles of three vertices).
    const size_t vertices = plane.vertices.size() + cube.vertices.size() + 2 * cube.vertices.size() + cube.vertices.size() + 12;
    const size_t indices = plane.indices.size() + cube.indices.size() + 2 * cube.indices.size() + cube.indices.size() + 12;
    CHECK(vertices == 112u && indices == 162u && 65 * 2 * sizeof(glm::vec4) == 65u * 32u);
    auto city = City();
    CHECK(city.size() == 65u && city[36].x == -6.0f && city[36].y == 6.0f);
    CHECK(Near(city[36].z, 7.532f, 0.0005f) && Near(std::exp(-72.0f / 900.0f), 0.9231f, 0.00005f));
    CHECK(Near(city[36].w / (8.0f + 52.0f * std::exp(-72.0f / 900.0f)), 0.9736f, 0.00005f) && Near(city[36].w, 54.52f, 0.005f));
    CHECK(Near((8.0f + 52.0f * 0.9231f) * 0.9736f, 54.52f, 0.005f));   // the page's sum, with its rounded numbers
}

// =====================================================================================================================
// Step 18: a spire's command, and the one call's check
TRACE(step18)
{
    std::array<uint32_t, 4> firstIndex{0, 6, 42, 114};      // the indices before each mesh: 0, 6, 6 + 36, 42 + 72
    CHECK(firstIndex[1] == 6u && firstIndex[2] == 6u + 36u && firstIndex[3] == 42u + 72u);
    std::array<int32_t, 4> vertexOffset{0, 4, 28, 76};      // the vertices before each: 0, 4, 4 + 24, 28 + 48
    CHECK(vertexOffset[1] == 4 && vertexOffset[2] == 4 + 24 && vertexOffset[3] == 28 + 48);
    VkDrawIndexedIndirectCommand spire{48, 1, 114, 76, 36}; // building 36, 54.5 tall: the spire's mesh, 1 instance, entry 36
    CHECK(City()[36].w > 40.0f && Near(City()[36].w, 54.5f, 0.05f) && spire.indexCount == 48u && spire.firstInstance == 36u);
    IndirectLimits limits{true, true, 0xFFFFFFFF};           // this device: many commands a call, first instances, up to 2^32 - 1
    std::vector<std::string> problems = ValidateIndirectDraw(1300, VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, 0, 65, 20, 20, limits);  // empty
    CHECK(problems.empty() && 65 * 20 == 1300);
}

// The order, the shapes, and b04's sentence.
TRACE(byhand_step18)
{
    auto city = City();
    const glm::vec3 eye{-40.f, 28.f, 128.f};
    std::vector<uint32_t> order(64);
    std::iota(order.begin(), order.end(), 1u);
    auto distance = [&](uint32_t b) { return glm::length(glm::vec3(city[b].x, 0.f, city[b].y) - eye); };
    std::stable_sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) { return distance(a) < distance(b); });
    CHECK(order.front() == 57u && Near(distance(57u), 90.5f, 0.05f) && order.back() == 8u && Near(distance(8u), 190.8f, 0.05f));
    CHECK(std::find(order.begin(), order.end(), 48u) - order.begin() + 1 == 33);
    int spires = 0, setbacks = 0, boxes = 0;
    for (size_t b = 1; b < city.size(); ++b) { float h = city[b].w; if (h > 40.f) ++spires; else if (h > 25.f) ++setbacks; else ++boxes; }
    CHECK(spires == 8 && setbacks == 12 && boxes == 44);
    auto noMulti = ValidateIndirectDraw(1300, VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, 0, 65, 20, 20, IndirectLimits{false, true, 1});
    CHECK(!noMulti.empty() && noMulti[0] == "65 draws without the multiDrawIndirect feature (VUID-vkCmdDrawIndexedIndirect-drawCount-02718)");
}

// =====================================================================================================================
// Step 19: the projection's depths, and the viewport
TRACE(step19)
{
    glm::mat4 projection = glm::perspectiveRH_ZO(glm::radians(40.0f), 1.0f, 1.0f, 400.0f);  // 40 degrees tall, square
    glm::vec4 atNear = projection * glm::vec4(0.0f, 0.0f, -1.0f, 1.0f);    // z / w = 0: the near plane has depth 0
    CHECK(Near(atNear.z / atNear.w, 0.0f, 1e-6f));
    glm::vec4 atFar = projection * glm::vec4(0.0f, 0.0f, -400.0f, 1.0f);   // z / w = 1: the far plane has depth 1
    CHECK(Near(atFar.z / atFar.w, 1.0f, 1e-5f));
    VkViewport viewport = FlippedViewport(512.0f, 512.0f);                 // y 512, height -512, depths 0 to 1
    CHECK(viewport.x == 0.0f && viewport.y == 512.0f && viewport.width == 512.0f && viewport.height == -512.0f);
    CHECK(viewport.minDepth == 0.0f && viewport.maxDepth == 1.0f);
}

// b11: OpenGL's depth puts the near plane at -1 and a point 2 units away at 0.0025.
TRACE(byhand_step19)
{
    glm::mat4 no = glm::perspectiveRH_NO(glm::radians(40.0f), 1.0f, 1.0f, 400.0f);
    glm::vec4 a = no * glm::vec4(0.f, 0.f, -1.f, 1.f), b = no * glm::vec4(0.f, 0.f, -2.f, 1.f);
    CHECK(Near(a.z / a.w, -1.0f, 1e-5f) && Near(b.z / b.w, 0.0025f, 0.00005f));
}

// =====================================================================================================================
// Step 20: building 36's spire
TRACE(step20)
{
    glm::vec4 place(-6.0f, 6.0f, 7.5317f, 54.5235f);                 // building 36: x, z, width, height
    CHECK(Near(place.z, City()[36].z, 0.00005f) && Near(place.w, City()[36].w, 0.00005f));
    glm::vec3 size(place.z, place.w, place.z);                       // (7.53, 54.52, 7.53)
    glm::vec3 point = glm::vec3(place.x, 0.0f, place.y) + glm::vec3(0.0f, 1.0f, 0.0f) * size;  // (-6, 54.52, 6): the spire's point
    CHECK(point.x == -6.0f && Near(point.y, 54.52f, 0.005f) && point.z == 6.0f);
    glm::vec3 normal(0.0f, 0.8944f, 0.4472f);                        // the spire's south face, in the unit mesh
    CHECK(glm::length(normal - glm::normalize(glm::cross(glm::vec3(1, 0, 0), glm::vec3(0.5f, 0.25f, -0.5f)))) < 0.0001f);
    glm::vec3 stretched = glm::normalize(normal / size);             // (0, 0.266, 0.964): the face is steeper, so it leans less up
    CHECK(stretched.x == 0.0f && Near(stretched.y, 0.266f, 0.0005f) && Near(stretched.z, 0.964f, 0.0005f));
}

// The three questions.
TRACE(byhand_step20)
{
    glm::vec3 size(7.5317f, 54.5235f, 7.5317f);
    glm::vec3 n = glm::vec3(0.f, 0.894f, 0.447f) / size;
    CHECK(Near(n.y, 0.01640f, 0.00001f) && Near(n.z, 0.05935f, 0.00001f) && Near(glm::length(n), 0.06158f, 0.00001f));
    CHECK(Near(n.z / glm::length(n), 0.964f, 0.0005f));
    CHECK(Near(0.0f + 1.0f * size.y, 54.52f, 0.005f));
    CHECK(6.0f + (-0.5f) * 8.0f == 2.0f && 6.0f + 0.5f * 8.0f == 10.0f);
}
