// fixit 11a - "Fine for two hours, then a 4 MiB texture does not fit". Find the bug in TextureHeap.hpp.
// main.cpp plays a long session, compressed: the heap fills with tiles, tiles stream in and out, the level ends
// and everything is freed - then the next level asks for one 4 MiB texture.
#include "TextureHeap.hpp"
#include <cstdio>
#include <deque>
#include <utility>

constexpr uint64_t MiB = 1u << 20;

int main()
{
    TextureHeap heap(64 * MiB);
    std::deque<std::pair<uint64_t, uint64_t>> resident;                 // offset, size of each tile in the heap

    for (int tile = 0; tile < 20000; ++tile) {
        const uint64_t size = (256u << 10) * (1 + tile % 4);            // 256 KiB to 1 MiB
        auto at = heap.Allocate(size);
        while (!at) {                                                   // full: evict the oldest tile and try again
            heap.Free(resident.front().first, resident.front().second);
            resident.pop_front();
            at = heap.Allocate(size);
        }
        resident.emplace_back(*at, size);
    }
    while (!resident.empty()) {                                         // the level ends
        heap.Free(resident.front().first, resident.front().second);
        resident.pop_front();
    }

    std::printf("level over: TotalFree %llu MiB, LargestFree %llu KiB, %zu free ranges\n",
                (unsigned long long)(heap.TotalFree() / MiB), (unsigned long long)(heap.LargestFree() >> 10), heap.RangeCount());
    const auto texture = heap.Allocate(4 * MiB);
    std::printf("next level, Allocate(4 MiB): %s\n", texture ? "ok" : "no range fits");
    const bool ok = texture && heap.TotalFree() == 60 * MiB && heap.RangeCount() == 1;
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
