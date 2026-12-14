kind: debug
title: Every kernel is bound by bytes
whose: a colleague's roofline

A colleague's `Roofline.hpp` places a kernel on the roofline from what it does: its intensity, the FLOPs a second it
can reach, and whether its bytes set its time. `main.cpp` asks it about three of Lesson 77's kernels, 4, 64 and 1024
FMAs an element at 8 bytes, against the two roofs written in `main.cpp`, 29.89 GB/s and 283.29 GFLOP/s, and passes when
each answer is right. Fix `Roofline.hpp`; leave `main.cpp` as it is.

@output
The 4-FMA kernel is right. The other two come out bytes-bound, at 1.87 and 0.12 GFLOP/s, with intensities that fall as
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

The 64-FMA kernel does 128 FLOPs for 8 bytes, 16 a byte, above these roofs' meeting point, 283.29 / 29.89 = 9.5: its
arithmetic sets its time, and fewer bytes would not make it faster.
