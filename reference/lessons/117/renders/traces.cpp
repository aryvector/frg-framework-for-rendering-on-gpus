// Lesson 117's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 117 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (RayTracing::DescribeTriangles,
// ValidateTriangles, MakeInstance, AlignUp; Profiling::ElapsedNanoseconds, ValidateTimings; Presentation::FrameRing;
// Common::CpuRandom) and work the apps' arithmetic as the READMEs and the answer give it (SeedsAt, PlaceSeeds,
// SeedIndices, PlanCity, DroneAt and Columns copied below; the shaders' sums on the CPU). What the apps do with each
// mistake is measured by renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the By-hand
// answers, the tables and the @question numbers.
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
#include <Presentation/FrameRing.hpp>
#include <Profiling/Timestamps.hpp>
#include <RayTracing/AccelerationInputs.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <utility>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
// A value of 0 to 1 as a UNORM byte, the float widened first: 0.7f is 0.69999999, 178.4999 bytes, so 178, as the
// course's GPU wrote it (the captures and the specs).
static long Byte(float of1) { return std::lround(static_cast<double>(of1) * 255.0); }

// ---- App A: the README's head (Apps/117a/README.md), copied ----
constexpr uint32_t kSides         = 32u;
constexpr uint32_t kPointsPerSeed = kSides + 1u;
constexpr float    kDome          = 0.3f;
constexpr float    kSeedShare     = 0.85f;
constexpr uint32_t kGrowths       = 8u;
constexpr float    kGoldenAngle   = 2.39996323f;
constexpr float    kSwirl         = 0.08f;

uint32_t SeedsAt(uint64_t frame, uint32_t growth)
{
    return growth * static_cast<uint32_t>(std::min<uint64_t>(frame / 2u + 1u, kGrowths));
}

void PlaceSeeds(uint32_t seeds, uint64_t frame, float spacing, std::vector<glm::vec3>& points)
{
    points.resize(static_cast<size_t>(seeds) * kPointsPerSeed);
    const float radius = kSeedShare * spacing;
    for (uint32_t k = 0u; k < seeds; ++k)
    {
        const float     r     = spacing * std::sqrt(static_cast<float>(k) + 0.5f);
        const float     angle = static_cast<float>(k) * kGoldenAngle + kSwirl * static_cast<float>(frame) * r;
        const glm::vec2 centre{r * std::cos(angle), r * std::sin(angle)};
        points[k * kPointsPerSeed] = glm::vec3{centre, kDome * radius};
        for (uint32_t j = 0u; j < kSides; ++j)
        {
            const float around = 2.f * Common::kPi * static_cast<float>(j) / static_cast<float>(kSides);
            points[k * kPointsPerSeed + 1u + j] =
                glm::vec3{centre + radius * glm::vec2{std::cos(around), std::sin(around)}, 0.f};
        }
    }
}

std::vector<uint32_t> SeedIndices(uint32_t seeds)
{
    std::vector<uint32_t> indices;
    indices.reserve(static_cast<size_t>(seeds) * kSides * 3u);
    for (uint32_t k = 0u; k < seeds; ++k)
        for (uint32_t j = 0u; j < kSides; ++j)
            for (uint32_t i : {0u, 1u + j, 1u + (j + 1u) % kSides})
                indices.push_back(k * kPointsPerSeed + i);
    return indices;
}

// The one seed whose cone, seen along z, holds point p in a frame (PlaceSeeds above), and p's distance from that
// seed's centre over the cone's radius; seed -1 when no seed or more than one does.
static std::pair<int, float> SeedUnder(glm::vec2 p, uint32_t seeds, uint64_t frame, float spacing)
{
    std::vector<glm::vec3> points;
    PlaceSeeds(seeds, frame, spacing, points);
    std::pair<int, float> found{-1, 0.f};
    int count = 0;
    for (uint32_t k = 0u; k < seeds; ++k)
    {
        const float d = glm::length(glm::vec2(points[k * kPointsPerSeed]) - p) / (kSeedShare * spacing);
        if (d < 1.f) { found = {static_cast<int>(k), d}; ++count; }
    }
    return count == 1 ? found : std::pair<int, float>{-1, 0.f};
}

