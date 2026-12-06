kind: debug
title: Reverse-Z in one line
whose: a colleague's shader

A colleague's `depth.frag` draws Lesson 43's picture, and reverses depth for the right half in one line: "standard
depth, then 1 - z: near at 1, far at 0". The numbers are right, 1 at the near plane and 0 at the far one, yet the
right half looks exactly like the left. The checks draw Lesson 43's picture and expect, at three pixels, what the
lesson's shader gives. Fix `depth.frag`.

@output
One check fails: the right half is black where the lesson's is white, at a separation of about 1e-6 at 136 units.
The other three pass.

@hint1
Lesson 43, Step 5: is 1 - z computed from a depth that has already been rounded?

@hint2
z is standard depth, rounded to a float32 near 1, where neighbouring floats are about 6e-8 apart. Two surfaces whose
standard depths rounded to the same float give the same 1 - z: the subtraction is exact, and the difference was lost
before it. Reversed depth helps only when the projection itself produces the small numbers, `a + b / d` with `a` and
`b` chosen for 1 at the near plane and 0 at the far one.

@answer
```
    float a = reversed ? -kNear / (kFar - kNear) : kFar / (kFar - kNear);              // reversed: 1 at the near plane,
    float b = reversed ? kFar * kNear / (kFar - kNear) : -kFar * kNear / (kFar - kNear);   // 0 at the far one
    precise float z1 = a + b / d;
    precise float z2 = a + b / d2;
```

and the `if (reversed)` block removed. Lesson 43, Step 5 drew the colleague's version: the right half is the left
half again.
