// Picking.hpp - a colleague's mouse picking for the level editor: the triangles of the mesh under the cursor, "the ones
// the GPU drew there", so that a click selects what the user sees.
// Fixed: the rule the GPU uses for a centre on an edge (Lesson 25, Step 4), not "inside or on every edge".
#pragma once
#include <Rasterizer/Rasterization.hpp>
#include <array>
#include <cstddef>
#include <span>
#include <vector>

using Triangle = std::array<FRG::Rasterizer::FramebufferPosition, 3>;

// The indices of the triangles of `mesh` that cover the pixel centre (x, y), in framebuffer coordinates.
inline std::vector<size_t> TrianglesUnder(std::span<const Triangle> mesh, float x, float y)
{
    std::vector<size_t> hits;
    for (size_t i = 0; i < mesh.size(); ++i)
        if (FRG::Rasterizer::TopLeftCovers(mesh[i], x, y))
            hits.push_back(i);
    return hits;
}