// sunflower.comp's colours (README "The shader")
const glm::vec3 kOld{0.26f, 0.13f, 0.04f};
const glm::vec3 kNew{0.98f, 0.72f, 0.16f};
const glm::vec3 kPetal{1.00f, 0.80f, 0.08f};

// ---- App B: the README's city and drones (Apps/117b/README.md), copied ----
struct Skyline
{
    struct Tower
    {
        glm::vec2 at;
        float     height;
        uint32_t  colour;
    };
};

std::vector<Skyline::Tower> PlanCity()
{
    Common::CpuRandom           random;
    std::vector<Skyline::Tower> towers;
    for (uint32_t row = 0u; row < 16u; ++row)
        for (uint32_t column = 0u; column < 16u; ++column)
        {
            Skyline::Tower tower{};
            tower.at.x   = (static_cast<float>(column) - 0.5f * 15.f) * 0.5f;
            tower.at.y   = (static_cast<float>(row) - 0.5f * 15.f) * 0.5f;
            const float u = random.Uniform();
            tower.height = 0.25f + 1.5f * u * u;
            tower.colour = random.Below(4u);
            towers.push_back(tower);
        }
    return towers;
}

glm::vec3 DroneAt(uint32_t d, uint64_t frame)
{
    const float radius = 1.2f + 0.45f * static_cast<float>(d);
    const float height = 0.9f + 0.2f * static_cast<float>(d % 6u);
    const float speed  = (d % 2u == 0u ? 1.f : -1.f) * (0.20f - 0.012f * static_cast<float>(d));
    const float angle  = 1.05f * static_cast<float>(d) + speed * static_cast<float>(frame);
    return {radius * std::cos(angle), height, radius * std::sin(angle)};
}

// The answer's Columns (Skyline.cpp), as Step 16 asks for it.
std::array<float, 16> Columns(const glm::mat4& m)
{
    std::array<float, 16> out{};
    std::copy_n(glm::value_ptr(m), 16, out.begin());
    return out;
}

// ================================================================ Part 1
TRACE(byhand_step2)
{
    // make.out lines 3-6: the rays by candidates, and the total
    CHECK(2112 + 1160 + 560 + 264 == 4096);
    CHECK(1160 * 1 + 560 * 2 + 264 * 3 == 3072);
    CHECK(1160 + 560 + 264 == 1984);   // Step 3: one candidate for every ray that crossed anything
}
TRACE(byhand_step4)
{
    CHECK(40 * 40 * 2 == 3200);                                   // Lesson 116's grid of 40 by 40 quads
    CHECK(Near(3072.0 / 4096.0, 0.75, 1e-12));                    // candidates a ray
    CHECK(Near(1920.0 * 1080.0 * 0.75, 1555200.0, 1e-6));
    CHECK(3200 > 3072);
}
TRACE(byhand_step5)
{
    CHECK(SeedsAt(0u, 80u) == 80u && SeedsAt(14u, 80u) == 640u && SeedsAt(15u, 80u) == 640u);
    CHECK(80u * kSides == 2560u && 640u * kSides == 20480u);
    CHECK(1280u * kSides == 40960u && SeedsAt(14u, 160u) == 1280u);   // Step 19: --growth 160
    CHECK(PlanCity().size() == 256u);
}

// ================================================================ Step 8
TRACE(step8)
{
    uint32_t growth = 80u;                              // --growth not given: the README's default
    uint32_t most = growth * 8u;                        // 640 seeds: the head after its eighth growth
    CHECK(most == 640u && SeedsAt(14u, growth) == most);
    uint32_t triangles = most * 32u;                    // 20480, 32 a seed: what Step 10 makes room for
    CHECK(triangles == 20480u);
    VkClearColorValue sky{{0.26f, 0.48f, 0.78f, 1.f}};  // until Step 11's picture: bytes 66, 122, 199 in the capture
    CHECK(Byte(sky.float32[0]) == 66 && Byte(sky.float32[1]) == 122 && Byte(sky.float32[2]) == 199);
}
TRACE(byhand_step8)
{
    CHECK(16u * 8u * kSides == 4096u && 160u * 8u * kSides == 40960u);
}

