// Lesson 125's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 125 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Common::Colour,
// RayTracing::MakeInstance) and work the apps' and the shaders' arithmetic as the READMEs and the answer give it
// (Apps/125a and 125b, answer/a and answer/b). What the apps do with each mistake is measured by
// renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the @question numbers and the By-hand
// answers. The point and the ray of Step 11 were chosen with a numpy search for a paving point whose shadow ray crosses
// a hole of the near trellis and a bar of the far one.
#include <Common/Colour.hpp>
#include <RayTracing/AccelerationInputs.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 v, float x, float y, float z, float tol)
{
    return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol);
}

// The apps' public structs, as Steps 10 and 15 ask for them (the answer's headers).
struct Courtyard
{
    struct Draw
    {
        glm::mat4 model;
        glm::vec4 colour;
        uint32_t  kind;
    };
};
struct Atrium
{
    struct Camera
    {
        glm::mat4 viewProjection;
        glm::vec4 eye;
    };
    struct Draw
    {
        glm::mat4 model;
        glm::vec4 colour;
    };
};

// The READMEs' constants.
const glm::vec3 kLight{-1.4f, 2.8f, -0.9f};   // App A's lamp
const glm::vec3 kEye{0.f, 1.5f, 5.2f};        // App B's eye

// App A's README: a row's model matrix, read from the right: scale, stand about x, turn about y, move.
static glm::mat4 PlaceRow(glm::vec3 at, glm::vec3 size, float stand, float turn)
{
    return glm::translate(glm::mat4(1.f), at) * glm::rotate(glm::mat4(1.f), glm::radians(turn), glm::vec3{0.f, 1.f, 0.f}) *
           glm::rotate(glm::mat4(1.f), glm::radians(stand), glm::vec3{1.f, 0.f, 0.f}) * glm::scale(glm::mat4(1.f), size);
}
// App A's README: a trellis's rule in its own space.
static bool OnBar(glm::vec3 p)
{
    const glm::vec2 cell = glm::fract((glm::vec2{p.x, p.z} + 0.5f) * 6.f);
    return cell.x < 0.3f || cell.y < 0.3f;
}
// App B's README: Schlick's term with F0 0.04.
static float Schlick(float cosine) { return 0.04f + (1.f - 0.04f) * std::pow(1.f - std::max(cosine, 0.f), 5.f); }

TRACE(step8)
{
    Common::Colour night = Common::Colour::FromHex(0x0B0E1A);   // r 0.043, g 0.055, b 0.102: each byte over 255
    CHECK(Near(night.r, 0.043, 0.0005) && Near(night.g, 0.055, 0.0005) && Near(night.b, 0.102, 0.0005));
    VkClearColorValue clear = night.AsClearColor();              // clear.float32: 0.043, 0.055, 0.102, 1
    CHECK(Near(clear.float32[0], 0.043, 0.0005) && Near(clear.float32[1], 0.055, 0.0005) &&
          Near(clear.float32[2], 0.102, 0.0005) && clear.float32[3] == 1.f);
}

TRACE(step9)
{
    glm::mat4 place = glm::translate(glm::mat4(1.f), glm::vec3{1.4f, 0.8f, -0.4f})              // the near trellis: move,
                      * glm::rotate(glm::mat4(1.f), glm::radians(-60.f), glm::vec3{0.f, 1.f, 0.f})   // turn -60 about y,
                      * glm::rotate(glm::mat4(1.f), glm::radians(90.f), glm::vec3{1.f, 0.f, 0.f})    // stand 90 about x,
                      * glm::scale(glm::mat4(1.f), glm::vec3{1.4f, 1.f, 1.6f});                      // scale
    CHECK(place == PlaceRow({1.4f, 0.8f, -0.4f}, {1.4f, 1.f, 1.6f}, 90.f, -60.f));
    glm::vec3 facing = glm::vec3(place * glm::vec4(0.f, 1.f, 0.f, 0.f));   // (-0.866, 0, 0.5): the square's +y, stood and turned
    CHECK(Near3(facing, -0.866f, 0.f, 0.5f, 0.0005f));
    glm::vec3 top = glm::vec3(place * glm::vec4(0.f, 0.f, -0.5f, 1.f));    // (1.4, 1.6, -0.4): the square's edge at z -0.5, on top
    CHECK(Near3(top, 1.4f, 1.6f, -0.4f, 0.0005f));
    VkDeviceAddress lattice = 0x10000u;   //~
    RayTracing::AsInstanceDesc inst;
    std::copy_n(glm::value_ptr(place), 16, inst.transform.begin());       // column by column, as glm keeps it
    inst.blas = lattice;                                                   // the trellises' bottom level
    inst.mask = 0x01;                                                      // a shadow ray, cull mask 0x01, may hit it
    auto record = RayTracing::MakeInstance(inst);                          // record->transform.matrix[0][3]: 1.4, the move's x
    CHECK(record.has_value() && Near(record->transform.matrix[0][3], 1.4, 0.0005) && record->mask == 0x01);
    CHECK(Near(record->transform.matrix[1][3], 0.8, 0.0005) && Near(record->transform.matrix[2][3], -0.4, 0.0005));
}

