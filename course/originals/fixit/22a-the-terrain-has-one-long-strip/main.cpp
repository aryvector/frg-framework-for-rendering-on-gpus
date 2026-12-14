// fixit 22a - "One draw, many strips." Run it, read what it reports, and fix StripMesh.hpp.
// main.cpp joins three rows of terrain, each a triangle strip, into one index buffer, then asks your Lesson 22 code what
// a GPU would make of it: where primitive restart cuts it into strips, and which vertices each strip's triangles read.
#include "StripMesh.hpp"
#include <cstdio>
#include <vector>

int main()
{
    // Three rows of terrain: 4, 4 and 5 vertices, 13 in all (numbered 0 to 12).
    StripMesh mesh;
    mesh.AddStrip({0, 1, 2, 3});
    mesh.AddStrip({4, 5, 6, 7});
    mesh.AddStrip({8, 9, 10, 11, 12});
    const std::vector<uint32_t>& indices = mesh.Indices();
    const auto runs = FRG::Rasterizer::SplitAtRestart(indices, StripMesh::kIndexType);
    bool ok = runs.size() == 3u;
    std::printf("%zu indices; primitive restart cuts them into %zu strip(s), expected 3\n", indices.size(), runs.size());
    for (const FRG::Rasterizer::IndexRun& run : runs)
    {
        const uint32_t triangles = FRG::Rasterizer::PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, run.count);
        std::printf("  a strip of %u indices: %u triangles\n", run.count, triangles);
        for (uint32_t t = 0; t < triangles; ++t)
            for (const uint32_t v : FRG::Rasterizer::PrimitiveVertices(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, run.count, t))
                if (indices[run.first + v] > 12u)
                {
                    std::printf("    triangle %u reads vertex %u: the mesh has 13\n", t, indices[run.first + v]);
                    ok = false;
                }
    }
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
