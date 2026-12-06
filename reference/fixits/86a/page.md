kind: debug
title: Seen through the window, culled
whose: a colleague's depth pyramid

A colleague's renderer uses reverse-Z (Lesson 43): depth 1 is near, 0 is far. Their `DepthPyramid.hpp` builds a depth
pyramid on the CPU, as Lesson 86's shader does, and tests objects against it. `main.cpp` builds it from a 32 by 32
depth buffer, a wall at 0.7 with a window of 2 by 2 texels in it and the far plane, 0, around it, and tests five objects,
as Lesson 86 tests its six: two behind the wall, one in front of it, one behind the window, one in the open. It passes when each
verdict is the one the scene gives. It needs nothing of your engine. Fix `DepthPyramid.hpp`; leave `main.cpp` as it is.

@output
Four verdicts are right. The object behind the window is culled, though it can be seen through it: the farthest depth it
read is the wall's.

@hint1
Lesson 86, Step 2: which pyramid lost the hole, and culled the object seen through it? Then: under reverse-Z, which of
two depths is the farther?

@hint2
`Farther` returns the larger depth. With 1 near, the larger depth is the nearer one, so every level keeps the nearest of
its four texels, and the window is gone from level 1. The comparison in `Culled` is already reverse-Z's: only `Farther`
was written for 0 near.

@answer
```
inline float Farther(float a, float b)
{
    return std::min(a, b);
}
```

Under reverse-Z the farther depth is the smaller one. The pyramid then keeps the window, the object behind it reads the
far plane through it, and it is kept.
