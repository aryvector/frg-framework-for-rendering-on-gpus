/**
 * @file    Test91Meshlets.cpp
 * @brief   Lesson 91. Cutting a mesh into meshlets, checking the cut, and deciding which face away; the cone test on
 *          the GPU for meshlets of Lesson 91's sixteen patches.
 */
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include "Test91Spirv.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <MeshShading/Meshlets.hpp>

#include <cmath>
#include <cstring>
#include <string>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;
using namespace FRG::MeshShading;
using V3 = std::array<float, 3>;

TEST_SUITE("L91")
{

namespace
{
/// A strip of quads along x: 2 * quads triangles over 2 * (quads + 1) vertices.
std::vector<uint32_t> QuadStrip(uint32_t quads)
{
    std::vector<uint32_t> idx;
    for (uint32_t q = 0; q < quads; ++q) {
        const uint32_t a = 2 * q, b = a + 1, c = a + 2, d = a + 3;
        idx.insert(idx.end(), {a, c, b, b, c, d});
    }
    return idx;
}
const V3 kIntoScene{0.0f, 0.0f, 1.0f};
const V3 kTowardCamera{0.0f, 0.0f, -1.0f};

bool Has(const std::vector<std::string>& problems, const std::string& text)
{
    for (const std::string& p : problems)
        if (p.find(text) != std::string::npos) return true;
    return false;
}

// Lesson 91's fixture: sixteen patches of eight triangles, one a cell of a 4 x 4 grid. A faces the camera, B away,
// C is turned 50 degrees and D 130 about the vertical axis; E has six triangles facing away and two facing the camera,
// turned 30 degrees each way. Measured on the course's GPU (Lesson 91, Step 2): every pixel of A and C faces the
// camera, none of B and D, 37 of E's 145; of E's eight normals two point at the camera (Step 3).
struct Mesh
{
    std::vector<V3> positions;
    std::vector<uint32_t> indices;
};
const char kTypes[17] = "ABABCDAEBADCACBA";

V3 TurnY(float u, float deg)
{
    const float t = deg * 3.14159265358979f / 180.0f;
    return {u * std::cos(t), 0.0f, -u * std::sin(t)};
}

Mesh Fixture()
{
    Mesh m;
    const float H = 0.18f;
    for (int cell = 0; cell < 16; ++cell)
    {
        const float cx = -0.75f + 0.5f * float(cell % 4), cy = -0.75f + 0.5f * float(cell / 4);
        const char t = kTypes[cell];
        if (t != 'E')
        {
            const float deg = t == 'A' ? 0.0f : t == 'B' ? 180.0f : t == 'C' ? 50.0f : 130.0f;
            const uint32_t base = uint32_t(m.positions.size());
            for (int vy = 0; vy < 3; ++vy)
                for (int vx = 0; vx < 3; ++vx)
                {
                    const V3 r = TurnY(float(vx - 1) * H, deg);
                    m.positions.push_back({cx + r[0], cy + float(vy - 1) * H, r[2]});
                }
            for (uint32_t qy = 0; qy < 2; ++qy)
                for (uint32_t qx = 0; qx < 2; ++qx)
                {
                    const uint32_t a = base + qy * 3 + qx, b = a + 1, c = a + 3, d = c + 1;
                    m.indices.insert(m.indices.end(), {a, c, b, b, c, d});
                }
            continue;
        }
        const uint32_t base = uint32_t(m.positions.size());
        for (int row = 0; row < 4; ++row)
            for (int col = 0; col < 2; ++col) m.positions.push_back({cx + float(col) * H, cy - H + float(row) * (2.0f * H / 3.0f), 0.0f});
        for (uint32_t q = 0; q < 3; ++q)
        {
            const uint32_t a = base + q * 2, b = a + 1, c = a + 2, d = c + 1;
            m.indices.insert(m.indices.end(), {a, b, c, b, d, c});
        }
        const float s = H * 0.9f;
        const float tri[3][2] = {{-s / 2, -s / 2}, {-s / 2, s / 2}, {s / 2, -s / 2}};
        for (int k = 0; k < 2; ++k)
        {
            const float qcx = cx - H / 2, qcy = cy + (k == 0 ? -H / 2 : H / 2), deg = k == 0 ? 30.0f : -30.0f;
            const uint32_t b2 = uint32_t(m.positions.size());
            for (const auto& p : tri)
            {
                const V3 r = TurnY(p[0], deg);
                m.positions.push_back({qcx + r[0], qcy + p[1], r[2]});
            }
            m.indices.insert(m.indices.end(), {b2, b2 + 1, b2 + 2});
        }
    }
    return m;
}

// A meshlet's unit triangle normals, cross(p1 - p0, p2 - p0) normalised. Every index is checked before it is used: a
// build with a range past its arrays fails the test that asked, rather than reading past them and stopping the run.
std::vector<V3> Normals(const Mesh& mesh, const MeshletBuild& b, const Meshlet& ml)
{
    REQUIRE_MESSAGE(uint64_t(ml.vertexOffset) + ml.vertexCount <= b.vertices.size(), "a meshlet's vertices pass the build's list");
    REQUIRE_MESSAGE((uint64_t(ml.triangleOffset) + ml.triangleCount) * 3u <= b.triangles.size(),
                    "a meshlet's triangles pass the build's list: is triangleOffset counted in triangles?");
    std::vector<V3> out;
    for (uint32_t t = 0; t < ml.triangleCount; ++t)
    {
        V3 p[3];
        for (int k = 0; k < 3; ++k)
        {
            const uint32_t local = b.triangles[(size_t(ml.triangleOffset) + t) * 3u + k];
            REQUIRE_MESSAGE(local < ml.vertexCount, "a local index past its meshlet's vertices");
            const uint32_t vertex = b.vertices[size_t(ml.vertexOffset) + local];
            REQUIRE_MESSAGE(vertex < mesh.positions.size(), "a vertex past the mesh");
            p[k] = mesh.positions[vertex];
        }
        const V3 e1{p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]}, e2{p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]};
        const V3 n{e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
        const float l = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        out.push_back({n[0] / l, n[1] / l, n[2] / l});
    }
    return out;
}
} // namespace

