// TextureHeap.hpp - a colleague's sub-allocator from the old texture streamer. One big block, handed out in pieces.
// "Ranges are kept sorted by offset. Allocate takes from the first free range that fits; Free puts the range back."
#pragma once
#include <cstdint>
#include <optional>
#include <vector>

class TextureHeap
{
public:
    explicit TextureHeap(uint64_t size) : free_{{0, size}} {}

    std::optional<uint64_t> Allocate(uint64_t size)
    {
        for (size_t i = 0; i < free_.size(); ++i) {
            Range& r = free_[i];
            if (r.size < size) continue;
            const uint64_t offset = r.offset;
            r.offset += size;
            r.size -= size;
            if (r.size == 0) free_.erase(free_.begin() + i);
            return offset;
        }
        return std::nullopt;
    }

    void Free(uint64_t offset, uint64_t size)
    {
        size_t i = 0;
        while (i < free_.size() && free_[i].offset < offset) ++i;
        free_.insert(free_.begin() + i, Range{offset, size});
        if (i + 1 < free_.size() && free_[i].offset + free_[i].size == free_[i + 1].offset) {     // touches the next: merge
            free_[i].size += free_[i + 1].size;
            free_.erase(free_.begin() + i + 1);
        }
        if (i > 0 && free_[i - 1].offset + free_[i - 1].size == free_[i].offset) {                 // touches the previous: merge
            free_[i - 1].size += free_[i].size;
            free_.erase(free_.begin() + i);
        }
    }

    uint64_t TotalFree() const { uint64_t t = 0; for (const Range& r : free_) t += r.size; return t; }
    uint64_t LargestFree() const { uint64_t m = 0; for (const Range& r : free_) if (r.size > m) m = r.size; return m; }
    size_t   RangeCount() const { return free_.size(); }

private:
    struct Range { uint64_t offset, size; };
    std::vector<Range> free_;
};