TRACE(byhand_step9)
{
    // The record's transform given row by row (run a22): the move lands in the bottom row, which the record drops.
    const glm::mat4 place = PlaceRow({1.4f, 0.8f, -0.4f}, {1.4f, 1.f, 1.6f}, 90.f, -60.f);
    const glm::mat4 rows = glm::transpose(place);
    RayTracing::AsInstanceDesc desc;
    std::copy_n(glm::value_ptr(rows), 16, desc.transform.begin());
    desc.blas = 0x10000u;
    const auto record = RayTracing::MakeInstance(desc);
    CHECK(record.has_value() && record->transform.matrix[0][3] == 0.f && record->transform.matrix[1][3] == 0.f &&
          record->transform.matrix[2][3] == 0.f);
    // The lamp's mask 0x02 shares no bit with the cull mask 0x01; 0x01 does.
    CHECK((0x01 & 0x02) == 0 && (0x01 & 0x01) != 0 && (0xFF & 0x02) != 0);
}

TRACE(step10)
{
    size_t push = sizeof(Courtyard::Draw);           // 84: model 64, colour 16, kind 4
    CHECK(push == 84u);
    size_t withCamera = push + sizeof(glm::mat4);    // 148: past the 128 bytes your builder allows
    CHECK(withCamera == 148u);
    glm::vec2 cell = glm::fract((glm::vec2{0.1f, 0.1f} + 0.5f) * 6.f);   // (0.6, 0.6): the trellis's point x 0.1, z 0.1
    CHECK(Near(cell.x, 0.6, 0.0001) && Near(cell.y, 0.6, 0.0001));
    bool onBar = cell.x < 0.3f || cell.y < 0.3f;     // false: a hole, discarded when drawn
    CHECK(!onBar && !OnBar({0.1f, 0.f, 0.1f}));
}

TRACE(byhand_step10)
{
    // The square's centre: cell (0, 0), on a bar. Its corner x 0.5, z 0.5: 6 cells, fract 0, a bar too.
    CHECK(OnBar({0.f, 0.f, 0.f}));
    const glm::vec2 c = glm::fract((glm::vec2{0.f, 0.f} + 0.5f) * 6.f);
    CHECK(c.x == 0.f && c.y == 0.f);
    // x 0.2: (0.7 x 6) = 4.2, fract 0.2, below 0.3: a bar whatever z is.
    CHECK(OnBar({0.2f, 0.f, 0.1f}));
}