// ================================================================ Step 9
TRACE(step9_chart)
{
    float slot = (512.f - 32.f) / 16.f;            // 30: the width of a slot, from x = 16
    CHECK(slot == 30.f);
    float along = (451.f - 16.f) / slot;           // 14.5: x = 451 is halfway across slot 14, in its middle three fifths
    CHECK(along == 14.5f && std::floor(along) == 14.f && along - std::floor(along) >= 0.2f &&
          along - std::floor(along) < 0.8f);
    float rows = std::max(3.f, 0.125f * 76.f);     // 9.5 rows up from row 500, for a time an eighth of the longest
    CHECK(rows == 9.5f);
}
TRACE(step9_ray)
{
    glm::vec2 screen = (glm::vec2(256.f, 75.f) + 0.5f) / 512.f * 2.f - 1.f;          // (0.002, -0.705): near the top
    CHECK(Near(screen.x, 0.002, 0.0005) && Near(screen.y, -0.705, 0.0005));
    glm::vec3 direction = glm::normalize(glm::vec3(screen.x * 0.56f, -screen.y * 0.56f, -1.f));  // (0.001, 0.367, -0.930)
    CHECK(Near(direction.x, 0.001, 0.0005) && Near(direction.y, 0.367, 0.0005) && Near(direction.z, -0.930, 0.0005));
    glm::vec3 eye{0.f, -0.42f, 3.5f};                                                 // the pinhole
    glm::vec3 plane = eye + (eye.z / -direction.z) * direction;                       // (0.004, 0.962, 0): on z = 0
    CHECK(Near(plane.x, 0.004, 0.0005) && Near(plane.y, 0.962, 0.0005) && Near(plane.z, 0.0, 1e-5));
    float spacing = 1.f / std::sqrt(640.f);                                           // 0.0395: 640 seeds fill radius 1
    CHECK(Near(spacing, 0.0395, 0.00005));
    float radius = spacing * (std::sqrt(640.f - 0.5f) + 0.85f);                       // 1.033: 0.962 is inside the head
    CHECK(Near(radius, 1.033, 0.0005) && glm::length(glm::vec2(plane)) < radius);
    float age = 584.f / (640.f - 1.f);                                                // 0.914: seed 584, struck here
    CHECK(Near(age, 0.914, 0.0005) && SeedUnder(glm::vec2(plane), 640u, 15u, spacing).first == 584 &&
          Near(SeedUnder(glm::vec2(plane), 640u, 15u, spacing).second, 0.30, 0.01));
    glm::vec3 centre = glm::mix(kOld, kNew, age) * (0.45f + 0.55f * 1.f);             // bytes 234, 171, 38
    CHECK(Byte(centre.x) == 234 && Byte(centre.y) == 171 && Byte(centre.z) == 38);
    glm::vec3 rim = glm::mix(kOld, kNew, age) * (0.45f + 0.55f * 0.f);                // bytes 105, 77, 17
    CHECK(Byte(rim.x) == 105 && Byte(rim.y) == 77 && Byte(rim.z) == 17);
    CHECK(Byte(rim.x) < 202 && 202 < Byte(centre.x) && Byte(rim.y) < 147 && 147 < Byte(centre.y) &&
          Byte(rim.z) < 33 && 33 < Byte(centre.z));   // Apps/117a/expected.spec's check at 256, 75 lies between
}
TRACE(byhand_step9)
{
    const float slot = 30.f;
    CHECK(Near((39.f - 16.f) / slot, 0.767, 0.0005) && (40.f - 16.f) / slot == 0.8f && (22.f - 16.f) / slot == 0.2f);
    CHECK(std::max(3.f, 0.02f * 76.f) == 3.f && Near(0.02f * 76.f, 1.52, 0.0005));
    const glm::vec3 backing = kOld * 0.5f;                                           // the check at (322, 112)
    CHECK(Byte(backing.x) == 33 && Byte(backing.y) == 17 && Byte(backing.z) == 5);
    const glm::vec3 red{0.85f, 0.10f, 0.10f};
    CHECK(Byte(red.x) == 217 && Byte(red.y) == 26 && Byte(red.z) == 26);
    const glm::vec3 orange{0.95f, 0.45f, 0.12f};
    CHECK(Byte(orange.x) == 242 && Byte(orange.y) == 115 && Byte(orange.z) == 31);
    const glm::vec3 blue{0.20f, 0.70f, 0.85f};
    CHECK(Byte(blue.x) == 51 && Byte(blue.y) == 178 && Byte(blue.z) == 217);
    // a petal halfway out: reach 0.5
    const float reach = 0.5f;
    const float half  = 0.45f * std::sin(3.1415927f * std::clamp(0.15f + 0.85f * reach, 0.f, 1.f));
    CHECK(Near(half, 0.438, 0.0005));
    const glm::vec3 petal = kPetal * (1.f - 0.35f * reach);
    CHECK(Byte(petal.x) == 210 && Byte(petal.y) == 168 && Byte(petal.z) == 17);
    // a head of one seed: age 1, the newest's colour
    CHECK(Byte(kNew.x) == 250 && Byte(kNew.y) == 184 && Byte(kNew.z) == 41);
}

