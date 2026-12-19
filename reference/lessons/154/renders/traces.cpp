// Lesson 154's traces: every code block of the page, run, each comment checked; and the By-hand answers' arithmetic.
// Built and run by maintainer/tools/traces.py 154. The helpers model the README's courtyard and camera on the CPU.
#include <Common/Maths.hpp>
#include <FrameGraph/RenderGraph.hpp>
#include <PathTracing/Denoiser.hpp>
#include <PathTracing/Random.hpp>
#include <Pipelines/Compute.hpp>
#include <Profiling/Timestamps.hpp>
#include <RayTracing/ShadowRays.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

using namespace FRG;
using FrameGraph::Usage;

constexpr float kPi = 3.14159265358979f;
struct Patch { glm::vec3 corner, across, down; uint32_t quadsAcross, quadsDown, surface; };
static std::vector<Patch> Courtyard()
{
    std::vector<Patch> p;
    for (int row = 0; row < 6; ++row)
        for (int column = 0; column < 6; ++column)
            p.push_back({{-12.f + 4.f * column, 0.f, -12.f + 4.f * row}, {0.f, 0.f, 4.f}, {4.f, 0.f, 0.f}, 4u, 4u, 0u});
    p.push_back({{-3.f, 0.f, 3.f}, {0.f, 0.f, -6.f}, {0.f, 3.f, 0.f}, 4u, 2u, 1u});
    p.push_back({{-3.f, 0.f, -3.f}, {6.f, 0.f, 0.f}, {0.f, 3.f, 0.f}, 4u, 2u, 2u});
    const auto box = [&](float x0, float z0, float x1, float z1, float h, uint32_t s) {
        const float w = x1 - x0, d = z1 - z0;
        p.push_back({{x1, 0.f, z1}, {0.f, 0.f, -d}, {0.f, h, 0.f}, 1u, 2u, s});
        p.push_back({{x0, 0.f, z0}, {0.f, 0.f, d}, {0.f, h, 0.f}, 1u, 2u, s});
        p.push_back({{x0, 0.f, z1}, {w, 0.f, 0.f}, {0.f, h, 0.f}, 1u, 2u, s});
        p.push_back({{x1, 0.f, z0}, {-w, 0.f, 0.f}, {0.f, h, 0.f}, 1u, 2u, s});
        p.push_back({{x0, h, z1}, {w, 0.f, 0.f}, {0.f, 0.f, -d}, 1u, 1u, s});
    };
    box(0.3f, -1.5f, 1.5f, -0.3f, 2.0f, 3u);
    box(-1.7f, 0.3f, -0.7f, 1.3f, 0.8f, 4u);
    return p;
}
static const std::vector<Patch> kPatches = Courtyard();
static glm::vec3 NormalOf(const Patch& p) { return glm::normalize(glm::cross(p.across, p.down)); }
static const glm::vec3 kEye{5.0f, 3.6f, 6.5f}, kLookAt{-0.6f, 0.7f, -0.6f};
static const glm::vec3 kToSun = glm::normalize(glm::vec3{0.7f, 0.55f, -0.25f});
static const glm::vec3 kSun{1.8f, 1.7f, 1.5f}, kSky{0.16f, 0.22f, 0.34f};
static const glm::vec3 kAlbedo[5]{{0.58f, 0.56f, 0.52f}, {0.80f, 0.12f, 0.10f}, {0.80f, 0.80f, 0.78f}, {0.80f, 0.80f, 0.78f}, {0.15f, 0.28f, 0.80f}};
static glm::mat4 ViewProjection() { return Common::Perspective(glm::radians(50.0f), 1.0f, 0.1f, 100.0f) * Common::LookAt(kEye, kLookAt); }
struct Hit { int patch; float t; };
static Hit Meet(glm::vec3 o, glm::vec3 d)
{
    Hit best{-1, 100.f};
    for (int k = 0; k < int(kPatches.size()); ++k)
    {
        const Patch& p = kPatches[k];
        const glm::vec3 n = glm::cross(p.across, p.down);
        const float denom = glm::dot(d, n);
        if (std::fabs(denom) < 1e-12f) continue;
        const float t = glm::dot(p.corner - o, n) / denom;
        if (t <= 0.f || t >= best.t) continue;
        const glm::vec3 q = o + t * d - p.corner;
        const float u = glm::dot(q, p.across) / glm::dot(p.across, p.across), v = glm::dot(q, p.down) / glm::dot(p.down, p.down);
        if (u >= 0.f && u <= 1.f && v >= 0.f && v <= 1.f) best = {k, t};
    }
    return best;
}
static glm::vec3 RayThrough(int x, int y, int view = 512)
{
    const glm::vec2 ndc = (glm::vec2{float(x), float(y)} + 0.5f) / float(view) * 2.0f - 1.0f;
    const glm::vec4 far = glm::inverse(ViewProjection()) * glm::vec4(ndc, 1.0f, 1.0f);
    return glm::normalize(glm::vec3(far) / far.w - kEye);
}
struct Seen { int patch; glm::vec3 point; float depth; };
static Seen SeenAt(int x, int y)
{
    const glm::vec3 d = RayThrough(x, y);
    const Hit h = Meet(kEye, d);
    return {h.patch, kEye + h.t * d, h.patch < 0 ? -1.f : h.t};
}
static glm::vec3 Offset(glm::vec3 p, glm::vec3 n)
{
    const RayTracing::Vec3 o = RayTracing::OffsetRayOrigin({p.x, p.y, p.z}, {n.x, n.y, n.z});
    return {o[0], o[1], o[2]};
}
static bool SeesSun(glm::vec3 p, glm::vec3 n) { return Meet(Offset(p, n), kToSun).patch < 0; }
static glm::vec3 CosineAround(glm::vec3 n, float r, float turn)
{
    const float phi = 2.0f * kPi * turn, s = std::sqrt(r);
    const glm::vec3 t = glm::normalize(glm::cross(n, std::fabs(n.y) < 0.9f ? glm::vec3{0.f, 1.f, 0.f} : glm::vec3{1.f, 0.f, 0.f}));
    const glm::vec3 b = glm::cross(n, t);
    return glm::normalize(t * std::cos(phi) * s + b * std::sin(phi) * s + n * std::sqrt(1.0f - r));
}
static glm::vec3 Incoming(glm::vec3 p, glm::vec3 n, glm::vec3 d, int* met = nullptr, float* tt = nullptr)
{
    const glm::vec3 o = Offset(p, n);
    const Hit h = Meet(o, d);
    if (met) *met = h.patch;
    if (tt) *tt = h.t;
    if (h.patch < 0) return kSky;
    glm::vec3 m = NormalOf(kPatches[h.patch]);
    if (glm::dot(m, d) > 0.f) m = -m;
    const float sun = std::max(glm::dot(m, kToSun), 0.f);
    if (sun <= 0.f || !SeesSun(o + d * h.t, m)) return glm::vec3(0.f);
    return kAlbedo[kPatches[h.patch].surface] * kSun * sun;
}
static glm::vec3 Show(glm::vec3 x) { return glm::pow(x / (1.0f + x), glm::vec3(1.0f / 2.2f)); }
static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 v, double x, double y, double z, double tol) { return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol); }
// The view's six planes as App B's BuildScene makes them: rows of the matrix, each over the length of its first three.
static std::array<glm::vec4, 6> Planes()
{
    const glm::mat4 m = ViewProjection();
    const auto row = [&](int r) { return glm::vec4(m[0][r], m[1][r], m[2][r], m[3][r]); };
    std::array<glm::vec4, 6> planes{row(3) + row(0), row(3) - row(0), row(3) + row(1), row(3) - row(1), row(2), row(3) - row(2)};
    for (glm::vec4& q : planes) q /= glm::length(glm::vec3(q));
    return planes;
}
static glm::vec3 MiddleOf(const Patch& p) { return p.corner + 0.5f * (p.across + p.down); }
static float RadiusOf(const Patch& p) { return 0.5f * glm::length(p.across + p.down); }
// The task shader's test, and the middle alone (run b03).
static bool Outside(const Patch& p, bool middleAlone = false)
{
    const glm::vec3 m = MiddleOf(p);
    for (const glm::vec4& q : Planes())
        if (q.x * m.x + q.y * m.y + q.z * m.z + q.w < (middleAlone ? 0.f : -RadiusOf(p))) return true;
    return false;
}
// The graph's count for a frame, by BarrierFor: stage 0 the G-buffer and compose (Step 10), 1 with the sun (Step 11),
// 2 with the bounce (Step 12), 3 with `passes` filter passes (Step 13). always: a barrier even where none is needed.
static uint32_t GraphCount(int stage, uint32_t passes, bool always = false, std::string* each = nullptr)
{
    enum { Albedo, Position, Normal, Depth, Sunlight, Bounce, Ping, Pong, Picture };
    std::array<std::optional<Usage>, 9> last{};
    uint32_t count = 0u;
    const auto pass = [&](std::initializer_list<std::pair<int, Usage>> uses) {
        uint32_t here = 0u;
        for (auto [slot, usage] : uses)
        {
            const bool need = !last[slot] || always || FrameGraph::BarrierFor(*last[slot], usage).has_value();
            last[slot] = usage;
            here += need ? 1u : 0u;
        }
        count += here;
        if (each) *each += std::to_string(here) + " ";
    };
    pass({{Albedo, Usage::ColourAttachment}, {Position, Usage::ColourAttachment}, {Normal, Usage::ColourAttachment}, {Depth, Usage::DepthAttachment}});
    if (stage >= 1) pass({{Position, Usage::StorageRead}, {Normal, Usage::StorageRead}, {Sunlight, Usage::StorageWrite}});
    if (stage >= 2) pass({{Position, Usage::StorageRead}, {Normal, Usage::StorageRead}, {Bounce, Usage::StorageWrite}});
    int result = Bounce;
    if (stage >= 3)
        for (uint32_t i = 0u; i < passes; ++i)
        {
            const int to = i % 2u == 0u ? Ping : Pong;
            pass({{Position, Usage::StorageRead}, {Normal, Usage::StorageRead}, {result, Usage::StorageRead}, {to, Usage::StorageWrite}});
            result = to;
        }
    if (stage == 0) pass({{Albedo, Usage::StorageRead}, {Position, Usage::StorageRead}, {Picture, Usage::StorageWrite}});
    if (stage == 1) pass({{Albedo, Usage::StorageRead}, {Position, Usage::StorageRead}, {Sunlight, Usage::StorageRead}, {Picture, Usage::StorageWrite}});
    if (stage == 2) pass({{Albedo, Usage::StorageRead}, {Position, Usage::StorageRead}, {Sunlight, Usage::StorageRead}, {Bounce, Usage::StorageRead}, {Picture, Usage::StorageWrite}});
    if (stage == 3) pass({{Albedo, Usage::StorageRead}, {Position, Usage::StorageRead}, {Sunlight, Usage::StorageRead}, {Bounce, Usage::StorageRead}, {result, Usage::StorageRead}, {Picture, Usage::StorageWrite}});
    return count;
}
// rates.comp's decision for tile (tx, ty) of the 512 view, from the CPU's model of the G-buffer.
static uint32_t TileCode(int tx, int ty, bool edgeTest = true, float* nearestOut = nullptr, bool* mixedOut = nullptr)
{
    const auto surfaceAt = [](int x, int y) { const Seen s = SeenAt(x, y); return s.patch < 0 ? -1 : int(kPatches[s.patch].surface); };
    const int first = surfaceAt(tx * 8, ty * 8);
    bool mixed = false;
    float nearest = 1e30f;
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x)
        {
            const Seen s = SeenAt(tx * 8 + x, ty * 8 + y);
            mixed = mixed || surfaceAt(tx * 8 + x, ty * 8 + y) != first;
            if (s.patch >= 0) nearest = std::min(nearest, glm::distance(s.point, kEye));
        }
    if (nearestOut) *nearestOut = nearest;
    if (mixedOut) *mixedOut = mixed;
    return ((mixed && edgeTest) || nearest < 8.f) ? 0u : nearest < 11.f ? 4u : 5u;
}
static float Grain(glm::vec2 p) { return 0.5f * (std::sin(kPi * std::fmod(p.x, 2.f)) + std::sin(kPi * std::fmod(p.y, 2.f))); }
static glm::vec2 AreaCentre(glm::vec2 fragCoord, uint32_t code)
{
    const glm::vec2 size{float(1u << ((code >> 2u) & 3u)), float(1u << (code & 3u))};
    return (glm::floor(fragCoord / size) + 0.5f) * size;
}
// The filter's depth of a view pixel, and its slope there (filter.comp's Depth and DepthGradient).
static float SlopeAt(int x, int y)
{
    const float z = SeenAt(x, y).depth;
    const float across = std::min(std::fabs(SeenAt(x - 1, y).depth - z), std::fabs(SeenAt(x + 1, y).depth - z));
    const float down = std::min(std::fabs(SeenAt(x, y - 1).depth - z), std::fabs(SeenAt(x, y + 1).depth - z));
    return std::max(across, down);
}

