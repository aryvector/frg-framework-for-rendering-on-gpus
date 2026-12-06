// Reference implementation of Meshlets.hpp and MeshletStats.hpp (Lessons 91, 92).
#include <MeshShading/Meshlets.hpp>
#include <MeshShading/MeshletStats.hpp>
#include <algorithm>
#include <cmath>
#include <set>
#include <unordered_map>
namespace frg {
MeshletBuild BuildMeshlets(const std::vector<uint32_t>& idx, uint32_t maxV, uint32_t maxT) {
    MeshletBuild b;
    if (maxV == 0u || maxV > 256u || maxT == 0u) return b;
    std::unordered_map<uint32_t, uint32_t> local;
    Meshlet cur{0u, 0u, 0u, 0u};
    auto close = [&] {
        if (cur.triangleCount > 0u) b.meshlets.push_back(cur);
        cur = Meshlet{uint32_t(b.vertices.size()), 0u, uint32_t(b.triangles.size() / 3), 0u};
        local.clear();
    };
    for (size_t t = 0; t + 2 < idx.size(); t += 3) {
        uint32_t fresh = 0;
        for (int k = 0; k < 3; ++k)
            if (local.find(idx[t + k]) == local.end()) {
                bool dup = false;
                for (int j = 0; j < k; ++j) if (idx[t + j] == idx[t + k]) dup = true;
                if (!dup) ++fresh;
            }
        if (cur.vertexCount + fresh > maxV || cur.triangleCount + 1u > maxT) close();
        for (int k = 0; k < 3; ++k) {
            auto it = local.find(idx[t + k]);
            uint32_t li;
            if (it == local.end()) { li = cur.vertexCount++; local[idx[t + k]] = li; b.vertices.push_back(idx[t + k]); }
            else li = it->second;
            b.triangles.push_back(uint8_t(li));
        }
        ++cur.triangleCount;
    }
    if (cur.triangleCount > 0u) b.meshlets.push_back(cur);
    return b;
}
std::vector<std::string> ValidateMeshlets(const MeshletBuild& b, const std::vector<uint32_t>& idx,
                                          uint32_t vertexCount, uint32_t maxV, uint32_t maxT) {
    std::vector<std::string> m; std::vector<uint32_t> rebuilt;
    for (size_t i = 0; i < b.meshlets.size(); ++i) {
        const Meshlet& ml = b.meshlets[i];
        if (ml.vertexCount > maxV || ml.triangleCount > maxT) m.push_back("meshlet exceeds its limits");
        for (uint32_t t = 0; t < ml.triangleCount; ++t)
            for (int k = 0; k < 3; ++k) {
                const uint32_t li = b.triangles[(ml.triangleOffset + t) * 3 + k];
                if (li >= ml.vertexCount) { m.push_back("local index past its vertices"); rebuilt.push_back(~0u); continue; }
                const uint32_t g = b.vertices[ml.vertexOffset + li];
                if (g >= vertexCount) m.push_back("vertex out of range");
                rebuilt.push_back(g);
            }
    }
    if (rebuilt != idx) m.push_back("the meshlets do not reproduce the input triangles");
    return m;
}
NormalCone ComputeCone(const std::vector<std::array<float, 3>>& n) {
    NormalCone c; float s[3] = {0, 0, 0};
    for (const auto& v : n) { s[0] += v[0]; s[1] += v[1]; s[2] += v[2]; }
    const float len = std::sqrt(s[0]*s[0] + s[1]*s[1] + s[2]*s[2]);
    if (n.empty() || len < 1e-6f) { c.cutoff = 1.0f; return c; }
    c.axis = {s[0]/len, s[1]/len, s[2]/len};
    float minDot = 1.0f;
    for (const auto& v : n) minDot = std::min(minDot, c.axis[0]*v[0] + c.axis[1]*v[1] + c.axis[2]*v[2]);
    c.cutoff = (minDot <= 0.0f) ? 1.0f : std::sqrt(std::max(0.0f, 1.0f - minDot * minDot));
    return c;
}
bool ConeCulled(const NormalCone& c, const std::array<float, 3>& d) noexcept {
    return c.axis[0]*d[0] + c.axis[1]*d[1] + c.axis[2]*d[2] > c.cutoff;
}
MeshletStats ComputeMeshletStats(const MeshletBuild& b, uint32_t maxT, uint32_t threads) {
    MeshletStats s; s.meshlets = uint32_t(b.meshlets.size());
    if (s.meshlets == 0u) return s;
    s.uniqueVertices = uint32_t(std::set<uint32_t>(b.vertices.begin(), b.vertices.end()).size());
    uint64_t lanes = 0;
    for (const Meshlet& m : b.meshlets) {
        s.emittedVertices += m.vertexCount; s.triangles += m.triangleCount;
        if (threads > 0u) lanes += uint64_t((m.vertexCount + threads - 1u) / threads) * threads;
    }
    s.duplication = s.uniqueVertices ? float(s.emittedVertices) / float(s.uniqueVertices) : 0.0f;
    s.triangleFill = maxT ? float(s.triangles) / float(uint64_t(s.meshlets) * maxT) : 0.0f;
    s.vertexLaneUse = lanes ? float(s.emittedVertices) / float(lanes) : 0.0f;
    return s;
}
} // namespace frg
