kind: debug
title: The floor is a perfect mirror everywhere
whose: a colleague's Fresnel

A colleague's `Fresnel.hpp` is a CPU copy of Lesson 130's Fresnel, Schlick's approximation with F0 = 0.3: how much of
what a reflection ray sees shows on the polished floor, about a third looking down and towards all of it at a grazing
angle. Its formula is `F0 + (1 - F0) * pow(1 - cosine, 5)`, the cosine taken of the angle at the floor between two
directions: 1 square on gives F0, 0 at a graze gives 1. The colleague's floor reflects all of it everywhere. `main.cpp` asks `Fresnel` for camera rays from straight
above to nearly flat, and passes when it starts at 0.3 and grows. It needs no engine. Fix `Fresnel.hpp`; leave
`main.cpp` as it is.

@output
F is 1.000 at every angle, straight down included.

@hint1
Lesson 130, Step 2: between which two directions is the angle taken? Which way does the camera ray's `dir` point?

@hint2
`dir` points down, into the floor, so `dot(dir, n)` is negative for every camera ray that meets the floor, and the
`max` with 0 makes the cosine 0: F is F0 + 0.7, which is 1, at every angle. The angle is between the normal and the way
back to the camera, `-dir`.

@answer
```
    const float cosine = std::max(-Dot(dir, n), 0.0f);               // the way back to the camera, -dir, against n
```

F is now 0.3 straight down and grows to nearly 1 as the ray grazes.
