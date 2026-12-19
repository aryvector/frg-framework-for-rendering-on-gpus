// Lesson 22's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 22 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py.
#include <Rasterizer/PrimitiveAssembly.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

using namespace FRG::Rasterizer;
using namespace FRG::Pipelines;

// The tests' short names (Test22Topology.cpp), which the page's Step 7 lists.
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

using V = std::vector<uint32_t>;
static bool Run(const std::vector<IndexRun>& runs, size_t k, uint32_t first, uint32_t count)
{
    return k < runs.size() && runs[k].first == first && runs[k].count == count;
}
static const uint32_t r = 0xFFFFFFFFu;

// ------------------------------------------------------------------------------------------------ Part 1

TRACE(byhand_step2)
{
    // Step 2: a list of 6 is 0 1 2 and 3 4 5; a strip of 0 1 2 3 is 0 1 2 and 1 2 3 before Step 3 turns it round
    CHECK(PrimitiveVertices(kTriangles, 6u, 0u) == (V{0u, 1u, 2u}) && PrimitiveVertices(kTriangles, 6u, 1u) == (V{3u, 4u, 5u}));
    CHECK(PrimitiveCount(kStrip, 4u) == 2u && PrimitiveVertices(kStrip, 4u, 1u) == (V{1u, 3u, 2u}));
    CHECK(PrimitiveVertices(kFan, 4u, 0u) == (V{1u, 2u, 0u}) && PrimitiveVertices(kFan, 4u, 1u) == (V{2u, 3u, 0u}));
    // the table's rows, for i = 0 to 4 of a draw of 20 vertices, against the formulas printed there
    for (uint32_t i = 0; i < 5u; ++i)
    {
        CHECK(PrimitiveVertices(kPoints, 20u, i) == (V{i}));
        CHECK(PrimitiveVertices(kLines, 20u, i) == (V{2u * i, 2u * i + 1u}));
        CHECK(PrimitiveVertices(kLineStrip, 20u, i) == (V{i, i + 1u}));
        CHECK(PrimitiveVertices(kTriangles, 20u, i) == (V{3u * i, 3u * i + 1u, 3u * i + 2u}));
        CHECK(PrimitiveVertices(kStrip, 20u, i) == (V{i, i + 1u + i % 2u, i + 2u - i % 2u}));
        CHECK(PrimitiveVertices(kFan, 20u, i) == (V{i + 1u, i + 2u, 0u}));
        // Step 5's table
        CHECK(PrimitiveVertices(kLinesAdj, 20u, i) == (V{4u * i, 4u * i + 1u, 4u * i + 2u, 4u * i + 3u}));
        CHECK(PrimitiveVertices(kLineStripAdj, 20u, i) == (V{i, i + 1u, i + 2u, i + 3u}));
        CHECK(PrimitiveVertices(kTrianglesAdj, 60u, i) == (V{6u * i, 6u * i + 1u, 6u * i + 2u, 6u * i + 3u, 6u * i + 4u, 6u * i + 5u}));
        CHECK(PrimitiveVertices(kPatches, 20u, i, 4u) == (V{4u * i, 4u * i + 1u, 4u * i + 2u, 4u * i + 3u}));
    }
    for (uint32_t n = 0; n < 30u; ++n)
    {
        CHECK(PrimitiveCount(kPoints, n) == n && PrimitiveCount(kLines, n) == n / 2u && PrimitiveCount(kTriangles, n) == n / 3u);
        CHECK(PrimitiveCount(kLineStrip, n) == (n >= 1u ? n - 1u : 0u));
        CHECK(PrimitiveCount(kStrip, n) == (n >= 2u ? n - 2u : 0u) && PrimitiveCount(kFan, n) == (n >= 2u ? n - 2u : 0u));
        CHECK(PrimitiveCount(kLinesAdj, n) == n / 4u && PrimitiveCount(kTrianglesAdj, n) == n / 6u);
        CHECK(PrimitiveCount(kLineStripAdj, n) == (n >= 3u ? n - 3u : 0u));
        CHECK(PrimitiveCount(kStripAdj, n) == (n >= 4u ? (n - 4u) / 2u : 0u));
        CHECK(PrimitiveCount(kPatches, n, 3u) == n / 3u);
    }
    // a list of 7: 2 triangles; 100 triangles: 102 vertices as a strip, 300 as a list
    CHECK(PrimitiveCount(kTriangles, 7u) == 2u && PrimitiveCount(kTriangles, 8u) == 2u);
    CHECK(PrimitiveCount(kStrip, 102u) == 100u && PrimitiveCount(kStrip, 101u) == 99u);
    CHECK(PrimitiveCount(kTriangles, 300u) == 100u && PrimitiveCount(kTriangles, 299u) == 99u);
    // Step 4: a fan's provoking vertex is i + 1; triangle 0 is vertex 1's, 1 vertex 2's, 2 vertex 3's; 0 provokes none
    CHECK(ProvokingVertexOf(kFan, 5u, 0u) == 1u && ProvokingVertexOf(kFan, 5u, 1u) == 2u && ProvokingVertexOf(kFan, 5u, 2u) == 3u);
    CHECK(PrimitiveCount(kFan, 5u) == 3u);
    // a strip's provoking vertex is vertex i of triangle i
    for (uint32_t i = 0; i < 3u; ++i) CHECK(ProvokingVertexOf(kStrip, 5u, i) == i);
    // Step 6's figure: {first 0, count 4} and {first 5, count 4}
    const std::vector<uint32_t> fig{0u, 1u, 2u, 3u, 0xFFFFu, 4u, 5u, 6u, 7u};
    const auto runs = SplitAtRestart(fig, VK_INDEX_TYPE_UINT16);
    CHECK(runs.size() == 2u && Run(runs, 0, 0u, 4u) && Run(runs, 1, 5u, 4u));
    CHECK(RestartIndex(VK_INDEX_TYPE_UINT16) == 0xFFFFu && RestartIndex(VK_INDEX_TYPE_UINT32) == 0xFFFFFFFFu && RestartIndex(VK_INDEX_TYPE_UINT8_EXT) == 0xFFu);
    // the At work box: with restart on, a 16-bit index names 65,535 vertices: 0 to 0xFFFE
    CHECK(0xFFFFu == 65535u);
    // Step 5's figure (adjacency): the triangle drawn is the first, third and fifth of six
    CHECK(VerticesPerPrimitive(kLinesAdj) == 4u && VerticesPerPrimitive(kTrianglesAdj) == 6u);
    // Step 10's figure: triangle 1 of 10 vertices
    CHECK(PrimitiveVertices(kStripAdj, 10u, 1u) == (V{2u, 5u, 6u, 8u, 4u, 0u}));
    CHECK(PrimitiveVertices(kStripAdj, 10u, 0u)[0] == 0u && PrimitiveVertices(kStripAdj, 10u, 2u)[0] == 4u);
}

