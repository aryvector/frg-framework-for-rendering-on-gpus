kind: debug
title: The nearer point counts for less
whose: a colleague's Jacobian

A colleague's `Jacobian.hpp` computes Lesson 150's Jacobian: how much larger a small patch around a sample point `s`
looks from here than from there. `main.cpp` asks it about four pairs of floor points under a point on a ceiling 0.3
up, and checks each answer against a measurement: the patch's solid angle added up cell by cell from each floor point,
one divided by the other. It needs no engine. Fix `Jacobian.hpp`; leave `main.cpp` as it is.

@output
The same point twice, and two points as far from `s`, come out 1, as they should. But a point nearer than the
neighbour gets 0.4834 where the patch really looks 8.8505 times larger, and a farther one gets 2.0685 where it looks
0.1130 as large: the nearer point counts for less.

@hint1
Lesson 150, Step 2: `J = (cos phi_here / cos phi_there) x (d_there^2 / d_here^2)`. Which distance is on top in the colleague's
code?

@hint2
A patch's solid angle is its area times its cosine over the distance squared: it shrinks as the distance grows. So the
ratio here over there has the distance there, squared, on top, and the distance here below. The colleague has them the
other way round, so where the cosines say "larger" the distances say "smaller", more strongly. Here the distance there
is 2.0685 times the distance here, and so is the cosine ratio: 2.0685 x (1 / 2.0685)^2 is 0.4834, where 2.0685 x
2.0685^2 is 8.8505.

@answer
```
    return cosHere / cosThere * (dt * dt) / (dh * dh);         // there squared over here squared
```

All four now agree with the measurement: 8.8505 for the nearer point and 0.1130 for the farther one. In Lesson 150's
Step 4, the whole Jacobian turned upside down, 1 / J, made band C 0.2566, 70% too bright.
