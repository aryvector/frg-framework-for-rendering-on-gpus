// A colleague's scene report: "how full our mesh workgroups are, over the whole scene, not mesh by mesh". For a scene
// of 256 small cubes, each a mesh of its own, it says every lane does work.
#pragma once

#include <MeshShading/Meshlets.hpp>

#include <cstdint>
#include <vector>

namespace colleague
{

// The scene's vertices made, over the lanes launched for them, a pass of threadsPerGroup invocations at a time.
inline float SceneLaneUse(const std::vector<FRG::MeshShading::MeshletBuild>& scene, uint32_t threadsPerGroup)
{
    uint64_t vertices = 0u;
    for (const FRG::MeshShading::MeshletBuild& build : scene)
        for (const FRG::MeshShading::Meshlet& m : build.meshlets) vertices += m.vertexCount;
    if (vertices == 0u || threadsPerGroup == 0u) return 0.0f;
    const uint64_t passes = (vertices + threadsPerGroup - 1u) / threadsPerGroup;   // rounded up: a part pass is a pass
    return float(vertices) / float(passes * threadsPerGroup);
}

} // namespace colleague
