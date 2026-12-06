kind: debug
title: Each frame reads the one before last
whose: a colleague's double buffer

A colleague's `Parts.hpp` keeps the books for Lesson 148's reservoir buffer: which of the two result parts frame f writes,
and which it reads last frame's results from. `main.cpp` runs 6 frames as the shader does, each first reading last
frame's results and then writing its own, a result being the number of the frame that wrote it. It needs no engine.
Fix `Parts.hpp`; leave `main.cpp` as it is.

@output
Frame 1 reads nothing written yet, and every later frame reads the results of the frame two before it: frame 3 reads
frame 1's.

@hint1
Lesson 148, Step 1: frame f writes part 1 + f % 2 and reads the other. Which part does the colleague's `Previous` give?

@hint2
`Previous` and `Current` are the same formula, so a frame reads the part it is about to write. That part was last
written two frames ago, since the parts take turns: frame 3 reads what frame 1 left in part 2, before overwriting it.
The other part is `1 + (f + 1) % 2`: the one frame f - 1 wrote.

@answer
```
inline uint32_t Previous(uint32_t f) { return 1u + (f + 1u) % 2u; }   // the other part: last frame wrote it
```

Every frame from 1 on now reads the frame before it: frame 3 reads frame 2's results from part 1.
