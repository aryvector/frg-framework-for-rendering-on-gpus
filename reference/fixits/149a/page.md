kind: debug
title: The NaN reservoir looks healthy
whose: a colleague's finite test

A colleague's `Finite.hpp` is the first of Lesson 149's five rules: is a reservoir's number finite, neither NaN nor
infinite? `main.cpp` makes five reservoirs the way a GPU makes them, the faults by arithmetic at run time: a healthy one,
a `W` made by 0 / 0, a weight sum that overflowed, a `W` made by -1 / 0, and an empty one. It needs no engine. Fix
`Finite.hpp`; leave `main.cpp` as it is.

@output
The two infinities are found. The `W` made by 0 / 0, a NaN, is judged finite: that reservoir would pass as healthy.

@hint1
Lesson 149, Step 8: the first rule is written with `std::isfinite`, not with comparisons. What does `NaN > largest` give?
And `NaN < -largest`?

@hint2
Every comparison with a NaN is false: `NaN > largest` and `NaN < -largest` are both false, so "not past the largest
either way" is true, and the NaN passes. The infinities are past the largest and are caught. Written the other way round,
`x <= largest && x >= -largest`, the same test would reject a NaN, but only because of how it happens to be phrased: two
tests that mean the same on paper disagree on a NaN. `std::isfinite` asks the question itself.

@answer
```
inline bool Finite(float x) { return std::isfinite(x); }   // NaN compares false with everything: ask directly
```

with `<cmath>` included in place of `<limits>`. The three faulty reservoirs are now found, and the healthy and the empty
one pass.