FRG_TEST("A mesh within both limits becomes one meshlet",
         "Two quads: four triangles over six vertices. Nothing to cut.",
         "One meshlet holding every triangle.")
{
    const auto b = BuildMeshlets(QuadStrip(2), 64u, 124u);
    REQUIRE(b.meshlets.size() == 1u);
    CHECK(b.meshlets[0].triangleCount == 4u);
    CHECK(b.meshlets[0].vertexCount == 6u);
}

FRG_TEST("A vertex repeated in a triangle is counted once",
         "A degenerate triangle names one vertex twice. Counted twice, a new vertex can seem not to fit, and the meshlet "
         "closes early: three vertices held, a limit of 5, and a triangle (3, 3, 4) adds two, not three.",
         "Count a vertex the triangle has already named as held.")
{
    const auto b = BuildMeshlets({0u, 1u, 2u, 3u, 3u, 4u}, 5u, 124u);
    REQUIRE(b.meshlets.size() == 1u);
    CHECK(b.meshlets[0].vertexCount == 5u);
}

FRG_TEST("A shared vertex is stored once per meshlet",
         "Two triangles of a quad share two vertices, so the quad needs four "
         "local vertices, not six. That sharing is what makes a meshlet smaller "
         "than the triangles it holds.",
         "Look the vertex up in this meshlet's map before adding it.")
{
    const auto b = BuildMeshlets(QuadStrip(1), 64u, 124u);
    REQUIRE(b.meshlets.size() == 1u);
    CHECK(b.meshlets[0].vertexCount == 4u);
}

