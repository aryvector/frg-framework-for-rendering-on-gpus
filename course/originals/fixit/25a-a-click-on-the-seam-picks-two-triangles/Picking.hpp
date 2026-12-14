// Picking.hpp - a colleague's mouse picking for the level editor: the triangles of the mesh under the cursor, "the ones
// the GPU drew there", so that a click selects what the user sees.
// "Inside every edge, or on it: a point on the edge still belongs to the triangle."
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
    {
        const Triangle& t = mesh[i];
        const auto edge = [&](const FRG::Rasterizer::FramebufferPosition& a, const FRG::Rasterizer::FramebufferPosition& b) {
            return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x);
        };
        const float e0 = edge(t[0], t[1]), e1 = edge(t[1], t[2]), e2 = edge(t[2], t[0]);
        const bool inside = (e0 >= 0.0f && e1 >= 0.0f && e2 >= 0.0f) || (e0 <= 0.0f && e1 <= 0.0f && e2 <= 0.0f);
        if (inside)
            hits.push_back(i);
    }
    return hits;
}