TRACE(step11)
{
    glm::mat4 farPlace = PlaceRow({1.83f, 0.8f, -0.65f}, {1.4f, 1.f, 1.6f}, 90.f, -60.f);   //~
    glm::vec3 from{2.6f, 0.f, -0.33f};                  // a point of the paving, behind both trellises
    glm::vec3 toLight = kLight - from;                  // (-4, 2.8, -0.57)
    CHECK(Near3(toLight, -4.f, 2.8f, -0.57f, 0.0005f));
    float reach = glm::length(toLight);                 // 4.916: the ray's tmax, the distance to the lamp
    CHECK(Near(reach, 4.916, 0.0005));
    glm::vec3 direction = toLight / reach;              // (-0.814, 0.570, -0.116): length 1
    CHECK(Near3(direction, -0.814f, 0.570f, -0.116f, 0.0005f));
    glm::mat4 worldToObject = glm::inverse(farPlace);   // the far trellis's place, undone
    glm::vec3 o = glm::vec3(worldToObject * glm::vec4(from, 1.f));       // (0.473, -0.507, 0.5): the object-space origin
    CHECK(Near3(o, 0.473f, -0.507f, 0.5f, 0.0005f));
    glm::vec3 d = glm::vec3(worldToObject * glm::vec4(direction, 0.f));  // (-0.362, 0.647, -0.356): not of length 1
    CHECK(Near3(d, -0.362f, 0.647f, -0.356f, 0.0005f) && !Near(glm::length(d), 1.0, 0.1));
    float t = -o.y / d.y;                               // 0.784: where y is 0, the square's plane
    CHECK(Near(t, 0.784, 0.0005));
    glm::vec3 p = o + d * t;                            // (0.189, 0, 0.221): the point crossed, in the square's space
    CHECK(Near3(p, 0.189f, 0.f, 0.221f, 0.0005f));
    glm::vec2 cell = glm::fract((glm::vec2{p.x, p.z} + 0.5f) * 6.f);   // (0.134, 0.326): x below 0.3, a bar: confirm it
    CHECK(Near(cell.x, 0.134, 0.0005) && Near(cell.y, 0.326, 0.0005) && OnBar(p));
    CHECK(Near3(glm::vec3(farPlace * glm::vec4(p, 1.f)), from.x + direction.x * t, from.y + direction.y * t,
                from.z + direction.z * t, 0.0005f));
}

TRACE(byhand_step11)
{
    const glm::vec3 from{2.6f, 0.f, -0.33f};
    const glm::vec3 direction = glm::normalize(kLight - from);
    // The near trellis: crossed farther along the same ray, in a hole.
    const glm::mat4 nearPlace = PlaceRow({1.4f, 0.8f, -0.4f}, {1.4f, 1.f, 1.6f}, 90.f, -60.f);
    const glm::mat4 toNear = glm::inverse(nearPlace);
    const glm::vec3 o = glm::vec3(toNear * glm::vec4(from, 1.f)), d = glm::vec3(toNear * glm::vec4(direction, 0.f));
    const float t = -o.y / d.y;
    CHECK(Near(t, 1.553, 0.0005));
    const glm::vec3 p = o + d * t;
    CHECK(std::fabs(p.x) <= 0.5f && std::fabs(p.z) <= 0.5f);   // inside the square
    const glm::vec2 cell = glm::fract((glm::vec2{p.x, p.z} + 0.5f) * 6.f);
    CHECK(Near(cell.x, 0.455, 0.0005) && Near(cell.y, 0.683, 0.0005) && !OnBar(p));
    // One of the two candidates is confirmed: the far one.
    int confirmed = 0;
    for (const glm::mat4& m : {PlaceRow({1.83f, 0.8f, -0.65f}, {1.4f, 1.f, 1.6f}, 90.f, -60.f), nearPlace})
    {
        const glm::mat4 w = glm::inverse(m);
        const glm::vec3 oo = glm::vec3(w * glm::vec4(from, 1.f)), dd = glm::vec3(w * glm::vec4(direction, 0.f));
        confirmed += OnBar(oo + dd * (-oo.y / dd.y));
    }
    CHECK(confirmed == 1);
    // A point at the paving's centre: tmax is the lamp's distance from the origin.
    CHECK(Near(glm::length(kLight - glm::vec3{0.f}), 3.257, 0.0005));
    // The direction left at the length of toLight, tmax the distance (run a06): the ray reaches reach * reach.
    CHECK(Near(glm::length(kLight - from) * glm::length(kLight - from), 24.165, 0.001));
}

TRACE(step13)
{
    Common::Colour horizon = Common::Colour::FromHex(0xB8C8DC);   // r 0.722, g 0.784, b 0.863: floor.frag's kHorizon
    CHECK(Near(horizon.r, 0.722, 0.0005) && Near(horizon.g, 0.784, 0.0005) && Near(horizon.b, 0.863, 0.0005));
}

TRACE(step14)
{
    glm::mat4 place = glm::translate(glm::mat4(1.f), glm::vec3{-1.5f, 0.6f, -0.8f})   // the red ball: to (x, radius, z),
                      * glm::scale(glm::mat4(1.f), glm::vec3{0.6f});                  // after a scale by its radius
    CHECK(Near3(glm::vec3(place * glm::vec4(0.f, -1.f, 0.f, 1.f)), -1.5f, 0.f, -0.8f, 0.0001f));
    VkDeviceAddress sphere = 0x20000u;   //~
    RayTracing::AsInstanceDesc ball;
    std::copy_n(glm::value_ptr(place), 16, ball.transform.begin());
    ball.blas = sphere;                                              // the ball's bottom level
    ball.customIndex = 0xD2402Eu;                                    // the red ball's colour: 24 bits
    auto record = RayTracing::MakeInstance(ball);                    // record->instanceCustomIndex: 0xD2402E
    CHECK(record.has_value() && record->instanceCustomIndex == 0xD2402Eu);
    ball.customIndex = 0x1000000u;                                   // 2 to the 24th: one bit too many
    auto refused = RayTracing::MakeInstance(ball);                   // empty: MakeInstance refuses it
    CHECK(!refused.has_value());
}