FRG_TEST("The triangle limit closes a meshlet",
         "Ten quads are twenty triangles; at eight per meshlet that is three "
         "meshlets of 8, 8 and 4.",
         "Close before adding the triangle that would exceed maxTriangles.")
{
    const auto b = BuildMeshlets(QuadStrip(10), 64u, 8u);
    REQUIRE(b.meshlets.size() == 3u);
    CHECK(b.meshlets[0].triangleCount == 8u);
    CHECK(b.meshlets[2].triangleCount == 4u);
}

FRG_TEST("The vertex limit closes a meshlet with triangle room to spare",
         "Six vertices hold two quads' worth of the strip; the third quad needs "
         "new vertices the meshlet has no room for, though it has room for many "
         "more triangles. Either limit can be the one that binds.",
         "Count the vertices a triangle would add, and close if they do not fit.")
{
    const auto b = BuildMeshlets(QuadStrip(4), 6u, 124u);
    REQUIRE(b.meshlets.size() >= 2u);
    for (const Meshlet& m : b.meshlets) CHECK(m.vertexCount <= 6u);
}

FRG_TEST("A vertex on the boundary is copied into both meshlets",
         "Each meshlet must be drawable alone, from its own vertex list. The "
         "vertices it shares with its neighbour are duplicated, and that "
         "duplication is the cost of cutting.",
         "Start each meshlet with an empty map.")
{
    const auto b = BuildMeshlets(QuadStrip(4), 64u, 4u);
    REQUIRE(b.meshlets.size() == 2u);
    CHECK(b.meshlets[0].vertexCount + b.meshlets[1].vertexCount > 10u);   // 10 unique, 2 shared
}

FRG_TEST("Every input triangle is reproduced once, in order",
         "Map each meshlet triangle back through its local vertices and the "
         "original index list comes out. Anything else loses or duplicates "
         "geometry.",
         "ValidateMeshlets checks this; a correct build reports nothing.")
{
    const auto idx = QuadStrip(25);
    const auto b = BuildMeshlets(idx, 16u, 12u);
    CHECK(ValidateMeshlets(b, idx, 52u, 16u, 12u).empty());
}

FRG_TEST("A local index past its own meshlet's vertices is reported",
         "The bug from reusing the previous meshlet's map: an index pointing at "
         "a slot this meshlet never filled. It renders as triangles stretching "
         "to wherever that slot points.",
         "Every local index below the meshlet's vertexCount: \"meshlet 1, triangle 0: local index 60, past its 6 vertices\".")
{
    const auto idx = QuadStrip(4);
    auto b = BuildMeshlets(idx, 64u, 4u);
    REQUIRE(b.meshlets.size() == 2u);
    REQUIRE_MESSAGE(size_t(b.meshlets[1].triangleOffset) * 3u < b.triangles.size(),
                    "meshlet 1's triangleOffset passes the build's triangles: is it counted in triangles?");
    b.triangles[size_t(b.meshlets[1].triangleOffset) * 3u] = 60u;
    const std::vector<std::string> p = ValidateMeshlets(b, idx, 10u, 64u, 4u);
    CHECK(Has(p, "meshlet 1, triangle 0: local index 60, past its " + std::to_string(b.meshlets[1].vertexCount) + " vertices"));
}

FRG_TEST("A meshlet over its limit is reported",
         "The mesh shader declares max_vertices and max_primitives; SetMeshOutputsEXT "
         "must not ask for more, and its output arrays are only that long.",
         "\"meshlet 0: 10 vertices, more than 4\"; the same for triangles.")
{
    const auto idx = QuadStrip(4);
    auto b = BuildMeshlets(idx, 64u, 124u);
    CHECK(Has(ValidateMeshlets(b, idx, 10u, 4u, 124u), "meshlet 0: 10 vertices, more than 4"));
    CHECK(Has(ValidateMeshlets(b, idx, 10u, 64u, 3u), "meshlet 0: 8 triangles, more than 3"));
}

