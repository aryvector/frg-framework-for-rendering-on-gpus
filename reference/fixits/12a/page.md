kind: debug
title: The sign is back to front
whose: a colleague's shader

A colleague's shader for a two-colour sign: warm on the left of 0.4 of the width, cool from there on. It used to be an
`if`; they rewrote it with `mix` and `step` so that it has no branch, as Lesson 12 suggests for two cheap sides. Now
the sign is back to front: cool on the left, warm on the right. The fixit's spec checks four pixels and that there is
still no branch. Find out why, and fix the shader without bringing the `if` back.

@output

@hint1
The `if` it replaced is in the comment: warm where `x < 0.4`. Work out what `step(x, 0.4)` gives at `x = 0.1` and at
`x = 0.9`, then what `mix(warm, cool, t)` gives for each. Lesson 12, Step 7 says which argument of `step` is which.

@hint2
`step(edge, value)` is 0 where `value` is below `edge`, and 1 from there on: the edge comes first. `step(x, 0.4)` has
them the other way round, so it treats `x` as the edge and 0.4 as the value: it is 1 where `0.4 >= x`, on the left,
and `mix` gives its second colour, `cool`, there.

@answer
Put the edge first:

```
vec3 colour = mix(warm, cool, step(0.4, x));
```

`step(0.4, x)` is 0 left of 0.4 and 1 from there on, so `mix` gives `warm` on the left and `cool` on the right, with
no branch. Swapping the colours instead, `mix(cool, warm, step(x, 0.4))`, also draws the sign the right way round
(the two differ only at exactly `x = 0.4`, where no pixel's centre falls here); putting the edge first fixes the
reason rather than the symptom.
