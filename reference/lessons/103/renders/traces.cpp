// Lesson 103's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 103 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Lesson 22's PrimitiveCount and
// PrimitiveVertices) and work the apps' arithmetic as the READMEs and the answer give it (MakeWire, MakeWires, MakeFan,
// the overlap test of cells.frag and count.frag, the grown triangle of cells.vert, the bytes of a count, show.frag's
// colours, the wire's blend, the maps' pixels). What the apps do with each mistake is measured by
// renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the By-hand answers and the @question
// numbers, and that the cells the specs read are the ones the page says (renders/make.out for Step 2's triangle).
#include <Rasterizer/PrimitiveAssembly.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static long Byte(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded
static glm::ivec3 Bytes(glm::vec3 c)
{
    c = glm::min(c, glm::vec3(1.f));
    return {Byte(c.r), Byte(c.g), Byte(c.b)};
}

// ---- The shaders' test, in C++: cells.frag's and count.frag's Cross and Overlaps, line for line ----
static float Cross(glm::vec2 a, glm::vec2 b) { return a.x * b.y - a.y * b.x; }
static float Sign(float x) { return x > 0.f ? 1.f : x < 0.f ? -1.f : 0.f; }   // GLSL's sign()
static bool Overlaps(glm::vec2 a, glm::vec2 b, glm::vec2 c, glm::vec2 lo, glm::vec2 hi, bool box = true,
                     bool withSign = true, bool furthest = true, bool touchCounts = false, bool edges = true)
{
    if (box)
    {
        if (std::max(std::max(a.x, b.x), c.x) <= lo.x || std::min(std::min(a.x, b.x), c.x) >= hi.x) return false;
        if (std::max(std::max(a.y, b.y), c.y) <= lo.y || std::min(std::min(a.y, b.y), c.y) >= hi.y) return false;
    }
    if (!edges) return true;   // the test stopped at the box (run a03)
    const float s = withSign ? Sign(Cross(b - a, c - a)) : 1.f;
    const glm::vec2 p[3] = {a, b, c};
    for (int k = 0; k < 3; ++k)
    {
        const glm::vec2 e0 = p[k];
        const glm::vec2 e1 = p[(k + 1) % 3];
        const glm::vec2 inward = s * glm::vec2(-(e1.y - e0.y), e1.x - e0.x);
        glm::vec2 q{inward.x > 0.f ? hi.x : lo.x, inward.y > 0.f ? hi.y : lo.y};
        if (!furthest) q = {inward.x > 0.f ? lo.x : hi.x, inward.y > 0.f ? lo.y : hi.y};
        const float d = glm::dot(q - e0, inward);
        if (touchCounts ? d < 0.f : d <= 0.f) return false;
    }
    return true;
}
// The cells of a 32 x 32 grid a triangle overlaps (renders/make.out's grid).
static int CountCells(glm::vec2 a, glm::vec2 b, glm::vec2 c)
{
    int n = 0;
    for (int y = 0; y < 32; ++y)
        for (int x = 0; x < 32; ++x)
            n += Overlaps(a, b, c, {float(x), float(y)}, {x + 1.f, y + 1.f}) ? 1 : 0;
    return n;
}

