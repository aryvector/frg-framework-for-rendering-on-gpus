kind: debug
title: Two corners the lamp lights alike
whose: a colleague's next event estimate

A colleague's `Lamp.hpp` is Lesson 140's next event estimate on the CPU: a matte floor under a square lamp, a point
chosen on the lamp, and `f x L_e x cos(theta) x cos(theta') x area / d^2`. `main.cpp` averages 65,536 samples at four
floor points and compares each with the exact value from the form factor; it passes when every point is within 1%. It
needs no engine. Fix `Lamp.hpp`; leave `main.cpp` as it is.

@output
Under the lamp and beside it the estimate is right. The corners (-0.99, -0.99) and (0.99, -0.99), which the square lamp
lights exactly alike, come out 5.8% too bright and 5.4% too dark.

@hint1
Lesson 140, Step 2: the pdf `1 / area` is right only for points spread uniformly over the whole lamp. Where on the lamp
can the colleague's points land?

@hint2
One random number makes both `lx` and `lz`, so every point lies on the diagonal from (-0.25, 1, -0.25) to (0.25, 1,
0.25), and `1 / area` no longer describes where they land. At height 1 both cosines are `1 / d`, so a sample weighs
`1 / d^4`: near points count for far more than far ones. From (-0.99, -0.99) the diagonal runs straight away, from the
lamp's nearest corner to its furthest, and its near end pulls the average up: too bright. From (0.99, -0.99) it runs
across, its points all about the same distance away, and the lamp's nearest corner, (0.25, 1, -0.25), is not on it: too
dark. Under the lamp and beside it the difference is under 0.2%, which is why the first two points pass. Draw a second
number for `lz`.

@answer
```
inline float NextEventSample(float x, float z, uint32_t& state)
{
    const float u = NextFloat(state);
    const float lx = -kHalf + 2.0f * kHalf * u;
    const float lz = -kHalf + 2.0f * kHalf * NextFloat(state);   // a number of its own: the whole square, not its diagonal
    ...
```

Every point now comes out within 0.2% of the exact value, and the two corners alike, 0.0374.
