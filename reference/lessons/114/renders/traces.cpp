// Lesson 114's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 114 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/src/RayTracing/AccelerationInputs.cpp, or AlignUp in answer/include's header),
// which is linked first, so the answer's definitions are what runs. Nothing here needs a GPU: what the driver made of
// each input is renders/make.out's.
#include <RayTracing/AccelerationInputs.hpp>
#include "trace_support.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

using namespace FRG::RayTracing;

namespace
{
using Sentences = std::vector<std::string>;
// The tests' quad (Test114AccelerationInputs.cpp, Quad()): 4 vertices, 6 indices, two made-up addresses.
TriangleMeshDesc Quad()
{
    TriangleMeshDesc m;
    m.vertexAddress = 0x10000u; m.vertexCount = 4u; m.vertexStride = 12u;
    m.indexAddress = 0x20000u; m.indexCount = 6u;
    return m;
}
bool Rows(const VkTransformMatrixKHR& t, const float (&want)[3][4])
{
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c)
            if (t.matrix[r][c] != want[r][c]) return false;
    return true;
}
// The tests' turn (TurnAndMove()) converted, and its first twelve floats copied as they lie.
const float kTurned[3][4] = {{0.f, -1.f, 0.f, 5.f}, {1.f, 0.f, 0.f, 6.f}, {0.f, 0.f, 1.f, 7.f}};
const float kCopied[3][4] = {{0.f, 1.f, 0.f, 0.f}, {-1.f, 0.f, 0.f, 0.f}, {0.f, 0.f, 1.f, 0.f}};
const char* kSix[] = {"the mesh has no vertices", "the index count 5 is not a multiple of three",
                      "the stride 4 is shorter than one vertex, 12 bytes", "the vertex address is zero",
                      "the index address is zero",
                      "the index type is neither VK_INDEX_TYPE_UINT16 nor VK_INDEX_TYPE_UINT32"};
} // namespace

// ---- Step 1 and Step 4: the arrow's counts (7 vertices, 9 indices: maxVertex 6, primitiveCount 3)

TRACE(byhand_step4)
{
    TriangleMeshDesc m;
    m.vertexAddress = 0x10000u; m.vertexCount = 7u; m.vertexStride = 12u; m.indexAddress = 0x20000u; m.indexCount = 9u;
    const BlasGeometry g = DescribeTriangles(m);
    CHECK(g.geometry.geometry.triangles.maxVertex == 6u);
    CHECK(g.range.primitiveCount == 3u);
    WRONG("max_count", g.geometry.geometry.triangles.maxVertex == 7u);
    WRONG("primitives_as_indices", g.range.primitiveCount == 9u);
}

// Step 4's Deeper: the arrow reads vertices 0 to 6 (7 of them) and its largest index is 6 (measure114.cpp kIndices).
// 10418: vertices read <= maxVertex + 1; 10774: maxVertex >= firstVertex + largest index. 5 breaks both, 7 neither.
TRACE(byhand_deeper_step4)
{
    const uint32_t idx[] = {0u, 1u, 2u, 3u, 4u, 5u, 5u, 4u, 6u};
    uint32_t largest = 0u;
    for (uint32_t i : idx) largest = i > largest ? i : largest;
    const uint32_t read = largest + 1u, firstVertex = 0u;
    CHECK(read == 7u && largest == 6u);
    CHECK(!(read <= 5u + 1u) && !(5u >= firstVertex + largest));
    CHECK(read <= 7u + 1u && 7u >= firstVertex + largest);
}

// ---- Step 5: 16,777,216 through the 24-bit field keeps its low 24 bits, all zeros

TRACE(byhand_step5)
{
    CHECK(16777216u == (1u << 24));
    VkAccelerationStructureInstanceKHR r{};
    const uint32_t v = 1u << 24;
    r.instanceCustomIndex = v;
    CHECK(r.instanceCustomIndex == 0u);
    r.instanceCustomIndex = v + 2u;
    CHECK(r.instanceCustomIndex == 2u);
}

