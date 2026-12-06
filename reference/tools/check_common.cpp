// Maintainer check of frg/include/Common (shipped, no lesson tests it): winding, normals, sizes, the random numbers,
// the colours and a PNG round trip. Build: g++ -std=c++20 -I frg/include -I frg/third_party check_common.cpp
#include <Common/Colour.hpp>
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
#include <Common/Png.hpp>
#include <Common/Shapes.hpp>
#include <Common/Vertices.hpp>
#include <cstdio>
using namespace FRG::Common;
static int failures = 0;
#define EXPECT(c) do { if (!(c)) { std::printf("FAILED line %d: %s\n", __LINE__, #c); ++failures; } } while (0)
static void CheckMesh(const Mesh& m, const char* name, bool closed) {
    int bad = 0, degenerate = 0;
    for (size_t i = 0; i + 2 < m.indices.size(); i += 3) {
        const auto& a = m.vertices[m.indices[i]]; const auto& b = m.vertices[m.indices[i + 1]]; const auto& c = m.vertices[m.indices[i + 2]];
        const glm::vec3 n = glm::cross(b.position - a.position, c.position - a.position);
        if (glm::length(n) < 1e-9f) { ++degenerate; continue; }
        const glm::vec3 avg = a.normal + b.normal + c.normal;
        if (glm::dot(n, avg) <= 0.f) ++bad;                                    // counter-clockwise seen from outside
        if (closed && glm::dot(n, (a.position + b.position + c.position)) <= 0.f) ++bad;   // and outward
    }
    std::printf("  %s: %zu vertices, %zu triangles, %d wound the wrong way, %d degenerate\n", name, m.vertices.size(), m.indices.size() / 3, bad, degenerate);
    EXPECT(bad == 0); EXPECT(degenerate == 0); EXPECT(m.indices.size() % 3 == 0);
}
int main() {
    CheckMesh(MakeCube(2.f), "cube", true);
    CheckMesh(MakeSphere(1.f, 16u, 8u), "sphere", true);
    CheckMesh(MakePlane(4.f, 3u), "plane", false);
    const Mesh cube = MakeCube(2.f);
    for (const auto& v : cube.vertices) EXPECT(std::abs(std::max({std::abs(v.position.x), std::abs(v.position.y), std::abs(v.position.z)}) - 1.f) < 1e-6f);
    EXPECT(cube.vertices.size() == 24u && cube.indices.size() == 36u);
    const Mesh s = MakeSphere(2.f, 8u, 4u);
    for (const auto& v : s.vertices) EXPECT(std::abs(glm::length(v.position) - 2.f) < 1e-5f);
    EXPECT(s.indices.size() == 3u * (8u * 4u * 2u - 2u * 8u));   // two per square, less the poles' degenerate ones
    // Perspective: a point on the near plane has depth 0, on the far plane 1, and +y lands at the top (clip y < 0).
    const glm::mat4 p = Perspective(glm::radians(60.f), 1.f, 0.5f, 10.f);
    glm::vec4 nearPt = p * glm::vec4(0.f, 0.f, -0.5f, 1.f), farPt = p * glm::vec4(0.f, 0.f, -10.f, 1.f), up = p * glm::vec4(0.f, 1.f, -2.f, 1.f);
    EXPECT(std::abs(nearPt.z / nearPt.w) < 1e-6f); EXPECT(std::abs(farPt.z / farPt.w - 1.f) < 1e-5f); EXPECT(up.y / up.w < 0.f);
    const glm::mat4 o = Orthographic(-1.f, 1.f, -1.f, 1.f, 0.f, 2.f);
    const glm::vec4 top = o * glm::vec4(0.f, 1.f, -1.f, 1.f);
    EXPECT(top.y < 0.f); EXPECT(std::abs(top.z - 0.5f) < 1e-6f);
    // AppendQuad: pixels (0,0)-(256,128) of 512 x 512 -> clip (-1,-1)-(0,-0.5), counter-clockwise on screen (y down).
    std::vector<Vertex2DColour> q; AppendQuad(q, {0.f, 0.f, 256.f, 128.f}, Colours::Red, 512.f, 512.f);
    EXPECT(q.size() == 6u); EXPECT(q[0].position == glm::vec2(-1.f, -1.f)); EXPECT(q[2].position == glm::vec2(0.f, -0.5f));
    for (int t = 0; t < 2; ++t) { const glm::vec2 a = q[3 * t].position, b = q[3 * t + 1].position, c = q[3 * t + 2].position;
        const float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);   // in y-down coordinates, > 0 is clockwise to the eye
        EXPECT(cross < 0.f); }
    // Random: repeatable, in range, unbiased enough
    CpuRandom r1(7u), r2(7u); bool same = true; for (int i = 0; i < 100; ++i) same = same && r1.Next() == r2.Next(); EXPECT(same);
    CpuRandom r(1u); double sum = 0; for (int i = 0; i < 100000; ++i) { const float u = r.Uniform(); EXPECT(u >= 0.f && u < 1.f); sum += u; }
    std::printf("  random: mean of 100000 uniforms %.4f\n", sum / 100000.0); EXPECT(std::abs(sum / 100000.0 - 0.5) < 0.01);
    int counts[6] = {}; for (int i = 0; i < 60000; ++i) ++counts[r.Below(6u)]; for (int c : counts) EXPECT(c > 9500 && c < 10500);
    // Colour
    EXPECT(Colour::FromHex(0xFF8000u).g > 0.50f && Colour::FromHex(0xFF8000u).g < 0.51f);
    EXPECT(std::abs(LinearToSrgb(SrgbToLinear(0.5f)) - 0.5f) < 1e-6f); EXPECT(ToUnorm8(0.5f) == 128u); EXPECT(ToUnorm8(2.f) == 255u);
    EXPECT(Colours::Plum.AsClearValue().color.float32[0] == 0.4f);
    // PNG round trip
    std::vector<uint8_t> px(3 * 2 * 4); for (size_t i = 0; i < px.size(); ++i) px[i] = uint8_t(i * 10);
    const auto path = std::filesystem::temp_directory_path() / "frg_check_common.png";
    EXPECT(WritePng(path, px, 3u, 2u)); Picture back; EXPECT(ReadPng(path, back));
    EXPECT(back.width == 3u && back.height == 2u && back.rgba == px);
    std::filesystem::remove(path);
    std::printf("  Common: %s\n", failures ? "FAILED" : "every check passed");
    return failures ? 1 : 0;
}