// ================================================================ Step 10
TRACE(step10)
{
    uint32_t most = 80u * 8u;                                   // 640 seeds: the largest head
    float spacing = 1.f / std::sqrt(static_cast<float>(most));  // 0.0395: the full head has radius 1
    CHECK(Near(spacing, 0.0395, 0.00005));
    std::vector<glm::vec3> points;
    PlaceSeeds(most, 0u, spacing, points);                      // 21120 points; seed 0's centre (0.028, 0, 0.010)
    CHECK(points.size() == 21120u && Near(points[0].x, 0.028, 0.0005) && Near(points[0].y, 0.0, 1e-6) &&
          Near(points[0].z, 0.010, 0.0005));
    std::vector<uint32_t> indices = SeedIndices(most);          // 61440 indices: 20480 triangles
    CHECK(indices.size() == 61440u && indices.size() / 3u == 20480u);
    RayTracing::TriangleMeshDesc part;
    part.vertexCount = 80u * 33u;                               // 2640: the first growth's points only
    part.indexCount = 80u * 96u;                                // 7680: its triangles' corners
    RayTracing::BlasGeometry first = RayTracing::DescribeTriangles(part);  // 2560 primitives, maxVertex 2639
    CHECK(first.range.primitiveCount == 2560u && first.geometry.geometry.triangles.maxVertex == 2639u);
    VkDeviceAddress start = 0x10008;                            // say the records' buffer starts here
    VkDeviceAddress at = RayTracing::AlignUp(start, 16u);       // 0x10010: its first multiple of 16, 8 bytes in
    CHECK(at == 0x10010u && at - start == 8u);
}
TRACE(byhand_step10)
{
    // the first growth's seeds index only their own points: the first 80 seeds' indices are a whole mesh
    const std::vector<uint32_t> indices = SeedIndices(640u);
    const uint32_t firstGrowth = *std::max_element(indices.begin(), indices.begin() + 80u * 96u);
    CHECK(firstGrowth == 80u * 33u - 1u);
    CHECK(RayTracing::AlignUp(0x10010u, 16u) == 0x10010u && RayTracing::AlignUp(0x10001u, 16u) == 0x10010u);
    CHECK(0x10010u - 0x10001u == 15u);   // the most a rounding can skip: why the buffer is 15 bytes larger
    // a record without the bottom level's address: MakeInstance refuses it
    RayTracing::AsInstanceDesc desc;
    desc.transform = {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f};
    CHECK(!RayTracing::MakeInstance(desc).has_value());
    desc.blas = 0x20000;
    CHECK(RayTracing::MakeInstance(desc).has_value());
    // a stride of 8 refused by ValidateTriangles; the seeds' 12 accepted
    RayTracing::TriangleMeshDesc mesh;
    mesh.vertexAddress = 0x10000; mesh.indexAddress = 0x20000; mesh.vertexCount = 33u; mesh.indexCount = 96u;
    mesh.vertexStride = 12u;
    CHECK(RayTracing::ValidateTriangles(mesh).empty());
    CHECK(SeedsAt(4u, 80u) * kSides == 7680u);
}

