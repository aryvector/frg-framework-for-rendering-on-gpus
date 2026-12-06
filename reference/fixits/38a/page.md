kind: debug
title: The floor shines too much
whose: a colleague's shader

A colleague's floor shader, `floor.frag`, is Lesson 38's model with one change: "Fresnel is about how squarely you
look at a surface, so its angle is the one between the floor and the eye: dot(N, V)." Since then the glare on the
far part of the floor is brighter than the lesson's. The checks draw Lesson 38's plane and expect, at three pixels,
what the lesson's model gives. Fix `floor.frag`.

@output
Two checks fail, at the glare and beside it: 21 and 18 too bright in the channel furthest off. The pixel away from the
glare passes, 5 off.

@hint1
Which way do the parts of the floor that send the glare to the eye face: along N, or along H?

@hint2
dot(N, V) is the right cosine when light comes from every direction at once (Lesson 40), not for one light's
highlight.

@answer
```
    float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(H, V), 0.0), 5.0);   // Schlick: F0 square on, 1 at a glancing angle
```

F of `dot(H, V)`. Lesson 38, Step 7 measured the colleague's version as "N.V".
