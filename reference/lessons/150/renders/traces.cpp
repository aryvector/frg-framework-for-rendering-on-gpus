// Lesson 150's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 150 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Pipelines::DispatchFor,
// PathTracing::ValidateReservoirs, PathTracing::GpuReservoir) and glm, and work the apps' arithmetic as the READMEs
// and the answer's shaders give it, in C++ on floats. The helpers below are the shaders' functions (room.comp,
// check.comp) ported line for line, with the two rooms traced on the CPU (squares and one box) in place of the ray
// queries. The port gives the captures' bytes: App A's left panel at pixel (150, 230) and its middle panel's ceiling,
// App B's reference at (60, 100) (renders/reference-a.png, reference-b.png; the CHECKs that name bytes).
// What the apps do with each mistake is measured by renders/appvariants.py, not here: the byhand_
// traces check the arithmetic of the By-hand answers, the tables and the @question numbers.
// The pixels: (150, 230) is inside "The lamp's own light on the floor" (Apps/150a/expected.spec: 100 215 200 245);
// (128, 15) is inside both ceiling regions, a panel to the right (316 5 456 25 and 572 5 712 25); in App B, (60, 100)
// is inside "The reference is smooth" (300 60 340 120) and (188, 170) inside "The glass bends the camera's rays"
// (440 150 450 190), each a panel to the right.
#include <PathTracing/Reservoir.hpp>
#include <PathTracing/ReservoirValidation.hpp>
#include <Pipelines/Compute.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

using namespace FRG;

using glm::vec2; using glm::vec3; using glm::vec4; using glm::ivec2;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(vec3 v, double x, double y, double z, double tol = 0.0006)
{
    return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol);
}
static long Byte(float of1) { return std::lround(std::clamp(of1, 0.f, 1.f) * 255.0f); }   // a value of 0 to 1 as a UNORM byte

constexpr float kPi = 3.14159265358979f;
constexpr float kTanHalf = 0.42f;
static const vec3 kEye{0.f, 1.f, 3.4f};
constexpr float kLampHalf = 0.25f, kLampY = 1.98f, kLampArea = 0.25f;
static const vec3 kLe{16.f, 14.5f, 12.f};
static const vec4 kBall{0.3f, 0.52f, 0.2f, 0.5f};
constexpr float kEta = 1.5f;

// The answer's Columns (BounceRoom.cpp, ReferenceCheck.cpp): a column-major transform from its four columns.
static glm::mat4 Columns(vec3 x, vec3 y, vec3 z, vec3 at) { return glm::mat4(vec4(x, 0.f), vec4(y, 0.f), vec4(z, 0.f), vec4(at, 1.f)); }

// One room on the CPU, as the README's table places it: App A's (the box, the lamp custom index 6) or App B's (no box,
// the lamp 5). Each square is Common::MakePlane(1, 1), from -0.5 to 0.5 in x and z, under its instance's transform.
struct Room
{
    bool box;
    int  lamp;
};
static const Room kRoomA{true, 6}, kRoomB{false, 5};
struct Square { vec3 x, n, z, at; int what; };
static std::vector<Square> Squares(const Room& room)
{
    const vec3 x{1.f, 0.f, 0.f}, y{0.f, 1.f, 0.f}, z{0.f, 0.f, 1.f};
    return {{2.f * x, y, 2.f * z, {0.f, 0.f, 0.f}, 0},          {2.f * x, -y, 2.f * z, {0.f, 2.f, 0.f}, 1},
            {2.f * x, z, 2.f * y, {0.f, 1.f, -1.f}, 2},         {2.f * z, x, 2.f * y, {-1.f, 1.f, 0.f}, 3},
            {2.f * z, -x, 2.f * y, {1.f, 1.f, 0.f}, 4},         {0.5f * x, -y, 0.5f * z, {0.f, 1.98f, 0.f}, room.lamp}};
}
// room.comp's and check.comp's Trace, on the CPU: what a ray from o along d meets within tmax (its custom index, or
// -1), how far, and for the box which triangle (two a face, in MakeCube's order +x, -x, +y, -y, +z, -z).
static int Trace(const Room& room, vec3 o, vec3 d, float tmax, float& t, int& primitive)
{
    int what = -1;
    t = tmax;
    primitive = 0;
    for (const Square& s : Squares(room))
    {
        const float along = glm::dot(d, s.n);
        if (along == 0.f)
            continue;
        const float ts = glm::dot(s.at - o, s.n) / along;
        if (ts <= 1e-7f || ts > t)
            continue;
        const vec3 q = o + ts * d - s.at;
        if (std::fabs(glm::dot(q, s.x) / glm::dot(s.x, s.x)) <= 0.5f && std::fabs(glm::dot(q, s.z) / glm::dot(s.z, s.z)) <= 0.5f)
        {
            t = ts;
            what = s.what;
            primitive = 0;
        }
    }
    if (room.box)
    {
        const vec3 c{-0.4f, 0.6f, -0.35f}, h{0.3f, 0.6f, 0.3f};
        float enter = -1e30f, leave = 1e30f;
        int   face = 0;
        for (int a = 0; a < 3; ++a)
        {
            if (d[a] == 0.f)
            {
                if (std::fabs(o[a] - c[a]) > h[a]) { enter = 1e30f; break; }
                continue;
            }
            float t1 = (c[a] - h[a] - o[a]) / d[a], t2 = (c[a] + h[a] - o[a]) / d[a];
            int   f = 2 * a + 1;   // through the - face when d points along +
            if (t1 > t2) { std::swap(t1, t2); f = 2 * a; }
            if (t1 > enter) { enter = t1; face = f; }
            leave = std::min(leave, t2);
        }
        if (enter <= leave && enter > 1e-7f && enter <= t)
        {
            t = enter;
            what = 5;
            primitive = 2 * face;
        }
    }
    return what;
}

static float Luminance(vec3 c) { return glm::dot(c, vec3{0.2126f, 0.7152f, 0.0722f}); }

// Lesson 139's generator, as the shaders port it.
static uint32_t PcgHash(uint32_t v)
{
    const uint32_t state = v * 747796405u + 2891336453u;
    const uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}
static uint32_t NextUint(uint32_t& rng)
{
    rng = rng * 747796405u + 2891336453u;
    const uint32_t word = ((rng >> ((rng >> 28u) + 4u)) ^ rng) * 277803737u;
    return (word >> 22u) ^ word;
}
static float NextFloat(uint32_t& rng) { return float(NextUint(rng) >> 8u) * (1.f / 16777216.f); }
static uint32_t PixelRng(uint32_t x, uint32_t y, uint32_t width, uint32_t frame) { return PcgHash((y * width + x) ^ PcgHash(frame)); }

// Lesson 129's OffsetRayOrigin, as the shaders port it.
static vec3 OffsetRayOrigin(vec3 p, vec3 n)
{
    vec3 out;
    for (int a = 0; a < 3; ++a)
    {
        const int32_t of = int32_t(256.f * n[a]);
        int32_t bits;
        std::memcpy(&bits, &p[a], 4);
        bits += p[a] < 0.f ? -of : of;
        float stepped;
        std::memcpy(&stepped, &bits, 4);
        out[a] = std::fabs(p[a]) < 1.f / 32.f ? p[a] + n[a] / 65536.f : stepped;
    }
    return out;
}

static bool Visible(const Room& room, vec3 o, vec3 y)
{
    const vec3  d = y - o;
    const float l = glm::length(d);
    float t;
    int   primitive;
    return Trace(room, o, d / l, l * (1.f - 1e-4f), t, primitive) < 0;
}

