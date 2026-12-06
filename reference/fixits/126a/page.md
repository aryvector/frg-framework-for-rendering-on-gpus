kind: debug
title: The occlusion rays fall short
whose: a colleague's directions

A colleague's `Hemisphere.hpp` is a CPU copy of Lesson 126's occlusion directions, cosine-weighted around the normal
+z, for a test that predicts which rays reach the arrow. A ray query's `tmin` and `tmax` are values of `t` along
`origin + t × direction`: a direction shorter than 1 makes a ray shorter than the radius. `main.cpp` asks `Direction`
for the sixteen stratified samples and passes when every direction is one long, and above the floor. It needs no
engine. Fix `Hemisphere.hpp`; leave `main.cpp` as it is.

@output
Every direction is shorter than 1, down to 0.8666 in the middle: those rays stop at 0.26 of the radius's 0.3.

@hint1
Lesson 126, Step 13, the rule for the direction: what is its third coordinate?

@hint2
The direction is `r` out from the normal and `z` along it, with `r = sqrt(u)`; for it to be one long, `r² + z² = 1`, so
`z = sqrt(1 - u)`. The colleague writes `1 - u`, which is `z²`, not `z`.

@answer
```
    return {r * std::cos(phi), r * std::sin(phi), std::sqrt(1.f - u)};   // r squared plus z squared is 1
```

Every direction is now one long, and a ray of `tmax` 0.3 reaches 0.3 in every direction.
