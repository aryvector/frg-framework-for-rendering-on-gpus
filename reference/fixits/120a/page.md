kind: debug
title: The sky is upside down
whose: a colleague's camera

A colleague's `Camera.hpp` is a CPU copy of Lesson 120's camera, for a test that predicts which way each pixel's ray
points: one ray through each pixel's centre, a 60-degree field of view, the camera looking down -z. The top row's rays
point down. `main.cpp` asks the colleague's `RayDirection` about three pixels of a 64 by 64 frame, the top row's middle,
the bottom row's and the left column's, and passes when each ray points the way it must. It needs no engine. Fix
`Camera.hpp`; leave `main.cpp` as it is.

@output
The top row's ray points down and the bottom row's up; the left column's points left, as it should.

@hint1
Lesson 120, Steps 3 and 10: which way does launch y run, and which way world y?

@hint2
Launch y counts rows down the image, from row 0 at the top; world y goes up. `py` is -1 for the top row, so the ray's y
has to be `-py` for the top row to look up. x needs no flip: both run to the right.

@answer
```
    const Dir d{px * k, -py * k, -1.f};                         // launch y runs down, world y up
```

Flipped, row 0's ray points up, into the sky's blue, and row 63's down, into its warm colour, as in Lesson 120's frame.
