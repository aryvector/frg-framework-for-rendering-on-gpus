kind: debug
title: The shadow is gone just under 4,096
whose: a colleague's reach

A colleague's `Reach.hpp` works out how far a scene may reach before the shadow-ray offset swallows a contact shadow, as
Lesson 129 does: the offset moves a coordinate 256 float steps along the normal, and `Reach(gap)` is the largest power
of two under which every coordinate moves less than the gap. For a gap of 0.1 it says 4,096. `main.cpp` moves each of
the 1,000 floats just under that reach by 256 steps, as the offset does, and passes when every one moved less than the
gap. It needs no engine. Fix `Reach.hpp`; leave `main.cpp` as it is.

@output
`Reach` says 4,096; just under it, at 4,095.999756, a coordinate moves 0.124756, while `Lift` says 0.0625 there.

@hint1
Lesson 129, Step 5: what happens to the size of the steps when 256 of them cross a power of two?

@hint2
The colleague's `Lift` multiplies the spacing at the magnitude by 256, as if every one of the 256 steps were that size.
Just under 4,096 the first step reaches 4,096, and the other 255 are twice as wide. Count the steps where they land:
add 256 to the float's bits and subtract.

@answer
```
    const float m = std::fabs(magnitude);
    return std::bit_cast<float>(std::bit_cast<int32_t>(m) + 256) - m;   // the steps themselves, across a power of two too
```

With `<bit>` and `<cstdint>` included. `Reach(0.1)` is now 2,048, and every float under it moves less than 0.1.