// ---- App A: the README's wires (Apps/103a/README.md), copied ----
constexpr double kHalfWidth = 0.15;
struct Voxeliser
{
    enum class Mode
    {
        Auto,
        Emulate
    };
    static std::vector<glm::vec2> MakeWire(const std::vector<glm::dvec2>& centre, bool rightFirst)
    {
        std::vector<glm::vec2> strip;
        const size_t n = centre.size();
        for (size_t i = 0; i < n; ++i)
        {
            const glm::dvec2 before = centre[i == 0 ? 0 : i - 1];
            const glm::dvec2 after  = centre[i + 1 == n ? n - 1 : i + 1];
            const glm::dvec2 along  = after - before;
            const double     length = std::sqrt(along.x * along.x + along.y * along.y);
            const glm::dvec2 side{-along.y / length * kHalfWidth, along.x / length * kHalfWidth};
            const glm::vec2  left(centre[i] + side), right(centre[i] - side);
            strip.push_back(rightFirst ? right : left);
            strip.push_back(rightFirst ? left : right);
        }
        return strip;
    }
    static std::array<std::vector<glm::vec2>, 3> MakeWires()
    {
        std::vector<glm::dvec2> red, green, blue;
        for (int k = 0; k < 29; ++k)
            red.push_back({4.0 + 2.0 * k, 20.0 + 10.0 * std::sin(0.2 * (4.0 + 2.0 * k))});
        for (int k = 0; k < 37; ++k)
        {
            const double angle = 2.0 * 3.141592653589793 * k / 36.0 + 0.3;
            green.push_back({34.0 + 16.0 * std::cos(angle), 38.0 + 16.0 * std::sin(angle)});
        }
        for (int t = 0; t < 19; ++t)
            blue.push_back({5.0 + 54.0 * t / 18.0, 59.0 - 52.0 * t / 18.0 + 3.0 * std::sin(1.1 * t)});
        return {MakeWire(red, false), MakeWire(green, true), MakeWire(blue, false)};
    }
};
// How many of a strip's triangles (as PrimitiveVertices makes them) overlap cell (x, y); withSign = false: the test
// without the sign of the area (run a05); box = false: the edges alone (a04); furthest = false: the nearest corner
// (a06); edges = false: the box alone (a03).
static int TrianglesOver(const std::vector<glm::vec2>& strip, int x, int y, bool withSign = true, bool box = true,
                         bool furthest = true, bool edges = true)
{
    const uint32_t n = static_cast<uint32_t>(strip.size());
    int hits = 0;
    for (uint32_t t = 0; t < Rasterizer::PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n); ++t)
    {
        const auto v = Rasterizer::PrimitiveVertices(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n, t);
        hits += Overlaps(strip[v[0]], strip[v[1]], strip[v[2]], {float(x), float(y)}, {x + 1.f, y + 1.f}, box,
                         withSign, furthest, false, edges) ? 1 : 0;
    }
    return hits;
}
// The distance from point p to the segment a-b.
static double SegmentDistance(glm::dvec2 p, glm::dvec2 a, glm::dvec2 b)
{
    const glm::dvec2 ab = b - a;
    const double u = std::clamp(glm::dot(p - a, ab) / glm::dot(ab, ab), 0.0, 1.0);
    return glm::length(p - a - u * ab);
}
// The distance between cell (x, y)'s square and a triangle that does not overlap it: the nearest of each one's corners
// to the other's edges.
static double CellDistance(glm::vec2 a, glm::vec2 b, glm::vec2 c, int x, int y)
{
    const glm::dvec2 sq[4] = {glm::dvec2(x, y), glm::dvec2(x + 1, y), glm::dvec2(x + 1, y + 1), glm::dvec2(x, y + 1)};
    const glm::dvec2 tri[3] = {glm::dvec2(a), glm::dvec2(b), glm::dvec2(c)};
    double d = 1e9;
    for (int i = 0; i < 4; ++i)
        for (int k = 0; k < 3; ++k) d = std::min(d, SegmentDistance(sq[i], tri[k], tri[(k + 1) % 3]));
    for (int k = 0; k < 3; ++k)
        for (int i = 0; i < 4; ++i) d = std::min(d, SegmentDistance(tri[k], sq[i], sq[(i + 1) % 4]));
    return d;
}
// Step 4's margin: a triangle that overlaps the cell's square shrunk by 0.1 on every side, or misses it grown by 0.1,
// overlaps it by more than 0.1 of a cell or misses it by more than 0.1; one that does neither is within the margin.
static bool ClearOfMargin(glm::vec2 a, glm::vec2 b, glm::vec2 c, glm::vec2 cell)
{
    return Overlaps(a, b, c, cell + 0.1f, cell + 0.9f) == Overlaps(a, b, c, cell - 0.1f, cell + 1.1f);
}
// App A's show.frag colours (the README's).
static const glm::vec3 kBackground{0.055f, 0.063f, 0.090f};
static const glm::vec3 kGrid{0.120f, 0.135f, 0.180f};
static const glm::vec3 kWires[3] = {{0.95f, 0.22f, 0.25f}, {0.20f, 0.85f, 0.35f}, {0.25f, 0.45f, 1.00f}};

