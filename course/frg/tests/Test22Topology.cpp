/**
 * @file    Test22Topology.cpp
 * @brief   Lesson 22: how a draw's vertices become primitives (counts, each primitive's vertices, the provoking vertex,
 *          primitive restart), checked against the rules of the Vulkan specification's Drawing chapter, then against
 *          what the GPU draws. The tests are in the order the lesson writes the code.
 */
#include "TestSupport.hpp"
#include "GpuCanvas.hpp"
#include "Test22Spirv.hpp"
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Rasterizer/PrimitiveAssembly.hpp>
#include <algorithm>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;
using namespace FRG::Rasterizer;

namespace
{
using V = std::vector<uint32_t>;
constexpr VkPrimitiveTopology kPoints = VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
constexpr VkPrimitiveTopology kLines = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
constexpr VkPrimitiveTopology kLineStrip = VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
constexpr VkPrimitiveTopology kTriangles = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
constexpr VkPrimitiveTopology kStrip = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
constexpr VkPrimitiveTopology kFan = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN;
constexpr VkPrimitiveTopology kLinesAdj = VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY;
constexpr VkPrimitiveTopology kLineStripAdj = VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY;
constexpr VkPrimitiveTopology kTrianglesAdj = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST_WITH_ADJACENCY;
constexpr VkPrimitiveTopology kStripAdj = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP_WITH_ADJACENCY;
constexpr VkPrimitiveTopology kPatches = VK_PRIMITIVE_TOPOLOGY_PATCH_LIST;

bool Has(const std::vector<std::string>& messages, const char* text)
{
    return std::any_of(messages.begin(), messages.end(), [&](const std::string& m) { return m.find(text) != std::string::npos; });
}

// A pipeline that draws each primitive in its provoking vertex's colour: a vec2 position and a flat vec3 colour, 20 bytes
// a vertex, both faces drawn unless the test says otherwise.
GraphicsPipelineBuilder Flat(VkPrimitiveTopology topology)
{
    GraphicsPipelineBuilder b;
    b.AddShader(std::span<const uint32_t>(test22::k_flat_vert), ShaderStage::Vertex)
     .AddShader(std::span<const uint32_t>(test22::k_flat_frag), ShaderStage::Fragment)
     .AddVertexBinding(0u, 20u)
     .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32_SFLOAT, 0u)
     .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 8u)
     .SetTopology(topology).SetCullMode(CullMode::None)
     .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
    return b;
}

// The colours the GPU tests give their vertices, and the pixel value each one is drawn as.
const float kColour[5][3] = {{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, {1.f, 1.f, 1.f}, {1.f, 1.f, 0.f}};
uint32_t Pixel(uint32_t vertex)
{
    return FRG::Test::Rgba(uint32_t(kColour[vertex][0] * 255.f), uint32_t(kColour[vertex][1] * 255.f), uint32_t(kColour[vertex][2] * 255.f));
}
std::vector<float> Vertices(const std::vector<std::pair<float, float>>& positions)
{
    std::vector<float> data;
    for (size_t i = 0; i < positions.size(); ++i)
        data.insert(data.end(), {positions[i].first, positions[i].second, kColour[i % 5][0], kColour[i % 5][1], kColour[i % 5][2]});
    return data;
}
} // namespace

