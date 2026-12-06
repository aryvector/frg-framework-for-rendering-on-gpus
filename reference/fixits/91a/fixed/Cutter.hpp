// A colleague's meshlet cutter: "the engine's BuildMeshlets, but faster: one map for the whole mesh, so a vertex is
// looked up once". Their renderer draws the first meshlet right; every later one has triangles that stretch across the
// screen.
#pragma once

#include <MeshShading/Meshlets.hpp>

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace colleague
{

inline FRG::MeshShading::MeshletBuild Cut(const std::vector<uint32_t>& indices, uint32_t maxVertices, uint32_t maxTriangles)
{
    FRG::MeshShading::MeshletBuild build;
    std::unordered_map<uint32_t, uint32_t> local;   // mesh vertex -> local index in the current meshlet
    FRG::MeshShading::Meshlet current{};
    for (size_t t = 0; t + 2 < indices.size(); t += 3)
    {
        uint32_t fresh = 0u;
        for (int k = 0; k < 3; ++k)
        {
            bool held = local.count(indices[t + k]) > 0u;
            for (int j = 0; j < k; ++j) held = held || indices[t + j] == indices[t + k];
            fresh += held ? 0u : 1u;
        }
        if (current.vertexCount + fresh > maxVertices || current.triangleCount + 1u > maxTriangles)
        {
            build.meshlets.push_back(current);
            current = FRG::MeshShading::Meshlet{uint32_t(build.vertices.size()), 0u, uint32_t(build.triangles.size() / 3u), 0u};
            local.clear();   // the map belongs to one meshlet: its local indices are this meshlet's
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

} // namespace colleague