// ---- App B: the README's fan (Apps/103b/README.md), copied ----
struct Slivers
{
    static std::vector<glm::vec2> MakeFan()
    {
        std::vector<glm::vec2> rim;
        for (int k = -12; k < 12; k += 2) rim.push_back({12.f, float(k)});
        for (int k = 12; k > -12; k -= 2) rim.push_back({float(k), 12.f});
        for (int k = 12; k > -12; k -= 2) rim.push_back({-12.f, float(k)});
        for (int k = -12; k < 12; k += 2) rim.push_back({float(k), -12.f});
        const glm::vec2 hub{16.5f, 16.5f};
        std::vector<glm::vec2> fan;
        for (size_t i = 0; i < rim.size(); ++i)
        {
            fan.push_back(hub);
            fan.push_back(hub + rim[i]);
            fan.push_back(hub + rim[(i + 1) % rim.size()]);
        }
        return fan;
    }
};
// How many slivers of the fan overlap cell (x, y) of a map.
static int SliversOver(const std::vector<glm::vec2>& fan, glm::vec2 cell)
{
    int n = 0;
    for (size_t i = 0; i + 2 < fan.size(); i += 3)
        n += Overlaps(fan[i], fan[i + 1], fan[i + 2], cell, cell + 1.f) ? 1 : 0;
    return n;
}
// App B's show.frag colours (the README's).
static const glm::vec3 kCounts[5] = {{0.13f, 0.35f, 0.72f}, {0.10f, 0.62f, 0.58f}, {0.55f, 0.80f, 0.30f},
                                     {0.98f, 0.78f, 0.25f}, {0.98f, 0.42f, 0.22f}};

// ================= Step 7: App A's background, and the path =================
TRACE(step7)
{
    VkClearColorValue background{{0.055f, 0.063f, 0.090f, 1.f}};   // the grid's background
    CHECK(background.float32[3] == 1.f);
    long red = std::lround(background.float32[0] * 255.f);         // 14: the target keeps a byte; green 16, blue 23
    CHECK(red == 14 && Byte(background.float32[1]) == 16 && Byte(background.float32[2]) == 23);
    bool offered = false;                                          // IsExtensionEnabled's answer on the course's GPU
    Voxeliser::Mode mode = Voxeliser::Mode::Auto;                  // no --conservative given: auto
    bool gpuConservative = offered && mode == Voxeliser::Mode::Auto;   // false: the emulation
    CHECK(!gpuConservative);
}
TRACE(byhand_step7)
{
    // A GPU with the extension, and --conservative emulate: the emulation; with auto, the GPU's own.
    bool offered = true;
    CHECK(!(offered && Voxeliser::Mode::Emulate == Voxeliser::Mode::Auto));
    CHECK(offered && Voxeliser::Mode::Auto == Voxeliser::Mode::Auto);
}

