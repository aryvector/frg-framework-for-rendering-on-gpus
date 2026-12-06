// A colleague's plan of a frame's acceleration structure work, for a renderer whose meshes deform and whose instances
// move: which updates to record, in order. After a mesh is stretched, the rays still miss its new triangles.
#pragma once

#include <string>
#include <vector>

namespace colleague
{

// The updates to record this frame, in order: "refit the BLAS", "update the TLAS".
inline std::vector<std::string> PlanUpdates(bool meshChanged, bool instanceMoved)
{
    std::vector<std::string> steps;
    if (meshChanged) steps.push_back("refit the BLAS");
    if (meshChanged || instanceMoved) steps.push_back("update the TLAS");
    return steps;
}

} // namespace colleague
