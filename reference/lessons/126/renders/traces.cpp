// Lesson 126's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 126 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Common::MakeSphere,
// Resources::ImageViewProblems, Pipelines::DispatchFor, Devices::SubgroupOps) and work the apps' and the shaders'
// arithmetic as the READMEs and the answer give it, on the CPU. What the apps do with each mistake is measured by
// renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the By-hand answers and the @question
// numbers. The colours of Steps 8 and 17 are checked against Apps/126a and 126b's expected.spec.
#include <Common/Shapes.hpp>
#include <Common/Vertices.hpp>
#include <Devices/Device.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Pipelines/Compute.hpp>
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <numeric>
#include <string>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 v, float x, float y, float z, float tol)
{
    return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol);
}
static long Byte(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// ---- App A's README: ao.comp's hash and radical inverse, in uint arithmetic ----
static uint32_t Hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}
static uint32_t Reverse(uint32_t v)
{
    uint32_t r = 0u;
    for (int k = 0; k < 32; ++k) r |= ((v >> k) & 1u) << (31 - k);
    return r;
}
static float Radical(uint32_t i) { return static_cast<float>(Reverse(i)) * 2.3283064365386963e-10f; }

// ---- App B's README: the terrain's height ----
static float Bump(float x, float z, float cx, float cz, float height, float width)
{
    const float dx = x - cx, dz = z - cz;
    return height * std::exp(-(dx * dx + dz * dz) / width);
}
static float Height(float x, float z)
{
    return Bump(x, z, -1.4f, -0.5f, 0.75f, 0.30f) + Bump(x, z, 1.5f, 0.8f, 0.95f, 0.40f) +
           Bump(x, z, 0.3f, -1.5f, 0.60f, 0.20f) + Bump(x, z, -2.3f, 1.2f, 0.85f, 0.50f) +
           Bump(x, z, 2.4f, -1.3f, 0.50f, 0.25f) + 0.08f * std::sin(2.3f * x + 0.5f) * std::cos(1.9f * z - 0.3f);
}

TRACE(step8)
{
    VkClearColorValue clay{{0.95f, 0.91f, 0.85f, 1.f}};   // clay where every ray gets out, each channel from 0 to 1
    long red = std::lround(clay.float32[0] * 255.f);      // 242: the byte the capture holds; green 232, blue 217
    CHECK(red == 242 && Byte(clay.float32[1]) == 232 && Byte(clay.float32[2]) == 217);   // spec: pixel 30 20 rgb 242 232 217
}

TRACE(step9)
{
    Common::Mesh sphere = Common::MakeSphere(1.f, 64u, 32u);   // 2145 vertices, 11904 indices: 3968 triangles
    CHECK(sphere.vertices.size() == 2145u && sphere.indices.size() == 11904u && sphere.indices.size() / 3u == 3968u);
    size_t stride = sizeof(Common::Vertex3D);                  // 32: a position, a normal and a uv, the position first
    CHECK(stride == 32u && offsetof(Common::Vertex3D, position) == 0u);
    glm::mat4 one(1.f);
    glm::mat4 seventh = glm::translate(one, glm::vec3(1.45f, 0.5f, -0.95f)) * glm::scale(one, glm::vec3(0.4f));
    glm::vec3 centre = glm::vec3(seventh * glm::vec4(0.f, 0.f, 0.f, 1.f));   // (1.45, 0.5, -0.95): the radius 0.4 plus 0.1
    CHECK(Near3(centre, 1.45f, 0.5f, -0.95f, 0.0005f));
    glm::vec3 lowest = glm::vec3(seventh * glm::vec4(0.f, -1.f, 0.f, 1.f));  // (1.45, 0.1, -0.95): the gap under it
    CHECK(Near3(lowest, 1.45f, 0.1f, -0.95f, 0.0005f));
    CHECK(Near3(glm::vec3(seventh[3]), 1.45f, 0.5f, -0.95f, 1e-6f));   // the transform's fourth column is the centre
}

