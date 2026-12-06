/**
 * @file    Shapes.hpp
 * @brief   Ready-made geometry: rectangles in clip space, and indexed meshes of a cube, a sphere and a plane. Shipped
 *          ready-made: no lesson writes it.
 * @details Every triangle of a mesh is counter-clockwise seen from outside (its cross product (b - a) x (c - a) points
 *          the way its normal does). Drawn through Perspective or Orthographic (Maths.hpp), which flip y for Vulkan,
 *          outward faces are counter-clockwise on the screen too: FrontFace::CounterClockwise culls the inside.
 */
#pragma once

#include <Common/Colour.hpp>
#include <Common/Maths.hpp>
#include <Common/Vertices.hpp>

#include <cmath>
#include <cstdint>
#include <vector>

namespace FRG::Common
{

/// An indexed triangle list.
struct Mesh final
{
    std::vector<Vertex3D> vertices;
    std::vector<uint32_t> indices;   ///< three per triangle
};

/// A rectangle in pixels: top-left corner, width and height, y growing downwards as on the screen.
struct PixelRect final
{
    float x{0.f}, y{0.f}, width{0.f}, height{0.f};
};

/// @brief  A point in pixels (y down, origin top-left) to Vulkan clip space (x and y from -1 to 1, y down too).
[[nodiscard]] inline glm::vec2 PixelToClipSpace(glm::vec2 pixel, float targetWidth, float targetHeight) noexcept
{
    return {pixel.x / targetWidth * 2.f - 1.f, pixel.y / targetHeight * 2.f - 1.f};
}

/// @brief  Appends two triangles covering @p rect (in pixels, of a target @p targetWidth x @p targetHeight), all in
///         @p colour, to @p out: six vertices, no index buffer needed. Both triangles are counter-clockwise on screen.
inline void AppendQuad(std::vector<Vertex2DColour>& out, PixelRect rect, Colour colour, float targetWidth, float targetHeight)
{
    const glm::vec2 a = PixelToClipSpace({rect.x, rect.y}, targetWidth, targetHeight);
    const glm::vec2 b = PixelToClipSpace({rect.x + rect.width, rect.y + rect.height}, targetWidth, targetHeight);
    const glm::vec3 c = colour.AsVec3();
    // On screen (y down): top-left, bottom-left, bottom-right, then top-left, bottom-right, top-right.
    out.push_back({{a.x, a.y}, c}); out.push_back({{a.x, b.y}, c}); out.push_back({{b.x, b.y}, c});
    out.push_back({{a.x, a.y}, c}); out.push_back({{b.x, b.y}, c}); out.push_back({{b.x, a.y}, c});
}

/// @brief  A cube centred on the origin, @p size along each side: 6 faces of 4 vertices (each face its own normal and
///         UVs 0 to 1), 36 indices.
[[nodiscard]] inline Mesh MakeCube(float size = 1.f)
{
    Mesh m;
    const float h = size * 0.5f;
    // Each face: its normal, and two axes u and v with u x v = normal, so corners in the order (-u,-v) (+u,-v) (+u,+v)
    // (-u,+v) go counter-clockwise seen from outside.
    const glm::vec3 faces[6][3] = {
        {{1, 0, 0}, {0, 0, -1}, {0, 1, 0}},  {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}},
        {{0, 1, 0}, {1, 0, 0}, {0, 0, -1}},  {{0, -1, 0}, {1, 0, 0}, {0, 0, 1}},
        {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}},   {{0, 0, -1}, {-1, 0, 0}, {0, 1, 0}},
    };
    for (const auto& f : faces)
    {
        const glm::vec3 n = f[0], u = f[1], v = f[2];
        const uint32_t base = static_cast<uint32_t>(m.vertices.size());
        const float corners[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
        for (const auto& c : corners)
            m.vertices.push_back({(n + c[0] * u + c[1] * v) * h, n, {(c[0] + 1.f) * 0.5f, (1.f - c[1]) * 0.5f}});
        for (uint32_t i : {0u, 1u, 2u, 0u, 2u, 3u}) m.indices.push_back(base + i);
    }
    return m;
}

/// @brief  A sphere of @p radius centred on the origin: @p slices around (longitude), @p stacks from pole to pole.
///         The normal of each vertex is its direction from the centre; u goes once around, v from the top (0) down.
[[nodiscard]] inline Mesh MakeSphere(float radius = 1.f, uint32_t slices = 32u, uint32_t stacks = 16u)
{
    Mesh m;
    for (uint32_t i = 0; i <= stacks; ++i)
    {
        const float v = static_cast<float>(i) / static_cast<float>(stacks);
        const float theta = v * kPi;                                   // 0 at the top (+y), pi at the bottom
        for (uint32_t j = 0; j <= slices; ++j)
        {
            const float u = static_cast<float>(j) / static_cast<float>(slices);
            const float phi = u * 2.f * kPi;
            const glm::vec3 n{std::sin(theta) * std::sin(phi), std::cos(theta), std::sin(theta) * std::cos(phi)};
            m.vertices.push_back({n * radius, n, {u, v}});
        }
    }
    const uint32_t row = slices + 1u;
    for (uint32_t i = 0; i < stacks; ++i)
        for (uint32_t j = 0; j < slices; ++j)
        {
            const uint32_t a = i * row + j, b = a + row, c = b + 1u, d = a + 1u;   // a top-left, b below it
            if (i != 0u) for (uint32_t k : {a, b, d}) m.indices.push_back(k);            // none at the top pole
            if (i + 1u != stacks) for (uint32_t k : {d, b, c}) m.indices.push_back(k);   // none at the bottom pole
        }
    return m;
}

/// @brief  A flat square in the xz plane at y = 0, @p size wide, facing +y, split into @p divisions x @p divisions
///         squares (two triangles each); UVs 0 to 1 across it.
[[nodiscard]] inline Mesh MakePlane(float size = 1.f, uint32_t divisions = 1u)
{
    Mesh m;
    const uint32_t row = divisions + 1u;
    for (uint32_t i = 0; i <= divisions; ++i)
        for (uint32_t j = 0; j <= divisions; ++j)
        {
            const float s = static_cast<float>(j) / static_cast<float>(divisions);   // along x
            const float t = static_cast<float>(i) / static_cast<float>(divisions);   // along z
            m.vertices.push_back({{(s - 0.5f) * size, 0.f, (t - 0.5f) * size}, {0.f, 1.f, 0.f}, {s, t}});
        }
    for (uint32_t i = 0; i < divisions; ++i)
        for (uint32_t j = 0; j < divisions; ++j)
        {
            const uint32_t a = i * row + j, b = a + 1u, c = a + row, d = c + 1u;   // a at (x, z), b at x+1, c at z+1
            for (uint32_t k : {a, c, b, b, c, d}) m.indices.push_back(k);
        }
    return m;
}

} // namespace FRG::Common
