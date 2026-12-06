kind: debug
title: Power sampling comes out a quarter short
whose: a colleague's power sampling

A colleague's `Power.hpp` chooses a light in proportion to its power, as Lesson 146's band B does, and reports the chance
it was chosen with. `main.cpp` has four lights of power 1, 2, 3 and 4 that give a point 0.4, 0.3, 0.2 and 0.1, 1.0 in
all, and estimates that sum from 400,000 choices, each contribution over its chance. It passes when every light is
chosen its share of the power and the estimate is within 1% of 1.0. It needs no engine. Fix `Power.hpp`; leave
`main.cpp` as it is.

@output
Every light is chosen as often as it should be, to within the noise of 400,000 choices: 10.1%, 20.0%, 29.9% and 40.0%.
And still the estimate comes out 0.7423.

@hint1
Lesson 146, Step 4: power sampling divides each contribution by the light's probability, its power over the total. The
choice is right; what is the probability the colleague reports for light 2?

@hint2
When the walk stops, `acc` is the running total up to and including light k: 1, 3, 6 and 10 for the four lights. Over
the total that is 0.1, 0.3, 0.6 and 1.0, the chance of choosing light k or any before it, not light k alone. Each
contribution is divided by too large a chance: 0.1 x 0.4 / 0.1 + 0.2 x 0.3 / 0.3 + 0.3 x 0.2 / 0.6 + 0.4 x 0.1 / 1.0 =
0.74. The light's own chance is `power[k] / total`.

@answer
```
    probability = power[k] / total;                                // the chosen light's own share, not the running total's
```

The estimate now comes out 1.0022, within 1% of the sum.
