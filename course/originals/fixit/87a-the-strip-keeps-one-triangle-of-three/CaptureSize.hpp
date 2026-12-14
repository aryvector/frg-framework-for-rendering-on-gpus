// A colleague's sizing of transform feedback buffers, for Lesson 87's captures: how many bytes a buffer needs to hold
// everything one draw captures, at `stride` bytes a vertex.
#pragma once

#include <cstdint>

namespace colleague
{

enum class Topology { PointList, LineList, LineStrip, TriangleList, TriangleStrip, TriangleFan };

// The bytes a capture of a draw of `vertexCount` vertices writes.
inline uint64_t BytesFor(Topology topology, uint32_t vertexCount, uint32_t stride)
{
    (void)topology;   // every vertex of the draw is captured once
    return uint64_t(vertexCount) * stride;
}

} // namespace colleague
