// Builds meshlets (and optionally cones) from a Lesson 91/69 mesh file with the
// engine's reference code, and writes the four buffers the mesh shaders read.
//   genmesh <mesh.bin> <maxVerts> <maxTris> [--cones]
#include <MeshShading/Meshlets.hpp>
#include <MeshShading/MeshletStats.hpp>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
int main(int argc, char** argv) {
    const uint32_t maxV = std::atoi(argv[2]), maxT = std::atoi(argv[3]);
    const bool cones = argc > 4 && std::strcmp(argv[4], "--cones") == 0;
    std::ifstream f(argv[1], std::ios::binary);
    uint32_t nv = 0, nt = 0; f.read((char*)&nv, 4); f.read((char*)&nt, 4);
    std::vector<float> P(nv * 3); f.read((char*)P.data(), nv * 12);
    std::vector<uint32_t> I(nt * 3); f.read((char*)I.data(), nt * 12);
    const FRG::MeshShading::MeshletBuild b = FRG::MeshShading::BuildMeshlets(I, maxV, maxT);
    const auto problems = FRG::MeshShading::ValidateMeshlets(b, I, nv, maxV, maxT);
    std::printf("  meshlets %zu, validation messages %zu\n", b.meshlets.size(), problems.size());
    std::ofstream om("meshlets.bin", std::ios::binary), op("positions.bin", std::ios::binary),
                  ov("mverts.bin", std::ios::binary), ot("mtris.bin", std::ios::binary);
    for (const auto& m : b.meshlets) {
        float cone[4] = {0, 0, 1, 1};
        if (cones) {
            std::vector<std::array<float, 3>> normals;
            for (uint32_t t = 0; t < m.triangleCount; ++t) {
                float p[3][3];
                for (int k = 0; k < 3; ++k) {
                    const uint32_t g = b.vertices[m.vertexOffset + b.triangles[(m.triangleOffset + t) * 3 + k]];
                    for (int c = 0; c < 3; ++c) p[k][c] = P[g * 3 + c];
                }
                const float e1[3] = {p[1][0]-p[0][0], p[1][1]-p[0][1], p[1][2]-p[0][2]};
                const float e2[3] = {p[2][0]-p[0][0], p[2][1]-p[0][1], p[2][2]-p[0][2]};
                float n[3] = {e1[1]*e2[2]-e1[2]*e2[1], e1[2]*e2[0]-e1[0]*e2[2], e1[0]*e2[1]-e1[1]*e2[0]};
                const float l = std::sqrt(n[0]*n[0] + n[1]*n[1] + n[2]*n[2]);
                normals.push_back({n[0]/l, n[1]/l, n[2]/l});
            }
            const FRG::MeshShading::NormalCone c = FRG::MeshShading::ComputeCone(normals);
            cone[0] = c.axis[0]; cone[1] = c.axis[1]; cone[2] = c.axis[2]; cone[3] = c.cutoff;
        }
        const uint32_t hdr[4] = {m.vertexOffset, m.vertexCount, m.triangleOffset, m.triangleCount};
        om.write((const char*)hdr, 16); om.write((const char*)cone, 16);
    }
    for (uint32_t v = 0; v < nv; ++v) { const float p4[4] = {P[v*3], P[v*3+1], P[v*3+2], 1}; op.write((const char*)p4, 16); }
    ov.write((const char*)b.vertices.data(), b.vertices.size() * 4);
    for (size_t t = 0; t < b.triangles.size() / 3; ++t) {
        const uint32_t pk = b.triangles[t*3] | (b.triangles[t*3+1] << 8) | (b.triangles[t*3+2] << 16);
        ot.write((const char*)&pk, 4);
    }
    return problems.empty() ? 0 : 1;
}
