// Lesson 92's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 92 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/MeshShading/MeshletStats.cpp), which is linked first, so the
// answer's definitions are what runs. BuildMeshlets is Lesson 91's, from the reference engine.
// QuadStrip, Cubes and GridIndices are the tests' helpers (frg/tests/Test92MeshletStats.cpp), copied.
#include <MeshShading/MeshletStats.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <vector>

using namespace FRG::MeshShading;

namespace
{
std::vector<uint32_t> QuadStrip(uint32_t quads)
{
    std::vector<uint32_t> idx;
    for (uint32_t q = 0; q < quads; ++q)
    {
        const uint32_t a = 2u * q, b = a + 1u, c = a + 2u, d = a + 3u;
        idx.insert(idx.end(), {a, c, b, b, c, d});
    }
    return idx;
}

std::vector<uint32_t> GridIndices(uint32_t n, bool tiled)
{
    std::vector<uint32_t> idx;
    auto quad = [&](uint32_t x, uint32_t y) {
        const uint32_t a = y * (n + 1u) + x, b = a + 1u, c = a + n + 1u, d = c + 1u;
        idx.insert(idx.end(), {a, c, b, b, c, d});
    };
    const uint32_t step = tiled ? 7u : n;
    for (uint32_t ty = 0; ty < n; ty += tiled ? 7u : 1u)
        for (uint32_t tx = 0; tx < n; tx += step)
            for (uint32_t y = ty; y < std::min(ty + (tiled ? 7u : 1u), n); ++y)
                for (uint32_t x = tx; x < std::min(tx + step, n); ++x) quad(x, y);
    return idx;
}

std::vector<uint32_t> Cubes(uint32_t count)
{
    std::vector<uint32_t> idx;
    for (uint32_t c = 0; c < count; ++c)
        for (uint32_t f = 0; f < 6u; ++f)
        {
            const uint32_t a = c * 24u + f * 4u;
            idx.insert(idx.end(), {a, a + 1u, a + 2u, a, a + 2u, a + 3u});
        }
    return idx;
}

bool Near(float a, float b, float tolerance = 1e-5f) { return std::abs(a - b) < tolerance; }

// The mesh vertices one meshlet's list names, as a set.
std::set<uint32_t> ListOf(const MeshletBuild& b, size_t k)
{
    const Meshlet& m = b.meshlets[k];
    return {b.vertices.begin() + m.vertexOffset, b.vertices.begin() + m.vertexOffset + m.vertexCount};
}

bool Counts(const MeshletStats& s, uint32_t meshlets, uint32_t triangles, uint32_t emitted, uint32_t unique)
{
    return s.meshlets == meshlets && s.triangles == triangles && s.emittedVertices == emitted && s.uniqueVertices == unique;
}
} // namespace

// ---- Step 8: the counts

TRACE(step8)
{
    std::vector<uint32_t> strip = QuadStrip(4u);              // the figure's four quads: 8 triangles, vertices 0 to 9
    CHECK(strip.size() == 24u && *std::max_element(strip.begin(), strip.end()) == 9u);
    MeshletBuild one = BuildMeshlets(strip, 64u, 124u);       // 1 meshlet; its list: vertices 0 to 9
    CHECK((one.meshlets.size() == 1u && one.vertices.size() == 10u && ListOf(one, 0) == std::set<uint32_t>{0, 1, 2, 3, 4, 5, 6, 7, 8, 9}));
    MeshletStats a = ComputeMeshletStats(one, 124u, 32u);     // a: meshlets 1, triangles 8, emittedVertices 10, uniqueVertices 10
    CHECK(Counts(a, 1u, 8u, 10u, 10u));
    MeshletBuild two = BuildMeshlets(strip, 64u, 4u);         // 2 meshlets; their lists: 0 to 5, and 4 to 9
    CHECK(two.meshlets.size() == 2u && two.vertices.size() == 12u);
    CHECK((ListOf(two, 0) == std::set<uint32_t>{0, 1, 2, 3, 4, 5} && ListOf(two, 1) == std::set<uint32_t>{4, 5, 6, 7, 8, 9}));
    MeshletStats b = ComputeMeshletStats(two, 4u, 32u);       // b: meshlets 2, triangles 8, emittedVertices 12, uniqueVertices 10
    CHECK(Counts(b, 2u, 8u, 12u, 10u));
    WRONG("unique_size", b.uniqueVertices == 12u);            // By hand: the list's length counted as the mesh's vertices
}

