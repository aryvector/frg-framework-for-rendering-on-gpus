kind: debug
title: The highlight is a smudge
whose: a colleague's shader

A colleague's shader, `sphere.frag`, is Lesson 39's model with one change: "The artist sets a roughness of 0.4, so GGX
gets 0.4: a = kRoughness." Since then the sphere's highlight is a dim smudge rather than a highlight. The checks draw
Lesson 39's sphere and expect, at three pixels, what the lesson's model gives. Fix `sphere.frag`.

@output
The two checks in the highlight fail, both darker: 64 42 37 at its top where 141 120 114 is expected, and 24 darker
at its edge. The diffuse pixel passes.

@hint1
The colleague changed one line. Put the number it gives next to the a in Lesson 39, Step 9's table.

@hint2
Facing N exactly, GGX's D is 1 / (pi a^2): 12.43 for a = 0.16, the lesson's (Lesson 39, Step 2's run), and 1.99
for a = 0.4. With a = 0.4 the facets' normals spread much wider, and the same light goes into a wide, dim lobe.

@answer
```
    float a = kRoughness * kRoughness;             // GGX's alpha: the roughness, squared
```

a as the roughness squared, as in Lesson 39, Step 9's formula; the colleague's version is Step 7's wrong model "a".
