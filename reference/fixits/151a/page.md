kind: debug
title: The corners come out dark
whose: a colleague's blur

A colleague's `Blur.hpp` is Lesson 151's a-trous pass without guides: the 5 x 5 B3-spline kernel, its taps `step`
pixels apart, taps outside the image skipped. `main.cpp` blurs a flat grey image, 0.5 everywhere, 16 x 16 pixels, with
gap 1 and with gap 4, and reads five pixels of each. It needs no engine. Fix `Blur.hpp`; leave `main.cpp` as it is.

@output
With gap 1, the centre and the pixel two in from the corner are right; the edge comes out 0.3438, the corner 0.2363
and the pixel one in from it 0.4395. With gap 4, even the centre is wrong, 0.4395, and every pixel near the corner is 0.2363.

@hint1
Lesson 151, Step 10: the pass ends with `sum / weights`. What do the weights of the taps actually used add up to at
a corner?

@hint2
The 25 weights sum to 1 only when every tap is inside the image. At a corner only the taps at 0, 1 and 2 steps exist in
each direction, 3/8 + 1/4 + 1/16 = 11/16 of each row and column, (11/16)^2 = 0.4727 in all: 0.5 x 0.4727 is the
0.2363 printed. With gap 4 even the centre, (8, 8), loses its taps 8 to the right and 8 below, at 16, past the last
pixel: 0.5 x (15/16)^2 is the 0.4395 printed. Skipping a tap must also take its weight out of the total: add up the
weights used, and divide by them.

@answer
```
            float sum = 0.0f, weights = 0.0f;
            ...
                    const float weight = taps[dx + 2] * taps[dy + 2];
                    sum += weight * in[size_t(qy) * width + qx];
                    weights += weight;
            ...
            out[size_t(y) * width + x] = sum / weights;   // the weights actually used: near a border, less than 1
```

Every pixel read is now 0.5, with both gaps. In Lesson 151's Step 5, the same mistake on the GPU made band C, five
guided passes, 0.094 on average, far too dark: there the depth weights shrink the total too.
