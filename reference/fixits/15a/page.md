kind: debug
title: The bounds check that adds
whose: a colleague's code

A colleague's helper, `WriteVertices` in `VertexWrite.hpp`, writes vertex data straight into a host-visible buffer.
Their comment says it is bounds-checked, so a write that does not fit is refused and can never land in another
buffer's memory. `main.cpp` asks their `FitsIn` about four writes into a 256-byte buffer and says what it expected for
each; then it makes, for real, only the writes that should fit, and reads the buffer back. It builds on your Lesson 15,
so FixIt runs it only once `TestEngine.bat 15` has passed. Fix `VertexWrite.hpp`; leave `main.cpp` as it is.

@output
The four log lines at the top end in the file and line that wrote them; this run used the course's own reference
engine, `Reference.cpp`, so on your machine they name your own files and lines instead. The wrong answer is the third
line of results: a write of 8 bytes at offset 2^64 - 4, far past the end, is accepted. Had `main.cpp` made that write,
the address `MappedData() + offset` would itself have wrapped round (in C++ that is undefined behaviour; compiled with
MSVC 19.51 here, as FixIt compiles it, it comes out 4 bytes before the buffer's start): `memcpy` would have written
the 4 bytes just before the buffer, very likely the end of whatever the allocator put there, and the buffer's first 4.
That is exactly what the colleague's comment says cannot happen.

@hint1
Lesson 15, Step 2 lists the edges a bounds check must get right, and says why its check is two comparisons rather than
one. Work out `offset + count` for the third case by hand, in 64-bit unsigned arithmetic.

@hint2
18446744073709551612 is 2^64 - 4. Adding 8 gives 2^64 + 4, which does not fit in 64 bits: unsigned arithmetic wraps
round, and the sum is 4. 4 is less than 256, so `FitsIn` says yes. The check has to be written so that no sum is
formed that could pass the largest value: compare the offset with the size, then the count with what is left.

@answer
```
inline bool FitsIn(VkDeviceSize bufferSize, VkDeviceSize offset, VkDeviceSize count)
{
    return offset <= bufferSize && count <= bufferSize - offset;     // never their sum, which can wrap round
}
```

`offset <= bufferSize` comes first, so `bufferSize - offset` is never negative (in unsigned numbers, it would wrap round
to a huge value and accept everything). Then the count is compared with what is left after the offset. Both edge cases
in `main.cpp` stay right: 256 bytes at 0 exactly fills the buffer, and 0 bytes at 256 is allowed, as Lesson 15's own
check allows them. A check that is right for every input is the only kind worth having here: the third case is
nothing a game would ask on purpose, but an offset read from a corrupt file, or computed from a negative number stored
in an unsigned variable, can be anything.