// ================= Step 8: the overlap test, worked on Step 2's ordinary triangle =================
TRACE(step8)
{
    glm::vec2 a{4.f, 12.f}, b{14.f, 12.5f}, c{6.5f, 27.f};       // Step 2's ordinary triangle, in cells
    float s = Sign(Cross(b - a, c - a));                          // 1: the cross product is 148.75
    CHECK(Cross(b - a, c - a) == 148.75f && s == 1.f);
    glm::vec2 lo = glm::min(glm::min(a, b), c) - 1.f;             // (3, 11): the box's low corner, a cell further out
    CHECK(lo == glm::vec2(3.f, 11.f));
    glm::vec2 size = glm::max(glm::max(a, b), c) + 1.f - lo;      // (12, 17): the grown box's size
    CHECK(size == glm::vec2(12.f, 17.f));
    glm::vec2 corner1 = lo + glm::vec2{2.f * size.x, 0.f};        // (27, 11): the grown triangle's corner 1
    glm::vec2 corner2 = lo + glm::vec2{0.f, 2.f * size.y};        // (3, 45): its corner 2
    CHECK(corner1 == glm::vec2(27.f, 11.f) && corner2 == glm::vec2(3.f, 45.f));
    glm::vec2 inward = s * glm::vec2{-(b.y - a.y), b.x - a.x};    // (-0.5, 10): edge a to b's normal, into the triangle
    CHECK(inward == glm::vec2(-0.5f, 10.f));
    glm::vec2 q{8.f, 15.f};                                       // cell (8, 14)'s corner furthest along it
    float d = glm::dot(q - a, inward);                            // 28: above 0, inside this edge
    CHECK(d == 28.f);
    bool in = Overlaps(a, b, c, {8.f, 14.f}, {9.f, 15.f});        // true: no axis separates them
    CHECK(in);
    bool touch = Overlaps(a, b, c, {4.f, 18.f}, {5.f, 19.f});     // false: only its corner (5, 18) is on edge c to a
    CHECK(!touch);
    uint32_t add = 1u << (8u * 1u);                               // 256: the green wire's 1, in bits 8 to 15
    CHECK(add == 256u);
}
TRACE(byhand_step8)
{
    const glm::vec2 a{4.f, 12.f}, b{14.f, 12.5f}, c{6.5f, 27.f};
    // The triangle covers 96 cells of the 32 x 32 grid, as renders/make.out's clipping and the GPU's test said.
    CHECK(CountCells(a, b, c) == 96);
    // Cell (8, 14) is wholly inside: every corner of its square is.
    CHECK(Overlaps(a, b, c, {8.f, 14.f}, {8.01f, 14.01f}) && Overlaps(a, b, c, {8.99f, 14.99f}, {9.f, 15.f}));
    // Cell (4, 18): edge c to a passes through its corner (5, 18) and the square is on its outer side: a touch.
    const float atY18 = a.x + (18.f - a.y) / (c.y - a.y) * (c.x - a.x);
    CHECK(atY18 == 5.f);
    CHECK(Overlaps(a, b, c, {4.f, 18.f}, {5.f, 19.f}, true, true, true, true));   // with `<`, the touch counts (a07)
    // @question 1: the needle's grown corner 1 is at x 59.
    const glm::vec2 na{2.f, 3.f}, nb{29.f, 5.6f}, nc{29.f, 5.f};
    const glm::vec2 nlo = glm::min(glm::min(na, nb), nc) - 1.f;
    const glm::vec2 nsize = glm::max(glm::max(na, nb), nc) + 1.f - nlo;
    CHECK(nlo == glm::vec2(1.f, 2.f) && nsize.x == 29.f && Near(nsize.y, 4.6, 1e-5));
    CHECK(nlo.x + 2.f * nsize.x == 59.f);
    // @question 2: the needle's sign is -1 (its corners go round the other way): the cross product is -16.2.
    CHECK(Near(Cross(nb - na, nc - na), -16.2, 1e-4) && Sign(Cross(nb - na, nc - na)) == -1.f);
    // @question 3: edge b to c, cell (13, 14): q = (13, 14), the dot product 3.25: inside that edge.
    const glm::vec2 n = Sign(Cross(b - a, c - a)) * glm::vec2(-(c.y - b.y), c.x - b.x);
    CHECK(n == glm::vec2(-14.5f, -7.5f));
    const glm::vec2 q{n.x > 0.f ? 14.f : 13.f, n.y > 0.f ? 15.f : 14.f};
    CHECK(q == glm::vec2(13.f, 14.f) && glm::dot(q - b, n) == 3.25f);
    CHECK(Overlaps(a, b, c, {13.f, 14.f}, {14.f, 15.f}));
    // @question 4: the blue wire adds 65536.
    CHECK((1u << (8u * 2u)) == 65536u);
    // The nearest corner (a06): a cell wholly inside still passes, one the triangle only crosses does not.
    CHECK(Overlaps(a, b, c, {8.f, 14.f}, {9.f, 15.f}, true, true, false));
    CHECK(!Overlaps(a, b, c, {13.f, 14.f}, {14.f, 15.f}, true, true, false));
    // The spec's cells, with the wires as the README makes them (apps' checks; renders/appvariants.out names them):
    const auto strips = Voxeliser::MakeWires();
    CHECK(TrianglesOver(strips[0], 60, 14) == 1);                          // (60, 14): one red triangle
    CHECK(TrianglesOver(strips[1], 29, 22) == 2);                          // (29, 22): two green ones
    CHECK(TrianglesOver(strips[1], 29, 22, false) == 0);                   // the sign left out: none (a05)
    CHECK(TrianglesOver(strips[0], 32, 22) == 2 && TrianglesOver(strips[1], 32, 22) == 2);   // the shared cell
    CHECK(TrianglesOver(strips[2], 5, 59) == 1);                           // (5, 59): one blue
    CHECK(TrianglesOver(strips[0], 14, 21) == 2);                          // (14, 21): two red
    CHECK(TrianglesOver(strips[2], 49, 9) == 0 && TrianglesOver(strips[2], 49, 9, true, true, true, false) > 0); // box only: lit (a03)
    CHECK(TrianglesOver(strips[0], 60, 14, true, true, false) == 0);       // the nearest corner: (60, 14) dark (a06)
    CHECK(TrianglesOver(strips[0], 60, 14, true, false) >= 1);             // the edges alone: at least as many (a04)
    CHECK(TrianglesOver(strips[0], 49, 9) == 0 && TrianglesOver(strips[1], 49, 9) == 0);
    // Cell (49, 9) is inside the box of one blue triangle, and its square is 2.11 cells from that triangle (a03).
    {
        const auto& blue = strips[2];
        const uint32_t n = static_cast<uint32_t>(blue.size());
        int boxes = 0;
        double apart = 0.0;
        for (uint32_t t = 0; t < Rasterizer::PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n); ++t)
        {
            const auto v = Rasterizer::PrimitiveVertices(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n, t);
            if (!Overlaps(blue[v[0]], blue[v[1]], blue[v[2]], {49.f, 9.f}, {50.f, 10.f}, true, true, true, false, false))
                continue;
            ++boxes;
            apart = CellDistance(blue[v[0]], blue[v[1]], blue[v[2]], 49, 9);
        }
        CHECK(boxes == 1 && Near(apart, 2.11, 0.005));
    }
    // Step 4's margin: each of the 164 triangles is clear of each of the seven cells App A's spec reads by 0.1 of a cell.
    {
        const glm::vec2 cells[7] = {{60.f, 14.f}, {49.f, 9.f}, {29.f, 22.f}, {32.f, 22.f}, {5.f, 59.f}, {14.f, 21.f}, {12.f, 25.f}};
        int tested = 0, within = 0;
        for (const auto& strip : strips)
        {
            const uint32_t n = static_cast<uint32_t>(strip.size());
            for (uint32_t t = 0; t < Rasterizer::PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n); ++t)
            {
                const auto v = Rasterizer::PrimitiveVertices(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n, t);
                for (const auto& cell : cells)
                {
                    ++tested;
                    within += ClearOfMargin(strip[v[0]], strip[v[1]], strip[v[2]], cell) ? 0 : 1;
                }
            }
        }
        CHECK(tested == 164 * 7 && within == 0);
    }
}

