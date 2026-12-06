kind: debug
title: The fours come before the ones
whose: a colleague's shader

A colleague's `sort.comp` is Lesson 64's radix sort for one group: 64 keys from 0 to 6, three stable splits, one for
each bit, row 1 the keys sorted. The zeros come first, as they should, and then the order goes wrong: 4s, 2s, 6s, 1s.
FixIt runs the shader with shadertool and checks four columns against `fixit.spec`, and that the shader takes its
places from the ballot's bit counts: five checks. Fix `sort.comp`; leave
`fixit.spec` as it is.

@output
Column 10 holds a 4 where a 1 belongs, column 37 a 1 where a 4 belongs, column 63 a 3 where a 6 belongs. The keys are
in order of their bits read backwards: 0, 4, 2, 6, 1, 5, 3.

@hint1
Lesson 64, Step 2: in which order must the passes take the bits, and what carries the earlier passes' order through
a later one?

@hint2
Each pass orders the keys by its own bit, and keeps the earlier order only among keys equal in that bit. So the last
pass has the last word, and the last pass here splits by bit 0: the keys end up ordered by bit 0 first, then bit 1,
then bit 2. The bit that matters most to the order, bit 2, must be split by last.

@answer
```
    for (uint b = 0u; b < 3u; ++b)                               // the lowest bit first: the last pass, by the highest, decides
```

and `((key >> b) & 1u)` in the pass. A least-significant-digit radix sort takes the lowest digit first; the stable
splits are what keep each lower digit's order inside the higher one's.
