// Lesson 91's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 91 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/MeshShading/Meshlets.cpp), which is linked first, so the answer's
// definitions are what runs. Nothing here needs a GPU. Built with cl (MSVC 19.51) and TestEngine.bat's flags, no
// optimisation, as the tests are: the last check of byhand_step9 (a dot that rounds past 1) depends on that.
#include <MeshShading/Meshlets.hpp>
#include "trace_support.hpp"

#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

using namespace FRG::MeshShading;

namespace
{
// The tests' strip of quads along x (Test91Meshlets.cpp's QuadStrip): 2 * quads triangles over 2 * (quads + 1) vertices.
std::vector<uint32_t> Strip(uint32_t quads)
{
    std::vector<uint32_t> idx;
    for (uint32_t q = 0; q < quads; ++q)
    {
        const uint32_t a = 2 * q, b = a + 1, c = a + 2, d = a + 3;
        idx.insert(idx.end(), {a, c, b, b, c, d});
    }
    return idx;
}

bool Is(const Meshlet& m, uint32_t vo, uint32_t vc, uint32_t to, uint32_t tc)
{
    return m.vertexOffset == vo && m.vertexCount == vc && m.triangleOffset == to && m.triangleCount == tc;
}

bool Lines(const std::vector<std::string>& p, const std::vector<std::string>& want) { return p == want; }

bool Near(float a, float b, float tolerance = 0.001f) { return std::fabs(a - b) < tolerance; }
} // namespace

// ---- Step 1: the strip of the figure, cut at 4 triangles (the same numbers as Step 7's trace)

TRACE(byhand_step1)
{
    const MeshletBuild b = BuildMeshlets(Strip(4), 64u, 4u);
    CHECK(Strip(4).size() == 24u && b.meshlets.size() == 2u);
    CHECK((b.vertices == std::vector<uint32_t>{0, 2, 1, 3, 4, 5, 4, 6, 5, 7, 8, 9}));
}

// ---- Step 7: the cut

TRACE(step7)
{
    std::vector<uint32_t> strip = {0, 2, 1, 1, 2, 3, 2, 4, 3, 3, 4, 5,    // four quads in a row, 8 triangles,
                                   4, 6, 5, 5, 6, 7, 6, 8, 7, 7, 8, 9};   // over the mesh's vertices 0 to 9
    CHECK(strip == Strip(4));
    MeshletBuild b = BuildMeshlets(strip, 64u, 4u);   // b.meshlets: 2, as the fifth triangle did not fit
    CHECK(b.meshlets.size() == 2u);
    Meshlet first = b.meshlets[0];                    // vertexOffset 0, vertexCount 6, triangleOffset 0, triangleCount 4
    CHECK(Is(first, 0u, 6u, 0u, 4u));
    Meshlet second = b.meshlets[1];                   // vertexOffset 6, vertexCount 6, triangleOffset 4, triangleCount 4
    CHECK(Is(second, 6u, 6u, 4u, 4u));
    // b.vertices: 0 2 1 3 4 5, then 4 6 5 7 8 9               12 entries: 4 and 5 are in both
    CHECK((b.vertices == std::vector<uint32_t>{0, 2, 1, 3, 4, 5, 4, 6, 5, 7, 8, 9}));
    // b.triangles: 0 1 2, 2 1 3, 1 4 3, 3 4 5, then the same   24 bytes: 3 a triangle
    CHECK((b.triangles == std::vector<uint8_t>{0, 1, 2, 2, 1, 3, 1, 4, 3, 3, 4, 5, 0, 1, 2, 2, 1, 3, 1, 4, 3, 3, 4, 5}));
}

