#include "Pch.hpp"   // the standard library, for this module (frg/src/MeshShading/Pch.hpp)
#include <MeshShading/Meshlets.hpp>



namespace FRG::MeshShading
{

//@@ step 7
MeshletBuild BuildMeshlets(const std::vector<uint32_t>& indices, uint32_t maxVertices, uint32_t maxTriangles)
{
    MeshletBuild build;
    if (maxVertices < 3u || maxVertices > 256u || maxTriangles == 0u) return build;   // a triangle needs 3; an index is a byte
    std::unordered_map<uint32_t, uint32_t> local;   // mesh vertex -> its index in the current meshlet
    Meshlet current{};
    for (size_t t = 0; t + 2 < indices.size(); t += 3)
    {
        uint32_t fresh = 0u;   // vertices of this triangle the meshlet does not hold yet, each counted once
        for (int k = 0; k < 3; ++k)
        {
            bool held = local.count(indices[t + k]) > 0u;
            for (int j = 0; j < k; ++j) held = held || indices[t + j] == indices[t + k];
            fresh += held ? 0u : 1u;
        }
        if (current.vertexCount + fresh > maxVertices || current.triangleCount + 1u > maxTriangles)
        {
            build.meshlets.push_back(current);   // close it: it cannot take this triangle
            current = Meshlet{uint32_t(build.vertices.size()), 0u, uint32_t(build.triangles.size() / 3u), 0u};
            local.clear();                       // the map belongs to one meshlet
        }
        for (int k = 0; k < 3; ++k)
        {
            const auto found = local.find(indices[t + k]);
            uint32_t index = 0u;
            if (found != local.end())
                index = found->second;
            else
            {
                index = current.vertexCount++;
                local.emplace(indices[t + k], index);
                build.vertices.push_back(indices[t + k]);
            }
            build.triangles.push_back(uint8_t(index));
        }
        ++current.triangleCount;
    }
    if (current.triangleCount > 0u) build.meshlets.push_back(current);
    return build;
}
//@@ end

//@@ step 8
std::vector<std::string> ValidateMeshlets(const MeshletBuild& build, const std::vector<uint32_t>& indices, uint32_t vertexCount,
                                          uint32_t maxVertices, uint32_t maxTriangles)
{
    std::vector<std::string> problems;
    std::vector<uint32_t> back;   // the triangles, mapped back to mesh vertices
    for (size_t i = 0; i < build.meshlets.size(); ++i)
    {
        const Meshlet& m = build.meshlets[i];
        const std::string name = "meshlet " + std::to_string(i);
        if (m.vertexCount > maxVertices)
            problems.push_back(name + ": " + std::to_string(m.vertexCount) + " vertices, more than " + std::to_string(maxVertices));
        if (m.triangleCount > maxTriangles)
            problems.push_back(name + ": " + std::to_string(m.triangleCount) + " triangles, more than " + std::to_string(maxTriangles));
        const bool verticesPast = uint64_t(m.vertexOffset) + m.vertexCount > build.vertices.size();
        const bool trianglesPast = (uint64_t(m.triangleOffset) + m.triangleCount) * 3u > build.triangles.size();
        if (verticesPast)
            problems.push_back(name + ": " + std::to_string(m.vertexCount) + " vertices from " + std::to_string(m.vertexOffset) +
                               ", past the build's " + std::to_string(build.vertices.size()));
        if (trianglesPast)
            problems.push_back(name + ": " + std::to_string(m.triangleCount) + " triangles from " + std::to_string(m.triangleOffset) +
                               ", past the build's " + std::to_string(build.triangles.size() / 3u));
        if (verticesPast || trianglesPast) continue;   // nothing of it can be read
        for (uint32_t t = 0; t < m.triangleCount; ++t)
            for (uint32_t k = 0; k < 3u; ++k)
            {
                const uint32_t index = build.triangles[(size_t(m.triangleOffset) + t) * 3u + k];
                if (index >= m.vertexCount)
                {
                    problems.push_back(name + ", triangle " + std::to_string(t) + ": local index " + std::to_string(index) +
                                       ", past its " + std::to_string(m.vertexCount) + " vertices");
                    back.push_back(~0u);
                    continue;
                }
                const uint32_t vertex = build.vertices[size_t(m.vertexOffset) + index];
                if (vertex >= vertexCount)
                    problems.push_back(name + ": vertex " + std::to_string(vertex) + ", past the mesh's " + std::to_string(vertexCount));
                back.push_back(vertex);
            }
    }
    if (back.size() != indices.size())
        problems.push_back("the meshlets hold " + std::to_string(back.size() / 3u) + " triangles, the mesh " +
                           std::to_string(indices.size() / 3u));
    else
        for (size_t k = 0; k < back.size(); ++k)
            if (back[k] != indices[k])
            {
                problems.push_back("the meshlets do not give the mesh's triangles back: index " + std::to_string(k) + " is " +
                                   std::to_string(back[k]) + ", not " + std::to_string(indices[k]));
                break;
            }
    return problems;
}
//@@ end

//@@ step 9
NormalCone ComputeCone(const std::vector<std::array<float, 3>>& normals)
{
    NormalCone cone;   // axis (0, 0, 1), cutoff 1: kept in almost every view (see Meshlets.hpp)
    float sum[3] = {0.0f, 0.0f, 0.0f};
    for (const auto& n : normals)
        for (int k = 0; k < 3; ++k) sum[k] += n[k];
    const float length = std::sqrt(sum[0] * sum[0] + sum[1] * sum[1] + sum[2] * sum[2]);
    if (normals.empty() || length < 1e-6f) return cone;   // no axis: nothing to test against
    cone.axis = {sum[0] / length, sum[1] / length, sum[2] / length};
    float smallest = 1.0f;   // the cosine of the half-angle; from 1, never past it, so the root below is of 0 or more
    for (const auto& n : normals)
        smallest = std::min(smallest, cone.axis[0] * n[0] + cone.axis[1] * n[1] + cone.axis[2] * n[2]);
    // Past 90 degrees the sine comes back down; the cone holds a hemisphere or more: cutoff 1, the most a dot can be.
    cone.cutoff = smallest > 0.0f ? std::sqrt(1.0f - smallest * smallest) : 1.0f;
    return cone;
}

bool ConeCulled(const NormalCone& cone, const std::array<float, 3>& viewDir) noexcept
{
    return cone.axis[0] * viewDir[0] + cone.axis[1] * viewDir[1] + cone.axis[2] * viewDir[2] > cone.cutoff;   // edge-on kept
}
//@@ end

} // namespace FRG::MeshShading
