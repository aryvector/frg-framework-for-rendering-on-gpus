kind: debug
title: Four samples come out a third too bright
whose: a colleague's estimate

A colleague's `Average.hpp` turns a pixel's samples into its estimate, as Lesson 136's shader does, and also into how
far the samples spread, for a noise readout. `main.cpp` gives it 100,000 pixels of 4 samples, then of 64, each sample
`cos(theta)^2` with `cos(theta)` uniform, as Lesson 136's floor makes them, and passes when the pixels average 1/3 and
their samples spread by 0.298. It needs no engine. Fix `Average.hpp`; leave `main.cpp` as it is.

@output
The 4-sample pixels average 0.4437 and the 64-sample ones 0.3386; the spreads come out right, 0.2981.

@hint1
Lesson 136, Step 4: which mistake makes few samples too bright and many nearly right?

@hint2
4 / 3 of 1/3 is 0.444, and 64 / 63 of it 0.339: the sum is divided by n - 1. That correction belongs on a variance
estimated from the samples' own mean, because that mean sits closer to the samples than the true one does; a mean is
the sum over n. The colleague put it on both.

@answer
```
    const double mean = sum / n;                          // the mean of an average: divided by n
    double squares = 0.0;
    // n - 1 belongs here, on the spread: the samples' own mean is closer to them than the true mean is.
```

The pixels now average 0.3328 and 0.3333, within 0.002 of 1/3.
