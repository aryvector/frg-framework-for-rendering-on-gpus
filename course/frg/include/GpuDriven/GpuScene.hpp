/**
 * @file    GpuScene.hpp
 * @brief   Per-object records the GPU reads, and the layout rules they obey: where a shader puts each member of a
 *          struct in a buffer, how many records a buffer holds for it, and every way a C++ struct disagrees.
 * @details Design discussion: lessons/88-the-gpu-scene-representation.html
 *
 *          A shader and C++ describe the same bytes in two languages. GLSL places a buffer's struct by its block's
 *          rules, std430 or std140; C++ by its own. The sizes agree: 4 bytes a scalar, and 8, 12, 16 and 64 for a
 *          vec2, vec3, vec4 and mat4, as for a C++ float array of as many. The alignments do not: GLSL aligns a vec2 to
 *          8 and a vec3, vec4 and mat4 to 16, where a C++ float array aligns to 4; and a struct is rounded up to its
 *          largest alignment, so an array of them can step by more than a C++ struct with the same members. Nothing
 *          checks this at run time: validation layer 1.4.357 reported no error, and every record after the first is
 *          read from the wrong place (Lesson 88, Step 4).
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace FRG::GpuDriven
{

/// @brief The GLSL member types a scene record uses.
enum class GlslType
{
    Float, Int, Uint,
    Vec2, Vec3, Vec4,
    Mat4,
};

/// @brief The rules of a buffer block: layout(std430) or layout(std140).
enum class BlockRules
{
    Std430,
    Std140,
};

/// @brief Where one member sits in a struct.
struct StructMember final
{
    uint32_t offset{0u};
    uint32_t size{0u};
    uint32_t alignment{0u};
};

/// @brief A whole struct's layout.
struct StructLayout final
{
    std::vector<StructMember> members;
    uint32_t size{0u};        ///< Rounded up to @c alignment: the stride of an array of the struct.
    uint32_t alignment{0u};   ///< The largest member alignment; under std140, at least 16.
};

/**
 * @brief   The layout of a struct with the given members, in order, under the block's rules.
 *
 * @par What must hold
 * Each member's size and alignment: scalars 4 and 4; @c vec2 8 and 8; @c vec3 12 and **16**; @c vec4 16 and 16;
 * @c mat4 64 and 16. Each member sits at the running offset rounded up to its alignment, and the offset moves on by its
 * size. The struct's alignment is the largest member's, under std140 rounded up to 16; its size is the end of its last
 * member rounded up to that alignment. An empty struct has size 0 and alignment 4 (std430) or 16 (std140).
 */
[[nodiscard]] StructLayout LayoutStruct(const std::vector<GlslType>& members, BlockRules rules = BlockRules::Std430);

/// @brief   The stride between consecutive elements of an array of the struct: its size, already rounded.
[[nodiscard]] constexpr uint32_t ArrayStride(const StructLayout& layout) noexcept
{
    return layout.size;
}

/**
 * @brief   How many records a buffer of @p bufferBytes holds for a shader that declares them as @p layout: what
 *          the shader's length() returns for an unsized array of them that starts at the buffer's first byte.
 * @details Whole records only: the remainder is not a record. A layout of size 0 holds none.
 */
[[nodiscard]] uint64_t RecordsInBuffer(uint64_t bufferBytes, const StructLayout& layout) noexcept;

/**
 * @brief   Every way a C++ struct's layout disagrees with the GLSL one.
 *
 * @param   cppOffsets  @c offsetof for each member, in the same order.
 * @param   cppSize     @c sizeof the C++ struct.
 *
 * @par What to check
 * - The member counts differ: "C++ has 5 members, the shader 6".
 * - For each member both have, the offsets differ: "member 1: C++ puts it at 12, the shader at 16".
 * - The sizes differ: "C++ steps by 92 bytes, the shader by 96: element 0 is read right, element 1 from 4 bytes off,
 *   and each later one 4 bytes further"; when C++ is larger, "... from 4 bytes off" the same way, the difference as a
 *   positive number of bytes. "element 0 is read right, " only when nothing above was reported: with a count or an
 *   offset that differs, element 0 is read wrong too, and the message goes straight to "element 1 from ...".
 */
[[nodiscard]] std::vector<std::string> CompareLayout(const StructLayout& glsl, const std::vector<uint32_t>& cppOffsets,
                                                     uint32_t cppSize);

/**
 * @brief   One object in the GPU scene, laid out to match this GLSL declaration:
 *
 * @code
 * struct ObjectRecord {
 *     mat4  transform;      //  0
 *     vec3  boundsCentre;   // 64
 *     float boundsRadius;   // 76  fills the vec3's fourth slot
 *     uint  firstVertex;    // 80
 *     uint  vertexCount;    // 84
 *     uint  material;       // 88
 * };                        // 96: rounded up to 16
 * @endcode
 *
 * The explicit padding is the whole point. Without it this struct is 92 bytes, the GPU steps through the array in
 * 96-byte strides, and every object after the first reads four bytes further off than the one before (Lesson 88,
 * Step 4).
 */
struct ObjectRecord final
{
    float    transform[16];   ///< column-major, as GLSL's mat4: the translation in elements 12 to 14
    float    boundsCentre[3];
    float    boundsRadius;
    uint32_t firstVertex;
    uint32_t vertexCount;
    uint32_t material;
    uint32_t pad0;           ///< Rounds the record to 96 bytes, as the shader does.
};
static_assert(sizeof(ObjectRecord) == 96u, "ObjectRecord must match its std430 stride");

} // namespace FRG::GpuDriven