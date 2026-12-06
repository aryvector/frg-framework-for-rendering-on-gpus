kind: debug
title: The corner pixel is left out
whose: a colleague's touch test

A colleague's `Touch.hpp` models overestimating rasterization on the CPU, to check a GPU's pixels against, as Lesson
104's `OverestimateCovers` does: whether a triangle touches a pixel's square, by separating axes. `main.cpp` asks it
about five pixels: four at the first corner of Lesson 103's needle, (2, 3), which is the corner of four pixels, and
one far from the needle. It needs no engine.
Fix `Touch.hpp`; leave `main.cpp` as it is.

@output
The pixel the needle runs through, and the one far from it, are right. The three pixels whose corner is the needle's
corner are judged not touched.

@hint1
Lesson 104, Step 8: why is the comparison `<` and not `<=`, and what did each give for the needle?

@hint2
The specification counts a pixel "if any part of the primitive, including its edges, covers any part of the
rectangular pixel area, including its sides". A triangle whose corner sits on a pixel's corner shares one point with
it: projected on an axis, the square's largest value equals the triangle's smallest. For pixel (1, 2), on the x axis,
the square runs from 1 to 2 and the needle from 2 to 29. The colleague calls that apart, with `<=`; only a gap, `<`,
separates them. With `<=` the model gives Lesson 103's area count, 38 for the needle, not
the 43 of Lesson 104, Step 3.

@answer
```
    return tmax < smin || smax < tmin;   // a gap, not a touch
```

All five are right. Lesson 104's test checks one of the same pixels, (1, 2), and the counts, 43, 103 and 32.
