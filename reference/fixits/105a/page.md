kind: debug
title: The fade ends too soon
whose: a colleague's frame prediction

A colleague's `Coverage.hpp` is a CPU copy of Lesson 105's sample mask, for a test that predicts the resolved frame:
"the samples to keep are alpha times the sample count; a cast to int is all the rounding it needs". Their prediction of
the fade's outer band is the plane, where Lesson 105's frame shows a quarter of the foliage. `main.cpp` takes the five
pixels of the foliage that Lesson 105's checks look at, works out each one's alpha as the lesson's shader does, and
compares the colleague's `MaskFor` with the number of samples Lesson 105's frame shows green there. It passes when all
five agree. It needs no engine. Fix `Coverage.hpp`; leave `main.cpp` as it is.

@output
Four pixels agree; at (27, 14), alpha 0.241, the colleague keeps no sample where the frame shows one.

@hint1
Lesson 105, Step 1: how does the shader turn alpha times four into a number of samples?

@hint2
A cast to an integer drops the fraction: 0.241 x 4 is 0.96, which becomes 0. The shader rounds to the nearest, and
0.96 is nearest 1. Every alpha just under a step loses a sample, so each band of the fade moves half a step inward.

@answer
```
    const uint32_t n = uint32_t(std::lround(alpha * float(samples)));   // the nearest whole number of samples
```

Rounding, as the shader's `round` does, with `<cmath>` included. Truncating instead is not wrong in itself, but then the
shader must truncate too: a prediction is only as good as its agreement with what it predicts.
