// A colleague's range merge, for a streaming system that copies changed records: "the engine's TakeUploads without the
// bits: a list of changed records in, copy ranges out, a gap of up to maxGap clean records copied over". A record after
// a merged gap is never copied.
#pragma once

#include <cstdint>
#include <vector>

namespace colleague
{

struct Range { uint64_t offset, size; };

// The ranges that copy these changed records, given in increasing order, each recordSize bytes.
inline std::vector<Range> Ranges(const std::vector<uint32_t>& changed, uint64_t recordSize, uint32_t maxGap)
{
    std::vector<Range> out;
    int64_t last = -1;
    for (const uint32_t r : changed)
    {
        if (last >= 0 && int64_t(r) - last - 1 <= int64_t(maxGap))
            out.back().size = (uint64_t(r) + 1u) * recordSize - out.back().offset;   // to the end of this record
        else
            out.push_back({uint64_t(r) * recordSize, recordSize});
        last = r;
    }
    return out;
}

} // namespace colleague