// ---- Step 8: the geometry and its check

TRACE(step8)
{
    TriangleMeshDesc m;   // vertexFormat VK_FORMAT_R32G32B32_SFLOAT, indexType VK_INDEX_TYPE_UINT32, opaque; the rest 0
    CHECK(m.vertexFormat == VK_FORMAT_R32G32B32_SFLOAT && m.indexType == VK_INDEX_TYPE_UINT32 && m.opaque);
    CHECK(m.vertexAddress == 0u && m.vertexCount == 0u && m.vertexStride == 0u && m.indexAddress == 0u && m.indexCount == 0u);
    m.vertexAddress = 0x10000u; m.vertexCount = 7u; m.vertexStride = 12u;   // the arrow's 7 vertices, 12 bytes apart
    m.indexAddress = 0x20000u; m.indexCount = 9u;                           // and its 9 indices
    BlasGeometry g = DescribeTriangles(m);
    // g.geometry: sType VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR,
    //     geometryType VK_GEOMETRY_TYPE_TRIANGLES_KHR, flags VK_GEOMETRY_OPAQUE_BIT_KHR
    // g.geometry.geometry.triangles: sType VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR,
    //     vertexFormat VK_FORMAT_R32G32B32_SFLOAT, vertexData 0x10000, vertexStride 12, maxVertex 6,
    //     indexType VK_INDEX_TYPE_UINT32, indexData 0x20000; pNext and transformData 0
    // g.range: primitiveCount 3; primitiveOffset, firstVertex and transformOffset 0
    CHECK(g.geometry.sType == VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR);
    CHECK(g.geometry.geometryType == VK_GEOMETRY_TYPE_TRIANGLES_KHR);
    CHECK(g.geometry.flags == VK_GEOMETRY_OPAQUE_BIT_KHR);
    CHECK(g.geometry.geometry.triangles.sType == VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR);
    CHECK(g.geometry.geometry.triangles.vertexFormat == VK_FORMAT_R32G32B32_SFLOAT);
    CHECK(g.geometry.geometry.triangles.vertexData.deviceAddress == 0x10000u);
    CHECK(g.geometry.geometry.triangles.vertexStride == 12u);
    CHECK(g.geometry.geometry.triangles.maxVertex == 6u);
    CHECK(g.geometry.geometry.triangles.indexType == VK_INDEX_TYPE_UINT32);
    CHECK(g.geometry.geometry.triangles.indexData.deviceAddress == 0x20000u);
    CHECK(g.geometry.geometry.triangles.pNext == nullptr && g.geometry.geometry.triangles.transformData.deviceAddress == 0u);
    CHECK(g.range.primitiveCount == 3u);
    CHECK(g.range.primitiveOffset == 0u && g.range.firstVertex == 0u && g.range.transformOffset == 0u);
    std::vector<std::string> p = ValidateTriangles(m);   // p: empty, nothing wrong
    CHECK(p.empty());
    m.vertexStride = 8u; m.indexCount = 7u;              // m: a stride of 8, 7 indices
    p = ValidateTriangles(m);   // p: "the index count 7 is not a multiple of three",
                                //    "the stride 8 is shorter than one vertex, 12 bytes"
    CHECK((p == Sentences{"the index count 7 is not a multiple of three", "the stride 8 is shorter than one vertex, 12 bytes"}));
}

