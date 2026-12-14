// fixit 87a - "The strip keeps one triangle of three." Run it, read what it reports, and fix CaptureSize.hpp; leave
// main.cpp as it is. main.cpp sizes a buffer with the colleague's BytesFor for each of six draws, then captures the
// draw into it as a GPU does (Lesson 87, Steps 2 and 3): each line or triangle written on its own, whole, and none that
// does not fit. Every primitive must fit, with no byte to spare.
#include "CaptureSize.hpp"

#include <cstdio>

namespace
{
using colleague::Topology;

uint32_t PerPrimitive(Topology t)
{
    return t == Topology::PointList ? 1u : (t == Topology::LineList || t == Topology::LineStrip) ? 2u : 3u;
}

uint32_t Primitives(Topology t, uint32_t n)   // Lesson 22's count
{
    const uint32_t k = PerPrimitive(t);
    if (t == Topology::LineStrip || t == Topology::TriangleStrip || t == Topology::TriangleFan) return n < k ? 0u : n - (k - 1u);
    return n / k;
}
} // namespace

int main()
{
    struct Draw { const char* name; Topology topology; uint32_t vertices; };
    const Draw draws[] = {{"a point list of 3     ", Topology::PointList, 3u},
                          {"a triangle list of 6  ", Topology::TriangleList, 6u},
                          {"a triangle list of 7  ", Topology::TriangleList, 7u},
                          {"a line strip of 4     ", Topology::LineStrip, 4u},
                          {"a triangle strip of 5 ", Topology::TriangleStrip, 5u},
                          {"a triangle fan of 5   ", Topology::TriangleFan, 5u}};
    const uint32_t stride = 16u;
    int wrong = 0;
    for (const Draw& d : draws)
    {
        const uint64_t size = colleague::BytesFor(d.topology, d.vertices, stride);
        const uint64_t primitiveBytes = uint64_t(PerPrimitive(d.topology)) * stride;
        const uint32_t needed = Primitives(d.topology, d.vertices);
        const uint64_t fit = size / primitiveBytes;
        const uint32_t written = fit < needed ? uint32_t(fit) : needed;
        const uint64_t spare = size - uint64_t(written) * primitiveBytes;
        const bool right = written == needed && spare == 0u;
        wrong += right ? 0 : 1;
        std::printf("%s buffer %3llu bytes: %u of %u primitives written, %2llu bytes spare%s\n", d.name,
                    (unsigned long long)size, written, needed, (unsigned long long)spare, right ? "" : "  <- wrong");
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 6 buffers are the wrong size\n", wrong);
    return 1;
}