TRACE(byhand_step9)
{
    // The floor, MakePlane(1, 1) scaled by 24: 12 either way; two triangles.
    Common::Mesh plane = Common::MakePlane(1.f, 1u);
    CHECK(plane.vertices.size() == 4u && plane.indices.size() == 6u);
    glm::vec3 corner = glm::vec3(glm::scale(glm::mat4(1.f), glm::vec3(24.f)) * glm::vec4(plane.vertices[0].position, 1.f));
    CHECK(Near(std::fabs(corner.x), 12.0, 1e-5) && Near(std::fabs(corner.z), 12.0, 1e-5));
}

TRACE(step10)
{
    Resources::ImageDesc buffer;                       // a 2D image of one layer, the defaults
    CHECK(buffer.arrayLayers == 1u && buffer.type == VK_IMAGE_TYPE_2D);
    buffer.extent = {400u, 250u};
    buffer.format = VK_FORMAT_R32_UINT;
    Resources::ImageViewDesc second;
    second.type = VK_IMAGE_VIEW_TYPE_2D;
    second.range = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 1u, 1u};   // mip 0, one level; layer 1, one layer
    std::vector<std::string> problems = Resources::ImageViewProblems(buffer, second, Devices::DeviceFeatures{});
    // 2 problems: the view starts at layer 1, and sees layers 1 to 1, of an image of 1
    CHECK(problems.size() == 2u && problems[0].rfind("the view starts at layer 1; the image has 1", 0) == 0);
    CHECK(problems.size() == 2u && problems[1].rfind("the view sees layers 1 to 1; the image has 1", 0) == 0);
    buffer.arrayLayers = 4u;
    problems = Resources::ImageViewProblems(buffer, second, Devices::DeviceFeatures{});   // none: layer 1 of 4
    CHECK(problems.empty());
}

TRACE(step11)
{
    glm::vec3 eye{0.f, 2.7f, 3.3f}, lookAt{0.f, 0.2f, 0.05f};                          // the README's kEye and kLookAt
    glm::vec3 forward = glm::normalize(lookAt - eye);                                  // (0, -0.610, -0.793)
    CHECK(Near3(forward, 0.f, -0.610f, -0.793f, 0.0005f));
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.f, 1.f, 0.f)));   // (1, 0, 0)
    CHECK(Near3(right, 1.f, 0.f, 0.f, 0.0005f));
    glm::vec3 up = glm::cross(right, forward);                                         // (0, 0.793, -0.610)
    CHECK(Near3(up, 0.f, 0.793f, -0.610f, 0.0005f));
    glm::vec2 screen = (glm::vec2(0.f, 0.f) + 0.5f) / glm::vec2(400.f, 250.f) * 2.f - 1.f;   // (-0.9975, -0.996)
    CHECK(Near(screen.x, -0.9975, 1e-5) && Near(screen.y, -0.996, 1e-5));
    glm::vec3 ray = glm::normalize(forward + screen.x * 1.6f * 0.42f * right - screen.y * 0.42f * up);
    // ray: (-0.526, -0.218, -0.822): down, even at the top left
    CHECK(Near3(ray, -0.526f, -0.218f, -0.822f, 0.0005f) && ray.y < 0.f);
    float t = -eye.y / ray.y;                                     // 12.37: where it meets the floor, y = 0
    CHECK(Near(t, 12.37, 0.005));
    glm::vec3 floorPoint = eye + t * ray;                         // (-6.51, 0, -6.87): inside the floor's 12 either way
    CHECK(Near3(floorPoint, -6.51f, 0.f, -6.87f, 0.005f) && std::fabs(floorPoint.x) < 12.f && std::fabs(floorPoint.z) < 12.f);
    glm::vec3 centre{1.45f, 0.5f, -0.95f};                        // the seventh stone's: its transform's fourth column
    glm::vec3 normal = glm::normalize(glm::vec3(1.45f, 0.9f, -0.95f) - centre);    // its top: (0, 1, 0)
    CHECK(Near3(normal, 0.f, 1.f, 0.f, 1e-5f));
    uint32_t count = uint32_t(16.f * std::max(normal.y, 0.f) + 0.5f);               // 16: the stand-in, all open
    CHECK(count == 16u);
}

