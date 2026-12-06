kind: debug
title: The statue turns inside out
whose: a colleague's mirror test

A colleague's `Mirror.hpp` decides whether an object's transform mirrors it, so that its front face can be turned
round before it is drawn with back faces culled, as Lesson 100's `FrontFaceFor` does. `main.cpp` asks it about seven
transforms of a statue and compares each answer with whether the transform really mirrors. It needs no engine. Fix
`Mirror.hpp`; leave `main.cpp` as it is.

@output
Four answers are right. The statue mirrored in z and the one with x and y swapped are judged not mirrored, and the one
turned 180 degrees about y is judged mirrored: each of the three would be drawn showing its inside.

@hint1
Lesson 100, Step 10: what decides whether a transform mirrors, and how much of the matrix does it look at?

@hint2
The colleague looks at one number, the sign of x's scale. A mirror in z leaves it positive; turning 180 degrees about
y makes it negative, but negates z as well, and two negated axes are a rotation, not a mirror; swapping x and y negates
nothing at all and still mirrors, across the line x = y. What mirrors is the sign of the determinant of the upper 3 x 3:
negative for a reflection, positive for a rotation, whatever the scale.

@answer
```
inline bool Mirrors(const std::array<float, 16>& m)
{
    const float a = m[0], b = m[4], c = m[8];
    const float d = m[1], e = m[5], f = m[9];
    const float g = m[2], h = m[6], i = m[10];
    return a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g) < 0.0f;
}
```

All seven are right. Lesson 100's `Mirrors` is the same determinant, and its test checks the same kinds of transform.
