// A colleague's mesh pool: meshes appended to one vertex array and one index array, each mesh's indices counted from
// its own first vertex, and the indexed indirect command that draws each.
#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <vector>

namespace colleague
{

struct Vertex { float x, y; };

class MeshPool
{
public:
    // Appends a mesh; returns the command that draws it, as instance @p instance.
    VkDrawIndexedIndirectCommand Add(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices, uint32_t instance)
    {
        VkDrawIndexedIndirectCommand c{};
        c.indexCount = static_cast<uint32_t>(indices.size());
        c.instanceCount = 1u;
        c.firstIndex = static_cast<uint32_t>(indices_.size());   // where this mesh's indices begin
        c.vertexOffset = static_cast<int32_t>(vertices_.size()); // added to each: the mesh's first vertex in the pool
        c.firstInstance = instance;
        vertices_.insert(vertices_.end(), vertices.begin(), vertices.end());
        indices_.insert(indices_.end(), indices.begin(), indices.end());
        return c;
    }

    const std::vector<Vertex>& Vertices() const { return vertices_; }
    const std::vector<uint32_t>& Indices() const { return indices_; }

private:
    std::vector<Vertex> vertices_;
    std::vector<uint32_t> indices_;
};

} // namespace colleague
