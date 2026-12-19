// Lesson 112's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 112 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Common::Colour,
// Common::CpuRandom, Common::Perspective and LookAt, Lesson 93's GenerateInstancedDraws, Lesson 81's StatisticIndex)
// and work the apps' arithmetic as the READMEs and the answer give it (the beam's planes, the boats, the culling's
// sums and slots, the map's pixels, the check's counts and verdicts, the band, the stars, the generator's three
// phases, the pool, the expected statistics, the panel). What the apps do with each mistake is measured by
// renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the By-hand answers and the
// @question numbers.
#include <Common/Colour.hpp>
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
#include <GpuDriven/DrawGeneration.hpp>
#include <Profiling/Queries.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }

// The apps' public types, as the answer's Harbour.hpp and Telescope.hpp declare them.
struct Harbour
{
    enum class Faults : uint32_t { None, Planted };
    struct Boat
    {
        glm::vec3 centre;
        float     radius;
    };
    struct Beam
    {
        std::array<glm::vec4, 6> planes;
        uint32_t                 faults;
    };
    enum class Should { Keep, Cull, Either };
    enum class Verdict : uint32_t { Unchecked, Kept, Culled, Either, Missing, Extra, Twice };
};
struct Telescope
{
    static constexpr uint32_t kStars = 192u, kMeshes = 4u;
    struct Star
    {
        glm::vec2 centre;
        float     radius;
        uint32_t  mesh;
    };
    struct Draws
    {
        uint32_t              listSize, pad0, pad1, pad2;
        VkDrawIndirectCommand commands[kMeshes];
        uint32_t              instances[kStars];
    };
    struct View
    {
        glm::vec2 centre;
        float     radius;
        uint32_t  plant;
    };
};

