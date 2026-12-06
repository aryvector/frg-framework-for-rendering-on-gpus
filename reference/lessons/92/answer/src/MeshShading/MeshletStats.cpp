#include "Pch.hpp"   // the standard library, for this module (frg/src/MeshShading/Pch.hpp)
#include <MeshShading/MeshletStats.hpp>



namespace FRG::MeshShading
{

//@@ step 8
MeshletStats ComputeMeshletStats(const MeshletBuild& build, uint32_t maxTriangles, uint32_t threadsPerGroup)
{
    MeshletStats stats;
    stats.meshlets = uint32_t(build.meshlets.size());
    if (stats.meshlets == 0u) return stats;   // an empty build: every field 0
    // build.vertices holds a vertex once for each meshlet that uses it: the distinct ones are the mesh's.
    stats.uniqueVertices = uint32_t(std::set<uint32_t>(build.vertices.begin(), build.vertices.end()).size());
    uint64_t lanes = 0u;
    for (const Meshlet& m : build.meshlets)
    {
        stats.emittedVertices += m.vertexCount;
        stats.triangles += m.triangleCount;
        if (threadsPerGroup > 0u)   // ceil(n / t) passes, every one of them t lanes
            lanes += (uint64_t(m.vertexCount) + threadsPerGroup - 1u) / threadsPerGroup * threadsPerGroup;   // 64 bits
    }
//@@ end
//@@ step 9
    if (stats.uniqueVertices > 0u) stats.duplication = float(stats.emittedVertices) / float(stats.uniqueVertices);
    if (maxTriangles > 0u) stats.triangleFill = float(stats.triangles) / (float(stats.meshlets) * float(maxTriangles));
    if (lanes > 0u) stats.vertexLaneUse = float(stats.emittedVertices) / float(lanes);
//@@ end
//@@ step 8
    return stats;
}
//@@ end

} // namespace FRG::MeshShading