TRACE(byhand_step11)
{
    // @question 0.9975: pixel 399's screen x at width 400; pixel 0's is -0.9975.
    CHECK(Near((399.f + 0.5f) / 400.f * 2.f - 1.f, 0.9975, 1e-5) && Near((0.f + 0.5f) / 400.f * 2.f - 1.f, -0.9975, 1e-5));
    // @question 13: the normal (0.6, 0.8, 0).
    CHECK(uint32_t(16.f * std::max(0.8f, 0.f) + 0.5f) == 13u);
    // @question 0: the second stone's side.
    glm::vec3 side = glm::normalize(glm::vec3(0.85f, 0.45f, -0.45f) - glm::vec3(0.40f, 0.45f, -0.45f));
    CHECK(Near3(side, 1.f, 0.f, 0.f, 1e-5f) && uint32_t(16.f * std::max(side.y, 0.f) + 0.5f) == 0u);
    // "every pixel's ray meets the floor": the top row's rays all point down, and the floor (12 either way) is reached
    // inside its edge for each corner of the picture.
    glm::vec3 eye{0.f, 2.7f, 3.3f};
    glm::vec3 f = glm::normalize(glm::vec3(0.f, 0.2f, 0.05f) - eye), r = glm::normalize(glm::cross(f, glm::vec3(0.f, 1.f, 0.f)));
    glm::vec3 u = glm::cross(r, f);
    for (int px : {0, 399})
        for (int py : {0, 249})
        {
            glm::vec2 s = (glm::vec2(float(px), float(py)) + 0.5f) / glm::vec2(400.f, 250.f) * 2.f - 1.f;
            glm::vec3 d = glm::normalize(f + s.x * 1.6f * 0.42f * r - s.y * 0.42f * u);
            CHECK(d.y < 0.f);
            glm::vec3 p = eye + (-eye.y / d.y) * d;
            CHECK(std::fabs(p.x) < 12.f && std::fabs(p.z) < 12.f);
        }
}

TRACE(step12)
{
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({400u, 250u, 1u}, {8u, 8u, 1u});   // 50 x 32: 250 / 8 rounded up
    CHECK(groups.x == 50u && groups.y == 32u && groups.z == 1u);
    uint32_t frame = 5u;
    uint32_t written = frame % 4u;                  // 1: set 1 is bound, and ao.comp writes layer 1
    CHECK(written == 1u);
    uint32_t averaged = std::min(frame + 1u, 4u);   // 4: the readers average all four layers
    CHECK(averaged == 4u);
    glm::vec3 shade{0.16f, 0.13f, 0.12f}, light{0.95f, 0.91f, 0.85f};   // clay where no ray gets out, and where all do
    glm::vec3 half = glm::mix(shade, light, 32.f / 64.f);              // (0.555, 0.52, 0.485): 32 of 64 rays open
    CHECK(Near3(half, 0.555f, 0.52f, 0.485f, 0.0005f));
}

TRACE(byhand_step12)
{
    // a33: the invocations dispatched cover 400 x 256, not 400 x 250.
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({400u, 250u, 1u}, {8u, 8u, 1u});
    CHECK(groups.x * 8u == 400u && groups.y * 8u == 256u);
}

TRACE(step13)
{
    glm::vec3 normal{0.f, 1.f, 0.f};                         // the floor's
    float sign = normal.z >= 0.f ? 1.f : -1.f;                // 1
    CHECK(sign == 1.f);
    float a = -1.f / (sign + normal.z);                       // -1
    CHECK(a == -1.f);
    float b = normal.x * normal.y * a;                        // 0
    CHECK(b == 0.f);
    glm::vec3 tangent{1.f + sign * normal.x * normal.x * a, sign * b, -sign * normal.x};   // (1, 0, 0)
    CHECK(Near3(tangent, 1.f, 0.f, 0.f, 1e-6f));
    glm::vec3 other{b, sign + normal.y * normal.y * a, -normal.y};                         // (0, 0, -1)
    CHECK(Near3(other, 0.f, 0.f, -1.f, 1e-6f));
    CHECK(Near(glm::dot(tangent, other), 0.0, 1e-6) && Near(glm::dot(tangent, normal), 0.0, 1e-6) && Near(glm::dot(other, normal), 0.0, 1e-6));
    float across = (8u + 0.5f) / 16.f;                        // 0.53125: ray 8's sixteenth
    CHECK(across == 0.53125f);
    float around = Radical(8u);                               // 0.0625: 8 is 1000 in binary; reversed, 0.0001, a sixteenth
    CHECK(around == 0.0625f);
    float r = std::sqrt(across);                              // 0.729
    CHECK(Near(r, 0.729, 0.0005));
    float phi = 6.2831853f * around;                          // 0.393: a sixteenth of a turn
    CHECK(Near(phi, 0.393, 0.0005));
    glm::vec3 d = r * std::cos(phi) * tangent + r * std::sin(phi) * other + std::sqrt(1.f - across) * normal;
    // d: (0.673, 0.685, -0.279), length 1
    CHECK(Near3(d, 0.673f, 0.685f, -0.279f, 0.0005f) && Near(glm::length(d), 1.0, 1e-5));
}