// ================= Step 9: the strips =================
TRACE(step9)
{
    auto strips = Voxeliser::MakeWires();                      // red 58 points, green 74, blue 38: two a centre point
    CHECK(strips[0].size() == 58u && strips[1].size() == 74u && strips[2].size() == 38u);
    uint32_t n = static_cast<uint32_t>(strips[0].size());     // 58
    uint32_t triangles = Rasterizer::PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n);   // 56: n - 2
    CHECK(triangles == 56u);
    auto t0 = Rasterizer::PrimitiveVertices(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n, 0u);       // 0, 1, 2
    CHECK((t0 == std::vector<uint32_t>{0u, 1u, 2u}));
    auto t1 = Rasterizer::PrimitiveVertices(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n, 1u);       // 1, 3, 2: turned round
    CHECK((t1 == std::vector<uint32_t>{1u, 3u, 2u}));
}
TRACE(byhand_step9)
{
    const auto strips = Voxeliser::MakeWires();
    uint32_t points = 0u, triangles = 0u, first[3] = {}, firstT[3] = {};
    for (int w = 0; w < 3; ++w)
    {
        first[w] = points;
        firstT[w] = triangles;
        points += static_cast<uint32_t>(strips[w].size());
        triangles += Rasterizer::PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, static_cast<uint32_t>(strips[w].size()));
    }
    CHECK(points == 170u && triangles == 164u);                       // the log's line
    CHECK(first[1] == 58u && firstT[1] == 56u && first[2] == 132u && firstT[2] == 128u);
    // A strip read as a list: 58 points make 19 triangles, a third of 56 and one more.
    CHECK(58u / 3u == 19u);
    // Every second triangle not turned round: either winding passes the test (the sign of the area), so the counts
    // of the spec's cells are the same.
    const auto& red = strips[0];
    int turned = 0, plain = 0;
    for (uint32_t t = 0; t + 2 < red.size(); ++t)
    {
        const auto v = Rasterizer::PrimitiveVertices(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 58u, t);
        turned += Overlaps(red[v[0]], red[v[1]], red[v[2]], {60.f, 14.f}, {61.f, 15.f}) ? 1 : 0;
        plain += Overlaps(red[t], red[t + 1], red[t + 2], {60.f, 14.f}, {61.f, 15.f}) ? 1 : 0;
    }
    CHECK(turned == 1 && plain == 1);
}

