#include "Pch.hpp"   // the standard library, for this module (frg/src/RayTracing/Pch.hpp)
#include <RayTracing/AccelerationInputs.hpp>



namespace FRG::RayTracing
{

//@@ step 8
BlasGeometry DescribeTriangles(const TriangleMeshDesc& mesh)
{
    BlasGeometry g;
    g.geometry.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
    g.geometry.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
    g.geometry.flags = mesh.opaque ? VkGeometryFlagsKHR(VK_GEOMETRY_OPAQUE_BIT_KHR) : VkGeometryFlagsKHR(0u);
    VkAccelerationStructureGeometryTrianglesDataKHR& t = g.geometry.geometry.triangles;
    t = VkAccelerationStructureGeometryTrianglesDataKHR{};
    t.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
    t.vertexFormat = mesh.vertexFormat;
    t.vertexData.deviceAddress = mesh.vertexAddress;
    t.vertexStride = mesh.vertexStride;
    t.maxVertex = mesh.vertexCount == 0u ? 0u : mesh.vertexCount - 1u;   // the last vertex's index, not the count
    t.indexType = mesh.indexType;
    t.indexData.deviceAddress = mesh.indexAddress;
    g.range.primitiveCount = mesh.indexCount / 3u;                      // triangles, not indices
    return g;
}

std::vector<std::string> ValidateTriangles(const TriangleMeshDesc& mesh)
{
    std::vector<std::string> problems;
    if (mesh.vertexCount == 0u) problems.push_back("the mesh has no vertices");
    if (mesh.indexCount % 3u != 0u)
        problems.push_back("the index count " + std::to_string(mesh.indexCount) + " is not a multiple of three");
    if (mesh.vertexFormat == VK_FORMAT_R32G32B32_SFLOAT && mesh.vertexStride < 12u)
        problems.push_back("the stride " + std::to_string(mesh.vertexStride) + " is shorter than one vertex, 12 bytes");
    if (mesh.vertexAddress == 0u) problems.push_back("the vertex address is zero");
    if (mesh.indexAddress == 0u) problems.push_back("the index address is zero");
    if (mesh.indexType != VK_INDEX_TYPE_UINT16 && mesh.indexType != VK_INDEX_TYPE_UINT32)
        problems.push_back("the index type is neither VK_INDEX_TYPE_UINT16 nor VK_INDEX_TYPE_UINT32");
    return problems;
}
//@@ end

//@@ step 9
VkTransformMatrixKHR ToTransformMatrix(const std::array<float, 16>& columnMajor)
{
    VkTransformMatrixKHR t{};
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c) t.matrix[r][c] = columnMajor[c * 4 + r];   // row r, column c
    return t;
}

std::optional<VkAccelerationStructureInstanceKHR> MakeInstance(const AsInstanceDesc& desc)
{
    if (desc.blas == 0u || desc.customIndex >= (1u << 24) || desc.sbtOffset >= (1u << 24) || desc.flags > 0xFFu)
        return std::nullopt;
    VkAccelerationStructureInstanceKHR i{};
    i.transform = ToTransformMatrix(desc.transform);
    i.instanceCustomIndex = desc.customIndex;
    i.mask = desc.mask;
    i.instanceShaderBindingTableRecordOffset = desc.sbtOffset;
    i.flags = desc.flags;
    i.accelerationStructureReference = desc.blas;
    return i;
}
//@@ end

} // namespace FRG::RayTracing