// ------------------------------------------------------------------------------------------------ Step 8

TRACE(step8)
{
    uint32_t perLine = VerticesPerPrimitive(kLineStrip);      // 2: a line, however much it shares
    CHECK(perLine == 2u);
    uint32_t perPatch = VerticesPerPrimitive(kPatches, 4u);   // 4: the pipeline's patch size
    CHECK(perPatch == 4u);
    uint32_t triangles = PrimitiveCount(kTriangles, 7u);      // 2: the seventh vertex makes nothing
    CHECK(triangles == 2u);
    WRONG("list_rounds_up", triangles == 3u);
    uint32_t inStrip = PrimitiveCount(kStrip, 5u);            // 3: 5 - 2
    CHECK(inStrip == 3u);
    uint32_t tooFew = PrimitiveCount(kStrip, 1u);             // 0: too few for one triangle
    CHECK(tooFew == 0u);
    WRONG("strip_no_compare", tooFew == 4294967295u);
}

TRACE(step8_wrap)
{
    uint32_t one = 1u;
    uint32_t wrapped = one - 2u;     // 4294967295, not -1
    CHECK(wrapped == 4294967295u);
}

TRACE(byhand_step8)
{
    // further cases
    CHECK(VerticesPerPrimitive(kStripAdj) == 6u);
    CHECK(VerticesPerPrimitive(kFan) == 3u && VerticesPerPrimitive(kLinesAdj) == 4u);
    CHECK(PrimitiveCount(kLinesAdj, 9u) == 2u && PrimitiveCount(kLineStripAdj, 2u) == 0u);
    CHECK(VerticesPerPrimitive(VK_PRIMITIVE_TOPOLOGY_MAX_ENUM) == 0u);
    CHECK(PrimitiveCount(kLineStrip, 0u) == 0u);
    CHECK(PrimitiveCount(kStripAdj, 10u) == 3u);
    WRONG("stripadj_no_halve", PrimitiveCount(kStripAdj, 10u) == 6u);
    CHECK(PrimitiveCount(kStripAdj, 5u) == 0u);
    CHECK(PrimitiveCount(kPatches, 10u, 3u) == 3u);
    CHECK(PrimitiveCount(kPatches, 10u, 0u) == 0u);
    // the contract's other counts by Steps 2 and 5
    CHECK(VerticesPerPrimitive(kPoints) == 1u && VerticesPerPrimitive(kLines) == 2u && VerticesPerPrimitive(kTriangles) == 3u);
    CHECK(VerticesPerPrimitive(kStrip) == 3u && VerticesPerPrimitive(kFan) == 3u && VerticesPerPrimitive(kLineStripAdj) == 4u);
    // Q4: 3 vertices as a strip with adjacency: 0; halved without the compare: 2147483647
    CHECK(PrimitiveCount(kStripAdj, 3u) == 0u);
    WRONG("stripadj_no_compare", PrimitiveCount(kStripAdj, 3u) == 2147483647u);
    CHECK((3u - 4u) / 2u == 2147483647u && 3u - 4u == 4294967295u);
    // Also required: an unknown topology counts 0
    CHECK(PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_MAX_ENUM, 5u) == 0u);
}

