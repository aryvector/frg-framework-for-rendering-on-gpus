kind: test
title: Every test is in whole atoms
whose: a colleague's code

A colleague's version of Lesson 16's `MakeMappedRange`, `QuickRange` in `theirs/QuickRange.hpp`, takes the same
arguments, and all five of their tests pass. On a GPU with memory that is not coherent, some of the bytes their flushes
are meant to cover still never reach the GPU.

It builds on your Lesson 16, so FixIt runs it only once `TestEngine 16` has passed. Do not fix their function. Write
**one test** in `MyTest.cpp` that proves the bug: it must fail on their `QuickRange` and pass on your
`FRG::GpuMemory::MakeMappedRange`. FixIt builds the tests twice, once against each, and passes when yours tells them apart. As
shipped, `MyTest.cpp` checks nothing, so it passes on both:

@output
A test that fails on both is not proof of their bug either: it checks something your function is right not to do.

@hint1
Lesson 16, Step 2 says what is rounded: the offset down, and the end up. Read `QuickRange` and say which number it
rounds up instead. Then look at their tests: in which of them does the range start on an atom?

@hint2
They round the size up, from an offset that may have moved down. When the offset is already on an atom, that gives
the same answer as rounding the end up, and every one of their tests starts on an atom (128, 0, 4032, 256, or atoms
of 1). Off an atom, the offset moves down by up to an atom less one byte, and the size, rounded up on its own, does not
always grow to cover that: the range can end before the last byte asked for, by up to an atom less one byte. Ask for a range that starts inside an atom and whose last
byte is in an atom its rounded-up size does not reach, such as offset 100, size 50: bytes 100 to 149.

@answer
```
TEST("every byte asked for is inside the range, even when the range crosses an atom")
{
    // Offset 100, size 50: bytes 100 to 149, in atoms 64 to 127 and 128 to 191.
    const VkMappedMemoryRange r = MakeRange(Memory(), 4096u, 100u, 50u, 64u);
    CHECK(r.offset <= 100u);                 // starts at or before the first byte asked for
    CHECK(r.offset + r.size >= 150u);        // ends at or after the last
}
```

Their range is offset 64, size 64: bytes 64 to 127, so bytes 128 to 149 are never flushed. Yours is offset 64, size
128. The test checks the one property every correct answer has, every byte asked for is inside the range, rather than
the exact numbers, so it does not depend on how the right answer is computed. Their tests could not see the bug
because every range in them starts on an atom, where rounding the size and rounding the end give the same answer.