TRACE(step8)
{
    VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};  // the stand-in until Step 10 draws
    VkImageSubresourceRange whole{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1u, .layerCount = 1u};  // level 0, layer 0
    uint32_t width = 1024u, height = 640u, strip = 128u;  // the size RunApps runs App A at
    bool refused = width % 2u != 0u || width < 256u || height != width / 2u + strip;  // false: 640 is 512 + 128
    uint32_t side = width / 2u;                           // 512: the square on the left of the picture
    CHECK(!refused && side == 512u && grey.float32[3] == 1.f && whole.levelCount == 1u && whole.baseMipLevel == 0u && whole.baseArrayLayer == 0u);
    CHECK(800u / 2u + strip == 528u);
}

TRACE(step9)
{
    glm::vec3 corner{-3.f, 0.f, 3.f}, across{0.f, 0.f, -6.f}, down{0.f, 3.f, 0.f};  // patch 36, the red wall: 4 by 2
    glm::vec3 facing = glm::normalize(glm::cross(across, down));           // (1, 0, 0): the wall faces the courtyard
    uint32_t cutAcross = 4u, cutDown = 2u, row = cutAcross + 1u;           // 5 grid points in each row
    glm::vec3 point = corner + across * (3.f / 4.f) + down * (1.f / 2.f);  // grid point (3, 1): (-3, 1.5, -1.5)
    uint32_t a = 1u * row + 3u, b = a + 1u, c = b + row, d = a + row;      // the piece at (3, 1): corners 8, 9, 14, 13
    uint32_t triangles[2][3]{{a, b, c}, {a, c, d}};                        // (8, 9, 14) and (8, 14, 13)
    uint32_t points = row * (cutDown + 1u), count = 2u * cutAcross * cutDown;  // 15 vertices and 16 triangles
    CHECK(Near3(facing, 1.0, 0.0, 0.0, 1e-6) && Near3(point, -3.0, 1.5, -1.5, 1e-6));
    CHECK(a == 8u && b == 9u && c == 14u && d == 13u && triangles[1][2] == 13u && points == 15u && count == 16u);
    CHECK(kPatches[36].corner == corner && kPatches[36].across == across && kPatches[36].down == down && kPatches[36].surface == 1u);
}
TRACE(byhand_step9)
{
    uint32_t vertices = 0u, triangles = 0u, firstOfWall = 0u;
    for (int k = 0; k < 48; ++k)
    {
        if (k == 36) firstOfWall = triangles;
        vertices += (kPatches[k].quadsAcross + 1u) * (kPatches[k].quadsDown + 1u);
        triangles += 2u * kPatches[k].quadsAcross * kPatches[k].quadsDown;
    }
    CHECK(kPatches.size() == 48u && vertices == 986u && triangles == 1220u && firstOfWall == 1152u);
    CHECK(36u * 25u == 900u && 36u * 32u == 1152u && 2u * 15u == 30u && 8u * 6u + 2u * 4u == 56u && 8u * 4u + 2u * 2u == 36u);
    CHECK(900u + 30u + 56u == 986u && 1152u + 32u + 36u == 1220u);
    CHECK(Near3(NormalOf(kPatches[42]), 0.0, 1.0, 0.0, 1e-6) && Near3(NormalOf(kPatches[37]), 0.0, 0.0, 1.0, 1e-6));  // the tall box's top; the white wall
    CHECK(64u + 16u + 16u + 16u == 112u);  // the block: a mat4, two vec4, four uint
}