TEST_SUITE("L22")
{

// ------------------------------------------------------------------ counting primitives

FRG_TEST("Each topology reads its own number of vertices",
         "A point has one vertex, a line two, a triangle three; with adjacency a line has four and a triangle six; a "
         "patch has as many as the pipeline says.",
         "One case per topology; a patch list returns patchControlPoints, and an unknown topology 0.")
{
    CHECK(VerticesPerPrimitive(kPoints) == 1u);
    CHECK(VerticesPerPrimitive(kLines) == 2u);
    CHECK(VerticesPerPrimitive(kLineStrip) == 2u);
    CHECK(VerticesPerPrimitive(kTriangles) == 3u);
    CHECK(VerticesPerPrimitive(kStrip) == 3u);
    CHECK(VerticesPerPrimitive(kFan) == 3u);
    CHECK(VerticesPerPrimitive(kLinesAdj) == 4u);
    CHECK(VerticesPerPrimitive(kLineStripAdj) == 4u);
    CHECK(VerticesPerPrimitive(kTrianglesAdj) == 6u);
    CHECK(VerticesPerPrimitive(kStripAdj) == 6u);
    CHECK(VerticesPerPrimitive(kPatches, 4u) == 4u);
    CHECK(VerticesPerPrimitive(VK_PRIMITIVE_TOPOLOGY_MAX_ENUM) == 0u);
}

FRG_TEST("A list rounds down to whole primitives",
         "Seven vertices drawn as a triangle list are two triangles: the seventh vertex makes nothing (a GPU may or may "
         "not shade it). Counting it as a third triangle is how a draw comes out one triangle short of what the code expected.",
         "vertexCount divided by the vertices of one primitive, in integers.")
{
    CHECK(PrimitiveCount(kTriangles, 7u) == 2u);
    CHECK(PrimitiveCount(kLines, 5u) == 2u);
    CHECK(PrimitiveCount(kPoints, 5u) == 5u);
    CHECK(PrimitiveCount(kLinesAdj, 9u) == 2u);
    CHECK(PrimitiveCount(kTrianglesAdj, 13u) == 2u);
    CHECK(PrimitiveCount(kPatches, 10u, 3u) == 3u);
}

FRG_TEST("Strips and fans share vertices between neighbours",
         "After the first primitive, each new vertex of a triangle strip or fan makes one more triangle: five vertices "
         "make three, where a list would need nine.",
         "A line strip: vertexCount - 1. A triangle strip or a fan: vertexCount - 2. A line strip with adjacency: "
         "vertexCount - 3. A triangle strip with adjacency: (vertexCount - 4) / 2.")
{
    CHECK(PrimitiveCount(kLineStrip, 5u) == 4u);
    CHECK(PrimitiveCount(kStrip, 5u) == 3u);
    CHECK(PrimitiveCount(kFan, 5u) == 3u);
    CHECK(PrimitiveCount(kLineStripAdj, 6u) == 3u);
    CHECK(PrimitiveCount(kStripAdj, 10u) == 3u);
    CHECK(PrimitiveCount(kStripAdj, 7u) == 1u);
}

FRG_TEST("Too few vertices make no primitives, and nothing divides by 0",
         "A strip of one vertex makes no triangle, not four billion: vertexCount - 2 in unsigned arithmetic wraps "
         "round. A patch list with no control points would divide by 0.",
         "Compare before subtracting; a patch list with 0 control points makes 0.")
{
    CHECK(PrimitiveCount(kStrip, 1u) == 0u);
    CHECK(PrimitiveCount(kStrip, 2u) == 0u);
    CHECK(PrimitiveCount(kFan, 0u) == 0u);
    CHECK(PrimitiveCount(kLineStrip, 0u) == 0u);
    CHECK(PrimitiveCount(kLineStrip, 1u) == 0u);
    CHECK(PrimitiveCount(kLineStripAdj, 2u) == 0u);
    CHECK(PrimitiveCount(kStripAdj, 4u) == 0u);
    CHECK(PrimitiveCount(kStripAdj, 5u) == 0u);
    CHECK(PrimitiveCount(kTriangles, 2u) == 0u);
    CHECK(PrimitiveCount(kPatches, 10u, 0u) == 0u);
}

// ------------------------------------------------------------------ each primitive's vertices

FRG_TEST("A list's primitives are consecutive vertices",
         "Triangle 1 of a list is vertices 3, 4 and 5: nothing is shared.",
         "The primitive's index times its size, and the next ones; nothing for an index past the last primitive.")
{
    CHECK(PrimitiveVertices(kTriangles, 7u, 1u) == V{3u, 4u, 5u});
    CHECK(PrimitiveVertices(kLines, 6u, 2u) == V{4u, 5u});
    CHECK(PrimitiveVertices(kPoints, 5u, 3u) == V{3u});
    CHECK(PrimitiveVertices(kPatches, 9u, 1u, 3u) == V{3u, 4u, 5u});
    CHECK(PrimitiveVertices(kTriangles, 7u, 2u).empty());
}

FRG_TEST("Every second triangle of a strip is turned round, so all wind one way",
         "Triangle 1 of a strip is vertices 1, 3, 2, not 1, 2, 3: taken in plain order, every second triangle would "
         "wind the other way, and back-face culling would remove half the strip.",
         "{i, i + 1 + i % 2, i + 2 - i % 2}: for an odd i the last two swap.")
{
    CHECK(PrimitiveVertices(kStrip, 5u, 0u) == V{0u, 1u, 2u});
    CHECK(PrimitiveVertices(kStrip, 5u, 1u) == V{1u, 3u, 2u});
    CHECK(PrimitiveVertices(kStrip, 5u, 2u) == V{2u, 3u, 4u});
    CHECK(PrimitiveVertices(kLineStrip, 5u, 1u) == V{1u, 2u});
    CHECK(PrimitiveVertices(kStrip, 5u, 3u).empty());
}

FRG_TEST("A fan's triangles all end at its first vertex",
         "Every triangle of a fan shares vertex 0, and the specification lists it last: triangle i is i + 1, i + 2, 0.",
         "{i + 1, i + 2, 0}.")
{
    CHECK(PrimitiveVertices(kFan, 5u, 0u) == V{1u, 2u, 0u});
    CHECK(PrimitiveVertices(kFan, 5u, 2u) == V{3u, 4u, 0u});
}

FRG_TEST("Adjacency vertices are where the specification puts them",
         "A geometry shader reads a primitive with adjacency as six vertices in a fixed order: the triangle is the first, "
         "third and fifth, and the others are its neighbours'. A strip with adjacency has six cases, by where the "
         "triangle is in the strip.",
         "Follow the specification's table: one triangle alone; the first; a middle one, odd or even; the last, odd or even.")
{
    CHECK(PrimitiveVertices(kLinesAdj, 8u, 1u) == V{4u, 5u, 6u, 7u});
    CHECK(PrimitiveVertices(kLineStripAdj, 5u, 1u) == V{1u, 2u, 3u, 4u});
    CHECK(PrimitiveVertices(kTrianglesAdj, 12u, 1u) == V{6u, 7u, 8u, 9u, 10u, 11u});
    CHECK(PrimitiveVertices(kStripAdj, 6u, 0u) == V{0u, 1u, 2u, 5u, 4u, 3u});        // one triangle alone
    CHECK(PrimitiveVertices(kStripAdj, 10u, 0u) == V{0u, 1u, 2u, 6u, 4u, 3u});       // the first of three
    CHECK(PrimitiveVertices(kStripAdj, 10u, 1u) == V{2u, 5u, 6u, 8u, 4u, 0u});       // a middle one, odd
    CHECK(PrimitiveVertices(kStripAdj, 10u, 2u) == V{4u, 2u, 6u, 9u, 8u, 7u});       // the last, even
    CHECK(PrimitiveVertices(kStripAdj, 12u, 2u) == V{4u, 2u, 6u, 10u, 8u, 7u});      // a middle one, even
    CHECK(PrimitiveVertices(kStripAdj, 12u, 3u) == V{6u, 9u, 10u, 11u, 8u, 4u});     // the last, odd
}

// ------------------------------------------------------------------ the provoking vertex

FRG_TEST("The provoking vertex is the first by default",
         "A flat output is not blended across the primitive: the whole primitive takes the value its provoking vertex "
         "wrote. Vulkan's own rule is the primitive's first vertex, by the specification's numbering.",
         "First: points i; lines 2i; line strips i; triangles 3i; triangle strips i; fans i + 1; with adjacency 4i + 1, "
         "i + 1, 6i and 2i.")
{
    CHECK(ProvokingVertexOf(kPoints, 5u, 4u) == 4u);
    CHECK(ProvokingVertexOf(kLines, 6u, 1u) == 2u);
    CHECK(ProvokingVertexOf(kLineStrip, 5u, 2u) == 2u);
    CHECK(ProvokingVertexOf(kTriangles, 6u, 1u) == 3u);
    CHECK(ProvokingVertexOf(kStrip, 5u, 1u) == 1u);
    CHECK(ProvokingVertexOf(kFan, 5u, 1u) == 2u);
    CHECK(ProvokingVertexOf(kLinesAdj, 8u, 1u) == 5u);
    CHECK(ProvokingVertexOf(kLineStripAdj, 5u, 0u) == 1u);
    CHECK(ProvokingVertexOf(kTrianglesAdj, 12u, 1u) == 6u);
    CHECK(ProvokingVertexOf(kStripAdj, 10u, 1u) == 2u);
}

FRG_TEST("With the last-vertex mode it is the last vertex, as OpenGL had it",
         "VK_EXT_provoking_vertex adds the last-vertex rule, so content made for OpenGL keeps its flat colours. For a "
         "strip's odd triangle the last vertex is i + 2, which the swapped order lists second.",
         "Last: points i; lines 2i + 1; line strips i + 1; triangles 3i + 2; strips and fans i + 2; with adjacency 4i + 2, i + 2, "
         "6i + 4 and 2i + 4.")
{
    CHECK(ProvokingVertexOf(kPoints, 5u, 4u, ProvokingVertex::Last) == 4u);       // a point is its own first and last vertex
    CHECK(ProvokingVertexOf(kLines, 6u, 0u, ProvokingVertex::Last) == 1u);
    CHECK(ProvokingVertexOf(kLineStrip, 5u, 2u, ProvokingVertex::Last) == 3u);
    CHECK(ProvokingVertexOf(kTriangles, 6u, 1u, ProvokingVertex::Last) == 5u);
    CHECK(ProvokingVertexOf(kStrip, 5u, 1u, ProvokingVertex::Last) == 3u);
    CHECK(ProvokingVertexOf(kFan, 5u, 1u, ProvokingVertex::Last) == 3u);
    CHECK(ProvokingVertexOf(kLinesAdj, 8u, 0u, ProvokingVertex::Last) == 2u);
    CHECK(ProvokingVertexOf(kLineStripAdj, 5u, 0u, ProvokingVertex::Last) == 2u);
    CHECK(ProvokingVertexOf(kTrianglesAdj, 12u, 0u, ProvokingVertex::Last) == 4u);
    CHECK(ProvokingVertexOf(kStripAdj, 10u, 1u, ProvokingVertex::Last) == 6u);
}

FRG_TEST("A patch has no provoking vertex, and neither has a primitive past the end",
         "Patches go to the tessellation stages and are never passed to vertex post-processing as they are: the "
         "specification defines no provoking vertex for them.",
         "std::nullopt for a patch list, and for an index not below PrimitiveCount.")
{
    CHECK_FALSE(ProvokingVertexOf(kPatches, 9u, 0u, ProvokingVertex::First, 3u).has_value());
    CHECK_FALSE(ProvokingVertexOf(kTriangles, 6u, 2u).has_value());
    CHECK_FALSE(ProvokingVertexOf(kStrip, 2u, 0u).has_value());
}

// ------------------------------------------------------------------ primitive restart

FRG_TEST("Each index type has its restart value",
         "With primitive restart on, the largest value an index type can hold does not name a vertex: it ends the strip.",
         "0xFFFF for 16-bit indices, 0xFFFFFFFF for 32-bit, 0xFF for 8-bit; 0 for any other type.")
{
    CHECK(RestartIndex(VK_INDEX_TYPE_UINT16) == 0xFFFFu);
    CHECK(RestartIndex(VK_INDEX_TYPE_UINT32) == 0xFFFFFFFFu);
    CHECK(RestartIndex(VK_INDEX_TYPE_UINT8_EXT) == 0xFFu);
    CHECK(RestartIndex(VK_INDEX_TYPE_NONE_KHR) == 0u);
}

FRG_TEST("Restart cuts an index stream into runs",
         "One draw of two strips: the restart index between them ends the first and starts the second, as if they were "
         "two draws.",
         "A run from after one restart to before the next; the restart index is in neither.")
{
    const uint32_t r = 0xFFFFFFFFu;
    const std::vector<uint32_t> stream{0u, 1u, 2u, r, 3u, 4u, 5u};
    const auto runs = SplitAtRestart(stream, VK_INDEX_TYPE_UINT32);
    REQUIRE(runs.size() == 2u);
    CHECK((runs[0].first == 0u && runs[0].count == 3u));
    CHECK((runs[1].first == 4u && runs[1].count == 3u));
}

FRG_TEST("Restarts together, or at an end, make no empty runs",
         "A run of no indices draws nothing; listing it would only make every caller skip it.",
         "Push a run only when it has at least one index; a stream with no restart is one run, an empty one none.")
{
    const uint32_t r = 0xFFFFFFFFu;
    const std::vector<uint32_t> stream{r, 0u, 1u, 2u, r, r, 3u, 4u, 5u, r};
    const auto runs = SplitAtRestart(stream, VK_INDEX_TYPE_UINT32);
    REQUIRE(runs.size() == 2u);
    CHECK((runs[0].first == 1u && runs[0].count == 3u));
    CHECK((runs[1].first == 6u && runs[1].count == 3u));
    const std::vector<uint32_t> plain{0u, 1u, 2u, 3u};
    const auto one = SplitAtRestart(plain, VK_INDEX_TYPE_UINT32);
    REQUIRE(one.size() == 1u);
    CHECK((one[0].first == 0u && one[0].count == 4u));
    CHECK(SplitAtRestart(std::vector<uint32_t>{}, VK_INDEX_TYPE_UINT32).empty());
}

FRG_TEST("The restart value is the index type's, not a fixed number",
         "0xFFFF ends a strip of 16-bit indices and is an ordinary vertex number among 32-bit ones.",
         "Compare with RestartIndex(type), not with a constant; a type whose RestartIndex is 0 has no restart value, "
         "and its index 0 is a vertex.")
{
    const std::vector<uint32_t> stream{0u, 1u, 2u, 0xFFFFu, 3u, 4u, 5u};
    CHECK(SplitAtRestart(stream, VK_INDEX_TYPE_UINT16).size() == 2u);
    CHECK(SplitAtRestart(stream, VK_INDEX_TYPE_UINT32).size() == 1u);
    const std::vector<uint32_t> zeros{0u, 1u, 0u, 2u};                                  // a type with no restart value: 0 is a vertex
    const auto none = SplitAtRestart(zeros, VK_INDEX_TYPE_NONE_KHR);
    REQUIRE_MESSAGE(none.size() == 1u, none.size() << " runs: index 0 was taken for the restart value of a type that has none");
    CHECK((none[0].first == 0u && none[0].count == 4u));
}

FRG_TEST("Restart needs no feature for strips and fans only",
         "Vulkan allows primitive restart for strips and fans; for lists and patch lists only with a feature "
         "(primitiveTopologyListRestart, primitiveTopologyPatchListRestart) the engine does not ask for.",
         "True for the five strip and fan topologies; false for every list and for patches.")
{
    for (const VkPrimitiveTopology t : {kLineStrip, kStrip, kFan, kLineStripAdj, kStripAdj})
        CHECK(RestartAllowedWithoutFeature(t));
    for (const VkPrimitiveTopology t : {kPoints, kLines, kTriangles, kLinesAdj, kTrianglesAdj, kPatches})
        CHECK_FALSE(RestartAllowedWithoutFeature(t));
}

FRG_TEST("The builder refuses restart where Vulkan needs a feature for it",
         "A triangle list with primitive restart on is invalid Vulkan on a device without the feature; a message before "
         "anything is created beats a validation error, or nothing at all, later.",
         "One more rule in Validate: restart on, and RestartAllowedWithoutFeature(topology) false.")
{
    const auto complete = [](VkPrimitiveTopology t) {
        GraphicsPipelineBuilder b;
        b.AddShader("a.vert").AddShader("a.frag").AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).SetTopology(t).SetPrimitiveRestart(true);
        return b;
    };
    CHECK(Has(complete(kTriangles).Validate(), "primitive restart"));
    CHECK_FALSE(Has(complete(kStrip).Validate(), "primitive restart"));
    CHECK(complete(kStrip).Validate().empty());
}