// ------------------------------------------------------------------------------------------------ Step 9

TRACE(step9)
{
    std::vector<uint32_t> t1 = PrimitiveVertices(kTriangles, 7u, 1u);     // {3, 4, 5}
    CHECK(t1 == (V{3u, 4u, 5u}));
    std::vector<uint32_t> s1 = PrimitiveVertices(kStrip, 5u, 1u);         // {1, 3, 2}: odd, so turned round
    CHECK(s1 == (V{1u, 3u, 2u}));
    WRONG("strip_plain", s1 == (V{1u, 2u, 3u}));
    std::vector<uint32_t> f0 = PrimitiveVertices(kFan, 5u, 0u);           // {1, 2, 0}: the shared vertex last
    CHECK(f0 == (V{1u, 2u, 0u}));
    WRONG("fan_shared_first", f0 == (V{0u, 1u, 2u}));
    std::vector<uint32_t> none = PrimitiveVertices(kTriangles, 7u, 2u);   // {}: 7 vertices make only 2 triangles
    CHECK(none.empty());
    WRONG("vertices_no_exist", none == (V{6u, 7u, 8u}));
}

TRACE(byhand_step9)
{
    CHECK(0u % 2u == 0u && 1u % 2u == 1u && 2u % 2u == 0u);
    CHECK(PrimitiveVertices(kPoints, 5u, 3u) == (V{3u}));
    CHECK(PrimitiveVertices(kLines, 6u, 2u) == (V{4u, 5u}));
    CHECK(PrimitiveVertices(kLineStrip, 5u, 1u) == (V{1u, 2u}));
    CHECK(PrimitiveVertices(kStrip, 5u, 0u) == (V{0u, 1u, 2u}) && PrimitiveVertices(kStrip, 5u, 2u) == (V{2u, 3u, 4u}));
    CHECK(PrimitiveVertices(kFan, 5u, 2u) == (V{3u, 4u, 0u}));
    CHECK(PrimitiveVertices(kPatches, 9u, 1u, 3u) == (V{3u, 4u, 5u}));
    WRONG("patch_from_i", PrimitiveVertices(kPatches, 9u, 1u, 3u) == (V{1u, 2u, 3u}));
    CHECK(PrimitiveVertices(kStrip, 5u, 3u).empty());
}