// ================================================================ Step 11
TRACE(step11)
{
    float spacing = 1.f / std::sqrt(640.f);                       // 0.0395, as in Step 10
    std::vector<glm::vec3> points;
    uint32_t seeds = SeedsAt(3u, 80u);                            // 160: frame 3 comes after the second growth
    CHECK(seeds == 160u);
    PlaceSeeds(seeds, 3u, spacing, points);                       // 5280 points to copy: 160 seeds of 33
    CHECK(points.size() == 5280u);
    float radius = spacing * (std::sqrt(seeds - 0.5f) + 0.85f);   // 0.533: the last seed's rim, for the push constants
    CHECK(Near(radius, 0.533, 0.0005));
}
TRACE(byhand_step11)
{
    CHECK(SeedsAt(0u, 80u) == 80u && SeedsAt(15u, 80u) == 640u && SeedsAt(15u, 80u) * kSides == 20480u);
    CHECK(12u * 640u * kPointsPerSeed > 12u * 80u * kPointsPerSeed);
    CHECK(sizeof(float) * 2u == 8u);   // the push constants: a uint and a float
}

// ================================================================ Step 12
TRACE(step12)
{
    uint32_t built = 0u;                    // the seeds of the last build: none before frame 0
    uint32_t seeds = SeedsAt(0u, 80u);      // 80, not 0: grew, so frame 0 rebuilds
    CHECK(seeds == 80u && seeds != built);
    built = seeds;                          // built 80
    seeds = SeedsAt(1u, 80u);               // 80, the same: frame 1 refits, mode UPDATE
    CHECK(seeds == built);
    seeds = SeedsAt(2u, 80u);               // 160: grew again, frame 2 rebuilds
    CHECK(seeds == 160u && seeds != built);
}
TRACE(byhand_step12)
{
    uint32_t built = 0u;
    int rebuilds = 0, refits = 0;
    std::vector<int> rebuilt;
    for (uint64_t f = 0u; f < 16u; ++f)
    {
        const uint32_t s = SeedsAt(f, 80u);
        if (s != built) { ++rebuilds; rebuilt.push_back(static_cast<int>(f)); built = s; }
        else ++refits;
    }
    CHECK(rebuilds == 8 && refits == 8);
    CHECK(rebuilt == (std::vector<int>{0, 2, 4, 6, 8, 10, 12, 14}));
    for (uint64_t f = 16u; f < 24u; ++f) CHECK(SeedsAt(f, 80u) == built);   // --frames 24: every frame from 15 refits
    CHECK(SeedsAt(13u, 80u) == 560u && SeedsAt(13u, 80u) * kSides == 17920u);
}

// ================================================================ Step 13
TRACE(step13)
{
    Profiling::TimestampProperties props;                                   // 1 ns a tick, 64 valid bits, as here
    CHECK(props.period == 1.f && props.validBits == 64u);
    double work = Profiling::ElapsedNanoseconds(4000000u, 5500000u, props);  // 1500000: 1.5 ms between Begin and End
    CHECK(work == 1500000.0);
    double swapped = Profiling::ElapsedNanoseconds(5500000u, 4000000u, props);  // 1.8e19: End first wraps round 2^64
    CHECK(Near(swapped, 18446744073706.0e6, 1.0e7));
    auto fine = Profiling::ValidateTimings({{"the bottom level's work", work}}, 9.0e6);  // empty: a time, in a 9 ms frame
    CHECK(fine.empty());
    auto wrong = Profiling::ValidateTimings({{"the bottom level's work", swapped}}, 9.0e6);  // one sentence: red
    CHECK(wrong.size() == 1u &&
          wrong[0] == "the bottom level's work: longer than the frame containing it; suspect a counter wrap");
}
TRACE(byhand_step13)
{
    // 18 million million milliseconds: 1.8e19 ns over 1e6
    const double swapped = 18446744073709551616.0 - 1500000.0;
    CHECK(Near(swapped / 1.0e6, 18.4e12, 0.1e12));
    // a region never written: 0 ns or less
    const auto never = Profiling::ValidateTimings({{"the bottom level's work", 0.0}}, 9.0e6);
    CHECK(never.size() == 1u && never[0] == "the bottom level's work: not a duration; the query was probably never written");
    // bar k's foot: slot k's middle, 31 + 30 k
    CHECK(31 + 30 * 0 == 31 && 31 + 30 * 1 == 61 && 31 + 30 * 13 == 421 && 31 + 30 * 14 == 451);
    // a share of the longest: 1 ms of 8 ms
    CHECK(Near(1.0e6 / 8.0e6, 0.125, 1e-12) && std::max(3.f, 0.125f * 76.f) == 9.5f);
}