TRACE(byhand_step7)
{
    // The table's rows, each a test's
    const MeshletBuild two = BuildMeshlets(Strip(2), 64u, 124u);
    CHECK(two.meshlets.size() == 1u && Is(two.meshlets[0], 0u, 6u, 0u, 4u));
    const MeshletBuild repeat = BuildMeshlets({0u, 1u, 2u, 3u, 3u, 4u}, 5u, 124u);
    CHECK(repeat.meshlets.size() == 1u && repeat.meshlets[0].vertexCount == 5u);
    CHECK((repeat.triangles == std::vector<uint8_t>{0, 1, 2, 3, 3, 4}));
    WRONG("repeat_twice", repeat.meshlets.size() == 2u && repeat.meshlets[0].vertexCount == 3u && repeat.meshlets[1].vertexCount == 2u);
    const MeshletBuild quad = BuildMeshlets(Strip(1), 64u, 124u);
    CHECK(quad.meshlets.size() == 1u && quad.meshlets[0].vertexCount == 4u);
    WRONG("not_looked_up", quad.meshlets.size() == 1u && quad.meshlets[0].vertexCount == 6u);
    const MeshletBuild ten = BuildMeshlets(Strip(10), 64u, 8u);
    CHECK(ten.meshlets.size() == 3u && ten.meshlets[0].triangleCount == 8u && ten.meshlets[1].triangleCount == 8u &&
          ten.meshlets[2].triangleCount == 4u);
    const MeshletBuild six = BuildMeshlets(Strip(4), 6u, 124u);
    CHECK(six.meshlets.size() == 2u && Is(six.meshlets[0], 0u, 6u, 0u, 4u) && Is(six.meshlets[1], 6u, 6u, 4u, 4u));
    WRONG("vertex_limit_ignored", six.meshlets.size() == 1u && six.meshlets[0].vertexCount == 10u);
    CHECK(BuildMeshlets(Strip(2), 300u, 124u).meshlets.empty() && BuildMeshlets(Strip(2), 0u, 124u).meshlets.empty() &&
          BuildMeshlets(Strip(2), 2u, 124u).meshlets.empty() && BuildMeshlets(Strip(2), 64u, 0u).meshlets.empty());
    const MeshletBuild three = BuildMeshlets(Strip(2), 3u, 124u);
    CHECK(three.meshlets.size() == 4u && Is(three.meshlets[0], 0u, 3u, 0u, 1u) && Is(three.meshlets[1], 3u, 3u, 1u, 1u) &&
          Is(three.meshlets[2], 6u, 3u, 2u, 1u) && Is(three.meshlets[3], 9u, 3u, 3u, 1u));   // four: one triangle each
    CHECK(BuildMeshlets({}, 64u, 124u).meshlets.empty());
    CHECK(BuildMeshlets({0u, 1u, 2u, 3u}, 64u, 124u).meshlets.size() == 1u && BuildMeshlets({0u, 1u, 2u, 3u}, 64u, 124u).triangles.size() == 3u);
    // Also required: the last one or two indices make no triangle; two of them here
    CHECK(BuildMeshlets({0u, 1u, 2u, 3u, 4u}, 64u, 124u).meshlets.size() == 1u &&
          BuildMeshlets({0u, 1u, 2u, 3u, 4u}, 64u, 124u).triangles.size() == 3u);
    // By hand: the map kept from meshlet 0, and the triangle offset in bytes, on Step 7's strip
    const MeshletBuild b = BuildMeshlets(Strip(4), 64u, 4u);
    CHECK(b.meshlets.size() == 2u && b.meshlets[1].vertexCount == 6u && b.vertices.size() == 12u);
    WRONG("map_kept", b.meshlets.size() == 2u && b.meshlets[1].vertexCount == 4u && b.vertices.size() == 10u);
    WRONG("map_kept", b.triangles[12] == 4u && b.triangles[13] == 0u && b.triangles[14] == 5u);
    WRONG("map_kept", (std::vector<uint32_t>(b.vertices.begin() + 6, b.vertices.end()) == std::vector<uint32_t>{6, 7, 8, 9}));
    WRONG("offset_bytes", b.meshlets.size() == 2u && b.meshlets[1].triangleOffset == 12u && b.triangles.size() == 24u);
    // By hand: a vertex limit of 2 let through
    const MeshletBuild limit2 = BuildMeshlets(Strip(2), 2u, 124u);
    WRONG("under_3", limit2.meshlets.size() == 5u && Is(limit2.meshlets[0], 0u, 0u, 0u, 0u) && limit2.meshlets[1].vertexCount == 3u &&
                     limit2.meshlets[4].vertexCount == 3u);
}

// ---- Step 8: the check