FRG_TEST("A meshlet whose ranges pass the build's arrays is reported, and not read",
         "A meshlet's offsets come from the cut; an offset in bytes where triangles are meant, or a stale one, points past "
         "the arrays. A check that read them anyway would read past the end of a vector instead of saying so.",
         "\"meshlet 1: 4 triangles from 12, past the build's 8\"; \"meshlet 1: 6 vertices from 10, past the build's 12\"; "
         "nothing more of that meshlet read, so only meshlet 0's triangles come back: \"the meshlets hold 4 triangles, "
         "the mesh 8\".")
{
    const auto idx = QuadStrip(4);
    const MeshletBuild b = BuildMeshlets(idx, 64u, 4u);   // two meshlets: 6 vertices and 4 triangles each
    REQUIRE(b.meshlets.size() == 2u);
    REQUIRE(b.vertices.size() == 12u);
    // A check that reads a meshlet out of range anyway gives back one index for each it reads, all 8 triangles; one
    // that skips it gives back meshlet 0's 4. The reserve keeps a check that reads anyway inside memory of its own.
    MeshletBuild bytes = b;
    bytes.meshlets[1].triangleOffset = 12u;   // in bytes, where triangles are meant
    bytes.triangles.reserve(64u);
    const std::vector<std::string> pb = ValidateMeshlets(bytes, idx, 10u, 64u, 4u);
    CHECK(Has(pb, "meshlet 1: 4 triangles from 12, past the build's 8"));
    CHECK_MESSAGE(Has(pb, "the meshlets hold 4 triangles, the mesh 8"), "meshlet 1 was read, though its triangles pass the build's");
    MeshletBuild far = b;
    far.meshlets[1].vertexOffset = 10u;
    far.vertices.reserve(64u);
    const std::vector<std::string> pf = ValidateMeshlets(far, idx, 10u, 64u, 4u);
    CHECK(Has(pf, "meshlet 1: 6 vertices from 10, past the build's 12"));
    CHECK_MESSAGE(Has(pf, "the meshlets hold 4 triangles, the mesh 8"), "meshlet 1 was read, though its vertices pass the build's");
}

FRG_TEST("A vertex past the mesh, and triangles not given back, are reported",
         "A cut must give back exactly the mesh it came from: a stored vertex the mesh does not have, a triangle lost or "
         "changed, each is geometry drawn wrong.",
         "\"meshlet 0: vertex 99, past the mesh's 10\"; \"the meshlets hold 7 triangles, the mesh 8\"; at the first "
         "different index, \"the meshlets do not give the mesh's triangles back: index 0 is ...\".")
{
    const auto idx = QuadStrip(4);
    MeshletBuild b = BuildMeshlets(idx, 64u, 124u);
    REQUIRE(b.meshlets.size() == 1u);
    MeshletBuild far = b;
    far.vertices[0] = 99u;
    CHECK(Has(ValidateMeshlets(far, idx, 10u, 64u, 124u), "meshlet 0: vertex 99, past the mesh's 10"));
    MeshletBuild shorter = b;
    shorter.meshlets[0].triangleCount = 7u;
    CHECK(Has(ValidateMeshlets(shorter, idx, 10u, 64u, 124u), "the meshlets hold 7 triangles, the mesh 8"));
    MeshletBuild swapped = b;
    std::swap(swapped.triangles[0], swapped.triangles[1]);
    CHECK(Has(ValidateMeshlets(swapped, idx, 10u, 64u, 124u), "the meshlets do not give the mesh's triangles back: index 0 is"));
    CHECK(ValidateMeshlets(b, idx, 10u, 64u, 124u).empty());
}