// ------------------------------------------------------------------------------------------------ Step 10

TRACE(step10)
{
    std::vector<uint32_t> line1 = PrimitiveVertices(kLinesAdj, 8u, 1u);   // {4, 5, 6, 7}
    CHECK(line1 == (V{4u, 5u, 6u, 7u}));
    std::vector<uint32_t> alone = PrimitiveVertices(kStripAdj, 6u, 0u);   // {0, 1, 2, 5, 4, 3}: one triangle alone
    CHECK(alone == (V{0u, 1u, 2u, 5u, 4u, 3u}));
    WRONG("adj_alone_as_first", alone == (V{0u, 1u, 2u, 6u, 4u, 3u}));
    std::vector<uint32_t> mid1 = PrimitiveVertices(kStripAdj, 10u, 1u);   // {2, 5, 6, 8, 4, 0}: the figure's triangle 1
    CHECK(mid1 == (V{2u, 5u, 6u, 8u, 4u, 0u}));
    WRONG("adj_odd_even_swapped", mid1 == (V{2u, 0u, 4u, 8u, 6u, 5u}));
}

TRACE(byhand_step10)
{
    // the six-case table, written out and compared with the answer for every triangle of strips of 6 to 30 vertices
    for (uint32_t n = 6u; n <= 30u; ++n)
    {
        const uint32_t tris = PrimitiveCount(kStripAdj, n);
        for (uint32_t i = 0; i < tris; ++i)
        {
            const uint32_t v = 2u * i;
            V want;
            if (tris == 1u) want = {0u, 1u, 2u, 5u, 4u, 3u};
            else if (i == 0u) want = {v, v + 1u, v + 2u, v + 6u, v + 4u, v + 3u};
            else if (i < tris - 1u && i % 2u == 1u) want = {v, v + 3u, v + 4u, v + 6u, v + 2u, v - 2u};
            else if (i < tris - 1u) want = {v, v - 2u, v + 2u, v + 6u, v + 4u, v + 3u};
            else if (i % 2u == 1u) want = {v, v + 3u, v + 4u, v + 5u, v + 2u, v - 2u};
            else want = {v, v - 2u, v + 2u, v + 5u, v + 4u, v + 3u};
            CHECK(PrimitiveVertices(kStripAdj, n, i) == want);
        }
    }
    // further cases
    CHECK(PrimitiveVertices(kLineStripAdj, 5u, 1u) == (V{1u, 2u, 3u, 4u}));
    WRONG("linestripadj_as_list", PrimitiveVertices(kLineStripAdj, 5u, 1u) == (V{4u, 5u, 6u, 7u}));
    CHECK(PrimitiveVertices(kTrianglesAdj, 12u, 1u) == (V{6u, 7u, 8u, 9u, 10u, 11u}));
    CHECK(PrimitiveVertices(kStripAdj, 10u, 0u) == (V{0u, 1u, 2u, 6u, 4u, 3u}));
    CHECK(PrimitiveVertices(kStripAdj, 12u, 2u) == (V{4u, 2u, 6u, 10u, 8u, 7u}) && PrimitiveCount(kStripAdj, 12u) == 4u);
    CHECK(PrimitiveVertices(kStripAdj, 12u, 3u) == (V{6u, 9u, 10u, 11u, 8u, 4u}));
    // Q1: triangle 2 of 10 is the last of 3, even
    CHECK(PrimitiveCount(kStripAdj, 10u) == 3u && PrimitiveVertices(kStripAdj, 10u, 2u) == (V{4u, 2u, 6u, 9u, 8u, 7u}));
    WRONG("adj_last_v6", PrimitiveVertices(kStripAdj, 10u, 2u) == (V{4u, 2u, 6u, 10u, 8u, 7u}));
    // Q4: the swapped version draws 2 4 6 where the answer draws 2 6 4, across the same edges from the same neighbours
    const V good = PrimitiveVertices(kStripAdj, 10u, 1u);
    CHECK(good[0] == 2u && good[2] == 6u && good[4] == 4u && good[1] == 5u && good[3] == 8u && good[5] == 0u);
}