// ---- App A: the beam, the boats, the culling, the check, the band ----
constexpr glm::vec3 kLamp{0.f, 4.f, 34.f};
static glm::vec4 Plane(const glm::vec4& row) { return row / glm::length(glm::vec3(row)); }
static std::array<glm::vec4, 6> BeamPlanes(const glm::vec3& lamp = kLamp)
{
    const glm::mat4 camera = Common::Perspective(glm::radians(50.f), 1.6f, 1.f, 64.f) *
                             Common::LookAt(lamp, lamp + glm::vec3(0.f, 0.f, -1.f));
    const glm::mat4 rows = glm::transpose(camera);
    return {Plane(rows[3] + rows[0]), Plane(rows[3] - rows[0]), Plane(rows[3] + rows[1]),
            Plane(rows[3] - rows[1]), Plane(rows[2]),           Plane(rows[3] - rows[2])};
}
static std::vector<Harbour::Boat> MakeBoats(const std::array<glm::vec4, 6>& planes)
{
    std::vector<Harbour::Boat> boats{
        {{-27.f, 0.f, 0.f}, 0.f},   {{0.f, 4.f, 33.4f}, 0.3f}, {{6.f, 30.f, 4.f}, 1.5f}, {{34.f, 0.f, -10.f}, 1.f},
        {{0.f, 0.f, -32.f}, 1.f},   {{0.f, 0.f, 38.f}, 1.f},   {{-19.1f, 0.f, 10.f}, 1.f}, {{-36.f, 0.f, 20.f}, 1.f},
        {{0.f, 0.f, 0.f}, 1.2f},    {{-6.f, 0.f, -8.f}, 1.f}};
    const glm::vec4& left = planes[0];
    const glm::vec3& c = boats[0].centre;
    boats[0].radius = static_cast<float>(-(double(left.x) * c.x + double(left.y) * c.y + double(left.z) * c.z +
                                           double(left.w)));
    Common::CpuRandom random(112u);
    while (boats.size() < 200u)
    {
        const float x = random.Range(-38.f, 38.f);
        const float z = random.Range(-38.f, 38.f);
        boats.push_back({{x, 0.f, z}, random.Range(0.5f, 1.3f)});
    }
    return boats;
}
// cull.comp's sum for one plane, in float, in the shader's order
static float Sum(const glm::vec4& q, const glm::vec3& c) { return q.x * c.x + q.y * c.y + q.z * c.z + q.w; }
static bool KeptByShader(const Harbour::Boat& b, const std::array<glm::vec4, 6>& planes)
{
    for (const glm::vec4& q : planes)
        if (Sum(q, b.centre) < -b.radius)
            return false;
    return true;
}
// Step 10's reference (exact), and Step 11's (with the band k u times the size)
static Harbour::Should Reference(const Harbour::Boat& b, const std::array<glm::vec4, 6>& planes, double k = 10.0)
{
    constexpr double u = 1.0 / 16777216.0;
    bool inside = true;
    for (const glm::vec4& q : planes)
    {
        const double terms[5] = {double(q.x) * b.centre.x, double(q.y) * b.centre.y, double(q.z) * b.centre.z,
                                 double(q.w), double(b.radius)};
        double margin = 0.0, size = 0.0;
        for (double t : terms)
        {
            margin += t;
            size += std::fabs(t);
        }
        const double bound = k * u * size;
        if (margin < -bound)
            return Harbour::Should::Cull;
        if (margin <= bound)
            inside = false;
    }
    return inside ? Harbour::Should::Keep : Harbour::Should::Either;
}
static double Margin(const Harbour::Boat& b, const glm::vec4& q)
{
    return double(q.x) * b.centre.x + double(q.y) * b.centre.y + double(q.z) * b.centre.z + double(q.w) +
           double(b.radius);
}
static double Bound(const Harbour::Boat& b, const glm::vec4& q)
{
    return 10.0 / 16777216.0 *
           (std::fabs(double(q.x) * b.centre.x) + std::fabs(double(q.y) * b.centre.y) +
            std::fabs(double(q.z) * b.centre.z) + std::fabs(double(q.w)) + std::fabs(double(b.radius)));
}
// The list the culling writes, in boat order (on the GPU the order is the GPU's; the counts are the same)
static std::vector<uint32_t> Culled(const std::vector<Harbour::Boat>& boats, const std::array<glm::vec4, 6>& planes,
                                    bool planted)
{
    std::vector<uint32_t> list;
    for (uint32_t i = 0; i < boats.size(); ++i)
    {
        bool kept = KeptByShader(boats[i], planes);
        if (planted && i == 6u) kept = false;
        if (planted && i == 7u) kept = true;
        if (planted && i == 8u) list.push_back(i);
        if (kept) list.push_back(i);
    }
    return list;
}
static Harbour::Verdict VerdictOf(uint32_t times, Harbour::Should should)
{
    if (times > 1u) return Harbour::Verdict::Twice;
    if (should == Harbour::Should::Either) return Harbour::Verdict::Either;
    if (should == Harbour::Should::Keep) return times == 1u ? Harbour::Verdict::Kept : Harbour::Verdict::Missing;
    return times == 0u ? Harbour::Verdict::Culled : Harbour::Verdict::Extra;
}
static std::vector<uint32_t> Times(const std::vector<uint32_t>& list)
{
    std::vector<uint32_t> times(200u, 0u);
    for (uint32_t b : list)
        if (b < 200u) ++times[b];
    return times;
}