FRG_TEST("The fixture's patches become sixteen meshlets, and only those facing away are culled",
         "Lesson 91 measured each patch: A and C face the camera, B and D away, and E has two triangles of eight facing "
         "it (37 pixels drawn facing the camera). Cut at 16 vertices and 8 triangles, each patch is one meshlet, and the cone test "
         "culls B and D, and keeps E.",
         "BuildMeshlets(indices, 16, 8); each meshlet's normals into ComputeCone; ConeCulled with (0, 0, 1).")
{
    const Mesh m = Fixture();
    const MeshletBuild b = BuildMeshlets(m.indices, 16u, 8u);
    REQUIRE(b.meshlets.size() == 16u);
    CHECK(ValidateMeshlets(b, m.indices, uint32_t(m.positions.size()), 16u, 8u).empty());
    for (size_t i = 0; i < 16u; ++i)
    {
        const bool away = kTypes[i] == 'B' || kTypes[i] == 'D';
        CHECK_MESSAGE(ConeCulled(ComputeCone(Normals(m, b, b.meshlets[i])), kIntoScene) == away,
                      "meshlet " << i << ", type " << std::string(1, kTypes[i]) << ": " << std::string(away ? "kept, though it faces away" : "culled, though it can be seen"));
    }
}

FRG_TEST("More than 256 vertices per meshlet cannot be expressed, and fewer than 3 cannot hold a triangle",
         "Local indices are one byte. A limit of 300 would need indices the "
         "format cannot hold, so the builder refuses rather than wrapping. A limit of 2 cannot hold a triangle of three "
         "vertices: the cut would close an empty meshlet, then put 3 vertices in a meshlet allowed 2.",
         "Return an empty build for maxVertices below 3 or above 256, or maxTriangles of 0.")
{
    CHECK(BuildMeshlets(QuadStrip(2), 300u, 124u).meshlets.empty());
    CHECK(BuildMeshlets(QuadStrip(2), 0u, 124u).meshlets.empty());
    CHECK(BuildMeshlets(QuadStrip(2), 2u, 124u).meshlets.empty());
    CHECK(BuildMeshlets(QuadStrip(2), 64u, 0u).meshlets.empty());
    CHECK(BuildMeshlets(QuadStrip(2), 3u, 124u).meshlets.size() == 4u);   // the least that holds a triangle
}

FRG_TEST("Identical normals give a zero-width cone, culled only from behind",
         "A flat meshlet facing away from the camera is culled; the same meshlet "
         "facing the camera is kept. A dot of two unit normals can round to just past 1: a cosine past 1 has no sine.",
         "Axis is the normal, cutoff is sin(0), which is 0; the smallest dot starts at 1.")
{
    const NormalCone away = ComputeCone({V3{0, 0, 1}, V3{0, 0, 1}});
    CHECK(std::abs(away.cutoff) < 1e-5f);
    CHECK(ConeCulled(away, kIntoScene));
    const NormalCone facing = ComputeCone({V3{0, 0, -1}, V3{0, 0, -1}});
    CHECK_FALSE(ConeCulled(facing, kIntoScene));
    // (1, 7, 3) normalised in floats: its dot with the cone's axis rounds to 1.00000012, past 1. Unless the smallest dot
    // starts at 1, 1 - smallest * smallest is negative, its root not a number, and a NaN cutoff never culls.
    const V3 n{0.130188912f, 0.911322415f, 0.390566736f};
    const NormalCone tilted = ComputeCone({n, n});
    CHECK_MESSAGE(tilted.cutoff < 1e-3f, "two identical normals: cutoff " << tilted.cutoff << ", not about 0");
    CHECK_MESSAGE(ConeCulled(tilted, n), "a flat meshlet seen from straight behind is culled");
}

FRG_TEST("A cone wider than a hemisphere is never culled",
         "Six normals facing away and two at 150 degrees from them, facing the "
         "camera. The half-angle is 150 degrees, and sin(150) is 0.5 — so taking "
         "the sine of the angle gives a cutoff the test can pass, and the two "
         "visible triangles vanish. Past 90 degrees the cutoff must be 1.",
         "If the smallest dot(axis, n) is not positive, the cutoff is 1.")
{
    const float s = 0.5f, c = std::sqrt(3.0f) / 2.0f;
    std::vector<V3> n(6, V3{0, 0, 1});
    n.push_back(V3{s, 0, -c});
    n.push_back(V3{-s, 0, -c});
    const NormalCone cone = ComputeCone(n);
    CHECK(cone.cutoff >= 1.0f);
    CHECK_FALSE(ConeCulled(cone, kIntoScene));
    CHECK_FALSE(ConeCulled(cone, kTowardCamera));
    std::vector<V3> first = {V3{s, 0, -c}};   // the far normal first: the smallest dot, wherever it comes
    for (int k = 0; k < 6; ++k) first.push_back(V3{0, 0, 1});
    CHECK(ComputeCone(first).cutoff >= 1.0f);
}