TRACE(byhand_step13)
{
    // @question 0.177: ray 15's height; ray 0's is 0.984.
    CHECK(Near(std::sqrt(1.f - (15.f + 0.5f) / 16.f), 0.177, 0.0005));
    CHECK(Near(std::sqrt(1.f - (0.f + 0.5f) / 16.f), 0.984, 0.0005));
    // @question 0.625: Radical(5).
    CHECK(Radical(5u) == 0.625f);
    // @question 0: pixel (0, 0) in frame 0 is not turned; in frame 1 its first number is 0.651.
    CHECK(Hash(0u * 1973u + 0u * 9277u + 0u * 26699u) == 0u && Hash(0u * 26699u + 0u * 3181u + 0u * 1973u) == 0u);
    CHECK(Near(Hash(0u * 1973u + 0u * 9277u + 1u * 26699u) * 2.3283064365386963e-10, 0.651, 0.0005));
    // The basis holds for a normal that is not up: (0.6, 0.8, 0) gives three directions at right angles.
    glm::vec3 n = glm::normalize(glm::vec3(0.6f, 0.8f, 0.f));
    float s = n.z >= 0.f ? 1.f : -1.f, a = -1.f / (s + n.z), b = n.x * n.y * a;
    glm::vec3 t{1.f + s * n.x * n.x * a, s * b, -s * n.x}, o{b, s + n.y * n.y * a, -n.y};
    CHECK(Near(glm::dot(t, o), 0.0, 1e-5) && Near(glm::dot(t, n), 0.0, 1e-5) && Near(glm::dot(o, n), 0.0, 1e-5));
    CHECK(Near(glm::length(t), 1.0, 1e-5) && Near(glm::length(o), 1.0, 1e-5));
}

TRACE(step14)
{
    uint32_t sums[8] = {16u, 12u, 0u, 16u, 9u, 16u, 0u, 0u};   // eight invocations' values; the last two brought 0
    for (uint32_t stride = 4u; stride > 0u; stride >>= 1u)      // strides 4, 2, 1: three steps for eight entries
        for (uint32_t lane = 0u; lane < stride; ++lane)
            sums[lane] += sums[lane + stride];                  // each lower entry adds the one a stride further on
    // sums[0]: 69, the sum of all eight
    CHECK(sums[0] == 69u && 16u + 12u + 0u + 16u + 9u + 16u == 69u);
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({400u, 250u, 1u}, {16u, 16u, 1u});   // 25 x 16: 256 rows for 250
    CHECK(groups.x == 25u && groups.y == 16u && groups.y * 16u == 256u);
}

TRACE(byhand_step14)
{
    // 1024 bytes of shared memory, 6,400,000 at most in the total; rounded down 25 x 15 leaves 10 rows.
    CHECK(16u * 16u * sizeof(uint32_t) == 1024u && 64u * 400u * 250u == 6400000u);
    Pipelines::ComputeLimits least{};
    least.maxSharedMemorySize = 16384u;   // the specification's least
    CHECK(Pipelines::SharedMemoryFits(1024u, least));
    CHECK(250u - (250u / 16u) * 16u == 10u);
}

