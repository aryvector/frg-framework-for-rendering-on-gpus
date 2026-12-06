// A colleague's copy of a ray tracing pipeline's groups, for a tool that writes pipeline descriptions to disk: the four
// stage fields of Vulkan's VkRayTracingShaderGroupCreateInfoKHR, and kUnused, VK_SHADER_UNUSED_KHR's value. Every group
// it writes names kUnused in the fields it does not use.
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

// A group of the type given with every stage field unused: the caller sets the ones it uses.
inline Group Unused(GroupType type)
{
    Group g{};
    g.type = type;
    g.general = g.closestHit = g.anyHit = g.intersection = kUnused;
    return g;
}

inline Group GeneralGroup(uint32_t stage)
{
    Group g = Unused(GroupType::General);
    g.general = stage;
    return g;
}

inline Group TriangleHitGroup(uint32_t closestHit)
{
    Group g = Unused(GroupType::TrianglesHit);
    g.closestHit = closestHit;
    return g;
}

} // namespace colleague