// Step 8's table of counts, and its lanes table (the lanes are read back through Step 9's vertexLaneUse).
TRACE(byhand_step8)
{
    const MeshletStats rows = ComputeMeshletStats(BuildMeshlets(GridIndices(64u, false), 64u, 124u), 124u, 32u);
    CHECK(Counts(rows, 135u, 8192u, 8582u, 4225u));
    const MeshletStats tiles = ComputeMeshletStats(BuildMeshlets(GridIndices(64u, true), 64u, 124u), 124u, 32u);
    CHECK(Counts(tiles, 92u, 8192u, 5845u, 4225u));
    const MeshletStats empty = ComputeMeshletStats(MeshletBuild{}, 124u, 32u);
    CHECK(Counts(empty, 0u, 0u, 0u, 0u) && empty.duplication == 0.0f && empty.triangleFill == 0.0f && empty.vertexLaneUse == 0.0f);
    WRONG("empty_not_returned", std::isnan(empty.triangleFill));   // 0 over 0 meshlets times 124
    WRONG("empty_not_returned", empty.duplication == 0.0f && empty.vertexLaneUse == 0.0f);   // only the fill goes wrong

    // lanes: one cube, 24 vertices on 32: one pass, 32 lanes
    const MeshletStats cube = ComputeMeshletStats(BuildMeshlets(Cubes(1u), 64u, 124u), 124u, 32u);
    CHECK(cube.meshlets == 1u && cube.emittedVertices == 24u && Near(cube.vertexLaneUse, 24.0f / 32.0f));
    WRONG("lanes_down", cube.vertexLaneUse == 0.0f);         // 24 / 32 rounds down to 0 passes: no lanes, the ratio left 0
    // 40 vertices (19 quads) on 32: two passes, 64 lanes
    const MeshletStats forty = ComputeMeshletStats(BuildMeshlets(QuadStrip(19u), 64u, 124u), 124u, 32u);
    CHECK(forty.meshlets == 1u && forty.emittedVertices == 40u && Near(forty.vertexLaneUse, 40.0f / 64.0f));
    WRONG("lanes_down", Near(forty.vertexLaneUse, 40.0f / 32.0f));   // one pass: 1.25, more vertices than lanes
    // two meshlets of 6 on 32: a pass each, 64 lanes
    const MeshletStats two = ComputeMeshletStats(BuildMeshlets(QuadStrip(4u), 64u, 4u), 4u, 32u);
    CHECK(two.meshlets == 2u && two.emittedVertices == 12u && Near(two.vertexLaneUse, 12.0f / 64.0f));
    WRONG("lanes_whole_build", Near(two.vertexLaneUse, 12.0f / 32.0f));   // 12 rounded up once: 32 lanes
    // two meshlets of 6 on 4: two passes each, 16 lanes
    const MeshletStats twoBy4 = ComputeMeshletStats(BuildMeshlets(QuadStrip(4u), 64u, 4u), 4u, 4u);
    CHECK(twoBy4.meshlets == 2u && twoBy4.emittedVertices == 12u && Near(twoBy4.vertexLaneUse, 12.0f / 16.0f));
    WRONG("lanes_down", Near(twoBy4.vertexLaneUse, 12.0f / 8.0f));          // 6 / 4 rounds down to 1 pass each: 8 lanes
    WRONG("lanes_whole_build", Near(twoBy4.vertexLaneUse, 1.0f));           // 12 rounded up once on 4: 12 lanes
    // 10 vertices on 4294967295 invocations: one pass of 4294967295 lanes
    const MeshletStats huge = ComputeMeshletStats(BuildMeshlets(QuadStrip(4u), 64u, 124u), 124u, 0xFFFFFFFFu);
    CHECK(huge.vertexLaneUse > 0.0f && Near(huge.vertexLaneUse, 10.0f / 4294967295.0f, 1e-12f));
    CHECK(uint32_t(10u + 0xFFFFFFFFu - 1u) == 8u && uint32_t(10u + 0xFFFFFFFFu - 1u) / 0xFFFFFFFFu == 0u);   // in 32 bits: 8, then 0 passes
    WRONG("lanes_32", huge.vertexLaneUse == 0.0f);
    // 0 invocations: no lanes at all
    const MeshletStats none = ComputeMeshletStats(BuildMeshlets(QuadStrip(4u), 64u, 124u), 124u, 0u);
    CHECK(none.emittedVertices == 10u && none.vertexLaneUse == 0.0f && Near(none.duplication, 1.0f));
}

// ---- Step 9: the ratios