// ------------------------------------------------------------------------------------------------ Step 11

TRACE(step11)
{
    std::optional<uint32_t> fan1 = ProvokingVertexOf(kFan, 5u, 1u);           // 2: vertex i + 1, not the shared 0
    CHECK(fan1 == 2u);
    std::optional<uint32_t> s1 = ProvokingVertexOf(kStrip, 5u, 1u);           // 1: the first of {1, 3, 2}
    CHECK(s1 == 1u && PrimitiveVertices(kStrip, 5u, 1u) == (V{1u, 3u, 2u}));
    std::optional<uint32_t> s1Last = ProvokingVertexOf(kStrip, 5u, 1u, ProvokingVertex::Last);   // 3
    CHECK(s1Last == 3u);
    WRONG("provoking_from_list", s1Last == 2u);
    std::optional<uint32_t> patch = ProvokingVertexOf(kPatches, 9u, 0u, ProvokingVertex::First, 3u);   // empty
    CHECK(!patch.has_value());
}

TRACE(byhand_step11)
{
    const auto L = ProvokingVertex::Last;
    CHECK(ProvokingVertexOf(kPoints, 5u, 4u) == 4u && ProvokingVertexOf(kPoints, 5u, 4u, L) == 4u);
    WRONG("point_last_i1", ProvokingVertexOf(kPoints, 5u, 4u, L) == 5u);
    CHECK(ProvokingVertexOf(kLines, 6u, 1u) == 2u && ProvokingVertexOf(kLines, 6u, 1u, L) == 3u);
    CHECK(ProvokingVertexOf(kLineStrip, 5u, 2u) == 2u && ProvokingVertexOf(kLineStrip, 5u, 2u, L) == 3u);
    CHECK(!ProvokingVertexOf(kStrip, 2u, 0u, L).has_value());
    CHECK(ProvokingVertexOf(kTriangles, 6u, 1u) == 3u && ProvokingVertexOf(kTriangles, 6u, 1u, L) == 5u);
    CHECK(ProvokingVertexOf(kFan, 5u, 1u) == 2u && ProvokingVertexOf(kFan, 5u, 1u, L) == 3u);
    WRONG("provoking_from_list", ProvokingVertexOf(kFan, 5u, 1u, L) == 0u);
    CHECK(ProvokingVertexOf(kLinesAdj, 8u, 1u) == 5u && ProvokingVertexOf(kLinesAdj, 8u, 1u, L) == 6u);
    WRONG("provoking_from_list", ProvokingVertexOf(kLinesAdj, 8u, 1u) == 4u);
    CHECK(ProvokingVertexOf(kLineStripAdj, 5u, 0u) == 1u && ProvokingVertexOf(kLineStripAdj, 5u, 0u, L) == 2u);
    CHECK(ProvokingVertexOf(kTrianglesAdj, 12u, 1u) == 6u && ProvokingVertexOf(kTrianglesAdj, 12u, 1u, L) == 10u);
    CHECK(ProvokingVertexOf(kStripAdj, 10u, 1u) == 2u && ProvokingVertexOf(kStripAdj, 10u, 1u, L) == 6u);
    CHECK(!ProvokingVertexOf(kTriangles, 6u, 2u).has_value() && !ProvokingVertexOf(kTriangles, 6u, 2u, L).has_value());
    WRONG("provoking_no_exist", ProvokingVertexOf(kTriangles, 6u, 2u) == 6u);
    // Also required: a patch not refused before the switch still gives nothing, by either rule (no test can tell)
    WRONG("provoking_patch_default", !ProvokingVertexOf(kPatches, 9u, 0u, ProvokingVertex::First, 3u).has_value() && !ProvokingVertexOf(kPatches, 9u, 1u, L, 3u).has_value());
    // the contract: first rule a vertex of the primitive drawn, never a neighbour; last rule its highest-numbered
    for (VkPrimitiveTopology t : {kPoints, kLines, kLineStrip, kTriangles, kStrip, kFan, kLinesAdj, kLineStripAdj, kTrianglesAdj, kStripAdj})
        for (uint32_t i = 0; i < PrimitiveCount(t, 24u); ++i)
        {
            V all = PrimitiveVertices(t, 24u, i), drawn;
            const uint32_t per = VerticesPerPrimitive(t);
            if (per == 4u) drawn = {all[1], all[2]};
            else if (per == 6u) drawn = {all[0], all[2], all[4]};
            else drawn = all;
            CHECK(ProvokingVertexOf(t, 24u, i) == drawn[0]);
            CHECK(ProvokingVertexOf(t, 24u, i, L) == *std::max_element(drawn.begin(), drawn.end()));
        }
    // the patch, by either rule, and past the end
    CHECK(!ProvokingVertexOf(kPatches, 9u, 0u, L, 3u).has_value() && !ProvokingVertexOf(kStrip, 2u, 0u).has_value());
}