// ================= Step 10: a count's bytes, and a wire's draw =================
TRACE(step10)
{
    uint32_t count = 0u;                         // a cell, cleared
    count += 1u << (8u * 0u);                    // 0x00000001: one red triangle
    CHECK(count == 0x1u);
    count += 1u << (8u * 0u);                    // 0x00000002: a second
    CHECK(count == 0x2u);
    count += 1u << (8u * 1u);                    // 0x00000102: one green
    CHECK(count == 0x102u);
    uint32_t green = (count >> 8u) & 255u;       // 1: the green wire's byte
    CHECK(green == 1u && (count & 255u) == 2u);
    uint32_t firstVertex = 3u * 56u;             // 168: the green wire's first triangle is 56
    uint32_t vertexCount = 3u * 72u;             // 216: its 72 triangles
    CHECK(firstVertex == 168u && vertexCount == 216u);
}
TRACE(byhand_step10)
{
    // Blue's draw: from 3 x 128 = 384, 3 x 36 = 108 vertices; the grid needs 64 x 8 = 512 pixels each way.
    CHECK(3u * 128u == 384u && 3u * 36u == 108u && 64u * 8u == 512u);
    // gl_VertexIndex 170 of the green wire's draw: triangle 56 + 0 ... index 170 / 3 * 3 = 168, its second corner.
    CHECK(170 / 3 * 3 == 168 && 170 - 168 == 2);
    // With every add into byte 0 (a12): the shared cell holds 4, read as red 4.
    CHECK(2u + 2u == 4u);
}