TRACE(step9)
{
    MeshletBuild two = BuildMeshlets(QuadStrip(4u), 64u, 4u);   //~
    MeshletStats b = ComputeMeshletStats(two, 4u, 32u);       // Step 8's strip, cut in two
    float d = b.duplication;                                  // 1.2: 12 vertices made, over the mesh's 10
    CHECK(Near(d, 1.2f));
    float f = b.triangleFill;                                 // 1: 8 triangles, over room for 2 meshlets of 4
    CHECK(Near(f, 1.0f));
    float u = b.vertexLaneUse;                                // 0.1875: 12 vertices, over 64 lanes, a pass of 32 each
    CHECK(Near(u, 0.1875f));
}

// Step 9's table, and its By-hand answers.
TRACE(byhand_step9)
{
    const MeshletStats rows = ComputeMeshletStats(BuildMeshlets(GridIndices(64u, false), 64u, 124u), 124u, 32u);
    CHECK(Near(rows.duplication, 8582.0f / 4225.0f) && Near(rows.duplication, 2.031f, 0.0005f));
    CHECK(Near(rows.triangleFill, 8192.0f / (135.0f * 124.0f)) && Near(rows.triangleFill, 0.489f, 0.0005f));
    CHECK(Near(rows.vertexLaneUse, 8582.0f / 8608.0f) && Near(rows.vertexLaneUse, 0.997f, 0.0005f));   // 134 meshlets of 64, one of 6
    WRONG("whole_numbers", rows.duplication == 2.0f);         // 8582 / 4225 in whole numbers
    WRONG("dup_inverted", Near(rows.duplication, 4225.0f / 8582.0f));
    const MeshletStats cube = ComputeMeshletStats(BuildMeshlets(Cubes(1u), 64u, 124u), 124u, 32u);
    CHECK(Near(cube.duplication, 1.0f) && Near(cube.triangleFill, 12.0f / 124.0f) && Near(cube.triangleFill, 0.097f, 0.0005f));
    CHECK(Near(cube.vertexLaneUse, 0.75f));
    const MeshletStats many = ComputeMeshletStats(BuildMeshlets(Cubes(256u), 64u, 124u), 124u, 32u);
    CHECK(many.meshlets == 96u && Near(many.duplication, 1.0f) && Near(many.triangleFill, 3072.0f / (96.0f * 124.0f)));
    CHECK(Near(many.triangleFill, 0.258f, 0.0005f) && Near(many.vertexLaneUse, 1.0f));
    WRONG("fill_one_meshlet", Near(many.triangleFill, 3072.0f / 124.0f, 0.001f));   // 24.77: the room of one meshlet
    const MeshletStats noRoom = ComputeMeshletStats(BuildMeshlets(QuadStrip(4u), 64u, 124u), 0u, 32u);
    CHECK(noRoom.triangles == 8u && noRoom.triangleFill == 0.0f);
    WRONG("fill_unguarded", std::isinf(noRoom.triangleFill));   // 8 over 0.0: infinity
    CHECK(Near(noRoom.duplication, 1.0f) && Near(noRoom.vertexLaneUse, 10.0f / 32.0f) && Near(noRoom.vertexLaneUse, 0.3125f));
    const MeshletStats noLanes = ComputeMeshletStats(BuildMeshlets(QuadStrip(4u), 64u, 124u), 124u, 0u);
    CHECK(Near(noLanes.duplication, 1.0f) && Near(noLanes.triangleFill, 8.0f / 124.0f) && Near(noLanes.triangleFill, 0.0645f, 0.00005f));
    CHECK(noLanes.vertexLaneUse == 0.0f);
    const MeshletStats empty = ComputeMeshletStats(MeshletBuild{}, 124u, 32u);
    CHECK(empty.duplication == 0.0f && empty.triangleFill == 0.0f && empty.vertexLaneUse == 0.0f);
    MeshletBuild hollow;                                      // one meshlet holding nothing
    hollow.meshlets.push_back(Meshlet{});
    const MeshletStats h = ComputeMeshletStats(hollow, 124u, 32u);
    CHECK(h.meshlets == 1u && h.duplication == 0.0f && h.triangleFill == 0.0f && h.vertexLaneUse == 0.0f);
    WRONG("dup_guard_meshlets", std::isnan(h.duplication));   // 0 over 0 uniqueVertices
    WRONG("dup_guard_meshlets", !(h.duplication < 1.0f) && !(h.duplication > 1.0f) && !(h.duplication == 1.0f));   // every comparison false
}
