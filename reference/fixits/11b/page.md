kind: test
title: All their tests pass
whose: a colleague's code

A colleague's free list, `QuickFreeList` in `theirs/QuickFreeList.hpp`, has the same interface as your `FRG::GpuMemory::FreeList`
from Lesson 11, and all four of their tests pass. Under load it still hands out memory past the end of a block, now
and then, and two textures end up sharing bytes.

It builds on your Lesson 11, so FixIt runs it only once `TestEngine 11` has passed. Do not fix their class. Write **one
test** in `MyTest.cpp` that proves the bug: it must fail on their `QuickFreeList` and pass on your `FRG::GpuMemory::FreeList`.
FixIt builds the tests twice, once against each, and passes when yours tells them apart. As shipped, `MyTest.cpp`
checks nothing, so it passes on both:

@output
A test that fails on both is not proof of their bug either: it checks something your free list is right not to do.

@hint1
Read their `Take` in the order it runs, and compare it with Lesson 11, Step 10's: which does it do first, decide
whether a range fits, or round the range's start up to the alignment? Then find a range that fits one way and not the
other.

@hint2
They check `r.size < size` before aligning. A free range that starts at an unaligned offset loses bytes when its start
is rounded up, so a request can fit the range's size and still not fit once aligned: their `Take` returns it anyway,
running past the end. Make a free range that starts unaligned by taking a few bytes first, then ask for a size that
fits its length but not what is left after aligning.

@answer
```
TEST("a range that fits only before alignment is refused")
{
    FreeList list(512);
    CHECK(list.Take(100, 1) == 0u);          // the free range is now [100, 512): 412 bytes, starting unaligned
    CHECK(list.Take(256, 256) == 256u);      // aligned to 256: [256, 512) still fits
    FreeList other(512);
    CHECK(other.Take(100, 1) == 0u);
    CHECK(!other.Take(300, 256));            // aligned to 256 it would end at 556, past the block
}
```

After `Take(100, 1)`, the free range is [100, 512), 412 bytes. A request of 300 bytes aligned to 256 fits those 412
bytes, so their size check lets it through; aligned, it starts at 256 and ends at 556, past the block's 512. Their
`Take` returns 256, and the last `CHECK` fails. Yours aligns first (Lesson 11, Step 10): from 256 only 256 bytes are
left, too few, and it refuses. The `Take(256, 256)` in the same test is there so a free list that refuses too much
fails as well: aligned, those 256 bytes do fit.
