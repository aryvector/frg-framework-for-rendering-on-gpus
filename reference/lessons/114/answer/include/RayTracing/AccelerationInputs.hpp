/**
 * @file    AccelerationInputs.hpp
 * @brief   The inputs an acceleration structure build needs, filled in correctly.
 * @details Design discussion: lessons/114-acceleration-structure-basics.html
 *
 * A ray tracing build is driven by a handful of structs whose fields each have a
 * precise meaning in the specification, and most wrong values are not errors:
 * they build something, just not what you meant. Lesson 114 measured each one on
 * the course's GPU (lavapipe, a software GPU); validation layer 1.4.357 reported
 * only the misaligned scratch.
 */
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

namespace FRG::RayTracing
{

/// @brief One indexed triangle mesh, already in device memory.
struct TriangleMeshDesc final
{
    VkDeviceAddress vertexAddress{0u};
    uint32_t        vertexCount{0u};
    VkDeviceSize    vertexStride{0u};
    VkFormat        vertexFormat{VK_FORMAT_R32G32B32_SFLOAT};
    VkDeviceAddress indexAddress{0u};
    uint32_t        indexCount{0u};
    VkIndexType     indexType{VK_INDEX_TYPE_UINT32};
    bool            opaque{true};
};

/// @brief What one bottom-level build needs for one mesh.
struct BlasGeometry final
{
    VkAccelerationStructureGeometryKHR       geometry{};   ///< sType is set by DescribeTriangles.
    VkAccelerationStructureBuildRangeInfoKHR range{};
};

/**
 * @brief   The geometry and build range for @p mesh.
 *
 * @par What must hold
 * The triangles data holds the vertex format, address and stride, and the index type
 * and address, of @p mesh. The specification (1.3.275): maxVertex "is the highest
 * index of a vertex that will be addressed by a build command using this structure";
 * later versions define it as the number of vertices minus one. For a mesh that
 * uses its last vertex, vertexCount - 1 is both; it is 0 for a mesh with no
 * vertices (which ValidateTriangles reports).
 * primitiveCount, for triangles, "is the number of triangles to be built", so
 * indexCount / 3. An opaque mesh has VK_GEOMETRY_OPAQUE_BIT_KHR, which lets rays skip
 * any-hit shaders. The range's offsets and firstVertex are 0.
 *
 * @warning Both counts are easy to get wrong by one step: the vertex count for
 *          maxVertex, the index count for primitiveCount. Measured (Lesson 114):
 *          neither changed the picture or drew a word from validation layer
 *          1.4.357.
 *          The index count builds three times the triangles, from indices past
 *          the mesh's (in the measurement, zeros in a padded buffer; past the end
 *          of a buffer, what is read is undefined).
 */
[[nodiscard]] BlasGeometry DescribeTriangles(const TriangleMeshDesc& mesh);

/**
 * @brief   Every way @p mesh cannot describe indexed triangles, one sentence each,
 *          in this order:
 *          "the mesh has no vertices";
 *          "the index count 7 is not a multiple of three";
 *          "the stride 8 is shorter than one vertex, 12 bytes" (checked for
 *          VK_FORMAT_R32G32B32_SFLOAT, whose vertex is 12 bytes; other formats'
 *          strides are not checked; this is the engine's rule, not the
 *          specification's, which asks that the stride be a multiple of the size
 *          of the format's smallest component, VUID-...-vertexStride-03735: a
 *          stride of 8 meets that rule and is refused here; a stride of 14
 *          breaks it and is not reported);
 *          "the vertex address is zero"; "the index address is zero";
 *          "the index type is neither VK_INDEX_TYPE_UINT16 nor VK_INDEX_TYPE_UINT32"
 *          (the specification also allows VK_INDEX_TYPE_NONE_KHR, triangles
 *          without indices; this mesh is indexed).
 *          Empty when the mesh can be built.
 */
[[nodiscard]] std::vector<std::string> ValidateTriangles(const TriangleMeshDesc& mesh);

/**
 * @brief   A 4x4 matrix stored column by column, as GLSL and most maths
 *          libraries store it, as the 3x4 "row-major affine transformation
 *          matrix" the specification requires: matrix[r][c] is columnMajor[c * 4 + r],
 *          for rows 0 to 2 and columns 0 to 3. The fourth row, (0, 0, 0, 1) for an
 *          affine matrix, is not kept.
 *
 * @warning Copying the first twelve floats across is the classic bug: it
 *          transposes the rotation, so a turned instance turns the other way, and it
 *          loses the translation, which in column-major order is the fourth
 *          column, floats 12 to 14, never copied. Measured (Lesson 114): all three
 *          instances at the centre, the second and third turned the other way,
 *          and validation layer 1.4.357 reported nothing.
 */
[[nodiscard]] VkTransformMatrixKHR ToTransformMatrix(const std::array<float, 16>& columnMajor);

/// @brief One instance of a bottom-level structure in the top level.
struct AsInstanceDesc final
{
    std::array<float, 16>      transform{};   ///< Column-major 4x4.
    uint32_t                   customIndex{0u};
    uint8_t                    mask{0xFFu};
    uint32_t                   sbtOffset{0u};
    VkGeometryInstanceFlagsKHR flags{0u};
    VkDeviceAddress            blas{0u};
};

/**
 * @brief   The packed instance record, or nothing if a value does not fit.
 *
 * @details The transform through ToTransformMatrix; the custom index, mask, binding
 *          table offset and flags into their fields; the BLAS's device address as
 *          accelerationStructureReference. instanceCustomIndex and the shader binding
 *          table offset are 24-bit fields and flags 8 bits. A C++ bitfield silently
 *          keeps the low bits of a value too large, so an index of 16,777,216
 *          becomes 0, and the ray reports another object (measured, Lesson 114).
 *          Refused: a custom index or offset of 2^24 or more, flags above 0xFF, and
 *          a BLAS address of 0. The specification allows 0, an inactive instance
 *          that no ray hits; the engine refuses it, because a 0 here is far more
 *          often a BLAS never built than a choice, and the object would vanish
 *          without a word.
 */
[[nodiscard]] std::optional<VkAccelerationStructureInstanceKHR> MakeInstance(const AsInstanceDesc& desc);

/// @brief @p value rounded up to a multiple of @p alignment, as scratch memory's
///        address must be, to minAccelerationStructureScratchOffsetAlignment (8 on
///        the course's GPU; the specification allows up to 256). A multiple stays
///        as it is.
/// @pre   @p alignment is a power of two, as the specification requires that limit
///        to be: (value + alignment - 1) with the low bits cleared.
[[nodiscard]] constexpr VkDeviceSize AlignUp(VkDeviceSize value, VkDeviceSize alignment) noexcept;

//----------------------------------------------------------------------------
// AlignUp is constexpr, so its definition must be visible wherever it is used:
// it belongs here, in the header, like a template's.
//----------------------------------------------------------------------------

//@@ step 10
constexpr VkDeviceSize AlignUp(VkDeviceSize value, VkDeviceSize alignment) noexcept
{
    return (value + alignment - 1u) & ~(alignment - 1u);
}
//@@ end

} // namespace FRG::RayTracing