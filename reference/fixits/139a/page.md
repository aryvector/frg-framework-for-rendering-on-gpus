kind: debug
title: A bin one past the end
whose: a colleague's conversion

A colleague's `Unit.hpp` turns 32 random bits into a float in [0, 1), as Lesson 139's `NextFloat` must, and picks which
of 64 bins the float falls in, as a sampler that chooses one of 64 lights does. `main.cpp` converts seven bit patterns,
the smallest, a middle one and five near the top, and passes when every float is in [0, 1) and every bin is 0 to 63. It
needs no engine. Fix `Unit.hpp`; leave `main.cpp` as it is.

@output
The three patterns from 0xFFFFFF80 up come out exactly 1.0, and their bin is 64, one past the end.

@hint1
Lesson 139, Step 2: how many bits does a float hold exactly, and what happens to the rest?

@hint2
A float has 24 bits of precision. Converting all 32 bits rounds away the low 8, and every pattern from 0xFFFFFF80 up
rounds to 2^32 itself: times 2^-32, exactly 1.0, 128 patterns of 2^32, once in about 34 million draws. Keep only the top
24 bits, which a float holds exactly, and scale by 2^-24: the largest is then 1 - 2^-24.

@answer
```
// 32 random bits as a float in [0, 1): the top 24, all a float holds exactly, times 2^-24.
inline float ToUnit(uint32_t bits) { return float(bits >> 8u) * (1.0f / 16777216.0f); }
```

Every pattern now comes out below 1, the largest 0.999999940, in bin 63.