TRACE(step15)
{
    Devices::SubgroupOps wanted = Devices::SubgroupOp::Basic | Devices::SubgroupOp::Arithmetic;   // subgroupElect's and subgroupAdd's
    CHECK(wanted.Mask() == (VK_SUBGROUP_FEATURE_BASIC_BIT | VK_SUBGROUP_FEATURE_ARITHMETIC_BIT));
    Devices::SubgroupOps three = Devices::SubgroupOps::FromMask(0x7u);   // a GPU with basic, vote and arithmetic
    CHECK(three.Mask() == (VK_SUBGROUP_FEATURE_BASIC_BIT | VK_SUBGROUP_FEATURE_VOTE_BIT | VK_SUBGROUP_FEATURE_ARITHMETIC_BIT));
    bool enough = three.Contains(wanted);                                 // yes: more than asked for is fine
    CHECK(enough);
    bool same = (three == wanted);                                        // no: a test of == would refuse it
    CHECK(!same);
}

TRACE(byhand_step15)
{
    // The course's GPU's ten operations (renders/subgroups.out) contain the two; == does not hold.
    const uint32_t ten = VK_SUBGROUP_FEATURE_BASIC_BIT | VK_SUBGROUP_FEATURE_VOTE_BIT | VK_SUBGROUP_FEATURE_ARITHMETIC_BIT |
                         VK_SUBGROUP_FEATURE_BALLOT_BIT | VK_SUBGROUP_FEATURE_SHUFFLE_BIT |
                         VK_SUBGROUP_FEATURE_SHUFFLE_RELATIVE_BIT | VK_SUBGROUP_FEATURE_CLUSTERED_BIT |
                         VK_SUBGROUP_FEATURE_QUAD_BIT | VK_SUBGROUP_FEATURE_ROTATE_BIT |
                         VK_SUBGROUP_FEATURE_ROTATE_CLUSTERED_BIT;
    const Devices::SubgroupOps gpu = Devices::SubgroupOps::FromMask(ten);
    const Devices::SubgroupOps wanted = Devices::SubgroupOp::Basic | Devices::SubgroupOp::Arithmetic;
    CHECK(gpu.Contains(wanted) && !(gpu == wanted));
}

TRACE(step16)
{
    uint32_t points = (160u + 1u) * (160u + 1u);   // 25921: 161 a row, 161 rows
    CHECK(points == 25921u);
    uint32_t triangles = 160u * 160u * 2u;         // 51200: two a square
    CHECK(triangles == 51200u);
    float top = Height(1.5f, 0.8f);                // 0.930: the centre of the tallest hill
    CHECK(Near(top, 0.930, 0.0005));
}

TRACE(byhand_step16)
{
    // The map, -3.5 to 3.5 by -2.1 to 2.1, plus one texel, lies inside the terrain's -4 to 4.
    const float t = 7.f / 420.f;
    CHECK(3.5f + t < 4.f && 2.1f + t < 4.f && Near(0.5f * t * 252.f, 2.1, 1e-5));
    // The two tallest hills, 0.93 and 0.82 (renders/b04where.out finds 0.931 and 0.821 on a finer grid): both over 0.75.
    CHECK(Height(1.5f, 0.8f) > 0.75f && Height(-2.3f, 1.2f) > 0.75f);
}

