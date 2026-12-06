kind: debug
title: The strip keeps one triangle of three
whose: a colleague's capture sizes

A colleague's `CaptureSize.hpp` says how many bytes a transform feedback buffer needs to hold everything one draw
captures, as in Lesson 87. `main.cpp` sizes a buffer with it for six draws, 16 bytes a vertex, then captures each draw
into it the way a GPU does: each line or triangle written on its own, whole, and none that does not fit. It passes
when every primitive is written and no byte is left over. It needs no engine. Fix `CaptureSize.hpp`; leave `main.cpp`
as it is.

@output
The point list and the list of 6 are right. The triangle strip and the fan of 5 vertices each keep 1 triangle of 3,
the line strip of 4 keeps 2 lines of 3, and the triangle list of 7 has 16 bytes it never uses.

@hint1
Lesson 87, Step 2: what did a strip of 5 vertices write, and how many vertices was that?

@hint2
A capture writes primitives, not the draw's vertices: "Individual lines or triangles of a strip or fan primitive will
be extracted and recorded separately." A strip of 5 makes 3 triangles, and each is written whole, 3 vertices: 9
vertices, 144 bytes, where the colleague's 5 vertices give 80, room for 1 triangle. A list of 7 makes 2 triangles; the
seventh vertex belongs to none and is not written, so 112 bytes leaves 16 over. The size is Lesson 22's count of the
primitives times the vertices each is written as, times the stride.

@answer
```
inline uint64_t BytesFor(Topology topology, uint32_t vertexCount, uint32_t stride)
{
    const uint32_t k = topology == Topology::PointList ? 1u
                     : (topology == Topology::LineList || topology == Topology::LineStrip) ? 2u : 3u;
    const bool shares = topology == Topology::LineStrip || topology == Topology::TriangleStrip || topology == Topology::TriangleFan;
    const uint32_t primitives = shares ? (vertexCount < k ? 0u : vertexCount - (k - 1u)) : vertexCount / k;
    return uint64_t(primitives) * k * stride;
}
```

Every buffer now holds its draw exactly. Lesson 87's `CapturedBytes` is the same count, with Lesson 22's
`PrimitiveCount`; and Step 3 showed what a buffer too small does: it keeps the primitives that fit, and only the query
says what was lost.
