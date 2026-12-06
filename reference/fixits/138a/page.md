kind: debug
title: The big frame counts for too little
whose: a colleague's running average

A colleague's `Accumulator.hpp` keeps a running average of frames, as Lesson 138's accumulation buffer does:
`average + (frame - average) x weight`. Their renderer raises the samples a frame when the GPU has time to spare, so
frames differ in how many samples they hold. `main.cpp` folds in three runs of frames and passes when each average is
the mean of every sample, each frame counted as many times as it has samples. It needs no engine. Fix
`Accumulator.hpp`; leave `main.cpp` as it is.

@output
Equal frames come out right; 12 samples after 4 come out 3.0000 where every sample's mean is 4.0000, and the run of
frames of 4, 4, 16 and 8 samples comes out 0.3625 where it is 0.3500.

@hint1
Lesson 138, Step 6: what is a frame's weight, a share of what?

@hint2
1, 1/2, 1/3 is the running mean of equal frames. A frame of 12 samples after one of 4 holds three quarters of all the
samples, so its weight is 12 / (4 + 12), not 1/2: the weight is the frame's samples over all the samples so far, its own
included.

@answer
```
        const double weight = double(samplesThisFrame) / double(samples + samplesThisFrame);   // its share of every sample
```

All three runs now come out the mean of every sample: 0.3500, 4.0000, 0.3500.