TRACE(step15)
{
    size_t camera = sizeof(Atrium::Camera);           // 80: the view-projection, 64, then the eye, 16
    CHECK(camera == 80u && sizeof(Atrium::Draw) == 80u);
    size_t eyeAt = offsetof(Atrium::Camera, eye);     // 64: where std140 puts a vec4 after a mat4
    CHECK(eyeAt == 64u);
    glm::vec2 tile = glm::vec2{0.51f, 0.52f} * 30.f;  // (15.3, 15.6): a point just past the floor's middle
    CHECK(Near(tile.x, 15.3, 0.0005) && Near(tile.y, 15.6, 0.0005));
    bool dark = (int(std::floor(tile.x)) + int(std::floor(tile.y))) % 2 == 0;   // 15 + 15 = 30, even: a black tile
    CHECK(dark);
}

TRACE(byhand_step15)
{
    const auto dark = [](glm::vec2 uv) {
        const glm::vec2 t = uv * 30.f;
        return (int(std::floor(t.x)) + int(std::floor(t.y))) % 2 == 0;
    };
    CHECK(dark({0.52f, 0.52f}) && !dark({0.52f, 0.55f}));
    CHECK(int(std::floor(0.55f * 30.f)) == 16 && int(std::floor(0.52f * 30.f)) == 15);
}

TRACE(step16)
{
    glm::vec3 from{-1.07f, 0.f, 0.91f};                // a point of the floor in front of the red ball
    glm::vec3 V = glm::normalize(kEye - from);         // (0.229, 0.321, 0.919): towards the eye
    CHECK(Near3(V, 0.229f, 0.321f, 0.919f, 0.0005f));
    glm::vec3 N{0.f, 1.f, 0.f};                        // the flat floor's normal
    glm::vec3 r = glm::reflect(-V, N);                 // (-0.229, 0.321, -0.919): the eye's ray, turned about N
    CHECK(Near3(r, -0.229f, 0.321f, -0.919f, 0.0005f));
    glm::vec3 centre{-1.5f, 0.6f, -0.8f};              // the red ball's: the fourth column of its object-to-world matrix
    glm::vec3 toCentre = from - centre;
    float b = glm::dot(toCentre, r), c = glm::dot(toCentre, toCentre) - 0.6f * 0.6f;
    float t = -b - std::sqrt(b * b - c);               // 1.263: the round ball's nearest hit along r
    CHECK(Near(t, 1.263, 0.0005));
    glm::vec3 hit = from + r * t;                      // (-1.359, 0.406, -0.250)
    CHECK(Near3(hit, -1.359f, 0.406f, -0.250f, 0.0005f));
    glm::vec3 normal = glm::normalize(hit - centre);   // (0.234, -0.324, 0.917): the ball's underside, seen from the floor
    CHECK(Near3(normal, 0.234f, -0.324f, 0.917f, 0.0005f));
    uint32_t colour = 0xD2402Eu;                       // the committed instance's custom index
    glm::vec3 albedo = glm::vec3((colour >> 16) & 0xFFu, (colour >> 8) & 0xFFu, colour & 0xFFu) / 255.f;   // (0.824, 0.251, 0.180)
    CHECK(Near3(albedo, 0.824f, 0.251f, 0.180f, 0.0005f));
}