// Step 8's table of further cases, a row each, on the tests' quad.
TRACE(byhand_step8_table)
{
    TriangleMeshDesc m = Quad(); m.vertexCount = 0u;
    CHECK(DescribeTriangles(m).geometry.geometry.triangles.maxVertex == 0u);
    CHECK((ValidateTriangles(m) == Sentences{"the mesh has no vertices"}));
    WRONG("max_wraps", DescribeTriangles(m).geometry.geometry.triangles.maxVertex == 4294967295u);
    m = Quad(); m.opaque = false;
    CHECK(DescribeTriangles(m).geometry.flags == 0u);
    m = Quad();
    CHECK(DescribeTriangles(m).range.primitiveCount == 2u && DescribeTriangles(m).geometry.geometry.triangles.maxVertex == 3u);
    CHECK(ValidateTriangles(m).empty());
    m = Quad(); m.vertexAddress = 0u;
    CHECK((ValidateTriangles(m) == Sentences{"the vertex address is zero"}));
    m = Quad(); m.indexAddress = 0u;
    CHECK((ValidateTriangles(m) == Sentences{"the index address is zero"}));
    for (VkIndexType t : {VK_INDEX_TYPE_NONE_KHR, VK_INDEX_TYPE_UINT8_EXT})
    {
        m = Quad(); m.indexType = t;
        CHECK((ValidateTriangles(m) == Sentences{"the index type is neither VK_INDEX_TYPE_UINT16 nor VK_INDEX_TYPE_UINT32"}));
    }
    m = Quad(); m.indexType = VK_INDEX_TYPE_UINT16;
    CHECK(ValidateTriangles(m).empty());
    m = Quad(); m.vertexFormat = VK_FORMAT_R32G32_SFLOAT; m.vertexStride = 8u;
    CHECK(ValidateTriangles(m).empty());
    m = Quad(); m.vertexStride = 12u;
    CHECK(ValidateTriangles(m).empty());
    m = Quad(); m.vertexFormat = VK_FORMAT_R32G32B32A32_SFLOAT; m.vertexStride = 16u; m.indexType = VK_INDEX_TYPE_UINT16;
    const BlasGeometry g = DescribeTriangles(m);
    CHECK(g.geometry.geometry.triangles.vertexFormat == VK_FORMAT_R32G32B32A32_SFLOAT);
    CHECK(g.geometry.geometry.triangles.vertexStride == 16u && g.geometry.geometry.triangles.indexType == VK_INDEX_TYPE_UINT16);
    // the six faults at once: all six sentences, in the header's order
    TriangleMeshDesc six;
    six.vertexStride = 4u; six.indexCount = 5u; six.indexType = VK_INDEX_TYPE_UINT8_EXT;
    const Sentences all = ValidateTriangles(six);
    CHECK(all.size() == 6u);
    for (size_t k = 0; k < 6u && k < all.size(); ++k) CHECK(all[k] == kSix[k]);
    WRONG("first_only", (ValidateTriangles(six) == Sentences{"the mesh has no vertices"}));
}

// Step 8's By hand: a stride of 14 for VK_FORMAT_R32G32B32_SFLOAT is not reported (renders/stride14.out)
TRACE(byhand_step8)
{
    TriangleMeshDesc m = Quad(); m.vertexStride = 14u;
    CHECK(ValidateTriangles(m).empty());
    CHECK(14u % 4u != 0u);   // the smallest component of R32G32B32_SFLOAT is a 4-byte float: 14 is no multiple of it
    m.vertexStride = 8u;
    CHECK((ValidateTriangles(m) == Sentences{"the stride 8 is shorter than one vertex, 12 bytes"}));
    CHECK(8u % 4u == 0u);
}

// ---- Step 9: the instances