// ================= Step 11: a cell's colour =================
TRACE(step11)
{
    glm::vec3 one = kBackground + kWires[0] * (0.30f + 0.175f * 1.f);   // one red triangle: 0.506, 0.168, 0.209
    CHECK(Near(one.r, 0.506, 0.0005) && Near(one.g, 0.168, 0.0005) && Near(one.b, 0.209, 0.0005));
    glm::ivec3 bytes = Bytes(one);                                       // 129, 43, 53: the check of cell (60, 14)
    CHECK(bytes == glm::ivec3(129, 43, 53));
    glm::vec3 line = glm::mix(one, kGrid, 0.6f);                         // 70, 38, 49 as bytes: 60 % towards the grid, on row 8 y
    CHECK(Bytes(line) == glm::ivec3(70, 38, 49));
}
TRACE(byhand_step11)
{
    // Two red: 171, 53, 64 (cell (14, 21)); two green: 47, 157, 81 (cell (29, 22)); both: 205, 193, 122 (32, 22);
    // one blue: 44, 71, 144 (cell (5, 59)); five red, the same as four.
    CHECK(Bytes(kBackground + kWires[0] * 0.65f) == glm::ivec3(171, 53, 64));
    CHECK(Bytes(kBackground + kWires[1] * 0.65f) == glm::ivec3(47, 157, 81));
    CHECK(Bytes(kBackground + kWires[0] * 0.65f + kWires[1] * 0.65f) == glm::ivec3(205, 193, 122));
    CHECK(Bytes(kBackground + kWires[2] * 0.475f) == glm::ivec3(44, 71, 144));
    CHECK(Bytes(kBackground) == glm::ivec3(14, 16, 23));
    // Counted twice (a14): one blue triangle shows as two, 55, 91, 189.
    CHECK(Bytes(kBackground + kWires[2] * 0.65f) == glm::ivec3(55, 91, 189));
}

// ================= Step 12: the wire over a cell =================
TRACE(step12)
{
    glm::vec3 cell = kBackground + kWires[0] * (0.30f + 0.175f * 2.f);   // two red triangles: 171, 53, 64 as bytes
    CHECK(Bytes(cell) == glm::ivec3(171, 53, 64));
    glm::vec3 wire{1.0f, 0.97f, 0.88f};                                   // wire.frag's colour, alpha 0.55
    glm::vec3 seen = wire * 0.55f + cell * (1.f - 0.55f);                 // 217, 160, 152 as bytes: the check at (101, 205)
    CHECK(Bytes(seen) == glm::ivec3(217, 160, 152));
}

// ================= Step 13: App B's background =================
TRACE(step13)
{
    VkClearColorValue background{{0.050f, 0.055f, 0.075f, 1.f}};   // the maps' background
    long red = std::lround(background.float32[0] * 255.f);         // 13; green 14, blue 19
    CHECK(red == 13 && Byte(background.float32[1]) == 14 && Byte(background.float32[2]) == 19);
}

// ================= Step 14: the fan, and the cell of the right map =================
TRACE(step14)
{
    auto fan = Slivers::MakeFan();                               // 144 corners: 48 slivers, three corners each
    CHECK(fan.size() == 144u);
    glm::vec2 fragment{44.5f, 12.5f};                            // gl_FragCoord.xy in texel (44, 12) of the image
    glm::vec2 cell = glm::floor(fragment) - glm::vec2{32.f, 0.f};   // (12, 12): the right map's origin taken away
    CHECK(cell == glm::vec2(12.f, 12.f));
    glm::vec2 wrong = fragment - glm::vec2{32.f, 0.f};           // (12.5, 12.5): without floor, half a cell off
    CHECK(wrong == glm::vec2(12.5f, 12.5f));
}
TRACE(byhand_step14)
{
    const auto fan = Slivers::MakeFan();
    // Every corner is the hub or one of 48 rim points: 49 points.
    std::vector<glm::vec2> distinct;
    for (const auto& p : fan)
    {
        bool seen = false;
        for (const auto& d : distinct) seen = seen || d == p;
        if (!seen) distinct.push_back(p);
    }
    CHECK(distinct.size() == 49u);
    // The origin left out (b12): the right map's cell (12, 12) tested as (44, 12): no sliver reaches x 44.
    CHECK(SliversOver(fan, {44.f, 12.f}) == 0);
    // The hub's cell: all 48.
    CHECK(SliversOver(fan, {16.f, 16.f}) == 48);
}

