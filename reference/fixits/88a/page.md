kind: debug
title: Every particle drifts
whose: a colleague's particles

A colleague's particles are written by C++ and moved by a compute shader, which declares
`struct Particle { vec3 position; vec3 velocity; float life; };` in a std430 block. Their `Particles.hpp` has the C++
side, "the same three members, in the same order". `main.cpp` compares the two with your Lesson 88 `LayoutStruct` and
`CompareLayout`, then reads three particles from the bytes C++ wrote as the shader would, at the stride and offsets your
`LayoutStruct` gives. It passes when nothing is reported and each particle reads back what C++ wrote. It builds on your
Lesson 88, so FixIt runs it only once `TestEngine.bat 88` has passed. Fix `Particles.hpp`; leave `main.cpp` as it is.

@output
Three problems: two members at the wrong offsets, and the stride. No particle reads back what C++ wrote, not even the
first, and the 84 bytes C++ wrote hold only 2 particles at the shader's stride.

@hint1
Lesson 88, Step 2: where did the shader put a `vec3` that follows a `vec3`, and a `float` that follows a `vec3`? Then:
where does C++ put a `float[3]` that follows a `float[3]`?

@hint2
The shader puts `velocity` at 16, not 12: a `vec3` starts on a multiple of 16. `life` then fills velocity's fourth slot,
at 28, and the struct is 32. C++ packs the three tightly: 0, 12, 24, and 28 bytes. One `float` of padding after
`position` moves `velocity` and `life` to where the shader reads them, and makes the struct 32.

@answer
```
struct Particle
{
    float position[3];
    float pad0;          // the shader starts a vec3 on a multiple of 16
    float velocity[3];
    float life;          // fills velocity's fourth slot, at 28
};
```

With `MakeParticles` writing a 0 for the padding. The members are then where the shader puts them, the struct is 32
bytes, and every particle is read from its own bytes.