struct Hit { vec3 p, n, albedo; int what; };
static Hit HitAt(const Room& room, vec3 p, int what, int primitive)
{
    static const vec3 normals[5]{{0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {1, 0, 0}, {-1, 0, 0}};
    static const vec3 albedos[5]{vec3{0.72f}, vec3{0.72f}, vec3{0.72f}, {0.70f, 0.12f, 0.10f}, {0.12f, 0.55f, 0.15f}};
    static const vec3 faces[6]{{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    Hit h;
    h.p = p;
    h.what = what;
    if (what == room.lamp) { h.n = vec3{0, -1, 0}; h.albedo = vec3{0.f}; }
    else if (what == 5) { h.n = faces[primitive / 2]; h.albedo = vec3{0.72f}; }
    else { h.n = normals[what]; h.albedo = albedos[what]; }
    return h;
}

static vec3 CosineDirection(vec3 n, uint32_t& rng)
{
    const float r = NextFloat(rng);
    const float phi = 2.f * kPi * NextFloat(rng);
    const float q = std::sqrt(r);
    const vec3  a = std::fabs(n.x) > 0.5f ? vec3{0, 1, 0} : vec3{1, 0, 0};
    const vec3  t = glm::normalize(glm::cross(a, n));
    const vec3  b = glm::cross(n, t);
    return glm::normalize(t * (std::cos(phi) * q) + b * (std::sin(phi) * q) + n * std::sqrt(1.f - r));
}
static vec3 LampPoint(uint32_t& rng)
{
    const float a = NextFloat(rng), b = NextFloat(rng);
    return vec3{(2.f * a - 1.f) * kLampHalf, kLampY, (2.f * b - 1.f) * kLampHalf};
}
static float Geometry(vec3 o, vec3 n, vec3 y)
{
    const vec3  d = y - o;
    const float d2 = glm::dot(d, d);
    const float l = std::sqrt(d2);
    return std::max(glm::dot(n, d) / l, 0.f) * std::max(d.y / l, 0.f) / d2;
}

// room.comp's Direct, with what it kept; weightTimes is kLampArea in the answer.
struct LampPick { vec3 y{0.f}; float targetPdf = 0.f, weightSum = 0.f; uint32_t count = 0u; float W = 0.f; bool seen = false; };
static vec3 Direct(const Room& room, const Hit& h, vec3 o, uint32_t& rng, uint32_t candidates, LampPick* kept = nullptr)
{
    LampPick pick;
    for (uint32_t m = 0u; m < candidates; ++m)
    {
        const vec3  y = LampPoint(rng);
        const float target = Luminance(kLe) * Geometry(o, h.n, y);
        const float weight = target * kLampArea;
        const float u = NextFloat(rng);
        pick.weightSum += weight;
        pick.count += 1u;
        if (u * pick.weightSum < weight) { pick.y = y; pick.targetPdf = target; }
    }
    pick.W = (pick.count == 0u || pick.targetPdf <= 0.f) ? 0.f : pick.weightSum / (float(pick.count) * pick.targetPdf);
    pick.seen = pick.W > 0.f && Visible(room, o, pick.y);
    if (kept) *kept = pick;
    return pick.seen ? h.albedo / kPi * kLe * Geometry(o, h.n, pick.y) * pick.W : vec3{0.f};
}

// room.comp's Bounced (two samples, the balance heuristic), with what each sample brought.
struct TwoSamples { vec3 lamp{0.f}, direction{0.f}; float pdfLamp = 0.f, pdfCosine = 0.f, cosHere = 0.f, cosLamp = 0.f, d2 = 0.f; bool metLamp = false; };
static vec3 BouncedA(const Room& room, const Hit& h, vec3 o, uint32_t& rng, TwoSamples* out = nullptr)
{
    TwoSamples s;
    const vec3  y = LampPoint(rng);
    const vec3  d = y - o;
    const float d2 = glm::dot(d, d);
    const float l = std::sqrt(d2);
    const float cosHere = glm::dot(h.n, d) / l, cosLamp = d.y / l;
    s.cosHere = cosHere; s.cosLamp = cosLamp; s.d2 = d2;
    if (cosHere > 0.f && cosLamp > 0.f && Visible(room, o, y))
    {
        const float pdfLamp = d2 / (cosLamp * kLampArea), pdfCosine = cosHere / kPi;
        s.pdfLamp = pdfLamp; s.pdfCosine = pdfCosine;
        s.lamp = h.albedo / kPi * kLe * cosHere / pdfLamp * (pdfLamp / (pdfLamp + pdfCosine));
    }
    const vec3 w = CosineDirection(h.n, rng);
    float t;
    int   primitive;
    if (Trace(room, o, w, 10.f, t, primitive) == room.lamp && w.y > 0.f)
    {
        const float cosW = glm::dot(h.n, w);
        const float pdfLamp = t * t / (w.y * kLampArea), pdfCosine = cosW / kPi;
        s.metLamp = true;
        s.direction = h.albedo / kPi * kLe * cosW / pdfCosine * (pdfCosine / (pdfLamp + pdfCosine));
    }
    if (out) *out = s;
    return s.lamp + s.direction;
}
// check.comp's Bounced: one lamp point, one shadow ray.
static vec3 BouncedB(const Room& room, const Hit& h, vec3 o, uint32_t& rng)
{
    const vec3  y = LampPoint(rng);
    const vec3  d = y - o;
    const float d2 = glm::dot(d, d);
    const float l = std::sqrt(d2);
    const float cosHere = glm::dot(h.n, d) / l, cosLamp = d.y / l;
    if (cosHere <= 0.f || cosLamp <= 0.f || !Visible(room, o, y))
        return vec3{0.f};
    return h.albedo / kPi * kLe * cosHere * cosLamp / d2 * kLampArea;
}

// The shaders' reservoir of sample points (check.comp's also keeps the side, `surface`).
struct StoredReservoir { vec3 point{0.f}; float weightSum = 0.f; vec3 normal{0.f}; uint32_t count = 0u; vec3 radiance{0.f}; float W = 0.f; uint32_t surface = 0u; };
struct Reservoir { vec3 point{0.f}, normal{0.f}; uint32_t surface = 0u; vec3 radiance{0.f}; float targetPdf = 0.f, weightSum = 0.f; uint32_t count = 0u; float W = 0.f; };
static Reservoir Empty() { return Reservoir{}; }
static StoredReservoir Stored(const Reservoir& r) { return StoredReservoir{r.point, r.weightSum, r.normal, r.count, r.radiance, r.W, r.surface}; }
static void Offer(Reservoir& r, vec3 point, vec3 normal, vec3 radiance, float weight, float target, float u, uint32_t surface = 0u)
{
    r.weightSum += weight;
    if (u * r.weightSum < weight) { r.point = point; r.normal = normal; r.surface = surface; r.radiance = radiance; r.targetPdf = target; }
}
static void Finalize(Reservoir& r) { r.W = (r.count == 0u || r.targetPdf <= 0.f) ? 0.f : r.weightSum / (float(r.count) * r.targetPdf); }
static void Combine(Reservoir& into, const StoredReservoir& other, float targetHere, float jacobian, float u)
{
    Offer(into, other.point, other.normal, other.radiance, targetHere * other.W * float(other.count) * jacobian, targetHere, u, other.surface);
    into.count += other.count;
}
static float Target(vec3 p, vec3 n, vec3 s, vec3 L)
{
    const vec3 d = s - p;
    return Luminance(L) * std::max(glm::dot(n, d) / glm::length(d), 0.f);
}
static float Jacobian(vec3 here, vec3 there, vec3 s, vec3 ns)
{
    const vec3  a = here - s, b = there - s;
    const float a2 = glm::dot(a, a), b2 = glm::dot(b, b);
    const float cosHere = std::fabs(glm::dot(ns, a)) / std::sqrt(a2), cosThere = std::fabs(glm::dot(ns, b)) / std::sqrt(b2);
    return cosThere > 0.f ? (cosHere / cosThere) * (b2 / a2) : 0.f;
}
static vec3 Shade(const Hit& h, const Reservoir& r)
{
    if (r.W <= 0.f)
        return vec3{0.f};
    const vec3 d = r.point - h.p;
    return h.albedo / kPi * r.radiance * std::max(glm::dot(h.n, d) / glm::length(d), 0.f) * r.W;
}

// The camera's ray through pixel (x, y) of a view `size` across.
static vec3 CameraRay(int x, int y, int size = 256)
{
    const vec2 ndc = (vec2{float(x), float(y)} + 0.5f) / float(size) * 2.f - 1.f;
    return glm::normalize(vec3{ndc.x * kTanHalf, -ndc.y * kTanHalf, -1.f});
}
static uint32_t Stream(int x, int y, uint32_t frame, uint32_t pass, uint32_t seed = 150u)
{
    return PixelRng(uint32_t(x), uint32_t(y), 256u, frame * 2u + pass + 65536u * seed);
}

// check.comp's Ball and Primary; ratioIn is 1 / 1.5 in the answer, flip whether the normal is turned to face the ray,
// bend whether the ray is bent at all. crossings counts the crossings of the ball's surface.
static float Ball(vec3 o, vec3 d)
{
    const vec3  oc = o - vec3(kBall);
    const float b = glm::dot(oc, d);
    const float disc = b * b - (glm::dot(oc, oc) - kBall.w * kBall.w);
    if (disc < 0.f)
        return -1.f;
    const float s = std::sqrt(disc);
    return -b - s > 1e-4f ? -b - s : (-b + s > 1e-4f ? -b + s : -1.f);
}
static vec3 Refract(vec3 i, vec3 n, float eta)   // GLSL's refract
{
    const float k = 1.f - eta * eta * (1.f - glm::dot(n, i) * glm::dot(n, i));
    return k < 0.f ? vec3{0.f} : eta * i - (eta * glm::dot(n, i) + std::sqrt(k)) * n;
}
static int Primary(int x, int y, Hit& h, int* crossings = nullptr, float ratioIn = 1.f / kEta, bool flip = true, bool bend = true)
{
    vec3 o = kEye, d = CameraRay(x, y);
    if (crossings) *crossings = 0;
    for (int crossing = 0; crossing < 8; ++crossing)
    {
        float t;
        int   primitive;
        const int   what = Trace(kRoomB, o, d, 100.f, t, primitive);
        const float tb = bend ? Ball(o, d) : -1.f;
        if (tb > 0.f && tb < t)
        {
            if (crossings) ++*crossings;
            const vec3  p = o + tb * d;
            const vec3  n = (p - vec3(kBall)) / kBall.w;
            const bool  entering = glm::dot(d, n) < 0.f;
            const vec3  facing = (entering || !flip) ? n : -n;
            const float eta = entering ? ratioIn : 1.f / ratioIn;
            const vec3  bent = Refract(d, facing, eta);
            if (bent == vec3{0.f}) { d = glm::reflect(d, facing); o = p + facing * 1e-4f; }
            else { d = glm::normalize(bent); o = p - facing * 1e-4f; }
            continue;
        }
        if (what >= 0)
            h = HitAt(kRoomB, o + t * d, what, 0);
        return what;
    }
    return -1;
}

// Pass 0 of room.comp for one pixel and frame, on the CPU, up to the fresh reservoir (before temporal reuse): what the
// camera's ray met, the lamp's light there, the bounce and its fresh reservoir, and the stream where it stands then.
struct Pass0A
{
    int what = -1; Hit h{}; vec3 o{0.f}, direct{0.f}; LampPick pick{};
    vec3 w{0.f}; int what2 = -1; Hit h2{}; vec3 L{0.f}; TwoSamples two{};
    Reservoir fresh{}; uint32_t rng = 0u;
};
static Pass0A RoomPass0(int x, int y, uint32_t frame, uint32_t candidates = 8u, uint32_t seed = 150u)
{
    Pass0A r;
    r.rng = Stream(x, y, frame, 0u, seed);
    const vec3 d = CameraRay(x, y);
    float t; int primitive;
    r.what = Trace(kRoomA, kEye, d, 100.f, t, primitive);
    if (r.what < 0 || r.what == kRoomA.lamp)
        return r;
    r.h = HitAt(kRoomA, kEye + t * d, r.what, primitive);
    r.o = OffsetRayOrigin(r.h.p, r.h.n);
    r.direct = Direct(kRoomA, r.h, r.o, r.rng, candidates, &r.pick);
    r.fresh = Empty();
    r.fresh.count = 1u;
    r.w = CosineDirection(r.h.n, r.rng);
    float t2; int primitive2;
    r.what2 = Trace(kRoomA, r.o, r.w, 10.f, t2, primitive2);
    if (r.what2 >= 0 && r.what2 != kRoomA.lamp)
    {
        r.h2 = HitAt(kRoomA, r.o + t2 * r.w, r.what2, primitive2);
        r.L = BouncedA(kRoomA, r.h2, OffsetRayOrigin(r.h2.p, r.h2.n), r.rng, &r.two);
        Offer(r.fresh, r.h2.p, r.h2.n, r.L, Luminance(r.L) * kPi, Target(r.h.p, r.h.n, r.h2.p, r.L), 0.f);
    }
    Finalize(r.fresh);
    return r;
}
// What Put stores for a colour: clamped, raised to 1 / 2.2, as three bytes; and the brightness a check reads from them.
static glm::ivec3 Stored8(vec3 c, float times = 1.f)
{
    const vec3 v = glm::pow(glm::clamp(times * c, 0.f, 1.f), vec3{1.f / 2.2f});
    return {int(Byte(v.x)), int(Byte(v.y)), int(Byte(v.z))};
}
static double Brightness(glm::ivec3 b) { return (b.x + b.y + b.z) / 3.0 / 255.0; }

// check.comp's pass 0 for one pixel and frame, on the CPU: the fresh reservoir (before temporal reuse), and the
// reference's sum of `samples` plain bounces, with how many of them met a side.
struct Pass0B { int what = -1; Hit h{}; vec3 w{0.f}; int what2 = -1; Hit h2{}; vec3 L{0.f}; Reservoir fresh{}; vec3 sum{0.f}; int sides = 0; };
static Pass0B CheckPass0(int x, int y, uint32_t frame, uint32_t samples = 8u)
{
    Pass0B r;
    uint32_t rng = Stream(x, y, frame, 0u);
    r.what = Primary(x, y, r.h);
    if (r.what < 0 || r.what == kRoomB.lamp)
        return r;
    const vec3 o = OffsetRayOrigin(r.h.p, r.h.n);
    r.fresh = Empty();
    r.fresh.count = 1u;
    r.w = CosineDirection(r.h.n, rng);
    float t; int primitive;
    r.what2 = Trace(kRoomB, o, r.w, 10.f, t, primitive);
    if (r.what2 >= 0 && r.what2 != kRoomB.lamp)
    {
        r.h2 = HitAt(kRoomB, o + t * r.w, r.what2, 0);
        r.L = BouncedB(kRoomB, r.h2, OffsetRayOrigin(r.h2.p, r.h2.n), rng);
        Offer(r.fresh, r.h2.p, r.h2.n, r.L, Luminance(r.L) * kPi, Target(r.h.p, r.h.n, r.h2.p, r.L), 0.f, uint32_t(r.what2));
    }
    Finalize(r.fresh);
    if (frame > 0u) { NextFloat(rng); NextFloat(rng); }   // the two combines of temporal reuse draw their u first
    for (uint32_t k = 0u; k < samples; ++k)
    {
        const vec3 wk = CosineDirection(r.h.n, rng);
        const int  wh = Trace(kRoomB, o, wk, 10.f, t, primitive);
        if (wh >= 0 && wh != kRoomB.lamp)
        {
            const Hit hk = HitAt(kRoomB, o + t * wk, wh, 0);
            r.sum += r.h.albedo * BouncedB(kRoomB, hk, OffsetRayOrigin(hk.p, hk.n), rng);
            ++r.sides;
        }
    }
    return r;
}

// ================================================================ Step 8
TRACE(step8)
{
    VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                           // the stand-in until Step 10 draws
    CHECK(grey.float32[0] == 0.1f && grey.float32[1] == 0.1f && grey.float32[2] == 0.1f && grey.float32[3] == 1.f);
    VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    CHECK(whole.baseMipLevel == 0u && whole.levelCount == 1u && whole.baseArrayLayer == 0u && whole.layerCount == 1u);
    uint32_t seed = 150u, candidates = 8u, neighbours = 3u;                    // the three options' defaults
    CHECK(seed == 150u && candidates == 8u && neighbours == 3u);
    long stored = std::lround(0.1f * 255.f);                                   // 26: a check reads the grey as 26 / 255, 0.1020
    CHECK(stored == 26 && Near(stored / 255.0, 0.1020, 0.00005) && Byte(grey.float32[0]) == stored);
}

// ================================================================ Step 9
TRACE(step9)
{
    const Square wall = Squares(kRoomA)[2], light = Squares(kRoomA)[5];                                     //~
    glm::mat4 backWall = Columns({2.f, 0.f, 0.f}, {0.f, 0.f, 1.f}, {0.f, 2.f, 0.f}, {0.f, 1.f, -1.f});   // custom index 2
    CHECK(backWall == Columns(wall.x, wall.n, wall.z, wall.at) && wall.what == 2);
    glm::vec4 corner = backWall * glm::vec4{0.5f, 0.f, 0.5f, 1.f};   // (1, 2, -1): the square's corner, at the room's top right
    CHECK(corner == glm::vec4(1.f, 2.f, -1.f, 1.f));
    glm::vec4 facing = backWall * glm::vec4{0.f, 1.f, 0.f, 0.f};     // (0, 0, 1): the square's y axis, towards the camera
    CHECK(facing == glm::vec4(0.f, 0.f, 1.f, 0.f));
    glm::mat4 lamp = Columns({0.5f, 0.f, 0.f}, {0.f, -1.f, 0.f}, {0.f, 0.f, 0.5f}, {0.f, 1.98f, 0.f});   // custom index 6
    CHECK(lamp == Columns(light.x, light.n, light.z, light.at) && light.what == 6);
    glm::vec4 edge = lamp * glm::vec4{0.5f, 0.f, 0.5f, 1.f};         // (0.25, 1.98, 0.25): 0.5 across, just under the ceiling
    CHECK(edge == glm::vec4(0.25f, 1.98f, 0.25f, 1.f) && lamp * glm::vec4(0.f, 1.f, 0.f, 0.f) == glm::vec4(0.f, -1.f, 0.f, 0.f));
    uint32_t pixels = 256u * 256u;                                   // 65536: one reservoir a pixel of the view
    uint32_t reservoirBytes = 3u * pixels * 48u;                     // 9437184: three parts of 48-byte reservoirs
    CHECK(pixels == 65536u && reservoirBytes == 9437184u);
}
TRACE(byhand_step9)
{
    // the red wall's row: its corner goes to (-1, 2, 1), and it faces (1, 0, 0)
    const Square s = Squares(kRoomA)[3];
    const glm::mat4 red = Columns({0.f, 0.f, 2.f}, {1.f, 0.f, 0.f}, {0.f, 2.f, 0.f}, {-1.f, 1.f, 0.f});
    CHECK(red == Columns(s.x, s.n, s.z, s.at) && s.what == 3);
    CHECK(red * glm::vec4(0.5f, 0.f, 0.5f, 1.f) == glm::vec4(-1.f, 2.f, 1.f, 1.f));
    CHECK(red * glm::vec4(0.f, 1.f, 0.f, 0.f) == glm::vec4(1.f, 0.f, 0.f, 0.f));
    // triangle 9 of the box: face 4, the fifth of +x, -x, +y, -y, +z, -z
    CHECK(9 / 2 == 4 && HitAt(kRoomA, vec3{0.f}, 5, 9).n == vec3(0.f, 0.f, 1.f));
    // one part: 65,536 reservoirs, of the view and not of the picture (196,608 pixels); the surfaces: 3,145,728 bytes
    CHECK(256 * 256 == 65536 && 768 * 256 == 196608 && 65536 * 48 == 3145728);
}

// ================================================================ Step 10
TRACE(step10)
{
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({256u, 256u, 1u}, {8u, 8u, 1u});   // 32 x 32 x 1: the view's groups
    CHECK(groups.x == 32u && groups.y == 32u && groups.z == 1u);
    glm::vec2 ndc = (glm::vec2{150.f, 230.f} + 0.5f) / 256.f * 2.f - 1.f;            // (0.176, 0.801): pixel (150, 230)'s centre
    CHECK(Near(ndc.x, 0.176, 0.0006) && Near(ndc.y, 0.801, 0.0006));
    glm::vec3 d = glm::normalize(glm::vec3{ndc.x * 0.42f, -ndc.y * 0.42f, -1.f});    // (0.070, -0.318, -0.946): right, down, in
    CHECK(Near3(d, 0.070, -0.318, -0.946) && d == CameraRay(150, 230));
    float t = (0.f - 1.f) / d.y;                                                     // 3.14: from the eye, y = 1, down to the floor
    float met; int primitive;                                                        //~
    CHECK(Near(t, 3.14, 0.006) && Trace(kRoomA, kEye, d, 100.f, met, primitive) == 0 && Near(met, t, 0.0001));
    glm::vec3 p = glm::vec3{0.f, 1.f, 3.4f} + t * d;                                 // (0.220, 0, 0.427): in front of the box
    CHECK(Near3(p, 0.220, 0.0, 0.427) && Near3(p, 0.2195, 0.0, 0.4267, 0.0001));
    float shown = std::pow(0.72f, 1.f / 2.2f);                                       // 0.861: the floor's white, as Put writes it
    CHECK(Near(shown, 0.861, 0.0006));
    long stored = std::lround(shown * 255.f);                                        // 220: a check reads it as 220 / 255, 0.8627
    CHECK(stored == 220 && Near(stored / 255.0, 0.8627, 0.00005) && Stored8(vec3{0.72f}) == glm::ivec3(220, 220, 220));
}
TRACE(byhand_step10)
{
    // pixel (92, 163): the box, custom index 5, triangle 8, face 4 (+z), at (-0.402, 0.598, -0.05)
    float t; int primitive;
    const vec3 d = CameraRay(92, 163);
    CHECK(Trace(kRoomA, kEye, d, 100.f, t, primitive) == 5 && primitive == 8 && primitive / 2 == 4);
    CHECK(Near3(kEye + t * d, -0.402, 0.598, -0.05) && Near(-0.35 + 0.3, -0.05, 1e-9));
    CHECK(HitAt(kRoomA, kEye + t * d, 5, primitive).n == vec3(0.f, 0.f, 1.f));
    // a dispatch over the picture, 768 by 256: 96 by 32 groups, three times the work
    const Pipelines::DispatchSize wide = Pipelines::DispatchFor({768u, 256u, 1u}, {8u, 8u, 1u});
    CHECK(wide.x == 96u && wide.y == 32u && wide.x * wide.y == 3u * 32u * 32u);
    // five uints of push constants: 20 bytes
    CHECK(5 * sizeof(uint32_t) == 20);
}

// ================================================================ Step 11
TRACE(step11)
{
    const Pass0A real = RoomPass0(150, 230, 0u);                                                  //~
    uint32_t rng = Stream(150, 230, 0u, 0u);                                                      //~
    const float first = NextFloat(rng), second = NextFloat(rng);                                  //~
    glm::vec3 o{0.2195f, 0.f, 0.4267f}, n{0.f, 1.f, 0.f};                    // Step 10's point on the floor, and its normal
    CHECK(Near3(real.o, o.x, o.y, o.z, 0.0001) && real.h.n == n && real.what == 0);
    float a = 0.0588f, b = 0.8701f;                                          // pixel (150, 230)'s first two numbers, frame 0
    CHECK(Near(first, a, 0.00005) && Near(second, b, 0.00005));
    glm::vec3 y{(2.f * a - 1.f) * 0.25f, 1.98f, (2.f * b - 1.f) * 0.25f};    // (-0.221, 1.98, 0.185): a point on the lamp
    CHECK(Near3(y, -0.221, 1.98, 0.185));
    glm::vec3 toLamp = y - o;
    float d2 = glm::dot(toLamp, toLamp);                                     // 4.17: the point is 2.04 away
    CHECK(Near(d2, 4.17, 0.006) && Near(std::sqrt(d2), 2.04, 0.006));
    float cosHere = glm::dot(n, toLamp) / std::sqrt(d2);                     // 0.969; the lamp faces down: its cosine is the same
    CHECK(Near(cosHere, 0.969, 0.0006) && Near(toLamp.y / std::sqrt(d2), cosHere, 1e-7));
    float target = Luminance(kLe) * cosHere * cosHere / d2;                  // 3.30: Luminance(kLe) is 14.64
    CHECK(Near(target, 3.30, 0.006) && Near(Luminance(kLe), 14.64, 0.006));
    float weight = target * 0.25f;                                           // 0.824: the target over the pdf, 1 / area = 4
    const vec3 realY{(2.f * first - 1.f) * kLampHalf, kLampY, (2.f * second - 1.f) * kLampHalf};  //~
    CHECK(Near(weight, 0.824, 0.0006) && Near(weight, Luminance(kLe) * Geometry(real.o, real.h.n, realY) * kLampArea, 0.0005));
    CHECK(Near(1.0 / kLampArea, 4.0, 1e-9));
}
TRACE(byhand_step11)
{
    // the table's eight rows: the weight, u, the sum, u x the sum, and whether the point is kept
    const double rows[8][4]{{0.824, 0.068, 0.824, 0.056}, {0.764, 0.094, 1.589, 0.149}, {0.794, 0.728, 2.382, 1.735},
                            {0.858, 0.534, 3.240, 1.730}, {0.780, 0.080, 4.020, 0.320}, {0.857, 0.083, 4.877, 0.403},
                            {0.787, 0.190, 5.664, 1.074}, {0.830, 0.238, 6.494, 1.547}};
    const bool kept[8]{true, true, false, false, true, true, false, false};
    const Pass0A real = RoomPass0(150, 230, 0u);
    uint32_t rng = Stream(150, 230, 0u, 0u);
    float sum = 0.f, targetKept = 0.f, lowest = 1e9f, highest = 0.f;
    for (int m = 0; m < 8; ++m)
    {
        const vec3  y = LampPoint(rng);
        const float target = Luminance(kLe) * Geometry(real.o, real.h.n, y), weight = target * kLampArea, u = NextFloat(rng);
        sum += weight;
        CHECK(Near(weight, rows[m][0], 0.0006) && Near(u, rows[m][1], 0.0006) && Near(sum, rows[m][2], 0.0006));
        CHECK(Near(u * sum, rows[m][3], 0.0006) && (u * sum < weight) == kept[m]);
        if (u * sum < weight)
            targetKept = target;
        lowest = std::min(lowest, target);
        highest = std::max(highest, target);
    }
    // the sixth point is the one kept: target 3.428; W = 6.494 / (8 x 3.428) = 0.2368; its Geometry 0.2342
    CHECK(Near(targetKept, 3.428, 0.0006) && Near(sum / (8.f * targetKept), 0.2368, 0.00006) && Near(6.494 / (8 * 3.428), 0.2368, 0.00006));
    CHECK(Near(real.pick.W, 0.2368, 0.00006) && real.pick.count == 8u && Near(targetKept / Luminance(kLe), 0.2342, 0.00006));
    // seen: the light (0.203, 0.184, 0.153), stored as 124 118 108, brightness 0.4575
    CHECK(real.pick.seen && Near3(real.direct, 0.203, 0.184, 0.153) && Stored8(real.direct) == glm::ivec3(124, 118, 108));
    CHECK(Near(Brightness(Stored8(real.direct)), 0.4575, 0.00005));
    // weighed by the target alone, every weight, the sum and W are 4 times as large: 0.8601 here; W without the count, 8 times: white
    CHECK(Near(Brightness(Stored8(real.direct, 4.f)), 0.8601, 0.00005) && Near(Brightness(Stored8(real.direct, 8.f)), 1.0, 1e-9));
    // the eight targets run from 3.06 to 3.43
    CHECK(Near(lowest, 3.06, 0.005) && Near(highest, 3.43, 0.005));
    // a pixel on the ceiling: every target 0, nothing kept, W 0, black
    const Pass0A ceiling = RoomPass0(128, 15, 0u);
    CHECK(ceiling.what == 1 && ceiling.pick.targetPdf == 0.f && ceiling.pick.W == 0.f && ceiling.direct == vec3{0.f});
    CHECK(kLampY - 2.f < 0.f);
    // left of the box, pixel (49, 180), on the red wall: a point is kept, and the shadow ray meets the box
    const Pass0A shadow = RoomPass0(49, 180, 0u);
    CHECK(shadow.what == 3);
    CHECK(shadow.pick.W > 0.f);
    CHECK(!shadow.pick.seen);
    CHECK(shadow.direct == vec3{0.f});
}

// ================================================================ Step 12
TRACE(step12_light)
{
    const Pass0A real = RoomPass0(128, 15, 0u);                                                   //~
    float cosHere = 0.8120f, cosLamp = 0.5832f, d2 = 1.1958f;    // at s towards a lamp point, at the lamp, the distance squared
    CHECK(Near(real.two.cosHere, cosHere, 0.0001) && Near(real.two.cosLamp, cosLamp, 0.0001) && Near(real.two.d2, d2, 0.0001));
    float pdfLamp = d2 / (cosLamp * 0.25f);                      // 8.20 a steradian: 1 / area, 4, as s sees it
    CHECK(Near(pdfLamp, 8.20, 0.006) && Near(real.two.pdfLamp, pdfLamp, 0.002));
    float pdfCosine = cosHere / kPi;                             // 0.258: what a cosine-weighted direction gives that way
    CHECK(Near(pdfCosine, 0.258, 0.0006) && Near(real.two.pdfCosine, pdfCosine, 0.0001));
    float share = pdfLamp / (pdfLamp + pdfCosine);               // 0.969: the lamp point's share
    CHECK(Near(share, 0.969, 0.0006));
    glm::vec3 f = glm::vec3{0.12f, 0.55f, 0.15f} / kPi;          // the green wall's BRDF, albedo / pi
    CHECK(real.what2 == 4 && real.h2.albedo == vec3(0.12f, 0.55f, 0.15f));
    glm::vec3 L = f * kLe * cosHere / pdfLamp * share;           // (0.0587, 0.2436, 0.0550); the direction met no lamp
    CHECK(Near3(L, 0.0587, 0.2436, 0.0550, 0.0001) && Near3(real.two.lamp, L.x, L.y, L.z, 0.0002));
    CHECK(!real.two.metLamp && real.two.direction == vec3{0.f} && real.L == real.two.lamp);
}
TRACE(step12)
{
    const Pass0A real = RoomPass0(128, 15, 0u);                                                   //~
    glm::vec3 p{0.0044f, 2.f, 0.6910f}, n{0.f, -1.f, 0.f};       // pixel (128, 15)'s point on the ceiling, facing down
    CHECK(real.what == 1 && Near3(real.h.p, p.x, p.y, p.z, 0.0001) && real.h.n == n);
    glm::vec3 s{1.f, 1.3423f, 0.2341f};                          // where its bounce landed, on the green wall
    CHECK(real.what2 == 4 && Near3(real.h2.p, s.x, s.y, s.z, 0.0001) && real.h2.n == vec3(-1.f, 0.f, 0.f));
    glm::vec3 L{0.0587f, 0.2436f, 0.0550f};                      // the light leaving s towards p
    CHECK(Near3(real.L, L.x, L.y, L.z, 0.0002));
    float cosP = glm::dot(n, glm::normalize(s - p));             // 0.515
    CHECK(Near(cosP, 0.515, 0.0006));
    float target = Luminance(L) * cosP;                          // 0.0982: p_hat
    CHECK(Near(target, 0.0982, 0.0001) && Near(real.fresh.targetPdf, target, 0.0001));
    float weight = Luminance(L) * kPi;                           // 0.599: p_hat over the pdf, cosP / pi
    CHECK(Near(weight, 0.599, 0.0006) && Near(real.fresh.weightSum, weight, 0.0006) && Near(target / (cosP / kPi), weight, 1e-5));
    float W = weight / (1.f * target);                           // 6.10: the sum over count x target kept, pi / cosP
    CHECK(Near(W, 6.10, 0.006) && Near(real.fresh.W, W, 0.002) && Near(W, kPi / cosP, 1e-4) && real.fresh.count == 1u);
    glm::vec3 light = glm::vec3{0.72f} / kPi * L * cosP * W;     // (0.042, 0.175, 0.040): albedo x L, whatever cosP was
    CHECK(Near3(light, 0.042, 0.175, 0.040) && Near3(light, 0.72 * L.x, 0.72 * L.y, 0.72 * L.z, 1e-6));
    CHECK(Near3(Shade(real.h, real.fresh), light.x, light.y, light.z, 0.0003));
    CHECK(Stored8(real.direct + Shade(real.h, real.fresh)) == glm::ivec3(61, 116, 59));   // the middle panel's pixel in frame 0
}
TRACE(byhand_question_step12)
{
    // a grey light of 0.1: weight 0.314
    CHECK(Near(Luminance(vec3{0.1f}) * kPi, 0.314, 0.0005) && Near(0.2126 + 0.7152 + 0.0722, 1.0, 1e-9));
    // a bounce at 60 degrees: W = pi / 0.5 = 6.283
    CHECK(Near(kPi / std::cos(glm::radians(60.f)), 6.283, 0.0005));
    // a bounce through the open front: count 1, W 0 (pixel (118, 14)'s in frame 0 is one)
    Reservoir missed = Empty();
    missed.count = 1u;
    Finalize(missed);
    const Pass0A real = RoomPass0(118, 14, 0u);
    CHECK(missed.count == 1u && missed.W == 0.f && real.fresh.count == 1u && real.fresh.W == 0.f && real.fresh.weightSum == 0.f);
    // a white wall, a kept light of 0.2 grey: Shade gives 0.72 x 0.2 = 0.144, whatever the cosine
    for (float cosine : {0.3f, 0.9f})
    {
        Hit h{vec3{0.f}, vec3{0.f, 1.f, 0.f}, vec3{0.72f}, 0};
        Reservoir r = Empty();
        r.count = 1u;
        const vec3 s = glm::normalize(vec3{std::sqrt(1.f - cosine * cosine), cosine, 0.f}) * 2.f;
        Offer(r, s, vec3{0.f, -1.f, 0.f}, vec3{0.2f}, Luminance(vec3{0.2f}) * kPi, Target(h.p, h.n, s, vec3{0.2f}), 0.f);
        Finalize(r);
        CHECK(Near3(Shade(h, r), 0.144, 0.144, 0.144, 0.0001));
    }
    // pdfs of 0.2 and 0.3: the lamp point's share 0.4
    CHECK(Near(0.2 / (0.2 + 0.3), 0.4, 1e-9));
}
TRACE(byhand_step12)
{
    const Pass0A real = RoomPass0(128, 15, 0u);
    const float pdfLamp = real.two.pdfLamp, pdfCosine = real.two.pdfCosine;
    // an offer that adds 1 to the count: count 2 for one hit, W halved, 3.05 here
    CHECK(Near(real.fresh.weightSum / (2.f * real.fresh.targetPdf), 3.05, 0.006));
    // weighed by the target alone: W = target / (1 x target) = 1 where pi / cos, 6.10 here, belongs
    CHECK(Near(real.fresh.targetPdf / (1.f * real.fresh.targetPdf), 1.0, 1e-9) && Near(real.fresh.W, 6.10, 0.006));
    // the lamp's pdf as 1 / area, 4, where 8.20 belongs here: the sample about twice too large
    const float wrong = 1.f / 4.f * (4.f / (4.f + pdfCosine)), right = 1.f / pdfLamp * (pdfLamp / (pdfLamp + pdfCosine));
    CHECK(Near(wrong / right, 2.0, 0.05) && Near(pdfLamp, 8.20, 0.006));
    // the shares swapped: the lamp point's sample gets 0.031 where 0.969 belongs
    CHECK(Near(pdfCosine / (pdfLamp + pdfCosine), 0.031, 0.0006) && Near(pdfLamp / (pdfLamp + pdfCosine), 0.969, 0.0006));
    // a count that is never summed stays 0: W 0
    Reservoir merged = Empty();
    Offer(merged, real.fresh.point, real.fresh.normal, real.fresh.radiance, real.fresh.targetPdf * real.fresh.W, real.fresh.targetPdf, 0.5f);
    Finalize(merged);
    CHECK(merged.count == 0u && merged.W == 0.f && merged.weightSum > 0.f);
    // combined into an empty reservoir and finalised, a reservoir keeps its W
    merged = Empty();
    Combine(merged, Stored(real.fresh), real.fresh.targetPdf, 1.f, 0.5f);
    Finalize(merged);
    CHECK(merged.count == 1u && Near(merged.W, real.fresh.W, 1e-5));
    // a visibility ray to the point's full distance meets the wall the point lies on
    const vec3 from = OffsetRayOrigin(real.h.p, real.h.n), to = real.fresh.point - from;
    float t; int primitive;
    CHECK(Visible(kRoomA, from, real.fresh.point) && Trace(kRoomA, from, glm::normalize(to), glm::length(to) * 1.0001f, t, primitive) == 4);
}

// ================================================================ Step 13
TRACE(step13)
{
    const Pass0A frame0 = RoomPass0(128, 15, 0u), frame1 = RoomPass0(128, 15, 1u);                //~
    const Reservoir fresh = frame1.fresh;               // this frame's bounce, finalised                //~
    const StoredReservoir old = Stored(frame0.fresh);   // what frame 0 stored for frame 1: Step 12's   //~
    uint32_t rng = frame1.rng;                                                                    //~
    const float u1 = NextFloat(rng), u2 = NextFloat(rng);                                         //~
    CHECK(Near(fresh.targetPdf, 0.0505, 0.0001) && Near(fresh.W, 4.19, 0.006) && fresh.count == 1u && frame1.what2 == 4);
    CHECK(Near(Target(frame1.h.p, frame1.h.n, old.point, old.radiance), 0.0982, 0.0001) && Near(old.W, 6.10, 0.006) && old.count == 1u);
    CHECK(Near(u1, 0.247, 0.0006) && Near(u2, 0.281, 0.0006));
    Reservoir combined = Empty();
    Combine(combined, Stored(fresh), 0.0505f, 1.f, 0.247f);   // this frame's bounce first: 0.0505 x 4.19 x 1 = 0.211, kept
    CHECK(Near(combined.weightSum, 0.211, 0.0006) && Near(0.0505 * 4.19 * 1, 0.211, 0.0006) && combined.point == fresh.point && combined.count == 1u);
    Combine(combined, old, 0.0982f, 1.f, 0.281f);             // then last frame's: 0.0982 x 6.10 x 1 = 0.599; 0.281 x 0.811 < 0.599, kept
    CHECK(Near(combined.weightSum - 0.211, 0.599, 0.001) && Near(0.0982 * 6.10 * 1, 0.599, 0.0006) && 0.281 * 0.811 < 0.599);
    CHECK(combined.point == old.point && combined.point != fresh.point);
    Finalize(combined);                                       // the sum 0.811, the count 2: W = 0.811 / (2 x 0.0982) = 4.13
    CHECK(Near(combined.weightSum, 0.811, 0.0006) && combined.count == 2u && Near(combined.W, 4.13, 0.006) && Near(0.811 / (2 * 0.0982), 4.13, 0.006));
    combined.count = std::min(combined.count, 20u);           // 2: the cap does not bind yet
    CHECK(combined.count == 2u && Near(combined.W, 4.13, 0.006));
}
TRACE(byhand_question_step13)
{
    // frame 7 writes part 2 and reads last frame's from part 1
    CHECK(1u + 7u % 2u == 2u && 1u + (7u + 1u) % 2u == 1u && 1u + 6u % 2u == 1u);
    // this step's app: the stored count grows by 1 a frame, 16 after frame 15, so the cap of 20 never binds in 16 frames
    uint32_t count = 0u;
    for (uint32_t frame = 0u; frame < 16u; ++frame)
        count = std::min(count + 1u, 20u);
    CHECK(count == 16u);
    // a sum of 0.9, a count of 3, a target kept of 0.15: W = 2
    Reservoir r = Empty();
    r.weightSum = 0.9f; r.count = 3u; r.targetPdf = 0.15f;
    Finalize(r);
    CHECK(Near(r.W, 2.0, 1e-5));
}
TRACE(byhand_step13)
{
    // a W of 0 last frame: its weight is 0 and its count is still added
    Reservoir merged = Empty();
    StoredReservoir old;
    old.count = 7u;
    Combine(merged, old, 0.f, 1.f, 0.5f);
    CHECK(merged.weightSum == 0.f && merged.count == 7u);
    // the count cut before Finalize: W divides by 20 where 84 belongs, 4.2 times too large
    CHECK(Near(84.0 / 20.0, 4.2, 1e-9));
}

// ================================================================ Step 14
TRACE(step14)
{
    const Pass0A own = RoomPass0(128, 15, 0u);                                                    //~
    uint32_t rng = Stream(128, 15, 0u, 1u);                                                       //~
    for (int skipped = 0; skipped < 7; ++skipped) NextFloat(rng);   // the pixel's own u, then two neighbours' three   //~
    const float ua = NextFloat(rng), ub = NextFloat(rng);                                         //~
    const ivec2 q{128 + int(ua * 21.f) - 10, 15 + int(ub * 21.f) - 10};                           //~
    const Pass0A other = RoomPass0(q.x, q.y, 0u);                                                 //~
    CHECK(q == ivec2(125, 11) && other.what == 1 && other.what2 == 3 && other.fresh.count == 1u);
    glm::vec3 here{0.0044f, 2.f, 0.6910f}, there{-0.0215f, 2.f, 0.7840f};   // pixel (128, 15)'s point, and neighbour (125, 11)'s
    CHECK(Near3(own.h.p, here.x, here.y, here.z, 0.0001) && Near3(other.h.p, there.x, there.y, there.z, 0.0001));
    glm::vec3 s{-1.f, 1.5127f, 0.5254f}, ns{1.f, 0.f, 0.f};                 // the neighbour's sample point, on the red wall
    CHECK(Near3(other.fresh.point, s.x, s.y, s.z, 0.0001) && other.fresh.normal == ns);
    glm::vec3 a = here - s, b = there - s;
    float cosHere = std::abs(glm::dot(ns, a)) / glm::length(a);             // 0.890: the point seen from here, 1.129 away
    CHECK(Near(cosHere, 0.890, 0.0006) && Near(glm::length(a), 1.129, 0.0006));
    float cosThere = std::abs(glm::dot(ns, b)) / glm::length(b);            // 0.871: seen from there, 1.123 away
    CHECK(Near(cosThere, 0.871, 0.0006) && Near(glm::length(b), 1.123, 0.0006));
    float J = cosHere / cosThere * glm::dot(b, b) / glm::dot(a, a);         // 1.012: 1.022 x 0.991
    CHECK(Near(J, 1.012, 0.0006) && Near(cosHere / cosThere, 1.022, 0.0006) && Near(glm::dot(b, b) / glm::dot(a, a), 0.991, 0.0006));
    CHECK(Near(Jacobian(own.h.p, other.h.p, other.fresh.point, other.fresh.normal), J, 0.0005) && Near(Jacobian(here, there, s, ns), J, 1e-6));
    float weight = 0.0253f * 7.24f * 1.f * J;                               // 0.185: the target here x its W x its count x J
    CHECK(Near(weight, 0.185, 0.0006) && Near(Target(own.h.p, own.h.n, other.fresh.point, other.fresh.radiance), 0.0253, 0.0001));
    CHECK(Near(other.fresh.W, 7.24, 0.006));
}
TRACE(byhand_question_step14)
{
    // a number of 0.99: 10 pixels to the right
    CHECK(int(0.99f * 21.f) - 10 == 10 && int(0.f * 21.f) - 10 == -10 && int(0.5f * 21.f) - 10 == 0);
    // near a wall: here (0, 2, -0.8), there (0, 2, -0.5), s (0, 1.7, -1) facing +z: J 1.692; swapped 0.591; the same point 1
    const vec3 here{0.f, 2.f, -0.8f}, there{0.f, 2.f, -0.5f}, s{0.f, 1.7f, -1.f}, ns{0.f, 0.f, 1.f};
    CHECK(Near(Jacobian(here, there, s, ns), 1.692, 0.0005) && Near(Jacobian(there, here, s, ns), 0.591, 0.0005));
    CHECK(Near(Jacobian(here, here, s, ns), 1.0, 1e-6));
    CHECK(Near(glm::dot(here - s, here - s), 0.13, 1e-5) && Near(glm::dot(there - s, there - s), 0.34, 1e-5));
    CHECK(Near(0.2 / std::sqrt(0.13), 0.555, 0.0005) && Near(0.5 / std::sqrt(0.34), 0.857, 0.0006) && Near(0.555 / 0.857 * 0.34 / 0.13, 1.692, 0.003));
    // a pixel on the floor, a neighbour on the box's top: the normals agree, and the point is 1.2 off the plane
    const vec3 floorPoint{-0.2f, 0.f, 0.1f}, boxTop{-0.3f, 1.2f, -0.2f}, up{0.f, 1.f, 0.f};
    CHECK(glm::dot(up, up) >= 0.9f && Near(std::abs(glm::dot(up, boxTop - floorPoint)), 1.2, 1e-6) && 1.2 > 0.05);
    CHECK(Near(0.6 + 0.6, 1.2, 1e-9));   // the box: its centre at 0.6, half its height 0.6
    // every neighbour taken: 4 after frame 0, 20 after frame 1, and in frame 2 (20 + 1) x 4 = 84 before the cut
    CHECK((1 + 3) == 4 && (4 + 1) * 4 == 20 && (20 + 1) * 4 == 84);
    // with no cap: 4, 20, 84, 340, ... 5,726,623,060 after the 16th frame, more than a uint holds
    unsigned long long count = 0ull;
    for (int frame = 0; frame < 16; ++frame)
    {
        count = (count + 1ull) * 4ull;
        CHECK(frame != 3 || count == 340ull);
    }
    CHECK(count == 5726623060ull && count > 4294967295ull);
}
TRACE(byhand_step14)
{
    // pixel (128, 15), frame 0, pass 1 of the finished app: its own reservoir, then (118, 14), (118, 7) and (125, 11)
    const Pass0A own = RoomPass0(128, 15, 0u);
    uint32_t rng = Stream(128, 15, 0u, 1u);
    Reservoir merged = Empty();
    const StoredReservoir mine = Stored(own.fresh);
    Combine(merged, mine, Target(own.h.p, own.h.n, mine.point, mine.radiance), 1.f, NextFloat(rng));
    CHECK(Near(merged.weightSum, 0.599, 0.0006) && merged.count == 1u);
    const ivec2 expected[3]{{118, 14}, {118, 7}, {125, 11}};
    for (int k = 0; k < 3; ++k)
    {
        const float ua = NextFloat(rng), ub = NextFloat(rng), u = NextFloat(rng);
        const ivec2 q{128 + int(ua * 21.f) - 10, 15 + int(ub * 21.f) - 10};
        CHECK(q == expected[k]);
        const Pass0A there = RoomPass0(q.x, q.y, 0u);
        CHECK(there.what == 1 && glm::dot(there.h.n, own.h.n) >= 0.9f && std::abs(glm::dot(own.h.n, there.h.p - own.h.p)) <= 0.05f);
        const StoredReservoir other = Stored(there.fresh);
        float target = 0.f, jacobian = 1.f;
        if (other.W > 0.f)
        {
            target = Target(own.h.p, own.h.n, other.point, other.radiance);
            jacobian = Jacobian(own.h.p, there.h.p, other.point, other.normal);
        }
        CHECK((other.W > 0.f) == (k == 2) && other.count == 1u);   // the first two neighbours' bounces brought nothing
        Combine(merged, other, target, jacobian, u);
    }
    Finalize(merged);
    // two neighbours of W 0 add their counts and no weight: count 4, sum 0.599 + 0.185 = 0.784, W = 0.784 / (4 x 0.0253) = 7.76
    CHECK(merged.count == 4u && Near(merged.weightSum, 0.784, 0.0006) && Near(merged.W, 7.76, 0.006) && Near(0.784 / (4 * 0.0253), 7.75, 0.006));
    CHECK(Near(merged.targetPdf, 0.0253, 0.0001) && Visible(kRoomA, OffsetRayOrigin(own.h.p, own.h.n), merged.point));
}

// ================================================================ Step 16
TRACE(step16)
{
    uint32_t pixels = 256u * 256u;                                                        // 65536
    uint32_t headerBytes = 3u * pixels * uint32_t(sizeof(PathTracing::GpuReservoir));     // 3145728: three parts of 16-byte headers
    CHECK(headerBytes == 3145728u && sizeof(PathTracing::GpuReservoir) == 16);
    uint32_t pointBytes = 3u * pixels * 48u;                                              // 9437184: the sample points beside them
    CHECK(pointBytes == 9437184u && pixels == 65536u);
    uint32_t pushBytes = 6u * 4u + 5u * 4u;                                               // 44: six uints, then problems[5]
    CHECK(pushBytes == 44u);
    bool wholeGroups = 256u % 8u == 0u;                                                   // true: every 8 by 8 group is whole
    CHECK(wholeGroups && 250u % 8u != 0u);
    float flat = std::min(3.f * 0.72f, 1.f);                                              // 1: Put would show the white walls white
    CHECK(flat == 1.f && Stored8(vec3{0.72f}, 3.f) == glm::ivec3(255, 255, 255));
    long grey = std::lround(0.5f * 255.f);                                                // 128: the right panel, read as 0.5020
    CHECK(grey == 128 && Near(grey / 255.0, 0.5020, 0.00005));
}
TRACE(byhand_step16)
{
    // Put's times 3 cuts the white walls, and the red and green walls' brightest channel, to 1
    CHECK(3.0 * 0.72 > 1.0 && 3.0 * 0.70 > 1.0 && 3.0 * 0.55 > 1.0);
    // a target of 750 by 250: three times the height, and 250 is not a multiple of 8
    CHECK(750 == 3 * 250 && 250 % 8 != 0);
    // the right panel's grey, 128, is inside 0.486 to 0.516
    CHECK(128 / 255.0 > 0.486 && 128 / 255.0 < 0.516);
    // the surfaces and the sums: 32 bytes a pixel each
    CHECK(65536 * 32 == 2097152);
}

// ================================================================ Step 17
TRACE(step17)
{
    Hit met{};                                                                                    //~
    int crossings = 0;                                                                            //~
    glm::vec3 o{0.f, 1.f, 3.4f}, d{0.1929f, -0.1355f, -0.9718f};           // the camera's ray through pixel (188, 170)
    CHECK(Near3(CameraRay(188, 170), d.x, d.y, d.z, 0.0001));
    float tb = Ball(o, d);                                                 // 2.858: the nearer root; the back wall is 4.53 away
    CHECK(Near(tb, 2.858, 0.002) && Near(4.4 / 0.9718, 4.53, 0.006));
    glm::vec3 p = o + tb * d;                                              // (0.551, 0.613, 0.622)
    CHECK(Near3(p, 0.551, 0.613, 0.622, 0.002));
    glm::vec3 n = (p - glm::vec3{0.3f, 0.52f, 0.2f}) / 0.5f;               // (0.503, 0.185, 0.844): the sphere's normal there
    CHECK(Near3(n, 0.503, 0.185, 0.844, 0.004) && Near(glm::length(n), 1.0, 0.001));
    bool entering = glm::dot(d, n) < 0.f;                                  // true: against the normal, 41.5 degrees from it
    CHECK(entering && Near(glm::degrees(std::acos(-glm::dot(d, n))), 41.5, 0.3));
    glm::vec3 inside = glm::normalize(glm::refract(d, n, 1.f / 1.5f));     // (-0.072, -0.164, -0.984): 26.2 degrees from it
    CHECK(Near3(inside, -0.072, -0.164, -0.984, 0.002) && Near(glm::degrees(std::acos(-glm::dot(inside, n))), 26.2, 0.2));
    CHECK(Near3(Refract(d, n, 1.f / 1.5f), glm::refract(d, n, 1.f / 1.5f).x, glm::refract(d, n, 1.f / 1.5f).y, glm::refract(d, n, 1.f / 1.5f).z, 1e-6));
    o = p - n * 1e-4f;                                                     // a hair inside: the side the ray goes to
    float across = Ball(o, inside);                                        // 0.897: the first root is behind now, so the second
    CHECK(Near(across, 0.897, 0.002));
    glm::vec3 p2 = o + across * inside;                                    // (0.487, 0.465, -0.260)
    CHECK(Near3(p2, 0.487, 0.465, -0.260, 0.002));
    glm::vec3 n2 = (p2 - glm::vec3{0.3f, 0.52f, 0.2f}) / 0.5f;             // (0.375, -0.109, -0.921): along the ray, so it leaves
    CHECK(Near3(n2, 0.375, -0.109, -0.921, 0.004) && glm::dot(inside, n2) > 0.f);
    glm::vec3 outside = glm::normalize(glm::refract(inside, -n2, 1.5f));   // (-0.331, -0.181, -0.926): normal turned, ratio turned
    CHECK(Near3(outside, -0.331, -0.181, -0.926, 0.003) && Near(glm::degrees(std::acos(glm::dot(outside, n2))), 41.5, 0.3));
    CHECK(Primary(188, 170, met, &crossings) == 2 && crossings == 2 && Near3(met.p, 0.223, 0.321, -1.0, 0.002));
}
TRACE(byhand_step17)
{
    Hit h{};
    int crossings = 0;
    // the ratio upside down: the green wall, at (1, 0.653, 0.593)
    CHECK(Primary(188, 170, h, &crossings, kEta) == 4 && Near3(h.p, 1.0, 0.653, 0.593, 0.001));
    // the normal not turned on the way out: 8 crossings, and nothing met
    CHECK(Primary(188, 170, h, &crossings, 1.f / kEta, false) == -1 && crossings == 8);
    // not bent: the back wall behind the ball, at (0.873, 0.386, -1)
    CHECK(Primary(188, 170, h, &crossings, 1.f / kEta, true, false) == 2 && Near3(h.p, 0.873, 0.386, -1.0, 0.001));
    // the critical angle: 41.8 degrees; this ray is 26.2 from the normal at both crossings inside
    CHECK(Near(glm::degrees(std::asin(1.f / 1.5f)), 41.8, 0.05) && 26.2 < 41.8);
    // from inside, a ray at 45 degrees cannot leave: refract gives the zero vector
    const vec3 steep = glm::normalize(vec3{1.f, -1.f, 0.f});
    CHECK(glm::refract(steep, vec3{0.f, 1.f, 0.f}, 1.5f) == vec3{0.f} && Refract(steep, vec3{0.f, 1.f, 0.f}, 1.5f) == vec3{0.f});
    // the roots: from outside the first, from a hair inside the second
    CHECK(Near(Ball(vec3{0.3f, 0.52f, 3.f}, vec3{0.f, 0.f, -1.f}), 2.3, 1e-5) && Near(Ball(vec3{0.3f, 0.52f, 0.6999f}, vec3{0.f, 0.f, -1.f}), 0.9999, 1e-5));
    CHECK(Ball(vec3{0.3f, 2.f, 3.f}, vec3{0.f, 0.f, -1.f}) == -1.f);
}

// ================================================================ Step 18
TRACE(step18)
{
    const Pass0B real = CheckPass0(60, 100, 0u);                                                  //~
    glm::vec3 p{-0.9745f, 1.3970f, -1.f}, n{0.f, 0.f, 1.f};              // pixel (60, 100)'s point, on the back wall
    CHECK(real.what == 2 && Near3(real.h.p, p.x, p.y, p.z, 0.0001) && real.h.n == n);
    glm::vec3 s{1.f, 1.0430f, 0.6361f};                                  // its bounce landed on the green wall: side 4
    CHECK(real.what2 == 4 && Near3(real.h2.p, s.x, s.y, s.z, 0.0001) && real.fresh.surface == 4u);
    glm::vec3 L{0.0387f, 0.1606f, 0.0362f};                              // the light leaving s: one lamp point, one shadow ray
    CHECK(Near3(real.L, L.x, L.y, L.z, 0.0001));
    float target = Luminance(L) * glm::dot(n, glm::normalize(s - p));    // 0.0794
    CHECK(Near(target, 0.0794, 0.0001) && Near(real.fresh.targetPdf, target, 0.0001));
    float weightSum = Luminance(L) * kPi;                                // 0.395
    CHECK(Near(weightSum, 0.395, 0.0006) && Near(real.fresh.weightSum, weightSum, 0.0003));
    PathTracing::GpuReservoir header{4u, weightSum, 1u, weightSum / (1.f * target)};   // the side, the sum, the count, W: 4.97
    CHECK(header.sample == 4u && header.count == 1u && Near(header.contributionWeight, 4.97, 0.006) && Near(real.fresh.W, 4.97, 0.006));
    uint32_t index = 100u * 256u + 60u;                                  // 25660: the same place in the headers and the sample points
    CHECK(index == 25660u);
}
TRACE(byhand_step18)
{
    // the side stored one too high: the green wall becomes 5, which is not a side
    const std::array<PathTracing::GpuReservoir, 1> high{{{4u + 1u, 0.395f, 1u, 4.97f}}}, right{{{4u, 0.395f, 1u, 4.97f}}};
    CHECK(PathTracing::ValidateReservoirs(high, 5u, 20u).lightOutOfRange == 1u && PathTracing::ValidateReservoirs(right, 5u, 20u).Healthy());
    // W without its guard: a sum of 0 over a target of 0 is NaN, which tile 0's rule counts
    volatile float nothing = 0.f;
    const float unguarded = nothing / (1.f * nothing);
    const std::array<PathTracing::GpuReservoir, 1> nan{{{0u, 0.f, 1u, unguarded}}};
    CHECK(std::isnan(unguarded) && PathTracing::ValidateReservoirs(nan, 5u, 20u).notFinite == 1u);
    // a count never cut: 84 in frame 2, above the cap
    const std::array<PathTracing::GpuReservoir, 1> grown{{{2u, 1.f, 84u, 0.5f}}};
    CHECK(PathTracing::ValidateReservoirs(grown, 5u, 20u).countOverCap == 1u);
    // one lamp point: albedo / pi x Le x cos x cos' / d^2 x area is the sample over its pdf, 1 / area
    CHECK(Near(1.0 / kLampArea, 4.0, 1e-9));
}

// ================================================================ Step 19
TRACE(step19)
{
    const Pass0B real = CheckPass0(60, 100, 0u);                                                  //~
    vec3 total{0.f};                                                                              //~
    for (uint32_t frame = 0u; frame < 32u; ++frame) total += CheckPass0(60, 100, frame).sum;      //~
    glm::vec3 sum{0.2973f, 0.1245f, 0.0989f};                    // pixel (60, 100), frame 0: 8 bounces, each albedo x L; 6 met a side
    CHECK(Near3(real.sum, sum.x, sum.y, sum.z, 0.0001) && real.sides == 6);
    glm::vec3 mean0 = sum / 8.f;                                 // (0.0372, 0.0156, 0.0124): the two that met nothing count too
    CHECK(Near3(mean0, 0.0372, 0.0156, 0.0124, 0.0001));
    glm::vec3 mean31{0.0475f, 0.0239f, 0.0144f};                 // after 32 frames: the running sum over its 256 bounces
    CHECK(Near3(total / 256.f, mean31.x, mean31.y, mean31.z, 0.0001) && 8 * 32 == 256);
    glm::vec3 shown = glm::pow(glm::clamp(3.f * mean31, 0.f, 1.f), glm::vec3{1.f / 2.2f});   // Put: times 3, clamped, the power
    long red = std::lround(shown.r * 255.f);                     // 105: the capture's pixel (316, 100) is 105 77 61
    CHECK(red == 105 && Stored8(total / 256.f, 3.f) == glm::ivec3(105, 77, 61) && 256 + 60 == 316);
    float grey = 0.5f + 4.f * 3.f * 0.002f;                      // 0.524: a block whose ReSTIR mean is 0.002 above the reference's
    CHECK(Near(grey, 0.524, 1e-6));
}
TRACE(byhand_question_step19)
{
    // 8 bounces a frame for 32 frames: 256
    CHECK(8 * 32 == 256);
    // a white wall, a bounce that brings 0.05: 0.036
    CHECK(Near(0.72 * 0.05, 0.036, 1e-9));
    // ReSTIR's mean 0.002 below the reference's: 0.476
    CHECK(Near(0.5 + 4.0 * 3.0 * -0.002, 0.476, 1e-9));
    // the check's upper end, 0.516: a bias of 0.00133
    CHECK(Near((0.516 - 0.5) / (4.0 * 3.0), 0.00133, 0.000005) && Near((0.5 - 0.486) / 12.0, 0.00117, 0.000005));
}
TRACE(byhand_step19)
{
    // without the albedo, the reference on a white wall is 1 / 0.72 = 1.39 times too bright
    CHECK(Near(1.0 / 0.72, 1.39, 0.005));
    // one frame's 8 bounces against 256: the noise falls by the square root of 32, 5.7
    CHECK(Near(std::sqrt(256.0 / 8.0), 5.7, 0.05));
    // 64 invocations a group, one entry each in the shared arrays
    CHECK(8 * 8 == 64);
}

// ================================================================ Step 20
TRACE(step20)
{
    std::array<PathTracing::GpuReservoir, 4> headers{{{2u, 1.5f, 20u, 0.4f},    // healthy: the back wall, a count at the cap
                                                      {5u, 1.f, 3u, 0.2f},      // a side of 5 with a W above 0: not a side
                                                      {0u, 0.f, 21u, 0.f},      // a count above the cap
                                                      {1u, 0.f, 1u, 0.f}}};     // healthy: a bounce that brought nothing
    PathTracing::ReservoirHealth health = PathTracing::ValidateReservoirs(headers, 5u, 20u);   // 2 bad of 4: rules 2 and 3
    CHECK(health.checked == 4u && health.bad == 2u && !health.Healthy() && health.firstBad == 1u);
    CHECK(health.notFinite == 0u && health.negative == 0u && health.lightOutOfRange == 1u && health.countOverCap == 1u && health.weightWithoutCount == 0u);
    uint32_t part = 1u + (31u - 1u) % 2u;                        // 1: frame 31 checks the part that frame 30 wrote
    CHECK(part == 1u && 1u + 30u % 2u == part);
    int tile = (596 - 512 - 8) / 32;                             // 2: the check's pixel (596, 236) lies in rule 2's tile
    CHECK(tile == 2 && (596 - 512 - 8) % 32 < 24 && 236 - 224 < 24 && (532 - 512 - 8) / 32 == 0 && (628 - 512 - 8) / 32 == 3);
}
TRACE(byhand_step20)
{
    // part 0 holds pass 0's reservoirs: a capped history, 20, and the fresh bounce, 21, above the cap
    const std::array<PathTracing::GpuReservoir, 1> pass0{{{2u, 1.f, 20u + 1u, 0.5f}}};
    CHECK(PathTracing::ValidateReservoirs(pass0, 5u, 20u).countOverCap == 1u);
    // the part this frame will write: frame 31 writes part 2, which holds frame 29's results
    CHECK(1u + 31u % 2u == 2u && 1u + 29u % 2u == 2u);
    // 4 sides given: a point on the green wall, side 4, is not below 4
    const std::array<PathTracing::GpuReservoir, 1> green{{{4u, 1.f, 1u, 0.5f}}};
    CHECK(PathTracing::ValidateReservoirs(green, 4u, 20u).lightOutOfRange == 1u && PathTracing::ValidateReservoirs(green, 5u, 20u).Healthy());
    // a cap of 19: a stored count of 20 is above it
    const std::array<PathTracing::GpuReservoir, 1> full{{{0u, 1.f, 20u, 0.5f}}};
    CHECK(PathTracing::ValidateReservoirs(full, 5u, 19u).countOverCap == 1u && PathTracing::ValidateReservoirs(full, 5u, 20u).Healthy());
    // the tiles' colours as bytes: green 26 191 64, red 230 31 26, grey 102
    CHECK(Byte(0.1f) == 26 && Byte(0.75f) == 191 && Byte(0.25f) == 64 && Byte(0.9f) == 230 && Byte(0.12f) == 31 && Byte(0.4f) == 102);
    // the log names the frame whose results were checked: the 32nd frame, index 31, checks frame 30's
    CHECK(31 - 1 == 30 && 256 * 256 == 65536);
}
