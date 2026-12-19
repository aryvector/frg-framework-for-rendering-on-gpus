kind: debug
title: Every point hugs the left edge
whose: a colleague's Sobol points

A colleague's `Sobol.hpp` has Lesson 144's first two Sobol dimensions, for a tool that bakes sample patterns on the CPU.
`main.cpp` prints the first 8 points, checks that the first 16 fill the 4 x 4 grid, one point a cell, and estimates the
quarter disc's area from the first 256. It needs no engine. Fix `Sobol.hpp`; leave `main.cpp` as it is.

@output
Every x is 0.0000, while the y are Lesson 144's 0, 1/2, 3/4, 1/4 and on; the 16 points leave 12 of the 16 cells empty,
and the quarter disc comes out 1.

@hint1
Lesson 144, Step 2: dimension 0 is the index with its bits reversed, so index 1 becomes one half, 0x80000000. What does
the colleague's `ReverseBits(1)` give?

@hint2
Swapping single bits, pairs, 4-bit groups and bytes reverses each 16-bit half on its own: 1 becomes 0x00008000, bit 15,
not bit 31. As a fraction that is 2^-17, 0.0000076, and every x from the first 65,536 indices is below 2^-16. The
comment says the two halves are swapped last; the code never does it.

@answer
```
    x = ((x >> 8u) & 0x00FF00FFu) | ((x & 0x00FF00FFu) << 8u);
    return (x >> 16u) | (x << 16u);                              // the two halves
```

The first x are now 0, 0.5, 0.25 and 0.75, the 16 points fill the grid, and the quarter disc comes out 0.7930 against
0.7854, within 1%.