TRACE(step17)
{
    float t = 7.f / 420.f;                                                                    // 0.0167: a texel's side
    CHECK(Near(t, 0.0167, 0.00005));
    glm::vec2 xz = glm::vec2(-3.5f, -0.5f * t * 252.f) + (glm::vec2(216.f, 136.f) + 0.5f) * t;  // (0.108, 0.175)
    CHECK(Near(xz.x, 0.108, 0.0005) && Near(xz.y, 0.175, 0.0005));
    float h = Height(xz.x, xz.y);                                         // 0.057: 10 less the downward query's distance
    CHECK(Near(h, 0.057, 0.0005));
    float hx = Height(xz.x + t, xz.y), hz = Height(xz.x, xz.y + t);       // one texel on in x, and in z
    glm::vec3 n = glm::normalize(glm::cross(glm::vec3(0.f, hz - h, t), glm::vec3(t, hx - h, 0.f)));   // (-0.150, 0.989, -0.004)
    CHECK(Near3(n, -0.150f, 0.989f, -0.004f, 0.0005f));
    glm::vec3 toward = glm::normalize(glm::vec3(-0.1f, 0.75f, 0.15f) - glm::vec3(xz.x, h, xz.y));    // (-0.288, 0.957, -0.035)
    CHECK(Near3(toward, -0.288f, 0.957f, -0.035f, 0.0005f));
    glm::vec3 tint = glm::mix(glm::vec3(0.42f, 0.62f, 0.30f), glm::vec3(0.82f, 0.71f, 0.46f), h / 0.5f);   // h below 0.5
    CHECK(h < 0.5f);
    glm::vec3 lit = tint * (0.45f + 0.55f * std::max(glm::dot(n, toward), 0.f));
    // lit: bytes (118, 160, 81), the colour "Flat ground next to the lamp is lit" expects there
    CHECK(Byte(lit.x) == 118 && Byte(lit.y) == 160 && Byte(lit.z) == 81);   // spec: pixel 216 136 rgb 118 160 81 tol 4
    CHECK(std::floor(h * 8.f) == std::floor(hx * 8.f) && std::floor(h * 8.f) == std::floor(hz * 8.f));   // no contour line here
}

TRACE(byhand_step17)
{
    // @question 0.0167; the map's height 4.2.
    CHECK(Near(7.0 / 420.0, 0.0167, 0.00005) && Near(252.0 * 7.0 / 420.0, 4.2, 1e-9));
    // @question 0.75: 10 - 9.25.
    CHECK(10.0 - 9.25 == 0.75);
    // @question 1: flat ground's normal; the other order points down.
    const float t = 7.f / 420.f;
    glm::vec3 up = glm::normalize(glm::cross(glm::vec3(0.f, 0.f, t), glm::vec3(t, 0.f, 0.f)));
    glm::vec3 down = glm::normalize(glm::cross(glm::vec3(t, 0.f, 0.f), glm::vec3(0.f, 0.f, t)));
    CHECK(Near3(up, 0.f, 1.f, 0.f, 1e-6f) && Near3(down, 0.f, -1.f, 0.f, 1e-6f));
    // The hillside check, pixel 131 101 rgb 175 160 126 tol 10, from the same arithmetic.
    glm::vec2 xz = glm::vec2(-3.5f, -0.5f * t * 252.f) + (glm::vec2(131.f, 101.f) + 0.5f) * t;
    float h = Height(xz.x, xz.y), hx = Height(xz.x + t, xz.y), hz = Height(xz.x, xz.y + t);
    glm::vec3 n = glm::normalize(glm::cross(glm::vec3(0.f, hz - h, t), glm::vec3(t, hx - h, 0.f)));
    glm::vec3 toward = glm::normalize(glm::vec3(-0.1f, 0.75f, 0.15f) - glm::vec3(xz.x, h, xz.y));
    glm::vec3 tint = glm::mix(glm::vec3(0.82f, 0.71f, 0.46f), glm::vec3(0.97f, 0.95f, 0.92f), std::min((h - 0.5f) / 0.5f, 1.f));
    glm::vec3 lit = tint * (0.45f + 0.55f * std::max(glm::dot(n, toward), 0.f));
    CHECK(h >= 0.5f && std::abs(Byte(lit.x) - 175) <= 10 && std::abs(Byte(lit.y) - 160) <= 10 && std::abs(Byte(lit.z) - 126) <= 10);
}

TRACE(step18)
{
    uint32_t seen[8] = {1u, 1u, 0u, 1u, 1u, 1u, 0u, 0u};   // eight lanes' texels: lit or not
    uint32_t sum = std::accumulate(seen, seen + 8, 0u);    // 5: what subgroupAdd hands every lane
    CHECK(sum == 5u);
    uint32_t total = 0u;
    total += sum;                                          // 5: the elected lane alone adds it, once
    CHECK(total == 5u);
}

TRACE(byhand_step18)
{
    // b13: 7,658 is about an eighth of 61,144.
    CHECK(Near(61144.0 / 7658.0, 8.0, 0.02));
}

