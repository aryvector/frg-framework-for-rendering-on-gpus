// A colleague's mesh shader finds its meshlet from its group's place in the launch. This is the same arithmetic in
// C++, which their tests use to check a launch before it is drawn:
//
//     const uint id = MeshletOf(gl_WorkGroupID.x, gl_WorkGroupID.y, gl_NumWorkGroups.x);
//     if (id >= meshletCount) return;   // a group past the last meshlet
#pragma once

#include <cstdint>

namespace colleague
{

// The x limit of a launch on the GPU they target: "the widest a row can be".
constexpr uint32_t kRowWidth = 1000u;

// The meshlet of the group at (x, y) in a launch launchX groups wide.
inline uint32_t MeshletOf(uint32_t x, uint32_t y, uint32_t launchX)
{
    return x + y * launchX;   // a row is as wide as the launch, not as wide as the limit
}

} // namespace colleague