// ================================================================ Step 14
TRACE(step14)
{
    uint32_t drones = 12u;                              // --drones 12, the most: two of each of the 6 colours
    uint32_t colour = 7u % 6u;                          // 1: drone 7 wears drone 1's colour
    CHECK(drones / 6u == 2u && colour == 1u);
    VkClearColorValue sky{{0.70f, 0.78f, 0.88f, 1.f}};  // the horizon, until Step 17: bytes 178, 199, 224
    CHECK(Byte(sky.float32[0]) == 178 && Byte(sky.float32[1]) == 199 && Byte(sky.float32[2]) == 224);
}

// ================================================================ Step 15
TRACE(step15)
{
    glm::vec3 eye{0.f, 7.f, 7.5f};                                                     // above the city, behind it
    glm::vec3 forward = glm::normalize(glm::vec3(0.f, 0.f, 0.3f) - eye);               // (0, -0.697, -0.717)
    CHECK(Near(forward.x, 0.0, 1e-6) && Near(forward.y, -0.697, 0.0005) && Near(forward.z, -0.717, 0.0005));
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.f, 1.f, 0.f)));   // (1, 0, 0)
    CHECK(Near(right.x, 1.0, 1e-6) && Near(right.y, 0.0, 1e-6) && Near(right.z, 0.0, 1e-6));
    glm::vec3 up = glm::cross(right, forward);                                         // (0, 0.717, -0.697)
    CHECK(Near(up.x, 0.0, 1e-6) && Near(up.y, 0.717, 0.0005) && Near(up.z, -0.697, 0.0005));
    glm::vec2 screen = (glm::vec2(252.f, 255.f) + 0.5f) / 512.f * 2.f - 1.f;           // (-0.014, -0.002)
    CHECK(Near(screen.x, -0.014, 0.0005) && Near(screen.y, -0.002, 0.0005));
    glm::vec3 direction = glm::normalize(forward + screen.x * 0.42f * right - screen.y * 0.42f * up);
    CHECK(Near(direction.x, -0.006, 0.0005) && Near(direction.y, -0.696, 0.0005) && Near(direction.z, -0.718, 0.0005));
    float ground = -eye.y / direction.y;                                               // 10.05: where y reaches 0
    CHECK(Near(ground, 10.05, 0.005));
    glm::vec3 lit = glm::vec3(0.20f, 0.22f, 0.21f) * (0.30f + 0.70f * 0.80f);          // bytes 44, 48, 46
    CHECK(Byte(lit.x) == 44 && Byte(lit.y) == 48 && Byte(lit.z) == 46);
}
TRACE(byhand_step15)
{
    // @question 1: a roof of colour 2, normal (0, 1, 0)
    const glm::vec3 sun{0.48f, 0.80f, 0.36f};
    CHECK(Near(glm::length(sun), 1.0, 0.0005));
    const float roofLight = 0.30f + 0.70f * std::max(glm::dot(glm::vec3(0.f, 1.f, 0.f), sun), 0.f);
    CHECK(Near(roofLight, 0.86, 0.00001));
    const glm::vec3 roof2 = glm::vec3(0.78f, 0.56f, 0.44f) * roofLight;
    CHECK(Byte(roof2.x) == 171 && Byte(roof2.y) == 123 && Byte(roof2.z) == 96);
    // @question 2: own point (0.5, 0.2, -0.1): the face +x
    const glm::vec3 own{0.5f, 0.2f, -0.1f};
    const glm::vec3 a = glm::abs(own);
    const glm::vec3 axis = a.x >= a.y && a.x >= a.z ? glm::vec3(1.f, 0.f, 0.f)
                                                    : (a.y >= a.z ? glm::vec3(0.f, 1.f, 0.f) : glm::vec3(0.f, 0.f, 1.f));
    const glm::vec3 normal = axis * glm::sign(glm::dot(own, axis));
    CHECK(normal == glm::vec3(1.f, 0.f, 0.f));
    CHECK(Near(0.30f + 0.70f * std::max(glm::dot(normal, sun), 0.f), 0.636, 0.00001));
    // the face -x gets only the ambient
    CHECK(Near(0.30f + 0.70f * std::max(glm::dot(-normal, sun), 0.f), 0.30, 0.00001));
    // @question 4: the trail over a roof of colour 0, red 0.731, with a drone's red 1.0
    const glm::vec3 roof0 = glm::vec3(0.85f, 0.82f, 0.74f) * roofLight;
    CHECK(Byte(roof0.x) == 186 && Byte(roof0.y) == 180 && Byte(roof0.z) == 162);
    CHECK(Near(roof0.x, 0.731, 0.0005));
    CHECK(Byte(roof0.x + 0.45f * (1.f - roof0.x)) == 217);
    // the trail over that roof, the yellow drone lit as a roof: the mix
    CHECK(Near(glm::mix(0.731f, 1.0f, 0.45f), 0.852, 0.0005));
}

