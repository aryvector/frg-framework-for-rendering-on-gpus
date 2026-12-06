kind: debug
title: The orange comes out red
whose: a colleague's shader

The "low fuel" light should be the design document's orange, rgb(255, 128, 0). A colleague remembered Lesson 02's
trap, that GLSL colours run from 0 to 1, and divided each byte by 255. The light comes out pure red. Fix
`warning.frag`.

@output

@hint1
Red is 1 and green is 0. Work out `255 / 255` and `128 / 255` exactly as written: what type is each number?

@hint2
`255`, `128` and `0` have no decimal point, so they are `int`s, and an `int` divided by an `int` is an `int`, with the
fraction thrown away: `128 / 255` is 0. The `vec4` constructor then turns 1, 0 and 0 into floats, too late.

@answer
Write the numbers as floats, so the division keeps its fraction:

```
out_color = vec4(255.0 / 255.0, 128.0 / 255.0, 0.0 / 255.0, 1.0);
```

One `.0` in each division is enough (`128.0 / 255` is a `float`, because GLSL turns the `int` into a `float` to match),
but writing both makes the type plain to the next reader. Lesson 02 divided a whole `vec4` by `255.0`, which is a
`float` division for all four components at once.
