// A colleague's hit region, for a table of three hit records, one an arrow. The writer puts record k at
// hitOffset + k x recordStride; the trace is given the region HitRegion returns. On a GPU with 32-byte handles, a handle
// alignment of 32 and a base alignment of 64, the second arrow runs the third hit group, and the third arrow none.
#pragma once

#include <cstdint>

namespace colleague
{

struct Limits { uint32_t handleSize, handleAlignment, baseAlignment; };
struct Region { uint64_t offset, stride, size; };   // offset from the table's start, as the trace will be given it

// A record's stride: the handle rounded up to the handle alignment. The writer uses this.
inline uint64_t RecordStride(const Limits& l)
{
    return (uint64_t(l.handleSize) + l.handleAlignment - 1u) / l.handleAlignment * l.handleAlignment;
}

// The hit region the trace is given: where the records start, the stride between them, and their bytes.
inline Region HitRegion(const Limits& l, uint64_t hitOffset, uint32_t records)
{
    const uint64_t stride = RecordStride(l);          // the stride the records were written at
    return {hitOffset, stride, records * stride};
}

} // namespace colleague