// ---- App B: the stars, the generator, the pool ----
constexpr Telescope::View kView{{256.f, 192.f}, 150.f, 0u};
constexpr std::array<uint32_t, 4> kPoints{4u, 5u, 6u, 8u};
static std::vector<Telescope::Star> MakeStars()
{
    std::vector<Telescope::Star> stars;
    Common::CpuRandom random(112u);
    for (uint32_t i = 0; i < 192u; ++i)
    {
        const float column = static_cast<float>(i % 16u), row = static_cast<float>(i / 16u);
        const float x = 16.f + 32.f * column + random.Range(-4.f, 4.f);
        const float y = 16.f + 32.f * row + random.Range(-4.f, 4.f);
        const float radius = random.Range(7.f, 12.f);
        stars.push_back({{x, y}, radius, random.Below(4u)});
    }
    stars[5u * 16u + 7u] = {{240.f, 176.f}, 12.f, 0u};
    stars[5u * 16u + 8u] = {{272.f, 176.f}, 12.f, 1u};
    stars[6u * 16u + 7u] = {{240.f, 208.f}, 12.f, 2u};
    stars[6u * 16u + 8u] = {{272.f, 208.f}, 12.f, 3u};
    stars[0u]            = {{16.f, 16.f}, 12.f, 3u};
    return stars;
}
static bool InView(const Telescope::Star& s) { return glm::distance(s.centre, kView.centre) <= kView.radius + s.radius; }
static GpuDriven::MeshRange RangeOf(uint32_t m)
{
    GpuDriven::MeshRange range{0u, 6u * kPoints[m]};
    for (uint32_t k = 0; k < m; ++k)
        range.firstVertex += 6u * kPoints[k];
    return range;
}
static std::array<uint32_t, 4> CountKept(const std::vector<Telescope::Star>& stars)
{
    std::array<uint32_t, 4> counts{};
    for (const Telescope::Star& s : stars)
        if (InView(s)) ++counts[s.mesh];
    return counts;
}
// generate.comp's draws, the stars placed in order of number
static Telescope::Draws Generate(const std::vector<Telescope::Star>& stars, uint32_t plant)
{
    Telescope::Draws d{};
    const std::array<uint32_t, 4> counts = CountKept(stars);
    std::array<uint32_t, 4> cursor{};
    uint32_t run = 0;
    for (uint32_t m = 0; m < 4u; ++m)
    {
        const uint32_t vertices = RangeOf(m).vertexCount + (plant == 1u && m == 0u ? 3u : 0u);
        d.commands[m] = {vertices, counts[m], RangeOf(m).firstVertex, run};
        cursor[m] = run;
        run += counts[m];
    }
    d.listSize = run;
    for (uint32_t i = 0; i < 192u; ++i)
        if (InView(stars[i])) d.instances[cursor[stars[i].mesh]++] = i;
    return d;
}
static uint64_t VerticesOf(const std::vector<VkDrawIndirectCommand>& commands)
{
    uint64_t v = 0;
    for (const VkDrawIndirectCommand& c : commands) v += uint64_t(c.vertexCount) * c.instanceCount;
    return v;
}
static uint64_t VerticesOf(const Telescope::Draws& d)
{
    return VerticesOf(std::vector<VkDrawIndirectCommand>(d.commands, d.commands + 4));
}
static std::vector<uint32_t> Kept(const std::vector<Telescope::Star>& stars)
{
    std::vector<uint32_t> v;
    for (uint32_t i = 0; i < stars.size(); ++i)
        if (InView(stars[i])) v.push_back(i);
    return v;
}
static std::vector<uint32_t> MeshOfEach(const std::vector<Telescope::Star>& stars)
{
    std::vector<uint32_t> v;
    for (const Telescope::Star& s : stars) v.push_back(s.mesh);
    return v;
}
static std::vector<GpuDriven::MeshRange> Ranges()
{
    std::vector<GpuDriven::MeshRange> v;
    for (uint32_t m = 0; m < 4u; ++m) v.push_back(RangeOf(m));
    return v;
}
// Step 10's reference: no band
static Harbour::Should Exact(const Harbour::Boat& b, const std::array<glm::vec4, 6>& planes)
{
    for (const glm::vec4& q : planes)
        if (Margin(b, q) < 0.0) return Harbour::Should::Cull;
    return Harbour::Should::Keep;
}
constexpr VkQueryPipelineStatisticFlags kStatistics = VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT |
                                                      VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT |
                                                      VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT;
// The panel's measured bar, as RecordPanel works it out
static long Bar(double measured, double expected) { return std::min(std::lround(150.0 * measured / expected), 154l); }

// =====================================================================================================================

TRACE(step7)
{
    VkClearColorValue night = Common::Colour::FromHex(0x0A1628u).AsClearColor();  // 0.039, 0.086, 0.157, 1: each byte over 255
    CHECK(Near(night.float32[0], 10.0 / 255, 1e-6) && Near(night.float32[1], 22.0 / 255, 1e-6));
    CHECK(Near(night.float32[2], 40.0 / 255, 1e-6) && night.float32[3] == 1.f);
    CHECK(Near(night.float32[0], 0.039, 0.0005) && Near(night.float32[1], 0.086, 0.0005) && Near(night.float32[2], 0.157, 0.0005));
    uint32_t pushed = static_cast<uint32_t>(Harbour::Faults::Planted);            // 1: what the culling is pushed for planted
    CHECK(pushed == 1u && static_cast<uint32_t>(Harbour::Faults::None) == 0u);
}

