kind: debug
title: Every kernel is bound by bytes
whose: a colleague's roofline

A colleague's `Roofline.hpp` places a kernel on the roofline from what it does: its intensity, the FLOPs a second it
can reach, and whether its bytes set its time. `main.cpp` asks it about three of Lesson 77's kernels, 4, 64 and 1024
FMAs an element at 8 bytes, against the roofs Lesson 77 measured for that kernel, 7.22 GB/s and 35.47 GFLOP/s, and
passes when each answer is the one Lesson 77 found. Fix `Roofline.hpp`; leave `main.cpp` as it is.

@output
The 4-FMA kernel is right. The other two come out bytes-bound, at under half a GFLOP/s, with intensities that fall as
their arithmetic rises: 0.0625 and 0.0039 where 16 and 256 belong.

@hint1
Lesson 77, Step 1: what is arithmetic intensity, and in which unit? Then compare it with what the colleague divides.

@hint2
Intensity is FLOPs for each byte moved: more arithmetic for the same bytes is a higher intensity. The colleague divides
bytes by FLOPs, the reciprocal, so every heavy kernel looks lighter than a copy, and lands below the ridge.

@answer
```
inline double Intensity(const Kernel& k) { return k.flops / k.bytes; }
```

The 64-FMA kernel does 128 FLOPs for 8 bytes, 16 a byte, above the ridge of 4.9: its arithmetic sets its time, as
Lesson 77 measured, and fewer bytes would not make it faster.
