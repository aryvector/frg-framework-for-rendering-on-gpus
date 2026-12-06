kind: debug
title: The uniform estimate is half the answer
whose: a colleague's estimator

A colleague's `Estimate.hpp` is a CPU copy of Lesson 135's two estimators: a matte floor, albedo 0.75, under a sky of
radiance cos(theta), each sample `f x L_i x cos(theta) / pdf`, with directions uniform or cosine-weighted. Its draws are
evenly spaced instead of random, so the answer is the same every run. `main.cpp` asks for each kind with 1,000 and
100,000 draws, and passes when every estimate is within 0.001 of 0.5. It needs no engine. Fix `Estimate.hpp`; leave
`main.cpp` as it is.

@output
The cosine-weighted estimates come out 0.5000; the uniform ones 0.2500, however many draws.

@hint1
Lesson 135, Step 4's table: which mistake halves the uniform half and leaves the cosine half right?

@hint2
More draws do not move it, so it is not noise: every uniform sample is too small by the same factor, 2. The uniform
`pdf` is 1 over the hemisphere's solid angle, and a hemisphere is 2 pi of it, not pi. Divided by a pdf twice too large,
every sample counts half.

@answer
```
        // How likely the direction was: the uniform one is spread over the hemisphere, 2 pi of solid angle.
        const double pdf = cosineWeighted ? cosTheta / kPi : 1.0 / (2.0 * kPi);
```

All four estimates now come out 0.5000.