TRACE(step8)
{
    glm::vec3 lamp{0.f, 4.f, 34.f};                           // the lamp: the camera's eye
    CHECK(lamp == kLamp);
    std::array<glm::vec4, 6> planes = BeamPlanes(lamp);       // planes[0], the left: normal (0.802, 0, -0.598), distance 20.332
    CHECK(Near(planes[0].x, 0.802, 0.0005) && planes[0].y == 0.f && Near(planes[0].z, -0.598, 0.0005) && Near(planes[0].w, 20.332, 0.0005));
    CHECK(Near(glm::length(glm::vec3(planes[0])), 1.0, 1e-6));
    std::vector<Harbour::Boat> boats = MakeBoats(planes);     // 200 boats: the README's ten, then 190 from the seed 112
    CHECK(boats.size() == 200u && boats[9].centre == glm::vec3(-6.f, 0.f, -8.f));
    float r0 = boats[0].radius;                               // 1.309: minus the left plane's sum at (-27, 0, 0)
    CHECK(Near(r0, 1.309, 0.0005) && Near(r0, -Sum(planes[0], boats[0].centre), 1e-6));
    float s6 = Sum(planes[0], boats[6].centre);               // -0.957: boat 6's centre is 0.957 outside the left plane
    CHECK(Near(s6, -0.957, 0.0005));
    bool kept6 = KeptByShader(boats[6], planes);              // true: -0.957 is not below -1, minus its radius
    CHECK(kept6 && boats[6].radius == 1.f);
    float s4 = Sum(planes[5], boats[4].centre);               // -2.000: boat 4's centre is 2 beyond the far plane
    CHECK(Near(s4, -2.0, 0.0005));
    bool kept4 = KeptByShader(boats[4], planes);              // false: -2 is below -1
    CHECK(!kept4 && boats[4].radius == 1.f);
    std::vector<uint32_t> list = Culled(boats, planes, true); // 114 slots: the 113 the test keeps, less 6, plus 7, plus 8 again
    CHECK(list.size() == 114u && Culled(boats, planes, false).size() == 113u);
    CHECK(Times(list)[6] == 0u && Times(list)[7] == 1u && Times(list)[8] == 2u);
    uint32_t groups = (200u + 63u) / 64u;                     // 4 groups: 256 invocations, of which the last 56 have no boat
    CHECK(groups == 4u && groups * 64u - 200u == 56u);
}

TRACE(byhand_step8)
{
    const std::array<glm::vec4, 6> planes = BeamPlanes();
    const std::vector<Harbour::Boat> boats = MakeBoats(planes);
    // @question -20.48: boat 7's left sum; culled by the test
    CHECK(Near(Sum(planes[0], boats[7].centre), -20.48, 0.005) && !KeptByShader(boats[7], planes));
    // @question 0.061: boat 3's sum on the right plane is -0.939; its sphere reaches 0.061 inside; kept
    CHECK(Near(Sum(planes[1], boats[3].centre), -0.939, 0.0005) && Near(Margin(boats[3], planes[1]), 0.061, 0.0005));
    CHECK(KeptByShader(boats[3], planes));
    // @question -0.4: boat 1 on the near plane (0, 0, -1, 33), culled, inside the other five
    CHECK(planes[4] == glm::vec4(0.f, 0.f, -1.f, 33.f) && Near(Sum(planes[4], boats[1].centre), -0.4, 0.0005));
    CHECK(!KeptByShader(boats[1], planes));
    for (int p = 0; p < 6; ++p)
        if (p != 4) CHECK(Sum(planes[p], boats[1].centre) >= -boats[1].radius);
    // @question 1616: the list's bytes
    CHECK((4u + 400u) * sizeof(uint32_t) == 1616u);
    // the faults: boat 6 is kept by the test, boat 7 is not, boat 8 is
    CHECK(KeptByShader(boats[6], planes) && !KeptByShader(boats[7], planes) && KeptByShader(boats[8], planes));
    // By hand, a06: boat 3's centre is 0.94 outside the right plane
    CHECK(Near(Sum(planes[1], boats[3].centre), -0.94, 0.005));
    // the struct sizes
    CHECK(sizeof(Harbour::Boat) == 16u && sizeof(Harbour::Beam) == 100u);
}

