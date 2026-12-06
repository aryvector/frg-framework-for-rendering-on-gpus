// A colleague's copy of a ray tracing pipeline's groups, for a tool that writes pipeline descriptions to disk: the four
// stage fields of Vulkan's VkRayTracingShaderGroupCreateInfoKHR, and kUnused, VK_SHADER_UNUSED_KHR's value. Every group
// it writes names stage 0 in the fields it does not use.
#pragma once

#include <cstdint>

namespace colleague
{

inline constexpr uint32_t kUnused = ~0u;                         // VK_SHADER_UNUSED_KHR
enum class GroupType { General, TrianglesHit };

struct Group
{
    GroupType type{GroupType::General};
    uint32_t general{0u}, closestHit{0u}, anyHit{0u}, intersection{0u};
};

inline Group GeneralGroup(uint32_t stage)
{
    Group g{};
    g.type = GroupType::General;
    g.general = stage;
    return g;
}

inline Group TriangleHitGroup(uint32_t closestHit)
{
    Group g{};
    g.type = GroupType::TrianglesHit;
    g.closestHit = closestHit;
    return g;
}

} // namespace colleague