TRACE(step8)
{
    std::vector<uint32_t> strip = Strip(4);   //~
    MeshletBuild b = BuildMeshlets(strip, 64u, 4u);                         // Step 7's two meshlets
    std::vector<std::string> p = ValidateMeshlets(b, strip, 10u, 64u, 4u);  // p: empty, a right build
    CHECK(p.empty());
    b.triangles[12] = 60u;                                                  // meshlet 1's first local index, was 0
    p = ValidateMeshlets(b, strip, 10u, 64u, 4u);                           // p: two lines
    // "meshlet 1, triangle 0: local index 60, past its 6 vertices"
    // "the meshlets do not give the mesh's triangles back: index 12 is 4294967295, not 4"
    CHECK(Lines(p, {"meshlet 1, triangle 0: local index 60, past its 6 vertices",
                    "the meshlets do not give the mesh's triangles back: index 12 is 4294967295, not 4"}));
    WRONG("no_entry", Lines(p, {"meshlet 1, triangle 0: local index 60, past its 6 vertices", "the meshlets hold 7 triangles, the mesh 8"}));
    WRONG("tri_in_build", p.size() == 2u && p[0] == "meshlet 1, triangle 4: local index 60, past its 6 vertices");
}

TRACE(byhand_step8)
{
    const std::vector<uint32_t> strip = Strip(4);
    const MeshletBuild b = BuildMeshlets(strip, 64u, 4u);
    const MeshletBuild whole = BuildMeshlets(strip, 64u, 124u);   // one meshlet: 10 vertices, 8 triangles
    CHECK(whole.meshlets.size() == 1u && Is(whole.meshlets[0], 0u, 10u, 0u, 8u));
    // the table's rows, each a test's
    CHECK(Lines(ValidateMeshlets(whole, strip, 10u, 4u, 124u), {"meshlet 0: 10 vertices, more than 4"}));
    CHECK(Lines(ValidateMeshlets(whole, strip, 10u, 64u, 3u), {"meshlet 0: 8 triangles, more than 3"}));
    MeshletBuild bytes = b;
    bytes.meshlets[1].triangleOffset = 12u;
    CHECK(Lines(ValidateMeshlets(bytes, strip, 10u, 64u, 4u),
                {"meshlet 1: 4 triangles from 12, past the build's 8", "the meshlets hold 4 triangles, the mesh 8"}));
    MeshletBuild far = b;
    far.meshlets[1].vertexOffset = 10u;
    CHECK(Lines(ValidateMeshlets(far, strip, 10u, 64u, 4u),
                {"meshlet 1: 6 vertices from 10, past the build's 12", "the meshlets hold 4 triangles, the mesh 8"}));
    MeshletBuild v99 = whole;
    v99.vertices[0] = 99u;
    CHECK(Lines(ValidateMeshlets(v99, strip, 10u, 64u, 124u),
                {"meshlet 0: vertex 99, past the mesh's 10", "the meshlets do not give the mesh's triangles back: index 0 is 99, not 0"}));
    MeshletBuild shorter = whole;
    shorter.meshlets[0].triangleCount = 7u;
    CHECK(Lines(ValidateMeshlets(shorter, strip, 10u, 64u, 124u), {"the meshlets hold 7 triangles, the mesh 8"}));
    MeshletBuild swapped = whole;
    std::swap(swapped.triangles[0], swapped.triangles[1]);
    CHECK(Lines(ValidateMeshlets(swapped, strip, 10u, 64u, 124u), {"the meshlets do not give the mesh's triangles back: index 0 is 2, not 0"}));
    const std::vector<uint32_t> long_ = Strip(25);
    CHECK(long_.size() == 150u && ValidateMeshlets(BuildMeshlets(long_, 16u, 12u), long_, 52u, 16u, 12u).empty());
    // By hand: the meshlet's own count, not the mesh's, in the limit line
    CHECK(Lines(ValidateMeshlets(b, strip, 10u, 4u, 4u), {"meshlet 0: 6 vertices, more than 4", "meshlet 1: 6 vertices, more than 4"}));
    // By hand: an offset past 2^32 when added in 32 bits
    MeshletBuild wrap = b;
    wrap.meshlets[1].vertexOffset = 4294967295u;
    CHECK(Lines(ValidateMeshlets(wrap, strip, 10u, 64u, 4u),
                {"meshlet 1: 6 vertices from 4294967295, past the build's 12", "the meshlets hold 4 triangles, the mesh 8"}));
    CHECK(uint32_t(4294967295u + 6u) == 5u);
}

// ---- Step 9: the cone