TRACE(step9)
{
    glm::vec2 middle6 = (glm::vec2(-19.1f, 10.f) + 40.f) * 6.4f;       // (133.76, 320): boat 6's middle, in pixel (133, 320)
    CHECK(Near(middle6.x, 133.76, 0.0005) && Near(middle6.y, 320.0, 0.0005) && int(middle6.x) == 133);
    glm::vec2 ndc6 = glm::vec2(-19.1f, 10.f) / 40.f;                   // (-0.4775, 0.25): where boat.vert puts its centre
    CHECK(Near(ndc6.x, -0.4775, 1e-6) && Near(ndc6.y, 0.25, 1e-7));
    float half1 = std::max(0.3f, 0.5f) * 6.4f;                         // 3.2 pixels: boat 1, radius 0.3, drawn at 0.5
    CHECK(Near(half1, 3.2, 1e-6));
    uint32_t last = 200u - 1u - 199u;                                  // 0: instance 199, drawn last, is boat 0
    CHECK(last == 0u);
    glm::vec3 kept = Common::Colour::FromHex(0x4ADE80u).AsVec3();      // 0.290, 0.871, 0.502: boat.frag's colour for Kept
    CHECK(Near(kept.r, 0.290, 0.0005) && Near(kept.g, 0.871, 0.0005) && Near(kept.b, 0.502, 0.0005));
    CHECK(static_cast<uint32_t>(Harbour::Verdict::Kept) == 1u && static_cast<uint32_t>(Harbour::Verdict::Twice) == 6u);
}

TRACE(byhand_step9)
{
    // boat 3's checked pixel (473, 192)
    const glm::vec2 m3 = (glm::vec2(34.f, -10.f) + 40.f) * 6.4f;
    CHECK(Near(m3.x, 473.6, 0.0005) && Near(m3.y, 192.0, 0.0005) && int(m3.x) == 473);
    // boat 1 at its own radius: 1.92 pixels; its middle pixel (256, 469) is 0.56 from its centre, inside 0.75 of it
    const glm::vec2 c1 = (glm::vec2(0.f, 33.4f) + 40.f) * 6.4f;
    CHECK(int(c1.x) == 256 && int(c1.y) == 469);
    const float d = glm::distance(glm::vec2(256.5f, 469.5f), c1);
    CHECK(Near(0.3 * 6.4, 1.92, 1e-6) && Near(d, 0.56, 0.005) && d < 0.75f * 1.92f);
}

TRACE(step10)
{
    std::array<glm::vec4, 6> planes = BeamPlanes(); //~
    std::vector<Harbour::Boat> boats = MakeBoats(planes); //~
    std::vector<uint32_t> list = {8u, 3u, 8u, 9u, 7u};                    // five slots, in the GPU's order; boat 6 in none
    CHECK(std::count(list.begin(), list.end(), 6u) == 0);
    std::vector<uint32_t> times = Times(list);                            // boat 8: 2; boats 3, 9 and 7: 1; boat 6: 0
    CHECK(times[8] == 2u && times[3] == 1u && times[9] == 1u && times[7] == 1u && times[6] == 0u);
    Harbour::Verdict v8 = VerdictOf(times[8], Exact(boats[8], planes));   // Twice: asked first, whatever the reference says
    CHECK(v8 == Harbour::Verdict::Twice && Exact(boats[8], planes) == Harbour::Should::Keep);
    CHECK(VerdictOf(2u, Harbour::Should::Cull) == Harbour::Verdict::Twice);
    Harbour::Verdict v3 = VerdictOf(times[3], Exact(boats[3], planes));   // Kept: keep, and once
    CHECK(v3 == Harbour::Verdict::Kept && Exact(boats[3], planes) == Harbour::Should::Keep);
    Harbour::Verdict v7 = VerdictOf(times[7], Exact(boats[7], planes));   // Extra: cull, and once: kept though culled
    CHECK(v7 == Harbour::Verdict::Extra && Exact(boats[7], planes) == Harbour::Should::Cull);
    Harbour::Verdict v6 = VerdictOf(times[6], Exact(boats[6], planes));   // Missing: keep, and 0 times
    CHECK(v6 == Harbour::Verdict::Missing && Exact(boats[6], planes) == Harbour::Should::Keep);
    Harbour::Verdict v0 = VerdictOf(0u, Exact(boats[0], planes));         // Missing: the exact reference keeps boat 0
    CHECK(v0 == Harbour::Verdict::Missing && Exact(boats[0], planes) == Harbour::Should::Keep);
    CHECK(!KeptByShader(boats[0], planes));   // and the float test culls it: Step 10's state, boat 0 red
}