TRACE(byhand_step16)
{
    // The green ball's colour 0x48B45A: green 0xB4, 180, over 255.
    const uint32_t green = 0x48B45Au;
    CHECK(((green >> 8) & 0xFFu) == 180u && Near(((green >> 8) & 0xFFu) / 255.f, 0.706, 0.0005));
    // The bytes the other way round (run b06): the red ball's 0xD2402E read blue, green, red: blue 0xD2.
    CHECK((0xD2402Eu & 0xFFu) == 0x2Eu && ((0xD2402Eu >> 16) & 0xFFu) == 0xD2u);
    // reflect(V, N) in place of reflect(-V, N) (run b02): y goes negative on the flat floor, into it.
    const glm::vec3 V = glm::normalize(kEye - glm::vec3{-1.07f, 0.f, 0.91f});
    CHECK(glm::reflect(V, glm::vec3{0.f, 1.f, 0.f}).y < 0.f && Near(glm::reflect(V, glm::vec3{0.f, 1.f, 0.f}).y, -0.321, 0.0005));
}

TRACE(step17)
{
    float cosine = 0.321f;                                            // N · V at Step 16's point: seen at a slant
    CHECK(Near(cosine, glm::dot(glm::vec3{0.f, 1.f, 0.f}, glm::normalize(kEye - glm::vec3{-1.07f, 0.f, 0.91f})), 0.0005));
    float F = 0.04f + (1.f - 0.04f) * std::pow(1.f - cosine, 5.f);   // 0.179: more than four times F0
    CHECK(Near(F, 0.179, 0.0005) && F > 4.f * 0.04f);
}

TRACE(byhand_step17)
{
    CHECK(Near(Schlick(1.f), 0.04, 0.00001));            // square on: F0
    CHECK(Near(Schlick(0.5f), 0.07, 0.0005));            // 60 degrees
    CHECK(Near(Schlick(0.2f), 0.355, 0.0005));
    CHECK(Near(Schlick(0.f), 1.0, 0.00001));             // glancing
    CHECK(Near(Schlick(-0.19f), 1.0, 0.00001));          // a cosine below 0 kept at 0
    CHECK(Near(0.04f + std::pow(1.f - 0.f, 5.f), 1.04, 0.00001));   // run b11's term at a glancing angle: above 1
}

TRACE(step18)
{
    glm::vec3 N{0.f, 1.f, 0.f};                                       //~
    glm::vec2 f{0.5f, 0.95f};                                         // fract(tile): halfway along u, near the +v edge
    glm::vec2 lean{0.f, 0.6f};                                        // f.y above 1 - kBevel: y leans by +kSlope
    glm::vec3 mapped = glm::normalize(glm::vec3(lean, 1.f));          // (0, 0.514, 0.857): the map's normal
    CHECK(f.y > 1.f - 0.08f && Near3(mapped, 0.f, 0.514f, 0.857f, 0.0005f));
    glm::vec3 T{1.f, 0.f, 0.f};                                       // u grows along +x on this floor
    glm::vec3 B = glm::cross(N, T);                                   // (0, 0, -1): but v grows along +z
    CHECK(Near3(B, 0.f, 0.f, -1.f, 0.00001f));
    B = -B;                                                           // (0, 0, 1): turned round
    glm::vec3 n = glm::mat3(T, B, N) * mapped;                        // (0, 0.857, 0.514): towards +z, the eye
    CHECK(Near3(n, 0.f, 0.857f, 0.514f, 0.0005f));
}

TRACE(byhand_step18)
{
    const glm::vec3 N{0.f, 1.f, 0.f}, T{1.f, 0.f, 0.f}, B{0.f, 0.f, 1.f};
    // A side bevel, f.x 0.03: x leans by -kSlope.
    const glm::vec3 side = glm::mat3(T, B, N) * glm::normalize(glm::vec3(-0.6f, 0.f, 1.f));
    CHECK(Near3(side, -0.514f, 0.857f, 0.f, 0.0005f));
    // The far bevel, f.y 0.03, at Step 16's point: n . V below 0, F 1.
    const glm::vec3 far = glm::mat3(T, B, N) * glm::normalize(glm::vec3(0.f, -0.6f, 1.f));
    CHECK(Near3(far, 0.f, 0.857f, -0.514f, 0.0005f));
    const glm::vec3 V = glm::normalize(kEye - glm::vec3{-1.07f, 0.f, 0.91f});
    CHECK(Near(glm::dot(far, V), -0.197, 0.0005) && Schlick(glm::dot(far, V)) == 1.f);
    // B never turned round (run b15): the near bevel's n leans away from the eye, as the far one's should.
    const glm::vec3 wrong = glm::mat3(T, -B, N) * glm::normalize(glm::vec3(0.f, 0.6f, 1.f));
    CHECK(Near3(wrong, 0.f, 0.857f, -0.514f, 0.0005f));
}