TRACE(step9)
{
    std::array<float, 16> turn = {0, 1, 0, 0,  -1, 0, 0, 0,  0, 0, 1, 0,  5, 6, 7, 1};
    // column by column: a turn of 90 degrees about z, then a move to (5, 6, 7)
    VkTransformMatrixKHR t = ToTransformMatrix(turn);   // t.matrix: rows (0, -1, 0, 5), (1, 0, 0, 6), (0, 0, 1, 7)
    CHECK(Rows(t, kTurned));
    WRONG("twelve_copied", Rows(t, kCopied));
    AsInstanceDesc d;                                   // d: mask 0xFF, everything else 0
    CHECK(d.mask == 0xFFu && d.customIndex == 0u && d.sbtOffset == 0u && d.flags == 0u && d.blas == 0u);
    d.transform = turn; d.customIndex = 42u; d.blas = 0xABC00u;   // d: the turn, custom index 42, a BLAS at 0xABC00
    std::optional<VkAccelerationStructureInstanceKHR> i = MakeInstance(d);
    // i holds a record: transform t, instanceCustomIndex 42, mask 0xFF, offset 0, flags 0,
    //     accelerationStructureReference 0xABC00
    CHECK(i.has_value());
    CHECK(i && Rows(i->transform, kTurned));
    CHECK(i && i->instanceCustomIndex == 42u && i->mask == 0xFFu && i->instanceShaderBindingTableRecordOffset == 0u);
    CHECK(i && i->flags == 0u && i->accelerationStructureReference == 0xABC00u);
    d.customIndex = 1u << 24;   // d: custom index 16,777,216, one past the largest 24-bit value
    i = MakeInstance(d);        // i: empty
    CHECK(!i.has_value());
    WRONG("index_gt", i.has_value() && i->instanceCustomIndex == 0u);
}

// Step 9's table of further cases.
TRACE(byhand_step9_table)
{
    AsInstanceDesc d; d.blas = 0x1000u;
    d.customIndex = (1u << 24) - 1u;
    CHECK(MakeInstance(d).has_value() && MakeInstance(d)->instanceCustomIndex == 16777215u);
    d.customIndex = 0u; d.sbtOffset = 1u << 24;
    CHECK(!MakeInstance(d).has_value());
    d.sbtOffset = (1u << 24) - 1u;
    CHECK(MakeInstance(d).has_value() && MakeInstance(d)->instanceShaderBindingTableRecordOffset == 16777215u);
    d.sbtOffset = 0u; d.flags = 0x100u;
    CHECK(!MakeInstance(d).has_value());
    WRONG("flags_unchecked", MakeInstance(d).has_value() && MakeInstance(d)->flags == 0u);
    d.flags = 0xFFu;
    CHECK(MakeInstance(d).has_value() && MakeInstance(d)->flags == 0xFFu);
    d.flags = 0u; d.blas = 0u; d.customIndex = 1u;
    CHECK(!MakeInstance(d).has_value());
    // the tests' record: 42, mask 0x0F, offset 3, the cull-disable flag, a BLAS at 0xABC00
    AsInstanceDesc e; e.customIndex = 42u; e.mask = 0x0Fu; e.sbtOffset = 3u; e.blas = 0xABC00u;
    e.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
    const auto r = MakeInstance(e);
    CHECK(r && r->mask == 0x0Fu && r->instanceShaderBindingTableRecordOffset == 3u);
    CHECK(r && r->flags == VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR);
}

// ---- Step 10: AlignUp

TRACE(step10)
{
    VkDeviceSize a = AlignUp(1u, 128u);     // a: 128, the next multiple of 128
    VkDeviceSize b = AlignUp(128u, 128u);   // b: 128: a multiple stays
    VkDeviceSize c = AlignUp(129u, 128u);   // c: 256
    CHECK(a == 128u && b == 128u && c == 256u);
    WRONG("one_too_far", b == 256u);
}

// Step 10's table and By hand.
TRACE(byhand_step10)
{
    CHECK(AlignUp(0u, 128u) == 0u);
    CHECK(AlignUp(1000u, 8u) == 1000u);
    CHECK(AlignUp(1001u, 8u) == 1008u);
    CHECK(AlignUp(5u, 1u) == 5u);
    CHECK(AlignUp(300u, 256u) == 512u);
    CHECK(AlignUp(0x10000000001ull, 0x100u) == 0x10000000100ull);
    WRONG("mask32", AlignUp(0x10000000001ull, 0x100u) == 0x100u);
}
