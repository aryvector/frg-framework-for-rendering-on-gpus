// StripMesh.hpp - a colleague's index buffer of many triangle strips, drawn in one indexed draw with primitive restart.
// "Each AddStrip ends the strip before it with the restart index, so one draw draws them all, each on its own."
#pragma once
#include <Rasterizer/PrimitiveAssembly.hpp>
#include <cstdint>
#include <vector>

class StripMesh
{
public:
    // Terrain has more than 65,536 vertices, so its index buffer is 32-bit.
    static constexpr VkIndexType kIndexType = VK_INDEX_TYPE_UINT32;
    static inline const uint32_t kRestart = FRG::Rasterizer::RestartIndex(kIndexType);   // the index type's own: 0xFFFFFFFF

    void AddStrip(const std::vector<uint32_t>& strip)
    {
        if (!indices_.empty())
            indices_.push_back(kRestart);                       // end the strip before
        indices_.insert(indices_.end(), strip.begin(), strip.end());
    }
    const std::vector<uint32_t>& Indices() const { return indices_; }

private:
    std::vector<uint32_t> indices_;
};