// ------------------------------------------------------------------------------------------------ Step 12

TRACE(step12)
{
    uint32_t r16 = RestartIndex(VK_INDEX_TYPE_UINT16);                          // 0xFFFF
    CHECK(r16 == 0xFFFFu);
    std::vector<uint32_t> stream{0u, 1u, 2u, 0xFFFFu, 3u, 4u, 5u};
    std::vector<IndexRun> as16 = SplitAtRestart(stream, VK_INDEX_TYPE_UINT16);   // {0, 3} and {4, 3}
    CHECK(as16.size() == 2u && Run(as16, 0, 0u, 3u) && Run(as16, 1, 4u, 3u));
    WRONG("split_restart_in_next", as16.size() == 2u && Run(as16, 0, 0u, 3u) && Run(as16, 1, 3u, 4u));
    WRONG("split_stops_early", as16.size() == 1u && Run(as16, 0, 0u, 3u));
    std::vector<IndexRun> as32 = SplitAtRestart(stream, VK_INDEX_TYPE_UINT32);   // {0, 7}: here 0xFFFF is a vertex
    CHECK(as32.size() == 1u && Run(as32, 0, 0u, 7u));
    bool fan = RestartAllowedWithoutFeature(kFan);                               // true
    CHECK(fan);
    bool list = RestartAllowedWithoutFeature(kTriangles);                        // false
    CHECK(!list);
}