TRACE(step19)
{
    Pipelines::DispatchSize map = Pipelines::DispatchFor({420u, 252u, 1u}, {8u, 8u, 1u});   // 53 x 32: 424 x 256 invocations
    CHECK(map.x == 53u && map.y == 32u && map.x * 8u == 424u && map.y * 8u == 256u);
    Pipelines::DispatchSize bar = Pipelines::DispatchFor({420u, 8u, 1u}, {8u, 8u, 1u});     // 53 x 1: the first 8 rows
    CHECK(bar.x == 53u && bar.y == 1u);
    float side = 2.f * 3.5f / 420.f;               // 0.0167: the push constants' texel
    CHECK(Near(side, 0.0167, 0.00005));
    float share = 61144.f / (420.f * 252.f);       // 0.578: the lit texels once Step 20 is done
    CHECK(Near(share, 0.578, 0.0005));
    float filled = share * 420.f;                  // 242.6: the bar's pixels with x + 0.5 below it, x = 0 to 242
    CHECK(Near(filled, 242.6, 0.05) && 242.f + 0.5f < filled && !(243.f + 0.5f < filled));
}

TRACE(byhand_step19)
{
    // Rounded down: 52 x 31 groups reach columns 0 to 415 and rows 0 to 247.
    CHECK(420u / 8u == 52u && 252u / 8u == 31u && 52u * 8u == 416u && 31u * 8u == 248u);
    // The push constants: a vec3 then a float, 16 bytes.
    struct Push { glm::vec3 lamp; float texel; };
    CHECK(sizeof(Push) == 16u && offsetof(Push, texel) == 12u);
    // b21: 62,474 counted, 1,330 more than 61,144; the bar through x = 247.
    CHECK(62474u - 61144u == 1330u);
    float s = 62474.f / (420.f * 252.f) * 420.f;
    CHECK(247.f + 0.5f < s && !(248.f + 0.5f < s));
}

TRACE(step20)
{
    float t = 7.f / 420.f;
    glm::vec2 xz = glm::vec2(-3.5f, -0.5f * t * 252.f) + (glm::vec2(131.f, 101.f) + 0.5f) * t;   // (-1.308, -0.408)
    CHECK(Near(xz.x, -1.308, 0.0005) && Near(xz.y, -0.408, 0.0005));
    glm::vec3 ground{xz.x, Height(xz.x, xz.y), xz.y};          // (-1.308, 0.687, -0.408)
    CHECK(Near3(ground, -1.308f, 0.687f, -0.408f, 0.0005f));
    glm::vec3 toLamp = glm::vec3(-0.1f, 0.75f, 0.15f) - ground;  // (1.208, 0.063, 0.558)
    CHECK(Near3(toLamp, 1.208f, 0.063f, 0.558f, 0.0005f));
    float reach = glm::length(toLamp);                         // 1.333: the ray ends at the lamp
    CHECK(Near(reach, 1.333, 0.0005));
    glm::vec3 dir = toLamp / reach;                            // (0.907, 0.047, 0.419): length 1
    CHECK(Near3(dir, 0.907f, 0.047f, 0.419f, 0.0005f) && Near(glm::length(dir), 1.0, 1e-5));
}

TRACE(byhand_step20)
{
    // @question 1.59 and -0.082: texel (290, 174)'s ground (1.34, 0.88, 0.81), as renders/b04where.out gives it.
    glm::vec3 toLamp = glm::vec3(-0.1f, 0.75f, 0.15f) - glm::vec3(1.34f, 0.88f, 0.81f);
    CHECK(Near(glm::length(toLamp), 1.59, 0.005));
    CHECK(Near(toLamp.y / glm::length(toLamp), -0.082, 0.001));
    CHECK(Near(1.44 * 1.44 + 0.13 * 0.13 + 0.66 * 0.66, 2.526, 0.0005));
    // @question 242: the bar's last filled x.
    float s = 61144.f / 105840.f * 420.f;
    CHECK(Near(61144.0 / 105840.0, 0.5777, 0.00005) && 242.f + 0.5f < s && !(243.f + 0.5f < s));
}
