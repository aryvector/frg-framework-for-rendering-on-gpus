/**
 * @file    Meshlets.hpp
 * @brief   Cutting a mesh into meshlets, checking the cut, and deciding which meshlets face away.
 * @details Design discussion: lessons/91-meshlet-generation-and-culling.html
 *
 *          A meshlet is a few triangles of a mesh with its own short list of vertices, so that one mesh workgroup
 *          (Lesson 89) can draw it alone. Its normal cone, a cone of directions around the normals' mean that holds
 *          every one of its triangles' normals, lets a task shader leave out a meshlet that faces entirely away
 *          before any of its vertices is made (Lesson 91, Steps 2 and 3).
 */
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace FRG::MeshShading
{

/// @brief One meshlet: a range of local vertices and a range of triangles.
struct Meshlet final
{
    uint32_t vertexOffset{0u};    ///< Into MeshletBuild::vertices.
    uint32_t vertexCount{0u};
    uint32_t triangleOffset{0u};  ///< Into MeshletBuild::triangles, in triangles.
    uint32_t triangleCount{0u};
};

/// @brief The whole mesh, cut into meshlets.
struct MeshletBuild final
{
    std::vector<Meshlet>  meshlets;
    /// @brief For each meshlet-local vertex, the mesh vertex it is.
    std::vector<uint32_t> vertices;
    /// @brief Three local indices per triangle, one byte each.
    std::vector<uint8_t>  triangles;
};

/**
 * @brief   Cut an indexed triangle list into meshlets, in order.
 *
 * @par What must hold
 * The triangles keep their order, and each meshlet holds a run of consecutive triangles. The current meshlet is
 * closed, and a new one begun, only when the next triangle does not fit: the vertices of it the meshlet does not yet
 * hold (a repeated index counted once) would pass @p maxVertices, or one more triangle would pass @p maxTriangles. In
 * a meshlet each mesh vertex is held once, and a new vertex gets the next local index.
 *
 * @warning The map from mesh vertex to local index belongs to one meshlet. Keep
 *          it from the previous meshlet and a triangle's local indices point at
 *          slots this meshlet never filled — which renders as triangles
 *          stretching to wherever those slots happen to point.
 *
 * @return  Nothing, if @p maxVertices is below 3 or above 256, or @p maxTriangles
 *          is 0. Local indices are one byte, which is where the 256 comes from;
 *          a triangle can need three vertices, which is where the 3 comes from.
 */
[[nodiscard]] MeshletBuild BuildMeshlets(const std::vector<uint32_t>& indices,
                                         uint32_t maxVertices, uint32_t maxTriangles);

/**
 * @brief   Every way a build is wrong for the mesh it came from.
 *
 * @par What to check
 * - Each meshlet within the limits: "meshlet 2: 17 vertices, more than 16"; "meshlet 2: 9 triangles, more than 8".
 * - Each meshlet's ranges within the build's arrays: "meshlet 1: 6 vertices from 10, past the build's 12"; "meshlet 1:
 *   4 triangles from 12, past the build's 8". A meshlet out of range is not read any further.
 * - Each local index below its own meshlet's vertex count: "meshlet 1, triangle 0: local index 60, past its 6
 *   vertices".
 * - Each stored vertex below @p vertexCount: "meshlet 1: vertex 200, past the mesh's 149".
 * - The triangles, mapped back through the vertices, give the input list exactly: "the meshlets hold 3 triangles, the
 *   mesh 4"; or "the meshlets do not give the mesh's triangles back: index 5 is 7, not 3", at the first difference.
 */
[[nodiscard]] std::vector<std::string> ValidateMeshlets(const MeshletBuild& build,
                                                        const std::vector<uint32_t>& indices,
                                                        uint32_t vertexCount,
                                                        uint32_t maxVertices,
                                                        uint32_t maxTriangles);

/**
 * @brief   The cone containing every triangle normal of one meshlet.
 *
 * A meshlet is culled when @c dot(axis, viewDir) > cutoff, where @c viewDir
 * points from the camera into the scene.
 */
struct NormalCone final
{
    std::array<float, 3> axis{0.0f, 0.0f, 1.0f};
    float cutoff{1.0f};           ///< 1: kept in almost every view (see ComputeCone).
};

/**
 * @brief   The normal cone of a set of unit triangle normals.
 *
 * @par What must hold
 * The axis is the normalised sum of the normals. The half-angle is set by the normal furthest from the axis: its
 * cosine is the smallest @c dot(axis, n), taken as no more than 1 (a dot of unit normals can round to just past 1, and
 * the root below would then not be a number). If that cosine is positive, the cutoff is the half-angle's sine,
 * @c sqrt(1 - cos*cos). Otherwise the normals span a hemisphere or more, and the cutoff is 1, the largest a dot
 * product of unit vectors can be, so the meshlet is kept in almost every view. Not in every one: seen exactly along
 * its own axis, the dot can round to 1.00000012 and pass, and the meshlet is culled though a triangle faces the camera
 * (measured: Lesson 91's renders/cone_round.out).
 *
 * @warning That last case is the trap. Past 90 degrees the sine comes back
 *          down — sin(150°) is 0.5 — so computing the angle and taking its sine
 *          produces a cutoff the test can pass, and a meshlet with visible
 *          triangles disappears.
 *
 * @details Normals that cancel out, leaving no axis, also get a cutoff of 1.
 */
[[nodiscard]] NormalCone ComputeCone(const std::vector<std::array<float, 3>>& normals);

/**
 * @brief   Whether a meshlet faces entirely away along @p viewDir.
 * @details Strictly greater: a meshlet exactly edge-on is kept, because
 *          conservative is the requirement and exact is the optimisation.
 */
[[nodiscard]] bool ConeCulled(const NormalCone& cone, const std::array<float, 3>& viewDir) noexcept;

} // namespace FRG::MeshShading