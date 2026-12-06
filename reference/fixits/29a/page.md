kind: debug
title: The far floor sparkles
whose: a colleague's shader

A colleague's terrain shader, `terrain.frag`, chooses its own mip level: it works the level out from the derivatives
of the terrain's coordinate and samples with `textureLod`. "The derivatives say how fast the texture moves; the
gentler of the two is the one that matters, or the ground goes blurry." Players report that the ground sparkles in the
distance. The checks draw Lesson 29's floor with `checks.png` and expect, at eight pixels, what the GPU draws when it
chooses the level itself. Fix `terrain.frag`; keep `textureLod`.

@output
Close up, where every choice gives level 0, the colours are right. Further off, every pixel is too light or too dark:
a level too sharp, read where a blurrier one belongs, so each pixel takes one square of a checkerboard it covers many
of.

@hint1
Lesson 29, Step 10 (the larger of the two), and Step 11's first and fourth questions: of the two derivatives, which one
decides the level, and what happens to the texels between two neighbouring pixels if the level is chosen for the
other one?

@hint2
On a floor going away from the camera, the coordinate changes much faster down the picture than across it. The
colleague's `min` picks the change across, the slower one, so the level is chosen for a pixel that covers few texels,
when down the picture it covers many: the pixel reads a level whose texels are smaller than its step, skips the ones
between, and lands on light or dark by chance. That is Lesson 28, Step 8's noise, back near the horizon.

@answer
```
    float rho = max(length(dFdx(texels)), length(dFdy(texels)));   // the faster of the two: no texel skipped
```

The larger of the two is the specification's ρ_max (Lesson 29, Step 2): the level must suit the direction the
coordinate moves fastest, or a pixel steps over texels it never reads. That makes the ground blurrier across than it
needs to be, which is what the colleague saw and wanted to avoid; the cure for that is anisotropic filtering (Lesson 28,
Step 9), which takes extra samples along the fast direction from a sharper level, not a smaller ρ.