TRACE(step9)
{
    std::vector<std::array<float, 3>> flat = {{0, 0, 1}, {0, 0, 1}};   // two triangles facing away
    NormalCone cone = ComputeCone(flat);           // axis (0, 0, 1), cutoff 0: a cone of no width
    CHECK(cone.axis == (std::array<float, 3>{0, 0, 1}) && Near(cone.cutoff, 0.0f, 1e-5f));
    bool culled = ConeCulled(cone, {0, 0, 1});     // true: dot(axis, view) is 1, greater than 0
    CHECK(culled);
    std::vector<std::array<float, 3>> e(6, {0, 0, 1});                  // Step 3's E: six facing away,
    e.push_back({0.5f, 0, -0.866f});                                    // and two 150 degrees from them,
    e.push_back({-0.5f, 0, -0.866f});                                   // facing the camera
    cone = ComputeCone(e);                         // axis (0, 0, 1); smallest dot -0.866: cutoff 1
    CHECK(Near(cone.axis[0], 0.0f) && Near(cone.axis[1], 0.0f) && Near(cone.axis[2], 1.0f) && cone.cutoff == 1.0f);
    CHECK(Near(cone.axis[0] * 0.5f + cone.axis[2] * -0.866f, -0.866f) && Near(cone.axis[0] * -0.5f + cone.axis[2] * -0.866f, -0.866f));
    culled = ConeCulled(cone, {0, 0, 1});          // false: 1 is not greater than 1
    CHECK(!culled);
    WRONG("sine_past_90", culled && Near(cone.cutoff, 0.5f, 0.001f));
    WRONG("not_normalised", culled && cone.axis[2] > 4.0f && cone.cutoff == 1.0f);
}

TRACE(byhand_step9)
{
    using V3 = std::array<float, 3>;
    const V3 into{0, 0, 1}, toward{0, 0, -1};
    // the table's rows, each a test's
    const NormalCone facing = ComputeCone({V3{0, 0, -1}, V3{0, 0, -1}});
    CHECK(facing.axis == toward && Near(facing.cutoff, 0.0f, 1e-5f) && !ConeCulled(facing, into));
    const NormalCone wideFirst = ComputeCone({V3{0.5f, 0, -0.866f}, into, into, into, into, into, into});
    CHECK(wideFirst.cutoff == 1.0f);
    WRONG("last_dot", wideFirst.cutoff < 1.0f);
    const NormalCone cancel = ComputeCone({into, toward});
    CHECK(cancel.axis == into && cancel.cutoff == 1.0f && !ConeCulled(cancel, into));
    WRONG("no_axis_guard", cancel.cutoff == 0.0f && std::isnan(cancel.axis[0]));
    const NormalCone edge = ComputeCone({V3{1, 0, 0}});
    CHECK(edge.axis == (V3{1, 0, 0}) && edge.cutoff == 0.0f);
    const bool edgeCulled = ConeCulled(edge, into);
    CHECK(!edgeCulled);
    WRONG("or_equal", edgeCulled);
    const NormalCone none = ComputeCone({});
    CHECK(none.axis == into && none.cutoff == 1.0f);
    // E seen from in front: kept as well
    std::vector<V3> e(6, into);
    e.push_back({0.5f, 0, -0.866f});
    e.push_back({-0.5f, 0, -0.866f});
    CHECK(!ConeCulled(ComputeCone(e), toward));
    // By hand: the smallest dot started past 1; the test's normal (1, 7, 3) normalised, twice
    const V3 n{0.130188912f, 0.911322415f, 0.390566736f};
    const NormalCone tilted = ComputeCone({n, n});
    const float d = tilted.axis[0] * n[0] + tilted.axis[1] * n[1] + tilted.axis[2] * n[2];
    CHECK(d > 1.0f && Near(d, 1.00000012f, 1e-7f));
    const bool tiltedCulled = ConeCulled(tilted, n);
    CHECK(tilted.cutoff < 1e-3f && tiltedCulled);
    WRONG("smallest_from_max", std::isnan(tilted.cutoff) && !tiltedCulled);
    // Deeper: a cone of cutoff 1 culled along its own axis (renders/cone_round.out), built as the tests are
    const V3 a{-0.235011011f, -0.657799959f, 0.71559f}, m{0.11237707f, 0.698560774f, -0.706671298f};
    std::vector<V3> round(6, a);
    round.push_back(m);
    const NormalCone r = ComputeCone(round);
    CHECK(r.cutoff == 1.0f && ConeCulled(r, r.axis));
    CHECK(r.axis[0] * m[0] + r.axis[1] * m[1] + r.axis[2] * m[2] < 0.0f);
}