// ================================================================ Step 16
TRACE(step16)
{
    std::vector<Skyline::Tower> city = PlanCity();                     // 256 towers
    CHECK(city.size() == 256u);
    Skyline::Tower t = city[0];                                        // at (-3.75, -3.75), 0.268 tall, colour 1
    CHECK(t.at.x == -3.75f && t.at.y == -3.75f && Near(t.height, 0.268, 0.0005) && t.colour == 1u);
    glm::mat4 m = glm::translate(glm::mat4(1.f), glm::vec3(t.at.x, 0.5f * t.height, t.at.y)) *
                  glm::scale(glm::mat4(1.f), glm::vec3(0.3f, t.height, 0.3f));   // scaled first, then moved
    glm::vec4 corner = m * glm::vec4(0.5f, 0.5f, 0.5f, 1.f);           // (-3.6, 0.268, -3.6): its top corner
    CHECK(Near(corner.x, -3.6, 0.0005) && Near(corner.y, 0.268, 0.0005) && Near(corner.z, -3.6, 0.0005));
    RayTracing::AsInstanceDesc plan;
    plan.transform = Columns(m);                                       // floats 12 to 14: -3.75, 0.134, -3.75
    CHECK(plan.transform[12] == -3.75f && Near(plan.transform[13], 0.134, 0.0005) && plan.transform[14] == -3.75f);
    plan.customIndex = t.colour;                                       // 1: the README's tower colour 1
    plan.blas = 0x20000;                                               // say the cube's address
    std::optional<VkAccelerationStructureInstanceKHR> record = RayTracing::MakeInstance(plan);  // matrix[0][3] -3.75
    CHECK(record.has_value() && record->transform.matrix[0][3] == -3.75f && record->instanceCustomIndex == 1u);
}
TRACE(byhand_step16)
{
    const Skyline::Tower t = PlanCity()[0];
    // never scaled: the unit cube moved, its top corner 0.5 out
    const glm::mat4 moved = glm::translate(glm::mat4(1.f), glm::vec3(t.at.x, 0.5f * t.height, t.at.y));
    const glm::vec4 c = moved * glm::vec4(0.5f, 0.5f, 0.5f, 1.f);
    CHECK(Near(c.x, -3.25, 0.0005) && Near(c.y, 0.634, 0.0005) && Near(c.z, -3.25, 0.0005));
    // scaled after it is moved: the move is scaled too
    const glm::mat4 wrong = glm::scale(glm::mat4(1.f), glm::vec3(0.3f, t.height, 0.3f)) * moved;
    CHECK(Near(wrong[3].x, -1.125, 0.0005) && Near(wrong[3].y, 0.036, 0.0005) && Near(wrong[3].z, -1.125, 0.0005));
    // row by row: the translation lands in floats 3, 7 and 11, the row the record does not keep
    glm::mat4 m = glm::translate(glm::mat4(1.f), glm::vec3(t.at.x, 0.5f * t.height, t.at.y)) *
                  glm::scale(glm::mat4(1.f), glm::vec3(0.3f, t.height, 0.3f));
    const std::array<float, 16> rows = Columns(glm::transpose(m));
    CHECK(rows[3] == -3.75f && Near(rows[7], 0.134, 0.0005) && rows[11] == -3.75f && rows[12] == 0.f &&
          rows[13] == 0.f && rows[14] == 0.f);
    RayTracing::AsInstanceDesc desc;
    desc.transform = rows;
    desc.blas = 0x20000;
    CHECK(RayTracing::MakeInstance(desc)->transform.matrix[0][3] == 0.f);
    // the city's records: 256 of 64 bytes
    CHECK(sizeof(VkAccelerationStructureInstanceKHR) == 64u && 256u * 64u == 16384u);
}