FRG_TEST("Normals that cancel out leave no axis, and are never culled",
         "A meshlet with triangles facing exactly opposite ways sums to zero. "
         "There is no direction to test, and some triangle faces any camera, or all are edge-on.",
         "Detect a near-zero sum before normalising it.")
{
    const NormalCone cone = ComputeCone({V3{0, 0, 1}, V3{0, 0, -1}});
    CHECK(cone.cutoff >= 1.0f);
    CHECK_FALSE(ConeCulled(cone, kIntoScene));
}

FRG_TEST("A meshlet exactly edge-on is kept",
         "Conservative is the requirement: when the test cannot tell, it keeps.",
         "Strictly greater than the cutoff, not greater-or-equal.")
{
    const NormalCone edge = ComputeCone({V3{1, 0, 0}});
    CHECK_FALSE(ConeCulled(edge, kIntoScene));
}

FRG_TEST("On the GPU: the cone test on uploaded cones gives ConeCulled's answers",
         "The cones are made on the CPU and tested on the GPU, in a task shader in a renderer: here a compute shader. A "
         "cone uploaded as a vec4, the axis in xyz and the cutoff in w, must give the same verdict there as here.",
         "A record of four uints and the cone's four floats, 32 bytes, as std430 lays out the shader's struct (Lesson 88).")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        const Mesh mesh = Fixture();
        const MeshletBuild b = BuildMeshlets(mesh.indices, 16u, 8u);
        REQUIRE(b.meshlets.size() == 16u);
        struct Record { uint32_t vertexOffset, vertexCount, triangleOffset, triangleCount; float cone[4]; };
        static_assert(sizeof(Record) == 32u, "the shader's struct is 32 bytes");
        std::vector<Record> records;
        std::vector<bool> culled;
        for (const Meshlet& ml : b.meshlets)
        {
            const NormalCone c = ComputeCone(Normals(mesh, b, ml));
            records.push_back({ml.vertexOffset, ml.vertexCount, ml.triangleOffset, ml.triangleCount, {c.axis[0], c.axis[1], c.axis[2], c.cutoff}});
            culled.push_back(ConeCulled(c, kIntoScene));
        }
        auto kit = FRG::Test::MakeKit();
        Device& device = kit->gpu.device;
        Buffer in = FRG::Test::MakeBuffer(*kit, records.size() * sizeof(Record), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible);
        Buffer out = FRG::Test::MakeBuffer(*kit, 16u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
        std::memcpy(in.MappedData(), records.data(), records.size() * sizeof(Record));
        std::memset(out.MappedData(), 0xFF, 16u * 4u);
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);
        REQUIRE(layout);
        auto sets = DescriptorAllocatorBuilder().SetSetsPerPool(1u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u).Build(device);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        DescriptorWriter()
            .WriteBuffer(0u, in.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
            .WriteBuffer(1u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
            .Update(device, *set);
        {
            const FRG::Test::RawCompute cones(device.Handle(), test91::k_cones_comp, layout->Handle());
            cones.Dispatch(*kit, *set, 1u);
        }
        const std::vector<uint32_t> kept = FRG::Test::Words(out, 16u);
        for (size_t i = 0; i < 16u; ++i)
            CHECK_MESSAGE(kept[i] == (culled[i] ? 0u : 1u), "meshlet " << i << ": the GPU said " << kept[i] << ", ConeCulled "
                                                                       << std::string(culled[i] ? "culled" : "kept"));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