TRACE(step10)
{
    glm::mat4 matrix = Common::Perspective(glm::radians(50.f), 1.f, 0.1f, 100.f) * Common::LookAt(glm::vec3{5.f, 3.6f, 6.5f}, glm::vec3{-0.6f, 0.7f, -0.6f});
    glm::vec4 clip = matrix * glm::vec4{3.01f, 0.f, 1.39f, 1.f};      // a point of the floor, in the sun
    glm::vec2 at = (glm::vec2{clip} / clip.w * 0.5f + 0.5f) * 512.f;  // (400.3, 420.6): in the square's pixel (400, 420)
    using FrameGraph::Usage;
    FrameGraph::StageAccess write = FrameGraph::StageAccessFor(Usage::ColourAttachment);  // COLOR_ATTACHMENT_OUTPUT, COLOR_ATTACHMENT_OPTIMAL
    std::optional<FrameGraph::Barrier> toRead = FrameGraph::BarrierFor(Usage::ColourAttachment, Usage::StorageRead);  // to COMPUTE_SHADER, GENERAL
    std::optional<FrameGraph::Barrier> again = FrameGraph::BarrierFor(Usage::StorageRead, Usage::StorageRead);        // nothing: a read after a read
    uint32_t recorded = 4u + 3u;  // 7: the G-buffer's four first uses, then the compose's albedo, position and picture
    std::printf("step10 at (%.3f, %.3f)\n", at.x, at.y); //~
    CHECK(Near(at.x, 400.3, 0.06) && Near(at.y, 420.6, 0.06) && int(at.x) == 400 && int(at.y) == 420);
    CHECK(SeenAt(400, 420).patch == 21 && Near3(SeenAt(400, 420).point, 3.0109, 0.0, 1.3878, 0.0006) && SeesSun(SeenAt(400, 420).point, {0.f, 1.f, 0.f}));
    CHECK(write.stage == VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT && write.layout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    CHECK(toRead && toRead->srcStage == VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT && toRead->srcAccess == VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    CHECK(toRead->dstStage == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT && toRead->dstAccess == VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
    CHECK(toRead->oldLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL && toRead->newLayout == VK_IMAGE_LAYOUT_GENERAL && !again);
    CHECK(recorded == GraphCount(0, 0u));
}
TRACE(byhand_step10)
{
    // every use from UNDEFINED is not what BarrierFor gives; a write after a read, and a write after a write, need one
    CHECK(FrameGraph::BarrierFor(Usage::StorageWrite, Usage::StorageRead) && FrameGraph::BarrierFor(Usage::StorageRead, Usage::StorageWrite) && FrameGraph::BarrierFor(Usage::StorageWrite, Usage::StorageWrite));
    const FrameGraph::StageAccess sampled = FrameGraph::StageAccessFor(Usage::SampledTexture), depth = FrameGraph::StageAccessFor(Usage::DepthAttachment);
    CHECK(sampled.layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL && depth.layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);  // run a15's layout
    CHECK(FrameGraph::StageAccessFor(Usage::StorageWrite).layout == VK_IMAGE_LAYOUT_GENERAL && FrameGraph::StageAccessFor(Usage::StorageRead).layout == VK_IMAGE_LAYOUT_GENERAL);
    const Pipelines::DispatchSize square = Pipelines::DispatchFor({512u, 512u, 1u}, {8u, 8u, 1u}), picture = Pipelines::DispatchFor({1024u, 640u, 1u}, {8u, 8u, 1u});
    CHECK(square.x == 64u && square.y == 64u && picture.x == 128u && picture.y == 80u);
    // the albedo at half size, top left of the right half: picture pixel (598, 140) is the albedo's pixel (172, 280)
    CHECK((598 - 512) % 256 * 2 == 172 && 140 % 256 * 2 == 280 && (598 - 512) / 256 == 0 && 140 / 256 == 0);
    const Seen blue = SeenAt(172, 280);
    std::printf("blue box pixel (172, 280): patch %d at (%.4f, %.4f, %.4f)\n", blue.patch, blue.point.x, blue.point.y, blue.point.z);
    CHECK(blue.patch >= 43 && blue.patch <= 47 && kPatches[blue.patch].surface == 4u);  // the blue box (its +x side, patch 43)
}

TRACE(step11)
{
    glm::vec3 toSun = glm::normalize(glm::vec3{0.7f, 0.55f, -0.25f});  // (0.757, 0.595, -0.270): the README's sun
    glm::vec3 p{0.0152f, 0.f, 0.167f}, n{0.f, 1.f, 0.f};               // pixel (256, 316): the floor in front of the tall box
    float cosine = std::max(glm::dot(n, toSun), 0.f);                  // 0.595: what the floor gets where the sun reaches it
    RayTracing::Vec3 start = RayTracing::OffsetRayOrigin({p.x, p.y, p.z}, {n.x, n.y, n.z});  // y 0.0000153: 1 / 65536 up
    float t = (-0.3f - start[2]) / toSun.z;                            // 1.727: the ray reaches z = -0.3, the box's front
    glm::vec3 hit = glm::vec3{start[0], start[1], start[2]} + t * toSun;  // (1.323, 1.027, -0.3)
    bool met = hit.x > 0.3f && hit.x < 1.5f && hit.y > 0.f && hit.y < 2.f;  // true: inside the front, so the sunlight is 0
    CHECK(Near3(toSun, 0.757, 0.595, -0.270, 0.0005) && Near(cosine, 0.595, 0.0005));
    CHECK(Near(start[1], 1.0 / 65536.0, 1e-9) && Near(start[1], 0.0000153, 5e-8) && start[0] == p.x && start[2] == p.z);
    CHECK(Near(t, 1.727, 0.0006) && Near3(hit, 1.323, 1.027, -0.3, 0.0006) && met);
    const Seen seen = SeenAt(256, 316); //~
    CHECK(seen.patch == 21 && Near3(seen.point, 0.0152, 0.0, 0.167, 0.0001) && !SeesSun(seen.point, n));
    const Hit box = Meet(Offset(seen.point, n), kToSun); //~
    CHECK(box.patch == 40 && Near(box.t, 1.727, 0.0006) && Near3(NormalOf(kPatches[40]), 0.0, 0.0, 1.0, 1e-6));  // the tall box's face at z = -0.3
    CHECK(Near(glm::length(seen.point - glm::vec3{0.9f, 0.f, -0.3f}), 1.0, 0.03));  // about 1 m from the middle of the box's foot
}
TRACE(byhand_step11)
{
    CHECK(std::lround(kToSun.y * 255.f) == 152 && Near(kToSun.y * 255.0, 151.7, 0.05));        // the sunlit floor's byte
    CHECK(Near(glm::dot(glm::vec3{1.f, 0.f, 0.f}, kToSun), 0.757, 0.0005));                     // the red wall's cosine
    CHECK(glm::dot(NormalOf(kPatches[37]), kToSun) < 0.f && Near(glm::dot(NormalOf(kPatches[37]), kToSun), -0.270, 0.0005));  // the white wall faces away
    const double flat = std::sqrt(double(kToSun.x) * kToSun.x + double(kToSun.z) * kToSun.z);
    CHECK(Near(flat, 0.804, 0.0005) && Near(2.0 * flat / kToSun.y, 2.70, 0.005) && Near(2.0 / 0.595 * 0.804, 2.70, 0.005));  // the shadow's length
    CHECK(GraphCount(1, 0u) == 10u && GraphCount(0, 0u) == 7u);
    std::string each;
    GraphCount(1, 0u, false, &each);
    CHECK(each == "4 3 3 ");  // the G-buffer, the sun's pass, the compose: the position needs none the second time
    // the floor in the sun, pixel (400, 420), seen at half size at picture pixel (968, 210)
    CHECK((968 - 512) % 256 * 2 == 400 && 210 % 256 * 2 == 420 && (968 - 512) / 256 == 1 && 210 / 256 == 0);
    const Seen wall = SeenAt(246, 228);
    const glm::vec3 lifted = Offset(wall.point, {0.f, 0.f, 1.f});
    std::printf("wall point (%.4f, %.4f, %.4f), offset z %.9g\n", wall.point.x, wall.point.y, wall.point.z, lifted.z);
    CHECK(wall.patch == 37 && lifted.z > -3.f && Near(lifted.z + 3.0, 0.000061, 0.000002));  // 256 float steps of 2^-22 off the wall
}

TRACE(step12)
{
    PathTracing::Rng rng = PathTracing::PixelRng(246u, 228u, 512u, 2u);         // pixel (246, 228) in frame 2: the white wall, in shadow
    float r = PathTracing::NextFloat(rng), turn = PathTracing::NextFloat(rng);  // 0.2677 and 0.7871: the first ray's two numbers
    glm::vec3 n{0.f, 0.f, 1.f}, t = glm::normalize(glm::cross(n, glm::vec3{0.f, 1.f, 0.f})), b = glm::cross(n, t);  // t (-1, 0, 0), b (0, -1, 0)
    float phi = 2.f * kPi * turn, s = std::sqrt(r);                             // 4.945 radians round n, 0.517 out from it
    glm::vec3 d = glm::normalize(t * std::cos(phi) * s + b * std::sin(phi) * s + n * std::sqrt(1.f - r));  // (-0.120, 0.503, 0.856)
    glm::vec3 brought = glm::vec3{0.80f, 0.12f, 0.10f} * glm::vec3{1.8f, 1.7f, 1.5f} * 0.757f;  // it meets the red wall, in the sun: (1.090, 0.154, 0.114)
    glm::vec3 mean = (brought + glm::vec3{0.f}) / 2.f;  // the second ray meets the floor in shadow, and brings 0: (0.545, 0.077, 0.057)
    CHECK(Near(r, 0.2677, 0.00005) && Near(turn, 0.7871, 0.00005) && Near3(t, -1.0, 0.0, 0.0, 1e-6) && Near3(b, 0.0, -1.0, 0.0, 1e-6));
    CHECK(Near(phi, 4.945, 0.0006) && Near(s, 0.517, 0.0006) && Near3(d, -0.120, 0.503, 0.856, 0.0006));
    CHECK(Near3(brought, 1.090, 0.154, 0.114, 0.0006) && Near3(mean, 0.545, 0.077, 0.057, 0.0006));
    const Seen seen = SeenAt(246, 228); //~
    CHECK(seen.patch == 37 && glm::dot(n, kToSun) < 0.f && Near3(d, CosineAround(n, r, turn).x, CosineAround(n, r, turn).y, CosineAround(n, r, turn).z, 1e-6));
    int met = -1; float far = 0.f; //~
    const glm::vec3 first = Incoming(seen.point, n, d, &met, &far); //~
    std::printf("step12 ray 1: met %d t %.4f at (%.4f, %.4f, %.4f)\n", met, far, (seen.point + far * d).x, (seen.point + far * d).y, (seen.point + far * d).z); //~
    CHECK(met == 36 && Near3(first, brought.x, brought.y, brought.z, 0.001));
    const float r2 = PathTracing::NextFloat(rng), turn2 = PathTracing::NextFloat(rng); //~
    const glm::vec3 d2 = CosineAround(n, r2, turn2); //~
    const glm::vec3 second = Incoming(seen.point, n, d2, &met, &far); //~
    std::printf("step12 ray 2: r %.4f turn %.4f d (%.4f, %.4f, %.4f) met %d t %.4f\n", r2, turn2, d2.x, d2.y, d2.z, met, far); //~
    CHECK(met >= 0 && met < 36 && second == glm::vec3(0.f) && d2.y < 0.f);  // the floor, and no sun there
    const glm::vec3 floorHit = Offset(seen.point, n) + d2 * far; //~
    const int blocker = Meet(Offset(floorHit, {0.f, 1.f, 0.f}), kToSun).patch; //~
    CHECK(Near(far, 0.529, 0.0005) && blocker == 37);  // 0.53 m away, and the white wall stands between it and the sun
    CHECK(Near(kToSun.x, 0.757, 0.0005));
}
TRACE(byhand_step12)
{
    CHECK(Near(std::sqrt(1.0 - 0.2677), 0.856, 0.0005) && Near(glm::degrees(std::acos(0.856)), 31.1, 0.1));
    CHECK(Near(0.80 * 1.8 * 0.757, 1.090, 0.0005) && Near(0.56 * 1.7 * 0.595, 0.566, 0.0006));
    CHECK(512u * 512u * 2u * 2u == 1048576u && 512u * 512u == 262144u);
    CHECK(GraphCount(2, 0u) == 12u);
    // a04: the sunlight on what the ray met, without its albedo: the red wall brings white light
    CHECK(Near3(kSun * kToSun.x, 1.363, 1.287, 1.136, 0.0006));
    // a pixel whose two rays both meet the sky
    PathTracing::Rng rng = PathTracing::PixelRng(256u, 316u, 512u, 2u);
    const Seen floor = SeenAt(256, 316);
    for (int k = 0; k < 2; ++k)
    {
        const float r = PathTracing::NextFloat(rng), turn = PathTracing::NextFloat(rng);
        CHECK(Incoming(floor.point, {0.f, 1.f, 0.f}, CosineAround({0.f, 1.f, 0.f}, r, turn)) == kSky);
    }
    CHECK(Near((0.16 + 0.22 + 0.34) / 3.0, 0.24, 1e-9));
}

TRACE(step13)
{
    uint32_t gap = PathTracing::ATrousStepWidth(3u);  // 8: the last of four passes, its taps 8 pixels apart
    float zP = 12.144f, slope = 0.01638f;             // pixel (282, 242): the white wall, left of the tall box
    float zQ = 8.600f;                                // the tap 8 pixels to its right: the tall box's front, 3.5 m nearer
    float byDepth = PathTracing::DepthWeight(zP, zQ, slope, float(gap), 1.f);  // e^(-3.544 / 0.131) = 1.8e-12
    float byNormal = std::pow(std::max(glm::dot(glm::vec3{0.f, 0.f, 1.f}, glm::vec3{0.f, 0.f, 1.f}), 0.f), 128.f);  // 1: both face +z
    float weight = PathTracing::ATrousWeight(1, 0) * byDepth * byNormal;  // 0.094 times nothing: the box's light stays off the wall
    CHECK(gap == 8u && Near(byDepth, 1.8e-12, 0.05e-12) && byNormal == 1.f && weight < 1e-12f);
    CHECK(Near(PathTracing::ATrousWeight(1, 0), 0.094, 0.0005) && Near(0.25 * 0.375, 0.09375, 1e-12));
    CHECK(Near(std::exp(-3.544 / (0.01638 * 8.0)), 1.8e-12, 0.05e-12) && Near(0.01638 * 8.0, 0.131, 0.0005) && Near(zP - zQ, 3.544, 1e-5));
    const Seen wall = SeenAt(282, 242), tap = SeenAt(290, 242); //~
    std::printf("step13 wall z %.4f slope %.5f tap patch %d z %.4f\n", wall.depth, SlopeAt(282, 242), tap.patch, tap.depth); //~
    CHECK(wall.patch == 37 && Near(wall.depth, 12.144, 0.0006) && Near(SlopeAt(282, 242), 0.01638, 0.00002));
    CHECK(tap.patch == 40 && Near(tap.depth, 8.600, 0.0006) && Near3(NormalOf(kPatches[40]), 0.0, 0.0, 1.0, 1e-6));
    CHECK(Near(PathTracing::NormalWeight({0.f, 0.f, 1.f}, {0.f, 0.f, 1.f}, 128.f), 1.0, 1e-6));
}
TRACE(byhand_step13)
{
    CHECK(2u * (1u + 2u + 4u + 8u) == 30u && 4u * 25u == 100u && 61u * 61u == 3721u);
    CHECK(Near(std::pow(std::cos(glm::radians(10.0)), 128.0), 0.14, 0.005));
    CHECK(Near(std::pow(std::cos(glm::radians(5.0)), 128.0), 0.614, 0.0005) && Near(std::cos(glm::radians(5.0)), 0.99619, 0.000005));
    CHECK(Near(PathTracing::NormalWeight({0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, 128.f), 0.0, 0.0));  // the floor and the wall at its foot
    CHECK(Near(PathTracing::DepthWeight(10.f, 10.5f, 0.02f, 8.f, 1.f), 0.0439, 0.00005) && Near(std::exp(-0.5 / 0.16), 0.0439, 0.00005) && Near(0.5 / 0.16, 3.125, 1e-9));
    CHECK(Near(PathTracing::ATrousWeight(0, 0), 0.1406, 0.00005) && Near(PathTracing::ATrousWeight(2, 2), 1.0 / 256.0, 1e-9) && Near(1.0 / 256.0, 0.0039, 0.00005));
    const auto pairFor = [](uint32_t i) { return i == 0u ? 0u : 2u - i % 2u; };
    CHECK(pairFor(0u) == 0u && pairFor(1u) == 1u && pairFor(2u) == 2u && pairFor(3u) == 1u && pairFor(4u) == 2u);
    std::string each;
    CHECK(GraphCount(3, 4u, false, &each) == 20u && each == "4 3 1 2 2 2 2 4 ");
    CHECK(GraphCount(3, 4u, true) > 20u && GraphCount(3, 0u) == 12u && GraphCount(3, 5u) == 22u);
    // the floor: the slope is down the picture, and a tap 8 across is at nearly the same depth
    const float z = SeenAt(256, 316).depth, slope = SlopeAt(256, 316);
    CHECK(Near(z, 8.827, 0.0006) && Near(slope, 0.0354, 0.0002) && PathTracing::DepthWeight(z, SeenAt(264, 316).depth, slope, 8.f, 1.f) > 0.99f);
    CHECK(std::fabs(SeenAt(257, 316).depth - z) < 0.0005f);  // across, nothing
    // filtered at half size, bottom right: picture pixel (828, 406) is the square's pixel (120, 300)
    CHECK((828 - 512) % 256 * 2 == 120 && 406 % 256 * 2 == 300 && (828 - 512) / 256 == 1 && 406 / 256 == 1);
}

TRACE(step14)
{
    std::vector<std::string> problems = Profiling::ValidateTimings({{"G-buffer", 1.1e6}}, 30.0e6);  // none: 1.1 ms inside a frame of 30 ms
    float share = float(1.1e6 / 30.0e6);                    // 0.0367 of the frame
    int bar = std::max(4, int(share * 480.f));              // 17 of the bar's 480 pixels; never under 4, so a bar always shows
    uint32_t firstTick = 544u, last = firstTick + 19u * 12u;  // ticks 12 apart, 8 wide: the 20th covers x 772 to 779
    CHECK(problems.empty() && Near(share, 0.0367, 0.00005) && bar == 17 && last == 772u && last + 7u == 779u);
    CHECK(512u - 32u == 480u && 512u + 32u == firstTick && firstTick + 20u * 12u == 784u);
}
TRACE(byhand_step14)
{
    const auto never = Profiling::ValidateTimings({{"G-buffer", -2.0e5}}, 30.0e6), zero = Profiling::ValidateTimings({{"G-buffer", 0.0}}, 30.0e6);
    const auto longer = Profiling::ValidateTimings({{"G-buffer", 40.0e6}}, 30.0e6);
    CHECK(never.size() == 1u && never.front() == "G-buffer: not a duration; the query was probably never written" && zero == never);
    CHECK(longer.size() == 1u && longer.front() == "G-buffer: longer than the frame containing it; suspect a counter wrap");
    CHECK(GraphCount(3, 4u) == 20u && Near(std::max(4.0, 0.001 * 480.0), 4.0, 0.0));
    CHECK(12u + 22u * 4u == 100u && 25u + 22u * 4u == 113u);  // the fifth bar's rows
}

TRACE(step15)
{
    uint32_t width = 768u, height = 512u, tile = 8u, column = 256u;  // the size RunApps runs App B at
    bool refused = height < 256u || height % tile != 0u || width != height + column;  // false
    uint32_t side = height, tiles = side / tile;  // the square is 512 a side: 64 tiles of 8 pixels each way
    CHECK(!refused && side == 512u && tiles == 64u);
}

TRACE(step16)
{
    glm::vec4 bottom{-0.4206f, 0.7340f, -0.5333f, 2.9272f};  // the bottom plane: row 3 less row 1 of the matrix, over its length
    glm::vec3 corner{0.f, 0.f, 4.f}, across{0.f, 0.f, 4.f}, down{4.f, 0.f, 0.f};  // patch 27: the floor under the camera's gaze
    glm::vec3 middle = corner + 0.5f * (across + down);  // (2, 0, 6)
    float radius = 0.5f * glm::length(across + down);    // 2.828: half the diagonal
    float sum = bottom.x * middle.x + bottom.y * middle.y + bottom.z * middle.z + bottom.w;  // -1.114: the middle is below the bottom edge
    bool outside = sum < -radius;                        // false: the sphere reaches 1.71 past the plane, so the patch is kept
    CHECK(Near3(middle, 2.0, 0.0, 6.0, 1e-6) && Near(radius, 2.828, 0.0005) && Near(sum, -1.114, 0.0005) && !outside && Near(sum + radius, 1.71, 0.005));
    const std::array<glm::vec4, 6> planes = Planes(); //~
    CHECK(Near(planes[3].x, bottom.x, 0.00005) && Near(planes[3].y, bottom.y, 0.00005) && Near(planes[3].z, bottom.z, 0.00005) && Near(planes[3].w, bottom.w, 0.00005));
    CHECK(kPatches[27].corner == corner && kPatches[27].across == across && kPatches[27].down == down && !Outside(kPatches[27]) && Outside(kPatches[27], true));
}
TRACE(byhand_step16)
{
    const std::array<glm::vec4, 6> planes = Planes();
    const glm::vec4 right{-0.9608f, -0.1291f, 0.2453f, 3.6743f};
    CHECK(Near(planes[1].x, right.x, 0.00005) && Near(planes[1].y, right.y, 0.00005) && Near(planes[1].z, right.z, 0.00005) && Near(planes[1].w, right.w, 0.00005));
    CHECK(Near3(MiddleOf(kPatches[5]), 10.0, 0.0, -10.0, 1e-6) && Near(right.x * 10.f + right.z * -10.f + right.w, -8.387, 0.0015) && Outside(kPatches[5]));
    CHECK(Near(-9.608 - 2.453 + 3.6743, -8.387, 0.0005));
    CHECK(Near(RadiusOf(kPatches[36]), 3.354, 0.0005) && Near(0.5 * std::sqrt(36.0 + 9.0), 3.354, 0.0005));
    CHECK(5u * 5u == 25u && 2u * 4u * 4u == 32u);
    int kept = 0;
    std::string lost;
    for (int k = 0; k < 48; ++k)
    {
        kept += Outside(kPatches[k]) ? 0 : 1;
        if (!Outside(kPatches[k]) && Outside(kPatches[k], true)) lost += std::to_string(k) + " ";
    }
    CHECK(kept == 33 && 48 - kept == 15 && lost == "3 16 18 19 22 26 27 28 ");  // run b03: eight go missing
    CHECK(!Outside(kPatches[41]) && Outside(kPatches[35]) && !Outside(kPatches[22]) && !Outside(kPatches[0]));
    CHECK(Near3(MiddleOf(kPatches[35]), 10.0, 0.0, 10.0, 1e-6) && Near3(MiddleOf(kPatches[22]), 6.0, 0.0, 2.0, 1e-6));
    CHECK(Near3(NormalOf(kPatches[41]), 0.0, 0.0, -1.0, 1e-6));  // the tall box's back face
}

TRACE(step17)
{
    double step = std::ldexp(1.0, -24);  // u, 2^-24: half the gap between two floats just above 1
    double terms[5]{-0.4206 * 2.0, 0.7340 * 0.0, -0.5333 * 6.0, 2.9272, 2.8284};  // patch 27 and the bottom plane: three products, w, the radius
    double margin = 0.0, sizes = 0.0;
    for (double term : terms) { margin += term; sizes += std::fabs(term); }  // margin 1.715, sizes 9.797
    double band = 10.0 * step * sizes;                   // 0.0000058: as far as the shader's float sum may be off
    bool culled = margin < -band, sure = margin > band;  // false and true: kept, and no float can say otherwise
    CHECK(Near(margin, 1.715, 0.0006) && Near(sizes, 9.797, 0.0006) && Near(band, 0.0000058, 0.00000005) && !culled && sure);
    CHECK(Near(step, 5.96e-8, 0.005e-8));
}
TRACE(byhand_step17)
{
    enum Verdict { Unchecked, Kept, Culled, Either, Missing, KeptThoughCulled, KeptTwice };
    const auto verdict = [](int times, Verdict reference) {
        return times >= 2 ? KeptTwice : reference == Kept && times == 0 ? Missing : reference == Culled && times == 1 ? KeptThoughCulled : reference;
    };
    CHECK(verdict(2, Kept) == KeptTwice && verdict(0, Kept) == Missing && verdict(1, Culled) == KeptThoughCulled);
    CHECK(verdict(1, Kept) == Kept && verdict(0, Culled) == Culled && verdict(1, Either) == Either && verdict(0, Either) == Either);
    // no patch within the band of any plane: 33 keep, 15 cull, 0 either
    const std::array<glm::vec4, 6> planes = Planes();
    int keep = 0, cull = 0, either = 0;
    for (const Patch& p : kPatches)
    {
        const glm::vec3 m = MiddleOf(p);
        bool culled = false, sure = true;
        for (const glm::vec4& qf : planes)
        {
            const glm::dvec4 q(qf);
            const double terms[5]{q.x * m.x, q.y * m.y, q.z * m.z, q.w, double(RadiusOf(p))};
            double margin = 0.0, size = 0.0;
            for (double term : terms) { margin += term; size += std::fabs(term); }
            const double band = 10.0 * std::ldexp(1.0, -24) * size;
            culled = culled || margin < -band;
            sure = sure && margin > band;
        }
        (culled ? cull : sure ? keep : either) += 1;
    }
    CHECK(keep == 33 && cull == 15 && either == 0);
    CHECK(33 - 1 + 1 + 1 == 34 && 2 * 34 == 68 && 68 > 64 && 2 * 33 == 66);  // the list's slots: one left out, one more kept, one twice
}

TRACE(step18)
{
    glm::vec3 floorAlbedo{0.58f, 0.56f, 0.52f}, sunLight{1.8f, 1.7f, 1.5f};  // the floor, and the README's kSun
    float cosine = 0.595f;                                    // the floor's, where the fragment shader's own query meets nothing
    glm::vec3 lit = floorAlbedo * (sunLight * cosine);        // (0.621, 0.566, 0.464), before the bounce is added
    glm::vec3 shown = glm::pow(lit / (1.f + lit), glm::vec3{1.f / 2.2f});  // (0.647, 0.630, 0.593): what Show makes of it
    glm::vec2 corners[3]{{-1.f, -1.f}, {3.f, -1.f}, {-1.f, 3.f}};  // light.vert's one triangle: it covers the -1 to 1 square
    CHECK(Near3(lit, 0.621, 0.566, 0.464, 0.0006) && Near3(shown, 0.647, 0.630, 0.593, 0.0006) && corners[1].x == 3.f);
    CHECK(Near3(shown, Show(kAlbedo[0] * kSun * kToSun.y).x, Show(kAlbedo[0] * kSun * kToSun.y).y, Show(kAlbedo[0] * kSun * kToSun.y).z, 0.0005));
    // the triangle's edge from (3, -1) to (-1, 3) passes through (1, 1): the square's far corner is on it
    CHECK(Near((corners[1].x + corners[2].x) / 2.f, 1.0, 0.0) && Near((corners[1].y + corners[2].y) / 2.f, 1.0, 0.0));
}

TRACE(step19)
{
    float nearest = 9.724f;  // tile (10, 16): the red wall alone, its nearest point 9.72 m from the eye
    bool edge = false;       // one surface in all 64 of its pixels
    uint32_t rate = edge || nearest < 8.f ? 0u : nearest < 11.f ? 1u << 2u : (1u << 2u) | 1u;  // 4: 2 by 1
    glm::vec2 area{float(1u << ((rate >> 2u) & 3u)), float(1u << (rate & 3u))};  // (2, 1): bits 2 and 3 the width, bits 0 and 1 the height
    glm::vec2 centre{81.5f, 128.5f};                                 // gl_FragCoord of pixel (81, 128), which is in that tile
    glm::vec2 shadedAt = (glm::floor(centre / area) + 0.5f) * area;  // (81, 128.5): the middle of its 2 by 1 area
    float grain = 0.5f * (std::sin(kPi * std::fmod(shadedAt.x, 2.f)) + std::sin(kPi * std::fmod(shadedAt.y, 2.f)));  // 0.5: the rows' half
    CHECK(rate == 4u && area == glm::vec2(2.f, 1.f) && shadedAt == glm::vec2(81.f, 128.5f) && Near(grain, 0.5, 1e-6) && 81 / 8 == 10 && 128 / 8 == 16);
    float measured = 0.f; bool mixed = true; //~
    CHECK(TileCode(10, 16, true, &measured, &mixed) == 4u && !mixed && Near(measured, 9.724, 0.002));
    std::printf("step19 tile (10, 16) nearest %.4f\n", measured); //~
}
TRACE(byhand_step19)
{
    CHECK(((1u << 2u) | 1u) == 5u && (1u << 2u) == 4u);
    CHECK(Near(Grain({320.5f, 440.5f}), 1.0, 1e-6) && Near(Grain({193.5f, 121.5f}), -1.0, 1e-6));
    CHECK(AreaCentre({193.5f, 121.5f}, 5u) == glm::vec2(193.f, 121.f) && Near(Grain({193.f, 121.f}), 0.0, 1e-6));
    CHECK(Near(1.0 + 0.25 * 0.5, 1.125, 1e-12) && 64u * 64u == 4096u && Pipelines::DispatchFor({64u, 64u, 1u}, {8u, 8u, 1u}).x == 8u);
    float nearest = 0.f; bool mixed = false;
    CHECK(TileCode(24, 15, true, &nearest, &mixed) == 5u && !mixed && Near(nearest, 11.40, 0.005));  // the far red wall
    CHECK(TileCode(40, 55, true, &nearest, &mixed) == 0u && !mixed && Near(nearest, 6.02, 0.005));   // the near floor
    CHECK(TileCode(29, 18, true, &nearest, &mixed) == 0u && mixed);                                  // where the walls meet
    std::printf("tile (29, 18) nearest %.3f without the edge test code %u\n", nearest, TileCode(29, 18, false));
    CHECK(TileCode(29, 18, false) == 5u);                                                            // run b07
    CHECK(320 / 8 == 40 && 440 / 8 == 55 && 193 / 8 == 24 && 121 / 8 == 15);
    // b08, the width and the height swapped: 2 by 1 shaded as 1 by 2, and pixel (81, 128) loses the rows' half
    const glm::vec2 swapped = (glm::floor(glm::vec2{81.5f, 128.5f} / glm::vec2{1.f, 2.f}) + 0.5f) * glm::vec2{1.f, 2.f};
    CHECK(swapped == glm::vec2(81.5f, 129.f) && Near(Grain(swapped), -0.5, 1e-6));
    // b10, the area's corner: a 1 by 1 area's corner is a whole number, and the grain there is 0
    CHECK(Near(Grain({320.f, 440.f}), 0.0, 1e-6));
    // App A's floor at pixel (256, 316) is the byte 89; App B's tile (32, 39) is 2 by 1, the grain 0.5 there
    CHECK(TileCode(32, 39) == 4u && Near(Grain(AreaCentre({256.5f, 316.5f}, 4u)), 0.5, 1e-6));
    const float x = std::pow(89.f / 255.f, 2.2f), lightTimesAlbedo = x / (1.f - x);
    CHECK(std::lround(Show(glm::vec3(lightTimesAlbedo * 1.125f)).x * 255.f) == 93);
}

TRACE(step20)
{
    bool offered = false, feature = false;         // written in from renders/faults.out: lavapipe offers no VK_KHR_fragment_shading_rate
    VkExtent2D smallest{8u, 8u}, largest{8u, 8u};  // a rate image's texel sizes on the learner's GPU (Lesson 102, Step 5)
    bool fits = smallest.width <= 8u && 8u <= largest.width && smallest.height <= 8u && 8u <= largest.height;  // true
    bool byTheGpu = offered && feature && fits;    // false here: the fragment shader emulates the rates
    VkFragmentShadingRateCombinerOpKHR combine[2]{VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR, VK_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE_KHR};  // the pipeline's rate kept, then the rate image's in its place
    CHECK(fits && !byTheGpu && combine[1] == VK_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE_KHR);
}
