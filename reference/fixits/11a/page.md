kind: debug
title: Fine for two hours, then a 4 MiB texture does not fit
whose: a colleague's code

`TextureHeap.hpp` is a colleague's sub-allocator from an old texture streamer, 41 lines. `main.cpp` plays a long
session, compressed: 20,000 tiles of 256 KiB to 1 MiB stream into a 64 MiB heap, the oldest is evicted whenever one
does not fit, the level ends and every tile is freed, and then the next level asks for one 4 MiB texture. It does not
fit, though the whole heap is free. Find out why, and fix `TextureHeap.hpp`.

@output

@hint1
All 64 MiB is free, in 103 pieces. Look at what `Free` does with a range that touches the one before it or the one
after it. Lesson 11, Step 4 is about exactly this.

@hint2
`TotalFree` counts bytes; `LargestFree` is what one allocation can actually use. The heap is fragmented, and it did
that to itself: every range given back stays a range of its own, even when it ends exactly where the next free range
begins. Nothing in `Free` ever joins two ranges.

@answer
Merge the range with its neighbours as it goes back in, as `FreeList::Give` does (Lesson 11, Step 11): the one after
first, then the one before.

```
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
```

Fixed, the same session ends with `TotalFree 64 MiB, LargestFree 65536 KiB, 1 free ranges`, the 4 MiB texture fits,
and it prints PASS. Merging with one neighbour only is not enough, measured on this same session: with the range after
only, 77 free ranges are left and the texture still does not fit; with the range before only, 3 are left, and the
check, one range when everything is free, still fails.
