// fixit 118a - "Two structures in the same bytes." Run it, read what it reports, and fix Place.hpp; leave main.cpp as it
// is. main.cpp places Lesson 118's three structures, 320, 208 and 152 bytes, with the colleague's PlaceStructures, checks
// each offset against the 256-byte rule and each pair for shared bytes, and passes when nothing is wrong.
#include "Place.hpp"

#include <algorithm>
#include <cstdio>

int main()
{
    const std::vector<uint64_t> sizes = {320u, 208u, 152u};
    const std::vector<uint64_t> at = colleague::PlaceStructures(sizes);
    std::printf("offsets: %llu, %llu, %llu\n", (unsigned long long)at[0], (unsigned long long)at[1], (unsigned long long)at[2]);
    int wrong = 0;
    for (size_t i = 0; i < 3; ++i)
    {
        if (at[i] % 256u != 0u) { std::printf("structure %zu is at %llu, not a multiple of 256\n", i, (unsigned long long)at[i]); ++wrong; }
        for (size_t j = i + 1; j < 3; ++j)
        {
            const uint64_t from = std::max(at[i], at[j]), to = std::min(at[i] + sizes[i], at[j] + sizes[j]);
            if (from < to)
            {
                std::printf("structures %zu and %zu both use bytes %llu to %llu\n", i, j, (unsigned long long)from, (unsigned long long)to);
                ++wrong;
            }
        }
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d problems\n", wrong);
    return 1;
}
