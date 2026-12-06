kind: debug
title: The rebuilt point is not under the pixel
whose: a colleague's rebuild, on the CPU

A colleague's `Rebuild.hpp` is a CPU copy of a visibility buffer's rebuild, "to test the shader's maths on the CPU":
from a pixel and the triangle that covers it, the point of the triangle the pixel shows. `main.cpp` takes Lesson 95's
floor triangle 6, every pixel of a 160 by 120 picture inside it, and rebuilds each pixel's point. A point a pixel shows
lies on the floor and projects back onto that pixel. It passes when every one does. It needs no engine. Fix
`Rebuild.hpp`; leave `main.cpp` as it is.

@output
Every one of the triangle's 54 pixels wrong: each rebuilt point at z 1, the floor's near edge, far in front of the
triangle, and projected back to row 96.

@hint1
Lesson 95, Step 2: after each weight is divided by its vertex's w, what do the three add up to?

@hint2
The three weights on the screen add up to 1. Divided by each vertex's w, they add up to 1 over the w of the point the
pixel shows, not to 1: they say how the vertices mix, but not at the right scale. Used as they are, they give the point
divided by its own w, which is its z here: every one of them at z 1. Made to add up to 1 again, they give the point.

@answer
```
    for (int k = 0; k < 3; ++k) w[k] /= c[k].w;  // corrected for perspective
    const float sum = w[0] + w[1] + w[2];       // and made to add up to 1 again
    for (float& x : w) x /= sum;
```

Both halves of the correction: the divide by w and the renormalising, as Lesson 95's rebuild does them.
