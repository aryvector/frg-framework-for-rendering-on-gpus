kind: debug
title: A point left of the image lands on it
whose: a colleague's nearest pixel

A colleague's `Nearest.hpp` finds, as Lesson 147's shader does, the nearest pixel to a point projected into last frame's
image, pixel centres whole numbers, and whether that pixel is in the image. `main.cpp` asks about seven positions in an
image 128 pixels wide: two left of it, four on it and one right of it. It needs no engine. Fix `Nearest.hpp`; leave
`main.cpp` as it is.

@output
The two positions left of the image, -1.3 and -0.7, come out at pixel 0, on the image. Everything else is right,
including 127.6, off the image on the right.

@hint1
Lesson 147, Step 2: the nearest pixel is the position plus a half, rounded down with `floor`, not a conversion. What
does C++'s `int(-0.8f)` give?

@hint2
Converting a float to an int drops the fraction, rounding towards 0: `int(-0.2)` and `int(-0.8)` are both 0, where
the nearest pixels to -0.7 and -1.3 are -1. On the right, towards 0 is downwards, the same as `floor`, which is why
127.6 came out right. Round down with `std::floor` first, so that negative positions go down too.

@answer
```
inline int NearestPixel(float p) { return int(std::floor(p + 0.5f)); }   // floor, not int(): int() rounds towards 0
```

with `<cmath>` included. All seven positions are now right: -1.3 and -0.7 at pixel -1, off the image.
