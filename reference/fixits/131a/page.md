kind: debug
title: The nearer neighbours outweigh the pixel itself
whose: a colleague's weight

A colleague's `Weight.hpp` is a CPU copy of Lesson 131's edge-aware weight: a Gaussian of the distance, 0 for another
surface, and a fall with the depth difference, as Lesson 131's filter weighs a neighbour. On a floor seen at an angle, the
neighbours nearer the camera count for more than the pixel itself. `main.cpp` asks `Weight` for the neighbours along a
row whose depth grows 1% a pixel, and passes when none counts more than the pixel and the two at the same distance
either side count alike. It needs no engine. Fix `Weight.hpp`; leave `main.cpp` as it is.

@output
The nearer neighbours weigh up to 1.649, more than the pixel's own 1.000; the further ones, at the same distances, weigh far less: 0.535 down to 0.018.

@hint1
Lesson 131, Step 2: the depth factor falls with the depth difference. Which way?

@hint2
For a neighbour nearer the camera, `depthJ - depthK` is negative, so `exp(-(depthJ - depthK) / ...)` is more than 1, and
grows with the step: the factor rewards a step towards the camera instead of shrinking with it. Lesson 131's filter takes
the step's size, whichever way it goes.

@answer
```
    w *= std::exp(-std::fabs(depthJ - depthK) / (0.02f * depthK));     // a depth step, either way
```

The weights now fall either side alike, and none is more than the pixel's own.