// ================= Step 15: a pixel of the target, its texel, its colour =================
TRACE(step15)
{
    glm::ivec2 pixel{356, 225};                                    // the check of cell (12, 12) of the right map
    glm::ivec2 local = pixel - glm::ivec2{0, 128};                 // (356, 97): from the maps' top
    CHECK(local == glm::ivec2(356, 97));
    int side = local.x / 256;                                      // 1: the right map
    CHECK(side == 1);
    glm::ivec2 cell = glm::ivec2{local.x % 256, local.y} / 8;      // (12, 12)
    CHECK(cell == glm::ivec2(12, 12));
    glm::ivec2 texel = cell + glm::ivec2{32 * side, 0};            // (44, 12)
    CHECK(texel == glm::ivec2(44, 12));
    glm::ivec3 four = Bytes(kCounts[4 - 1]);                       // 250, 199, 64: the colour of a count of 4
    CHECK(four == glm::ivec3(250, 199, 64));
}
TRACE(byhand_step15)
{
    CHECK(Bytes(kCounts[0]) == glm::ivec3(33, 89, 184));    // a count of 1
    CHECK(Bytes(kCounts[1]) == glm::ivec3(26, 158, 148));   // 2: b06's teal
    CHECK(int(48.f + 0.5f) == 48 && std::min(48, 5) - 1 == 4);   // the hub: the colour of 5 and more
    // Pixel (177, 263): the left map's cell (22, 16).
    CHECK(glm::ivec2(177 % 256, 263 - 128) / 8 == glm::ivec2(22, 16));
}

// ================= Step 16: the right map =================
TRACE(step16)
{
    auto fan = Slivers::MakeFan();
    int touching = SliversOver(fan, {12.f, 12.f});   // 4: the slivers that overlap cell (12, 12)
    CHECK(touching == 4);
}
TRACE(byhand_step16)
{
    const auto fan = Slivers::MakeFan();
    // The box alone (b03): more than four slivers' boxes hold cell (12, 12).
    int boxOnly = 0;
    for (size_t i = 0; i < fan.size(); i += 3)
    {
        const glm::vec2 lo = glm::min(glm::min(fan[i], fan[i + 1]), fan[i + 2]);
        const glm::vec2 hi = glm::max(glm::max(fan[i], fan[i + 1]), fan[i + 2]);
        boxOnly += (hi.x > 12.f && lo.x < 13.f && hi.y > 12.f && lo.y < 13.f) ? 1 : 0;
    }
    CHECK(boxOnly > 4);
    // Its centre (12.5, 12.5) is on the diagonal from the hub to the rim corner (4.5, 4.5), which two slivers share.
    int sharing = 0;
    for (size_t i = 0; i < fan.size(); i += 3)
        sharing += (fan[i + 1] == glm::vec2(4.5f, 4.5f) || fan[i + 2] == glm::vec2(4.5f, 4.5f)) ? 1 : 0;
    CHECK(sharing == 2);
    // Step 4's margin for the right map's checked cell: every sliver is clear of cell (12, 12) by 0.1 of a cell.
    int within = 0;
    for (size_t i = 0; i < fan.size(); i += 3)
        within += ClearOfMargin(fan[i], fan[i + 1], fan[i + 2], {12.f, 12.f}) ? 0 : 1;
    CHECK(within == 0);
    // The @seen's "1 or 2 along the rim": the 96 cells of the rim's ring (column or row 4 or 28, within 4 to 28).
    int ones = 0, twos = 0, others = 0;
    for (int y = 4; y <= 28; ++y)
        for (int x = 4; x <= 28; ++x)
        {
            if (x != 4 && x != 28 && y != 4 && y != 28) continue;
            const int k = SliversOver(fan, {float(x), float(y)});
            ones += k == 1 ? 1 : 0;
            twos += k == 2 ? 1 : 0;
            others += (k != 1 && k != 2) ? 1 : 0;
        }
    CHECK(ones == 48 && twos == 48 && others == 0);
}

// ================= Step 17: the edges' pixel =================
TRACE(step17)
{
    glm::vec2 centre{150.5f, 278.5f};                            // the check's pixel, its centre on the target
    glm::vec2 inMap = (centre - glm::vec2{0.f, 128.f}) / 8.f;    // (18.8125, 18.8125): x = y, on the edge to (28.5, 28.5)
    CHECK(inMap == glm::vec2(18.8125f, 18.8125f));
}