TRACE(byhand_step12)
{
    CHECK(RestartIndex(VK_INDEX_TYPE_UINT32) == 0xFFFFFFFFu);
    CHECK(RestartIndex(VK_INDEX_TYPE_UINT8_EXT) == 0xFFu);
    CHECK(RestartIndex(VK_INDEX_TYPE_NONE_KHR) == 0u);
    const std::vector<uint32_t> ends{r, 0u, 1u, 2u, r, r, 3u, 4u, 5u, r};
    const auto e = SplitAtRestart(ends, VK_INDEX_TYPE_UINT32);
    CHECK(e.size() == 2u && Run(e, 0, 1u, 3u) && Run(e, 1, 6u, 3u));
    WRONG("split_empty_kept", e.size() == 5u && Run(e, 0, 0u, 0u) && Run(e, 1, 1u, 3u) && Run(e, 2, 5u, 0u) && Run(e, 3, 6u, 3u) && Run(e, 4, 10u, 0u));
    const auto plain = SplitAtRestart(std::vector<uint32_t>{0u, 1u, 2u, 3u}, VK_INDEX_TYPE_UINT32);
    CHECK(plain.size() == 1u && Run(plain, 0, 0u, 4u));
    CHECK(SplitAtRestart(std::vector<uint32_t>{}, VK_INDEX_TYPE_UINT32).empty());
    const auto zeros = SplitAtRestart(std::vector<uint32_t>{0u, 1u, 0u, 2u}, VK_INDEX_TYPE_NONE_KHR);
    CHECK(zeros.size() == 1u && Run(zeros, 0, 0u, 4u));
    WRONG("split_no_zero_check", zeros.size() == 2u && Run(zeros, 0, 1u, 1u) && Run(zeros, 1, 3u, 1u));
    CHECK(!RestartAllowedWithoutFeature(kPoints));
    // the contract: the five strips and fans only
    for (VkPrimitiveTopology t : {kLineStrip, kStrip, kFan, kLineStripAdj, kStripAdj}) CHECK(RestartAllowedWithoutFeature(t));
    for (VkPrimitiveTopology t : {kPoints, kLines, kTriangles, kLinesAdj, kTrianglesAdj, kPatches}) CHECK(!RestartAllowedWithoutFeature(t));
    // Q1: 32-bit restarts, compared with 0xFFFF
    const std::vector<uint32_t> s32{0u, 1u, 2u, r, 3u, 4u, 5u};
    const auto q1 = SplitAtRestart(s32, VK_INDEX_TYPE_UINT32);
    CHECK(q1.size() == 2u && Run(q1, 0, 0u, 3u) && Run(q1, 1, 4u, 3u));
    WRONG("split_fixed_ffff", q1.size() == 1u && Run(q1, 0, 0u, 7u));
    // Q6: a uint32_t at 0xFFFFFFFF, plus 1
    uint32_t k = 0xFFFFFFFFu;
    ++k;
    CHECK(k == 0u);
}

// ------------------------------------------------------------------------------------------------ Step 13

static bool HasRestart(const std::vector<std::string>& ps)
{
    return std::any_of(ps.begin(), ps.end(), [](const std::string& p) { return p.find("primitive restart") != std::string::npos; });
}

TRACE(step13)
{
    GraphicsPipelineBuilder b;
    b.AddShader("a.vert").AddShader("a.frag").AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);   // complete: no problem
    CHECK(b.Validate().empty());
    b.SetTopology(kTriangles).SetPrimitiveRestart(true);    // a list, restart on
    std::vector<std::string> listProblems = b.Validate();   // one problem, holding "primitive restart"
    CHECK(listProblems.size() == 1u && HasRestart(listProblems));
    b.SetTopology(kStrip);                                  // a strip, restart still on
    std::vector<std::string> stripProblems = b.Validate();  // empty
    CHECK(stripProblems.empty());
    WRONG("validate_all", stripProblems.size() == 1u && HasRestart(stripProblems));
}

TRACE(byhand_step13)
{
    // a fan with restart on adds nothing either; restart off with a list adds nothing
    GraphicsPipelineBuilder b;
    b.AddShader("a.vert").AddShader("a.frag").AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).SetTopology(kFan).SetPrimitiveRestart(true);
    CHECK(b.Validate().empty());
    b.SetTopology(kTriangles).SetPrimitiveRestart(false);
    CHECK(b.Validate().empty());
    // either order of the two setters gives the same answer
    GraphicsPipelineBuilder c;
    c.AddShader("a.vert").AddShader("a.frag").AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).SetPrimitiveRestart(true).SetTopology(kPatches);
    CHECK(HasRestart(c.Validate()));
}
