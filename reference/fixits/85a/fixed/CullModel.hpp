// A colleague's model of GPU culling, on the CPU, which their tests use to say what a frame will draw before it runs:
// the two buffers every frame shares, and what each frame's culling does to them.
#pragma once

#include <vulkan/vulkan.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace colleague
{

constexpr uint32_t kObjects = 64u;
constexpr float kRadius = 0.15f;

// The region objects are culled against: x from minX to maxX, y from minY to maxY.
struct Region
{
    float minX, maxX, minY, maxY;
};

// What stays in GPU memory from frame to frame: room for a command for every object, and the count.
struct CullBuffers
{
    std::array<VkDrawIndirectCommand, kObjects> commands{};
    uint32_t count = 0u;   // 0 when the buffers are made
};

// Object i's centre on the 8 x 8 grid, as Lesson 85's shaders have it.
inline void Centre(uint32_t i, float& x, float& y)
{
    x = -0.875f + 0.25f * float(i % 8u);
    y = -0.875f + 0.25f * float(i / 8u);
}

// Kept when the object's circle reaches the region.
inline bool Kept(uint32_t i, const Region& r)
{
    float x = 0.0f, y = 0.0f;
    Centre(i, x, y);
    const float dx = x - std::clamp(x, r.minX, r.maxX);
    const float dy = y - std::clamp(y, r.minY, r.maxY);
    return std::sqrt(dx * dx + dy * dy) <= kRadius;
}

// One frame's culling, as the culling shader does it: each kept object takes the next slot on the count and writes its
// command there. The count is set to 0 first, every frame, as vkCmdFillBuffer does before the dispatch: the shader only
// adds to it. A slot past the buffer is not written: on the course's GPU a write past a descriptor's range was dropped
// (Lesson 78), and the range here is the whole buffer.
inline void Cull(CullBuffers& b, const Region& r)
{
    b.count = 0u;   // the fill: every frame, before the shader adds to it
    for (uint32_t i = 0; i < kObjects; ++i)
    {
        if (!Kept(i, r)) continue;
        const uint32_t slot = b.count++;
        if (slot < kObjects) b.commands[slot] = {3u, 1u, 0u, i};
    }
}

} // namespace colleague