TRACE(byhand_step10)
{
    // a list whose count is 3, holding 3, 300 and 3: boat 3 twice, one stray
    const std::vector<uint32_t> list = {3u, 300u, 3u};
    const std::vector<uint32_t> times = Times(list);
    uint32_t strays = 0;
    for (uint32_t b : list) strays += b >= 200u;
    CHECK(times[3] == 2u && strays == 1u && VerdictOf(times[3], Harbour::Should::Keep) == Harbour::Verdict::Twice);
    // a count of 450: only 400 slots read
    CHECK(std::min(450u, 400u) == 400u);
}

TRACE(step11)
{
    std::array<glm::vec4, 6> planes = BeamPlanes(); //~
    std::vector<Harbour::Boat> boats = MakeBoats(planes); //~
    double m0 = Margin(boats[0], planes[0]);     // 0.0000: boat 0's sphere touches the left plane
    CHECK(Near(m0, 0.0, 0.00005));
    double b0 = Bound(boats[0], planes[0]);      // 2.58e-05: 10 u times 43.28, the sum of its five terms' sizes
    CHECK(Near(b0, 2.58e-05, 0.005e-05) && Near(b0 * 16777216.0 / 10.0, 43.28, 0.005) && std::fabs(m0) <= b0);
    Harbour::Should s0 = Reference(boats[0], planes);  // Either: inside the band on the left plane
    CHECK(s0 == Harbour::Should::Either);
    double m6 = Margin(boats[6], planes[0]);     // 0.0432: boat 6's sphere is 0.043 inside the left plane
    CHECK(Near(m6, 0.0432, 0.00005));
    Harbour::Should s6 = Reference(boats[6], planes);  // Keep: above its bound on every plane; on the left, 2.54e-05
    CHECK(s6 == Harbour::Should::Keep && Near(Bound(boats[6], planes[0]), 2.54e-05, 0.005e-05));
    CHECK(std::all_of(planes.begin(), planes.end(), [&](const glm::vec4& q) { return Margin(boats[6], q) > Bound(boats[6], q); }));
    double m1 = Margin(boats[1], planes[4]);     // -0.1000: boat 1 is nearer than the near plane
    CHECK(Near(m1, -0.1, 0.00005));
    Harbour::Should s1 = Reference(boats[1], planes);  // Cull: below minus its bound, 3.98e-05
    CHECK(s1 == Harbour::Should::Cull && Near(Bound(boats[1], planes[4]), 3.98e-05, 0.005e-05));
}

TRACE(byhand_step11)
{
    const std::array<glm::vec4, 6> planes = BeamPlanes();
    const std::vector<Harbour::Boat> boats = MakeBoats(planes);
    // a04: compared exactly, the reference keeps boat 0, and the float test culls it
    CHECK(Exact(boats[0], planes) == Harbour::Should::Keep && !KeptByShader(boats[0], planes));
    // a05: a guessed tolerance of 0.05 calls boat 6 either (its margin 0.043 is inside it)
    CHECK(Margin(boats[6], planes[0]) < 0.05);
    // 5 u and 10 u: the same 113 / 86 / 1, and boat 0 the one either way
    int n10[3] = {}, n5[3] = {};
    for (const Harbour::Boat& b : boats)
    {
        ++n10[int(Reference(b, planes, 10.0))];
        ++n5[int(Reference(b, planes, 5.0))];
    }
    CHECK(n10[0] == 113 && n10[1] == 86 && n10[2] == 1 && n5[0] == 113 && n5[1] == 86 && n5[2] == 1);
    // the half-precision step: the reference's double rounding is 2^29 times smaller (2^-53 against 2^-24)
    CHECK(std::ldexp(1.0, -24) / std::ldexp(1.0, -53) == std::ldexp(1.0, 29));
}