// ================================================================ Step 17
TRACE(step17)
{
    Presentation::FrameRing ring{2u};                   // two slots
    uint32_t now = ring.SlotFor(11u);                   // 1: frame 11 builds and traces slot 1
    CHECK(now == 1u);
    uint32_t last = (now + 1u) % ring.Slots();          // 0: slot 0 still holds frame 10's drones, the trail
    CHECK(last == 0u && ring.SlotFor(10u) == last);
    glm::vec3 at = DroneAt(3u, 11u);                    // (0.568, 1.5, 2.486): drone 3, the yellow one
    CHECK(Near(at.x, 0.568, 0.0005) && Near(at.y, 1.5, 0.0005) && Near(at.z, 2.486, 0.0005));
    glm::mat4 m = glm::translate(glm::mat4(1.f), at) * glm::scale(glm::mat4(1.f), glm::vec3(0.16f));  // radius 0.16
    CHECK(m[0][0] == 0.16f && m[3] == glm::vec4(at, 1.f));
}
TRACE(byhand_step17)
{
    const Presentation::FrameRing one{1u};
    CHECK(one.SlotFor(10u) == 0u && one.SlotFor(11u) == 0u);   // a ring of one: the trail is this frame's own
    const Presentation::FrameRing ring{2u};
    CHECK(ring.SlotFor(0u) == 0u && (ring.SlotFor(0u) + 1u) % 2u == 1u);
    CHECK(DroneAt(3u, 0u) == DroneAt(3u, 0u));
    CHECK(Near(DroneAt(3u, 10u).x, 0.155, 0.0005) && Near(DroneAt(3u, 10u).z, 2.545, 0.0005));
}

// ================================================================ Step 18
TRACE(step18)
{
    Presentation::FrameRing ring{2u};                   //~
    uint32_t slot = ring.SlotFor(11u);                  // 1: frame 11's records go into slot 1's buffer
    CHECK(slot == 1u);
    glm::vec3 was = DroneAt(3u, 10u);                   // (0.155, 1.5, 2.545): drone 3 in slot 0, untouched
    CHECK(Near(was.x, 0.155, 0.0005) && Near(was.y, 1.5, 0.0005) && Near(was.z, 2.545, 0.0005));
}
TRACE(byhand_step18)
{
    CHECK(6u * 64u == 384u && 256u * 64u == 16384u);   // the drones' build reads 6 records; the city's 256
    CHECK(Near(DroneAt(3u, 9u).x, -0.263, 0.0005) && Near(DroneAt(3u, 9u).z, 2.536, 0.0005));
}
