kind: debug
title: A hole in the middle of the levels
whose: a colleague's clamp

A colleague's `Clamp.hpp` works out `firstResident` for Lesson 76's shader, which draws at `max(wanted,
firstResident)`: "the first level bound is the sharpest one there is, so that is the clamp". `main.cpp` hands it the
bound levels of a 9-level texture in four states of a streamer, the last after an eviction took level 4 out of the
middle, and checks that no level the shader can then read is without memory. Fix `Clamp.hpp`; leave `main.cpp` as it
is.

@output
Three states are right. In the fourth, levels 2, 3 and 5 to 8 bound, the clamp is 2, and level 4, with no memory, can
still be read.

@hint1
Lesson 76, Step 3: the clamp only stops reads below it. Which levels can a level of detail above the clamp still
reach?

@hint2
Any level from the clamp to the last. So every one of those must be bound, not only the first. Walk from the last level
up while each is bound: where the walk stops is the sharpest level with nothing missing behind it.

@answer
```
    uint32_t first = uint32_t(bound.size());
    while (first > 0u && bound[first - 1u]) --first;   // from the last level up, while every level is bound
    return first;
```

In the fourth state that is level 5: the texture is drawn blurrier than level 2 allows until level 4 is loaded again,
and never black. A streamer that evicts a level from the middle has, in effect, evicted every sharper one with it.