TRACE(step12)
{
    VkClearColorValue night = Common::Colour::FromHex(0x070B1Au).AsClearColor();  // 0.027, 0.043, 0.102, 1: each byte over 255
    CHECK(Near(night.float32[0], 0.027, 0.0005) && Near(night.float32[1], 0.043, 0.0005) && Near(night.float32[2], 0.102, 0.0005));
    CHECK(Near(night.float32[0], 7.0 / 255, 1e-6) && Near(night.float32[2], 26.0 / 255, 1e-6) && night.float32[3] == 1.f);
}

TRACE(step13)
{
    std::vector<Telescope::Star> stars = MakeStars();      // 192 stars, one in each cell of 16 x 12; five set by hand
    CHECK(stars.size() == 192u && stars[104].centre == glm::vec2(272.f, 208.f) && stars[104].mesh == 3u);
    bool in87 = InView(stars[87]);                         // true: (240, 176) is 22.6 from the view's middle
    CHECK(in87 && Near(glm::distance(stars[87].centre, kView.centre), 22.6, 0.05));
    bool in0 = InView(stars[0]);                           // false: (16, 16) is 297.6 from it, past 150 + 12
    CHECK(!in0 && Near(glm::distance(stars[0].centre, kView.centre), 297.6, 0.05) && stars[0].radius == 12.f);
    std::array<uint32_t, 4> counts = CountKept(stars);     // 18, 20, 19 and 23 stars of meshes 0 to 3: 80 in the view
    CHECK(counts[0] == 18u && counts[1] == 20u && counts[2] == 19u && counts[3] == 23u && Kept(stars).size() == 80u);
    Telescope::Draws sky = Generate(stars, 0u);            // (24, 18, 0, 0), (30, 20, 24, 18), (36, 19, 54, 38), (48, 23, 90, 57)
    CHECK(sky.commands[0].vertexCount == 24u && sky.commands[0].instanceCount == 18u && sky.commands[0].firstVertex == 0u && sky.commands[0].firstInstance == 0u);
    CHECK(sky.commands[1].vertexCount == 30u && sky.commands[1].instanceCount == 20u && sky.commands[1].firstVertex == 24u && sky.commands[1].firstInstance == 18u);
    CHECK(sky.commands[2].vertexCount == 36u && sky.commands[2].instanceCount == 19u && sky.commands[2].firstVertex == 54u && sky.commands[2].firstInstance == 38u);
    CHECK(sky.commands[3].vertexCount == 48u && sky.commands[3].instanceCount == 23u && sky.commands[3].firstVertex == 90u && sky.commands[3].firstInstance == 57u);
    Telescope::Draws planted = Generate(stars, 1u);        // the same, but mesh 0's command 27 vertices long
    CHECK(planted.commands[0].vertexCount == 27u && planted.commands[0].instanceCount == 18u);
    CHECK(planted.commands[1].vertexCount == 30u && planted.commands[2].vertexCount == 36u && planted.commands[3].vertexCount == 48u);
    size_t bytes = sizeof(Telescope::Draws);               // 848: 16 + 4 x 16 + 192 x 4
    CHECK(bytes == 848u && 16 + 4 * 16 + 192 * 4 == 848);
}

TRACE(byhand_step13)
{
    const std::vector<Telescope::Star> stars = MakeStars();
    const Telescope::Draws sky = Generate(stars, 0u), planted = Generate(stars, 1u);
    CHECK(sky.commands[3].firstInstance == 57u);            // @question 57
    CHECK(sky.listSize == 80u);                             // @question 80
    CHECK(VerticesOf(planted) == 2874u && VerticesOf(sky) == 2820u && 2874u - 2820u == 3u * 18u);   // @question 2874
    CHECK(486 + 600 + 684 + 1104 == 2874);
    CHECK(RangeOf(2).firstVertex == 54u);                   // @question 54
    CHECK(sizeof(Telescope::Star) == 16u && sizeof(Telescope::View) == 16u);
}

TRACE(step14)
{
    GpuDriven::MeshRange r2 = RangeOf(2);                                   // first vertex 54, 36 vertices: 12 triangles
    CHECK(r2.firstVertex == 54u && r2.vertexCount == 36u && r2.vertexCount / 3u == 12u && 2u * kPoints[2] == 12u);
    glm::vec2 tip = glm::vec2(240.f, 176.f) + 12.f * glm::vec2(0.f, -1.f);  // (240, 164): star 87's first point, straight up
    CHECK(tip == glm::vec2(240.f, 164.f));
    glm::vec2 clip = tip / glm::vec2(256.f, 192.f) - 1.f;                   // (-0.0625, -0.1458): where star.vert puts it
    CHECK(Near(clip.x, -0.0625, 1e-7) && Near(clip.y, -0.1458, 0.00005));
    size_t at = offsetof(Telescope::Draws, commands);                       // 16: the commands start after four uint
    CHECK(at == 16u);
}

