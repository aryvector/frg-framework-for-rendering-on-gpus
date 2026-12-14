// fixit 106a - "The last object stays behind." Run it, read what it reports, and fix Ranges.hpp; leave main.cpp as it
// is. main.cpp has ten records of 16 bytes on the CPU, a source and a copy; records 3, 5 and 6 change in the source,
// and the colleague's ranges, merged across one clean record, copy them. It passes when the copy matches the source.
#include "Ranges.hpp"

#include <cstdio>
#include <cstring>
#include <vector>

int main()
{
    std::vector<unsigned char> source(160u, 0u), copy(160u, 0u);
    const std::vector<uint32_t> changed = {3u, 5u, 6u};
    for (const uint32_t r : changed) std::memset(&source[r * 16u], int(r + 1u), 16u);   // each changed record its own bytes
    const std::vector<colleague::Range> ranges = colleague::Ranges(changed, 16u, 1u);
    for (const colleague::Range& r : ranges)
    {
        std::printf("range: bytes %llu to %llu, records %llu to %llu\n", (unsigned long long)r.offset,
                    (unsigned long long)(r.offset + r.size), (unsigned long long)(r.offset / 16u),
                    (unsigned long long)((r.offset + r.size) / 16u - 1u));
        std::memcpy(&copy[r.offset], &source[r.offset], r.size);
    }
    int wrong = 0;
    for (uint32_t r = 0; r < 10u; ++r)
        if (std::memcmp(&copy[r * 16u], &source[r * 16u], 16u) != 0)
        {
            std::printf("record %u: not copied\n", r);
            ++wrong;
        }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d changed record%s never reached the copy\n", wrong, wrong == 1 ? "" : "s");
    return 1;
}
