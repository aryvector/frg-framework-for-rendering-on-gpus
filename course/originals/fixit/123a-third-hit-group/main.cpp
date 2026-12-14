// fixit 123a - "The second arrow runs the third hit group." Run it, read what it reports, and fix Table.hpp; leave
// main.cpp as it is. main.cpp writes three hit records as the writer does, at hitOffset + k x RecordStride, and asks
// for the byte the trace reads for each record offset: the region's offset plus its stride times the offset, as the
// specification's formula gives it for one geometry and sbtRecordOffset 0. It passes when each offset reads its own
// record, inside the region.
#include "Table.hpp"

#include <cstdio>

int main()
{
    const colleague::Limits limits{32u, 32u, 64u};
    const uint64_t hitOffset = 128u;
    const uint64_t written = colleague::RecordStride(limits);
    const colleague::Region hit = colleague::HitRegion(limits, hitOffset, 3u);
    int wrong = 0;
    for (uint64_t offset = 0; offset < 3u; ++offset)
    {
        const uint64_t reads = hit.offset + hit.stride * offset;
        int record = -1;                                           // which record the writer put at that byte, if any
        for (uint64_t k = 0; k < 3u; ++k)
            if (hitOffset + k * written == reads) record = int(k);
        const bool inside = reads + limits.handleSize <= hit.offset + hit.size;
        if (record >= 0)
            std::printf("record offset %llu: reads byte %llu, record %d\n", (unsigned long long)offset, (unsigned long long)reads, record);
        else
            std::printf("record offset %llu: reads byte %llu, past the records written\n", (unsigned long long)offset,
                        (unsigned long long)reads);
        wrong += record != int(offset) || !inside;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d record offsets do not read their own record\n", wrong);
    return 1;
}
