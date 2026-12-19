// Lesson 95's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 95 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Common::MakePlane, MakeSphere,
// MakeCube, Perspective and LookAt; Lesson 41's BindlessIndexAllocator) and work the shaders' arithmetic as the
// answer's shaders and the READMEs give it. What the apps do with each mistake is measured by renders/appvariants.py,
// not here: the byhand_ traces check the arithmetic of the By-hand answers and the @question numbers.
// Rebuild, ObjectOf, ToyOf, TileBit and TileGold below are C++ copies of the answer's shader formulas (resolve.frag,
// show.frag), so a CHECK on them tests the copy; the shaders themselves are checked by the reference runs in
// renders/appvariants.out (12 of 12, 13 of 13). Bites of the copies (a wrong version of each): renders/bite.out.
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Descriptors/BindlessIndex.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

using namespace FRG;

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static long Stored(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// ---- App A: the scene, as Marbles.cpp makes it (Apps/95a/README.md gives kMarbles and the painter) ----
struct Object final { glm::mat4 model; uint32_t material; float uvScale; uint32_t pad[2]; };
struct Meshlet final { uint32_t object, firstTriangle, triangleCount, pad; };
struct Marble final { float x, z, radius; uint32_t material; float tilt, turn; };
static const std::array<Marble, 13> kMarbles{{
    {-1.70f, 2.30f, 0.66f, 4u, 35.f, 20.f},   {0.10f, 2.50f, 0.58f, 5u, -40.f, 75.f},  {1.90f, 2.20f, 0.74f, 1u, 25.f, 140.f},
    {1.55f, 1.05f, 0.40f, 2u, 60.f, 10.f},    {-2.80f, 0.50f, 0.56f, 5u, 20.f, 200.f}, {-1.20f, 0.30f, 0.70f, 3u, -30.f, 300.f},
    {0.45f, 0.20f, 0.52f, 1u, 50.f, 40.f},    {2.95f, 0.30f, 0.62f, 2u, -20.f, 110.f}, {-2.40f, -1.60f, 0.62f, 1u, 30.f, 250.f},
    {-0.70f, -1.90f, 0.50f, 2u, -50.f, 15.f}, {0.90f, -1.60f, 0.66f, 3u, 40.f, 170.f}, {2.60f, -1.80f, 0.54f, 4u, -25.f, 330.f},
    {0.20f, -3.40f, 0.60f, 5u, -150.f, 0.f},
}};
struct SceneA final
{
    std::vector<Common::Vertex3D> vertices;
    std::vector<uint32_t> indices;
    std::vector<Object> objects;
    std::vector<Meshlet> meshlets;
};
static SceneA MakeSceneA(uint32_t perMeshlet = 32u)
{
    SceneA s;
    const Common::Mesh square = Common::MakePlane(11.f, 1u), sphere = Common::MakeSphere(1.f, 15u, 8u);
    s.vertices = square.vertices;
    s.indices = square.indices;
    const uint32_t first = uint32_t(s.vertices.size());
    s.vertices.insert(s.vertices.end(), sphere.vertices.begin(), sphere.vertices.end());
    for (uint32_t i : sphere.indices) s.indices.push_back(first + i);
    const auto add = [&](const glm::mat4& m, uint32_t material, float uvScale, uint32_t from, uint32_t count) {
        const uint32_t object = uint32_t(s.objects.size());
        s.objects.push_back({m, material, uvScale, {0u, 0u}});
        for (uint32_t done = 0u; done < count; done += perMeshlet)
            s.meshlets.push_back({object, from + done, std::min(perMeshlet, count - done), 0u});
    };
    add(glm::mat4{1.f}, 0u, 5.5f, 0u, uint32_t(square.indices.size() / 3));
    for (const Marble& mb : kMarbles)
    {
        glm::mat4 m = glm::translate(glm::mat4{1.f}, {mb.x, mb.radius, mb.z});
        m = glm::rotate(m, glm::radians(mb.turn), {0.f, 1.f, 0.f});
        m = glm::rotate(m, glm::radians(mb.tilt), {1.f, 0.f, 0.f});
        m = glm::scale(m, glm::vec3{mb.radius});
        add(m, mb.material, 1.f, uint32_t(square.indices.size() / 3), uint32_t(sphere.indices.size() / 3));
    }
    return s;
}
static glm::mat4 CameraA()
{
    return Common::Perspective(glm::radians(40.f), 1.f, 0.5f, 40.f) * Common::LookAt({0.f, 6.f, 8.f}, {0.f, 0.3f, 0.1f});
}
static glm::vec3 Wood(float u, float v)   // MaterialColour(0, u, v), the README's
{
    const auto fract = [](float x) { return x - std::floor(x); };
    const float a = fract(2.f * u), b = fract(2.f * v);
    if (a < 0.04f || b < 0.04f) return {0.20f, 0.13f, 0.08f};
    return (a < 0.5f) == (b < 0.5f) ? glm::vec3{0.62f, 0.44f, 0.27f} : glm::vec3{0.47f, 0.31f, 0.19f};
}
static float Cross2(glm::vec2 a, glm::vec2 b) { return a.x * b.y - b.x * a.y; }
// resolve.frag's rebuild at a pixel, for one triangle of one object: the screen's weights, then the corrected ones.
struct Rebuilt final { glm::vec2 screen[3]; float clipW[3]; glm::vec3 onScreen, corrected; glm::vec2 uv; };
static Rebuilt Rebuild(const SceneA& s, uint32_t object, uint32_t triangle, glm::vec2 fragCoord, glm::vec2 size = {512.f, 512.f})
{
    Rebuilt r{};
    const glm::mat4 toClip = CameraA() * s.objects[object].model;
    glm::vec2 uvs[3];
    for (int k = 0; k < 3; ++k)
    {
        const Common::Vertex3D& v = s.vertices[s.indices[3u * triangle + uint32_t(k)]];
        const glm::vec4 clip = toClip * glm::vec4(v.position, 1.f);
        r.screen[k] = (glm::vec2(clip) / clip.w * 0.5f + 0.5f) * size;
        r.clipW[k] = clip.w;
        uvs[k] = v.uv;
    }
    const glm::vec2 e1 = r.screen[1] - r.screen[0], e2 = r.screen[2] - r.screen[0], d = fragCoord - r.screen[0];
    const float den = Cross2(e1, e2), b1 = Cross2(d, e2) / den, b2 = Cross2(e1, d) / den;
    r.onScreen = {1.f - b1 - b2, b1, b2};
    glm::vec3 w = r.onScreen / glm::vec3(r.clipW[0], r.clipW[1], r.clipW[2]);
    r.corrected = w / (w.x + w.y + w.z);
    r.uv = r.corrected.x * uvs[0] + r.corrected.y * uvs[1] + r.corrected.z * uvs[2];
    return r;
}

// ---- App B: the toys, as Picker.cpp makes them (Apps/95b/README.md gives IsDie and ToyModel) ----
static bool IsDie(uint32_t toy) { return (toy % 4u + toy / 4u) % 2u == 0u; }
static const uint32_t kNoObject = 0xffffffffu;
static uint32_t ObjectOf(uint32_t id) { return id == 0u ? kNoObject : (id - 1u) >> 8; }   // resolve.frag's
static uint32_t ToyOf(uint32_t id) { return id == 0u ? 0xffffffffu : (id - 1u) >> 16; }    // show.frag's
// show.frag's tiles: which bit a place shows of the picked id, or -1 for a gap; and whether the tile is gold.
static int TileBit(int place) { return place == 0 ? -2 : (place >= 2 && place < 6) ? 5 - place : place >= 7 ? 14 - place : -1; }
static bool TileGold(uint32_t picked, int place)
{
    const uint32_t packed = picked - 1u;
    const bool some = picked != 0u;
    if (place == 0) return some;
    if (place >= 2 && place < 6) return some && (((packed >> 16) >> uint32_t(5 - place)) & 1u) == 1u;
    if (place >= 7) return some && (((packed & 0xffffu) >> uint32_t(14 - place)) & 1u) == 1u;
    return false;
}

// =====================================================================================================================
// Step 8: the night
TRACE(step8)
{
    VkClearColorValue night{{0.055f, 0.065f, 0.110f, 1.f}};   // the clear colour: r 0.055, g 0.065, b 0.110, alpha 1
    CHECK(night.float32[0] == 0.055f && night.float32[1] == 0.065f && night.float32[2] == 0.110f && night.float32[3] == 1.f);
    long blue = std::lround(night.float32[2] * 255.f);        // 28: the target keeps a byte, the value times 255, rounded
    CHECK(blue == 28 && Stored(night.float32[0]) == 14 && Stored(night.float32[1]) == 17);   // rgb(14, 17, 28), the spec's night
}

// Step 9: the full-screen triangle, and the ids' clear value and size
TRACE(step9)
{
    int index = 1;                                                // gl_VertexIndex of the second vertex
    glm::vec2 corner{float((index << 1) & 2), float(index & 2)};  // (2, 0): vertex 0 gives (0, 0), vertex 2 (0, 2)
    CHECK(corner == glm::vec2(2.f, 0.f));
    CHECK(glm::vec2(float((0 << 1) & 2), float(0 & 2)) == glm::vec2(0.f, 0.f) && glm::vec2(float((2 << 1) & 2), float(2 & 2)) == glm::vec2(0.f, 2.f));
    glm::vec2 position = corner * 2.f - 1.f;                      // (3, -1): the three are (-1, -1), (3, -1), (-1, 3)
    CHECK(position == glm::vec2(3.f, -1.f));
    CHECK(glm::vec2(0.f, 0.f) * 2.f - 1.f == glm::vec2(-1.f, -1.f) && glm::vec2(0.f, 2.f) * 2.f - 1.f == glm::vec2(-1.f, 3.f));
    uint32_t cleared = VkClearValue{}.color.uint32[0];            // 0: a clear value left at its zeros, "nothing here"
    CHECK(cleared == 0u);
    size_t bytes = size_t{512} * 512 * sizeof(uint32_t);          // 1048576: the ids of a 512 x 512 target, 4 bytes a pixel
    CHECK(bytes == 1048576u);
}
TRACE(byhand_step9)
{
    // The screen's corners (1, 1) and (-1, 1), the far ends of its edges, are inside the triangle (-1, -1), (3, -1),
    // (-1, 3): x + y <= 2 on its long edge. The triangle (-1, -1), (1, -1), (-1, 1) of run a16 holds only x + y <= 0.
    CHECK(1.f + 1.f <= 2.f && !(1.f + 1.f <= 0.f) && (-1.f + 1.f) <= 0.f);
    // Its corners go round clockwise on the screen in Vulkan's y-down window: the signed area is negative.
    const glm::vec2 a{-1.f, -1.f}, b{3.f, -1.f}, c{-1.f, 3.f};
    CHECK(Cross2(b - a, c - a) > 0.f);   // positive in y-down coordinates: clockwise as the window shows it
}

// Step 10: the scene in numbers
TRACE(step10)
{
    Common::Mesh square = Common::MakePlane(11.f, 1u);       // 4 vertices, 6 indices: 2 triangles
    CHECK(square.vertices.size() == 4u && square.indices.size() == 6u);
    Common::Mesh sphere = Common::MakeSphere(1.f, 15u, 8u);  // 144 vertices, 630 indices: 210 triangles
    CHECK(sphere.vertices.size() == 144u && sphere.indices.size() == 630u);
    uint32_t shared = sphere.indices[0] + 4u;                // 5: the sphere's vertex 1, after the square's 4
    CHECK(sphere.indices[0] == 1u && shared == 5u && MakeSceneA().indices[6] == 5u);
    uint32_t runs = (210u + 32u - 1u) / 32u;                 // 7 meshlets a marble: six of 32, then one of 18
    CHECK(runs == 7u && 210u - 6u * 32u == 18u);
}
TRACE(byhand_step10)
{
    const SceneA s = MakeSceneA();
    CHECK(s.vertices.size() == 148u && s.indices.size() / 3u == 212u && s.objects.size() == 14u && s.meshlets.size() == 92u);
    // The table of meshlets on the page: 0, 1, 7, 8 and 91.
    const auto is = [&](uint32_t k, uint32_t o, uint32_t f, uint32_t c) {
        return s.meshlets[k].object == o && s.meshlets[k].firstTriangle == f && s.meshlets[k].triangleCount == c;
    };
    CHECK(is(0, 0, 0, 2) && is(1, 1, 2, 32) && is(7, 1, 194, 18) && is(8, 2, 2, 32) && is(91, 13, 194, 18));
    CHECK(is(50, 8, 2, 32));                                   // By hand: meshlet 50
    CHECK(sizeof(Object) == 80u && sizeof(Meshlet) == 16u && sizeof(Common::Vertex3D) == 32u);
    CHECK(sizeof(glm::mat4) == 64u);
    // Run a27's meshlets: every one of an object starting at its first triangle.
    CHECK(s.meshlets[2].firstTriangle == 34u);
}

// Step 11: the last meshlet's last triangle, and the id it writes
TRACE(step11)
{
    SceneA scene = MakeSceneA();                              //~
    uint32_t workgroup = 91;                                  // gl_WorkGroupID.x: the launch's last workgroup
    Meshlet meshlet = scene.meshlets[workgroup];              // object 13, first triangle 194, 18 triangles
    CHECK(meshlet.object == 13u && meshlet.firstTriangle == 194u && meshlet.triangleCount == 18u);
    uint32_t t = 17;                                          // the meshlet's last triangle
    uint32_t triangle = meshlet.firstTriangle + t;            // 211: the last triangle of the buffers
    CHECK(triangle == 211u && triangle == scene.indices.size() / 3u - 1u);
    uint32_t written = (meshlet.object << 8) | triangle;      // 3539: gl_PrimitiveID, as the mesh shader writes it
    CHECK(written == 3539u);
    uint32_t id = written + 1u;                               // 3540: what vis.frag stores in the ids
    CHECK(id == 3540u);
}
TRACE(byhand_step11)
{
    const SceneA s = MakeSceneA();
    CHECK(3u * s.meshlets[0].triangleCount == 6u);                                         // question: workgroup 0's vertices
    CHECK(((0u << 8) | 1u) + 1u == 2u);                                                     // question: the table's second triangle
    CHECK(((s.meshlets[8].object << 8) | (s.meshlets[8].firstTriangle + 0u)) + 1u == 515u); // question: workgroup 8, t = 0
    CHECK(211u < 256u && 13u < (1u << 24));                                                 // 8 bits hold every triangle, 24 every object
    CHECK(((0u << 8) | 0u) == 0u);                                                          // a02: the table's first triangle writes 0
    CHECK(3u * 96u == 288u && 3u * 32u == 96u);                                             // the declaration: 96 vertices, 32 triangles
}

// Step 12: the rebuild of pixel (148, 449), on the table's second triangle
TRACE(step12_id)
{
    uint32_t id = 2;                                          // the id stored at pixel (148, 449)
    uint32_t packed = id - 1u;                                // 1: what the mesh shader wrote
    uint32_t object = packed >> 8, triangle = packed & 255u;  // object 0, the table; triangle 1 of the buffers
    CHECK(packed == 1u && object == 0u && triangle == 1u);
}
TRACE(step12)
{
    const SceneA scene = MakeSceneA();                                                          //~
    const Rebuilt r = Rebuild(scene, 0u, 1u, {148.5f, 449.5f});                                 //~
    const glm::vec2 s0 = r.screen[0], s1 = r.screen[1], s2 = r.screen[2];                      //~
    CHECK(Near(s0.x, 523.55f, 0.01f) && Near(s0.y, 108.44f, 0.01f) && Near(s1.x, -442.52f, 0.01f) && Near(s1.y, 688.18f, 0.01f));
    CHECK(Near(s2.x, 954.52f, 0.01f) && Near(s2.y, 688.18f, 0.01f));
    CHECK(Near(r.clipW[0], 14.459f, 0.001f) && Near(r.clipW[1], 5.538f, 0.001f) && Near(r.clipW[2], 5.538f, 0.001f));
    glm::vec2 e1 = s1 - s0, e2 = s2 - s0;                     // the two edges from corner 0, on the screen
    glm::vec2 d = glm::vec2(148.5f, 449.5f) - s0;             // the pixel's centre, from corner 0
    float b1 = Cross2(d, e2) / Cross2(e1, e2);                // 0.4499: corner 1's weight on the screen
    CHECK(Near(b1, 0.4499f, 0.0001f));
    float b2 = Cross2(e1, d) / Cross2(e1, e2);                // 0.1384: corner 2's; corner 0's is 1 - b1 - b2
    CHECK(Near(b2, 0.1384f, 0.0001f) && Near(1.f - b1 - b2, 0.4117f, 0.0001f));
    glm::vec3 w = glm::vec3(1.f - b1 - b2, b1, b2) / glm::vec3(14.459f, 5.538f, 5.538f);  // each over its corner's w
    w = w / (w.x + w.y + w.z);                                // (0.2114, 0.6031, 0.1855): the place on the table
    CHECK(Near(w.x, 0.2114f, 0.0001f) && Near(w.y, 0.6031f, 0.0001f) && Near(w.z, 0.1855f, 0.0001f));
    CHECK(Near(r.corrected.x, w.x, 0.0001f) && Near(r.corrected.y, w.y, 0.0001f) && Near(r.corrected.z, w.z, 0.0001f));
}
TRACE(byhand_step12)
{
    const SceneA s = MakeSceneA();
    // The table of corners: triangle 1 is vertices 1, 2 and 3 of the square, at these places and coordinates.
    CHECK(s.indices[3] == 1u && s.indices[4] == 2u && s.indices[5] == 3u);
    CHECK(s.vertices[1].position == glm::vec3(5.5f, 0.f, -5.5f) && s.vertices[2].position == glm::vec3(-5.5f, 0.f, 5.5f));
    CHECK(s.vertices[3].position == glm::vec3(5.5f, 0.f, 5.5f));
    CHECK(s.vertices[1].uv == glm::vec2(1.f, 0.f) && s.vertices[2].uv == glm::vec2(0.f, 1.f) && s.vertices[3].uv == glm::vec2(1.f, 1.f));
    const Rebuilt r = Rebuild(s, 0u, 1u, {148.5f, 449.5f});
    // The pixel is inside triangle 1 (every weight on the screen positive) and outside triangle 0.
    CHECK(r.onScreen.x > 0.f && r.onScreen.y > 0.f && r.onScreen.z > 0.f);
    const Rebuilt other = Rebuild(s, 0u, 0u, {148.5f, 449.5f});
    CHECK(other.onScreen.x < 0.f);
    // Questions: corner 0's weight on the screen; u corrected; u not corrected.
    CHECK(Near(r.onScreen.x, 0.4117f, 0.0001f));
    CHECK(Near(r.uv.x, 0.3969f, 0.0001f) && Near(r.uv.y, 0.7886f, 0.0001f));
    const glm::vec2 flat = r.onScreen.x * s.vertices[1].uv + r.onScreen.y * s.vertices[2].uv + r.onScreen.z * s.vertices[3].uv;
    CHECK(Near(flat.x, 0.5501f, 0.0001f) && Near(flat.y, 0.5883f, 0.0001f));
    // The boards: corrected, a dark board (the spec's rgb(101, 67, 40) is the dark wood lit); not corrected, a light one.
    CHECK(Wood(r.uv.x * 5.5f, r.uv.y * 5.5f) == glm::vec3(0.47f, 0.31f, 0.19f));
    CHECK(Wood(flat.x * 5.5f, flat.y * 5.5f) == glm::vec3(0.62f, 0.44f, 0.27f));
    CHECK(Near(r.uv.x * 5.5f, 2.183f, 0.001f));
    // An id of 0, less 1, names object 16777215.
    CHECK(((0u - 1u) >> 8) == 16777215u && (0u - 1u) == 4294967295u);
    // The pixels of the two other checks on the table: (25, 354) is in triangle 0, (347, 329) in triangle 1.
    const Rebuilt q = Rebuild(s, 0u, 0u, {25.5f, 354.5f});
    CHECK(q.onScreen.x > 0.f && q.onScreen.y > 0.f && q.onScreen.z > 0.f);
    const Rebuilt p = Rebuild(s, 0u, 1u, {347.5f, 329.5f});
    CHECK(p.onScreen.x > 0.f && p.onScreen.y > 0.f && p.onScreen.z > 0.f);
}

// Step 13: places in the table
TRACE(step13)
{
    Descriptors::BindlessIndexAllocator slots{16u, 1u};      // a table of 16 places, 1 frame in flight
    std::optional<uint32_t> missing = slots.Acquire();       // 0: the first place, the missing material's
    CHECK(missing && *missing == 0u);
    std::optional<uint32_t> wood = slots.Acquire();          // 1: material 0's; material k gets place k + 1
    CHECK(wood && *wood == 1u);
}
TRACE(byhand_step13)
{
    Descriptors::BindlessIndexAllocator slots{16u, 1u};
    for (uint32_t k = 0u; k < 7u; ++k) { const auto p = slots.Acquire(); CHECK(p && *p == k); }   // material 3 at place 4
    Descriptors::BindlessIndexAllocator small{4u, 1u};
    for (uint32_t k = 0u; k < 4u; ++k) { const auto p = small.Acquire(); CHECK(p && *p == k); }
    CHECK(!small.Acquire().has_value());                    // the fifth texture, material 3, finds no place
    CHECK(16u - 7u == 9u);                                  // nine of the sixteen places are never written
}

// Step 14: the outline's numbers
TRACE(step14)
{
    uint32_t id = 3540;                                       // a pixel of the last marble (Step 11)
    uint32_t mine = ObjectOf(id);                             // 13: (3540 - 1) >> 8
    CHECK(mine == 13u);
    uint32_t night = ObjectOf(0u);                            // 4294967295, kNoObject: no object has that number
    CHECK(night == 0xffffffffu && night != mine);
    glm::ivec2 there = glm::clamp(glm::ivec2(510, 303) + glm::ivec2(2, 0), glm::ivec2(0), glm::ivec2(511));  // (511, 303)
    CHECK(there == glm::ivec2(511, 303));
}
TRACE(byhand_step14)
{
    CHECK(ObjectOf(2u) == 0u && ObjectOf(1u) == 0u);                       // both table triangles: object 0
    CHECK(ObjectOf(257u) == 1u);                                           // (257 - 1) >> 8: the first marble
    CHECK(glm::clamp(glm::ivec2(1, 40) + glm::ivec2(-2, 0), glm::ivec2(0), glm::ivec2(511)) == glm::ivec2(0, 40));
    CHECK(2 + 2 == 4);                                                     // the line: 2 pixels each side of an edge
}

// Step 15: the wall
TRACE(step15)
{
    VkClearColorValue wall{{0.075f, 0.085f, 0.130f, 1.f}};    // the clear colour: r 0.075, g 0.085, b 0.130, alpha 1
    CHECK(wall.float32[0] == 0.075f && wall.float32[1] == 0.085f && wall.float32[2] == 0.130f && wall.float32[3] == 1.f);
    long red = std::lround(wall.float32[0] * 255.f);          // 19: rgb(19, 22, 33), the colour the checks read for the wall
    CHECK(red == 19 && Stored(wall.float32[1]) == 22 && Stored(wall.float32[2]) == 33);
}

// Step 16: an id of App B, taken apart
TRACE(step16)
{
    uint32_t id = 393313;                                     // an id the first pass stores, from Step 18 on
    uint32_t toy = (id - 1u) >> 16;                           // 6: 393312 is 6 times 65536, plus 96
    uint32_t triangle = (id - 1u) & 0xffffu;                  // 96
    CHECK(toy == 6u && triangle == 96u && 6u * 65536u + 96u == 393312u);
}
TRACE(byhand_step16)
{
    CHECK(((1u - 1u) >> 16) == 0u && ((1u - 1u) & 0xffffu) == 0u);   // id 1: toy 0, triangle 0
    CHECK(((65537u - 1u) >> 16) == 1u);                              // id 65537: toy 1's triangle 0
}

// Step 17: the pool and the commands
TRACE(step17)
{
    Common::Mesh die = Common::MakeCube(1.3f);                         // 24 vertices, 36 indices
    CHECK(die.vertices.size() == 24u && die.indices.size() == 36u);
    Common::Mesh ball = Common::MakeSphere(0.85f, 16u, 8u);            // 153 vertices, 672 indices: 224 triangles
    CHECK(ball.vertices.size() == 153u && ball.indices.size() == 672u);
    VkDrawIndexedIndirectCommand toy1{672u, 1u, 36u, 24, 1u};          // toy 1, a ball: from index 36, each index plus 24
    CHECK(toy1.indexCount == 672u && toy1.firstIndex == 36u && toy1.vertexOffset == 24 && toy1.firstInstance == 1u && !IsDie(1u));
    uint32_t bytes = 12u * sizeof(VkDrawIndexedIndirectCommand);       // 240: twelve commands, 20 bytes each
    CHECK(bytes == 240u && sizeof(VkDrawIndexedIndirectCommand) == 20u && sizeof(VkDrawIndirectCommand) == 16u);
}
TRACE(byhand_step17)
{
    std::string kinds;
    for (uint32_t t = 0; t < 12u; ++t) kinds += IsDie(t) ? 'D' : 'B';
    CHECK(kinds == "DBDBBDBDDBDB");                                   // the wall: rows alternate like a chessboard
    CHECK(IsDie(0u) && !IsDie(6u) && !IsDie(11u));                    // toy 0 is a die; toys 6 and 11 balls
}

// Step 18: the id the first pass writes
TRACE(step18)
{
    uint32_t toy = 6;                                         // gl_InstanceIndex: toy 6's command's firstInstance
    uint32_t primitive = 96;                                  // gl_PrimitiveID: the ball's triangle 96, counted in its own draw
    uint32_t id = ((toy << 16) | primitive) + 1u;             // 393313
    CHECK(id == 393313u);
}
TRACE(byhand_step18)
{
    CHECK(((0u << 16) | 8u) + 1u == 9u);                      // toy 0, triangle 8: the window run's second pick
    CHECK(36u / 3u - 1u == 11u && 672u / 3u - 1u == 223u);    // a die's last triangle, a ball's
    CHECK(((11u << 16) | 0u) + 1u == 720897u);                // toy 11's first triangle
    CHECK((((6u << 8) | 96u) >> 16) == 0u);                   // b03: put 8 bits up, read 16 up: toy 0
}

// Step 19: the picked texel's bytes
TRACE(step19)
{
    std::vector<std::byte> texels(size_t{512} * 512 * 4);     //~
    const uint32_t stored = 393313u;                          //~
    std::memcpy(texels.data() + 529608, &stored, 4);          //~
    uint32_t pickX = 306, pickY = 258, width = 512;           // the README's pixel, on the 512 x 512 target
    size_t byte = sizeof(uint32_t) * (size_t{pickY} * width + pickX);  // 529608: the texel's first byte
    CHECK(byte == 529608u);
    uint32_t picked = 0;                                      // 0 before the first frame: nothing picked
    std::memcpy(&picked, texels.data() + byte, sizeof(picked));        // 393313 in the finished app: toy 6, triangle 96
    CHECK(picked == 393313u && ToyOf(picked) == 6u && ((picked - 1u) & 0xffffu) == 96u);
}
TRACE(byhand_step19)
{
    CHECK(size_t{512} * 512 * 4 == 1048576u && size_t{512} * 512 * 1 == 262144u);   // b26: a quarter
    CHECK(sizeof(uint32_t) * (size_t{306} * 512 + 258) == 627720u);                  // b22: x and y swapped
    CHECK(sizeof(uint32_t) * (size_t{120} * 512 + 100) == 246160u);                  // the window run's pixel (100, 120)
}

// Step 20: the tiles
TRACE(step20)
{
    int x = 167;                                              // the pixel the check "the tile worth 64" reads
    int place = (x - 16) / 18;                                // 8: its place in the row
    CHECK(place == 8 && (x - 16) % 18 < 14);
    uint32_t packed = 393313u - 1u;                           // 393312: toy 6, triangle 96
    uint32_t bit = ((packed & 0xffffu) >> (14 - place)) & 1u; // 1: bit 6 of 96, the one worth 64: gold
    CHECK(bit == 1u && TileBit(place) == 6 && TileGold(393313u, place));
}
TRACE(byhand_step20)
{
    // The four places the checks read, x 23, 77, 167 and 275: places 0, 3, 8, 14; gold, gold, gold, dark.
    CHECK((23 - 16) / 18 == 0 && (77 - 16) / 18 == 3 && (167 - 16) / 18 == 8 && (275 - 16) / 18 == 14);
    CHECK(TileGold(393313u, 0) && TileGold(393313u, 3) && TileGold(393313u, 8) && !TileGold(393313u, 14));
    CHECK(TileBit(3) == 2 && TileBit(14) == 0 && TileBit(1) == -1 && TileBit(6) == -1);
    // Nothing picked: every tile dark, though the packed number, 0 - 1, has every bit set.
    for (int p = 0; p < 15; ++p) CHECK(!TileGold(0u, p));
    CHECK(0u - 1u == 4294967295u);
    // b10: the 1 left on: 393313 is odd, so the tile worth 1 lights.
    CHECK(((393313u & 0xffffu) & 1u) == 1u);
    // b09: the lowest bit first: place 8 would show bit 1 of 96, which is 0.
    CHECK(((96u >> 1u) & 1u) == 0u);
    // 15 places of 18 pixels from x 16: the row ends at x 285.
    CHECK(16 + 15 * 18 - 1 == 285);
}
