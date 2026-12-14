// QuickFreeList.hpp - a colleague's free list, the same interface as your FRG::GpuMemory::FreeList from Lesson 11.
// It passes all of its tests (TheirTests.cpp). It still has a bug.
#pragma once
#include <cstdint>
#include <optional>
#include <vector>

class QuickFreeList
{
public:
    explicit QuickFreeList(uint64_t blockSize) : ranges_{{0, blockSize}} {}

    std::optional<uint64_t> Take(uint64_t size, uint64_t alignment)
    {
        for (size_t i = 0; i < ranges_.size(); ++i) {
            Range& r = ranges_[i];
            if (r.size < size) continue;
            const uint64_t aligned = (r.offset + alignment - 1) / alignment * alignment;
            const uint64_t end     = aligned + size;
            const Range before{r.offset, aligned - r.offset};
            const Range after{end, r.offset + r.size > end ? r.offset + r.size - end : 0};
            ranges_.erase(ranges_.begin() + i);
            if (after.size)  ranges_.insert(ranges_.begin() + i, after);
            if (before.size) ranges_.insert(ranges_.begin() + i, before);
            return aligned;
        }
        return std::nullopt;
    }

    void Give(uint64_t offset, uint64_t size)
    {
        size_t i = 0;
        while (i < ranges_.size() && ranges_[i].offset < offset) ++i;
        ranges_.insert(ranges_.begin() + i, Range{offset, size});
        if (i + 1 < ranges_.size() && ranges_[i].offset + ranges_[i].size == ranges_[i + 1].offset) {
            ranges_[i].size += ranges_[i + 1].size; ranges_.erase(ranges_.begin() + i + 1);
        }
        if (i > 0 && ranges_[i - 1].offset + ranges_[i - 1].size == ranges_[i].offset) {
            ranges_[i - 1].size += ranges_[i].size; ranges_.erase(ranges_.begin() + i);
        }
    }

    uint64_t LargestFree() const { uint64_t m = 0; for (const Range& r : ranges_) if (r.size > m) m = r.size; return m; }
    uint64_t TotalFree() const { uint64_t t = 0; for (const Range& r : ranges_) t += r.size; return t; }
    size_t   RangeCount() const { return ranges_.size(); }

private:
    struct Range { uint64_t offset, size; };
    std::vector<Range> ranges_;
};