TRACE(byhand_step14)
{
    // star 88's middle in clip coordinates
    const glm::vec2 c = glm::vec2(272.f, 176.f) / glm::vec2(256.f, 192.f) - 1.f;
    CHECK(Near(c.x, 0.0625, 1e-7) && Near(c.y, -0.0833, 0.00005));
    // the pool: 24, 30, 36, 48 from 0, 24, 54, 90
    CHECK(RangeOf(0).vertexCount == 24u && RangeOf(1).firstVertex == 24u && RangeOf(3).firstVertex == 90u && RangeOf(3).vertexCount == 48u);
}

TRACE(step15)
{
    VkQueryPipelineStatisticFlags flags = kStatistics;    // bits 0, 1 and 2: vertices, primitives, vertex shader runs
    CHECK(flags == 0x7u);
    uint32_t at = *Profiling::StatisticIndex(flags, VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT);  // 2
    CHECK(at == 2u);
    CHECK(*Profiling::StatisticIndex(flags, VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT) == 0u);
    CHECK(*Profiling::StatisticIndex(flags, VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT) == 1u);
    uint32_t two = *Profiling::StatisticIndex(VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT |
                                              VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT,
                                              VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT);  // 1: bit 1 not asked
    CHECK(two == 1u);
}

TRACE(step16)
{
    std::vector<Telescope::Star> stars = MakeStars(); //~
    GpuDriven::GeneratedDraws reference = GpuDriven::GenerateInstancedDraws(Kept(stars), MeshOfEach(stars), {RangeOf(0u), RangeOf(1u), RangeOf(2u), RangeOf(3u)},
                                                                            GpuDriven::EmptyMeshes::KeepSlot);  // 4 commands
    CHECK(reference.commands.size() == 4u);
    CHECK(std::equal(reference.commands.begin(), reference.commands.end(), Generate(stars, 0u).commands, [](const VkDrawIndirectCommand& a, const VkDrawIndirectCommand& b) { return a.vertexCount == b.vertexCount && a.instanceCount == b.instanceCount && a.firstVertex == b.firstVertex && a.firstInstance == b.firstInstance; }));
    uint64_t vertices = VerticesOf(reference.commands);    // 2820: 24 x 18 + 30 x 20 + 36 x 19 + 48 x 23
    CHECK(vertices == 2820u && 24 * 18 + 30 * 20 + 36 * 19 + 48 * 23 == 2820);
    std::array<uint64_t, 3> expected{vertices, vertices / 3u, vertices};  // 2820 vertices, 940 triangles, at least 2820 runs
    CHECK(expected[0] == 2820u && expected[1] == 940u && expected[2] == 2820u);
    long bar = std::lround(150.0 * 2874.0 / 2820.0);      // 153: the planted pass's vertices bar, past the dim one's 150
    CHECK(bar == 153l && Bar(2874.0, 2820.0) == 153l);
}

TRACE(byhand_step16)
{
    // b10: each command's vertices once: 138
    CHECK(24u + 30u + 36u + 48u == 138u);
    // b03: one query around both passes: 2820 + 2874 = 5694
    CHECK(2820u + 2874u == 5694u);
    // the lamps' middles: query q, row k at (192 q + 8, 400 + 36 k), 20 x 24
    CHECK(192 * 0 + 8 + 10 == 18 && 400 + 36 * 0 + 12 == 412);
    CHECK(192 * 1 + 8 + 10 == 210 && 400 + 36 * 1 + 12 == 448);
    // one percent more: 2 pixels past; the bar stops at 154
    CHECK(Bar(1.01, 1.0) == 152l && Bar(2.0, 1.0) == 154l);
    // planted triangles 958, not 940; the vertex shader 2874 >= 2820
    CHECK(2874u / 3u == 958u && 2874u >= 2820u);
}
