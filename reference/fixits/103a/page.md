kind: debug
title: The mirrored triangle covers nothing
whose: a colleague's decal binning

A colleague's `Coverage.hpp` is a CPU copy of Lesson 103's overlap test, for binning decals to tiles: "our meshes are
wound one way, so the sign of the area is one multiplication we can drop". A decal on a mirrored mesh is binned to no
tile at all. `main.cpp` counts the pixels of a 32 by 32 grid that the colleague's `Overlaps` covers for Lesson 103's
ordinary triangle, and for the same triangle mirrored left to right. It passes when both cover 96, as Lesson 103
measured for the original. It needs no engine. Fix `Coverage.hpp`; leave `main.cpp` as it is.

@output
The ordinary triangle covers 96 pixels; mirrored, it covers none.

@hint1
Lesson 103, Step 8: what does the sign of the triangle's area do, in the line that turns each edge's normal inward?

@hint2
Mirroring a triangle reverses its winding, and the normal `(-(e1.y - e0.y), e1.x - e0.x)` then points out of the
triangle instead of into it. Every square is then outside some edge, the edge whose outward side the test takes for its
inside. The sign of the triangle's area says which way it is wound: multiply each normal by it.

@answer
```
    const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    const float s = area > 0.0f ? 1.0f : -1.0f;
    ...
        const Vec2 inward{s * -(e1.y - e0.y), s * (e1.x - e0.x)};
```

One multiplication an edge, and either winding works. A mesh mirrored by a negative scale is common: a left hand made
from a right one.
