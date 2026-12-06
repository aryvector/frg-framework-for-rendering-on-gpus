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
    // Each primitive is written whole, on its own: Lesson 22's count of them, times the vertices each is written as.
    const uint32_t k = topology == Topology::PointList ? 1u
                     : (topology == Topology::LineList || topology == Topology::LineStrip) ? 2u : 3u;
    const bool shares = topology == Topology::LineStrip || topology == Topology::TriangleStrip || topology == Topology::TriangleFan;
    const uint32_t primitives = shares ? (vertexCount < k ? 0u : vertexCount - (k - 1u)) : vertexCount / k;
    return uint64_t(primitives) * k * stride;
}

} // namespace colleague