// ------------------------------------------------------------------ what the GPU draws

FRG_TEST("A strip drawn with back faces culled keeps both its triangles",
         "Four vertices, two triangles. Turned round as the specification says, both wind the same way and both are drawn; "
         "taken in plain order, the second would be a back face and vanish.",
         "Only the second missing means the pipeline drew a triangle list, where 4 vertices make 1 triangle: check "
         "SetTopology reached the pipeline. Both missing: check SetCullMode and SetFrontFace. The second triangle in a "
         "colour other than vertex 1's means ProvokingVertexOf disagrees with the GPU.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        // top-left, top-right, bottom-left, bottom-right: the first triangle is clockwise on the screen.
        const Buffer vertices = FRG::Test::VertexBuffer(*canvas, Vertices({{-1.f, -1.f}, {1.f, -1.f}, {-1.f, 1.f}, {1.f, 1.f}}));
        auto pipeline = Flat(kStrip).SetCullMode(CullMode::Back).SetFrontFace(FrontFace::Clockwise).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const auto px = FRG::Test::Draw(*canvas, *pipeline, [&](VkCommandBuffer cb) {
            const VkBuffer vb = vertices.Handle(); const VkDeviceSize zero = 0u;
            vkCmdBindVertexBuffers(cb, 0u, 1u, &vb, &zero);
            vkCmdDraw(cb, 4u, 1u, 0u, 0u);
        });
        CHECK_MESSAGE(FRG::Test::At(px, 2, 2) == Pixel(0), "the first triangle is " << FRG::Test::Hex(FRG::Test::At(px, 2, 2)) << ", not vertex 0's red");
        CHECK_MESSAGE(FRG::Test::At(px, 13, 13) == Pixel(1), "the second triangle is " << FRG::Test::Hex(FRG::Test::At(px, 13, 13)) << ", not vertex 1's green");
        CHECK(Pixel(*ProvokingVertexOf(kStrip, 4u, 0u)) == FRG::Test::At(px, 2, 2));
        CHECK(Pixel(*ProvokingVertexOf(kStrip, 4u, 1u)) == FRG::Test::At(px, 13, 13));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A fan's triangles take the colours its provoking vertices say",
         "Five vertices around a centre, three triangles: top, right, bottom. Each is drawn in its provoking vertex's colour, "
         "and the left, which would need a fourth triangle, stays empty.",
         "A colour other than the one ProvokingVertexOf names means the function and the GPU disagree; the left filled in "
         "means more triangles were drawn than PrimitiveCount says.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        // the centre, then the corners clockwise from the top-left
        const Buffer vertices = FRG::Test::VertexBuffer(*canvas, Vertices({{0.f, 0.f}, {-1.f, -1.f}, {1.f, -1.f}, {1.f, 1.f}, {-1.f, 1.f}}));
        auto pipeline = Flat(kFan).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const auto px = FRG::Test::Draw(*canvas, *pipeline, [&](VkCommandBuffer cb) {
            const VkBuffer vb = vertices.Handle(); const VkDeviceSize zero = 0u;
            vkCmdBindVertexBuffers(cb, 0u, 1u, &vb, &zero);
            vkCmdDraw(cb, 5u, 1u, 0u, 0u);
        });
        REQUIRE(PrimitiveCount(kFan, 5u) == 3u);
        const uint32_t inside[3][2] = {{8, 2}, {13, 8}, {8, 13}};           // top, right, bottom
        for (uint32_t i = 0; i < 3u; ++i)
            CHECK_MESSAGE(FRG::Test::At(px, inside[i][0], inside[i][1]) == Pixel(*ProvokingVertexOf(kFan, 5u, i)),
                          "triangle " << i << " is " << FRG::Test::Hex(FRG::Test::At(px, inside[i][0], inside[i][1])));
        CHECK_MESSAGE(FRG::Test::At(px, 2, 8) == FRG::Test::Rgba(0, 0, 0), "the left, which no triangle covers, is " << FRG::Test::Hex(FRG::Test::At(px, 2, 8)));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A restart index ends one strip and starts the next",
         "Two strips in one indexed draw: with restart on, the gap between them stays empty. Without it, the index 0xFFFF "
         "would be read as a vertex number.",
         "The gap filled means restart did not reach the pipeline: SetPrimitiveRestart(true), and 16-bit indices whose "
         "restart value is 0xFFFF.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        // two tall quads, the left from x -1 to -0.25, the right from 0.25 to 1
        const Buffer vertices = FRG::Test::VertexBuffer(*canvas, Vertices({{-1.f, -1.f}, {-0.25f, -1.f}, {-1.f, 1.f}, {-0.25f, 1.f},
                                                                     {0.25f, -1.f}, {1.f, -1.f}, {0.25f, 1.f}, {1.f, 1.f}}));
        const std::vector<uint16_t> indices16{0u, 1u, 2u, 3u, 0xFFFFu, 4u, 5u, 6u, 7u};
        const Buffer indices = FRG::Test::IndexBuffer16(*canvas, indices16);
        const std::vector<uint32_t> stream(indices16.begin(), indices16.end());
        REQUIRE(SplitAtRestart(stream, VK_INDEX_TYPE_UINT16).size() == 2u);
        auto pipeline = Flat(kStrip).SetPrimitiveRestart(true).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const auto px = FRG::Test::Draw(*canvas, *pipeline, [&](VkCommandBuffer cb) {
            const VkBuffer vb = vertices.Handle(); const VkDeviceSize zero = 0u;
            vkCmdBindVertexBuffers(cb, 0u, 1u, &vb, &zero);
            vkCmdBindIndexBuffer(cb, indices.Handle(), 0u, VK_INDEX_TYPE_UINT16);
            vkCmdDrawIndexed(cb, uint32_t(indices16.size()), 1u, 0u, 0, 0u);
        });
        CHECK_MESSAGE(FRG::Test::At(px, 2, 8) != FRG::Test::Rgba(0, 0, 0), "the left strip was not drawn");
        CHECK_MESSAGE(FRG::Test::At(px, 13, 8) != FRG::Test::Rgba(0, 0, 0), "the right strip was not drawn");
        CHECK_MESSAGE(FRG::Test::At(px, 8, 8) == FRG::Test::Rgba(0, 0, 0), "the gap between the strips is " << FRG::Test::Hex(FRG::Test::At(px, 8, 8)));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
