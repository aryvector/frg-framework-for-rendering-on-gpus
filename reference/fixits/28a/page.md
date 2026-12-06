kind: debug
title: The half-size copy keeps one texel in four
whose: a colleague's shader

A colleague's half-size copy, `half.frag`, is the first step of a bloom chain: each pixel of the copy should be the
average of the 2 by 2 texels of the original under it, made with one linear sample. "Texel centres are at + 0.5, so I
add half a texel to land on one." The checks copy `texels.png` (Lesson 27's texture, 8 by 8) to 4 by 4 and read four of
the pixels. Fix `half.frag`; keep the one `texture()` call.

@output
Every pixel is exactly one texel of the original, the lower-right one of its 2 by 2: pixel (0, 0) is texel (1, 1),
rgb(48, 48, 96), where the average is rgb(32, 32, 96).

@hint1
Lesson 28, Steps 2 and 3: a linear sample reads the four texel centres around it. Where is the centre of pixel (0, 0)
of the copy, in texels of the original, and which four centres are around it there?

@hint2
The copy's pixel (0, 0) covers the original's texels 0 and 1 on each axis, and its centre, `v_uv` = (1/8, 1/8), is
exactly the corner where those four texels meet: in texels, the position 1, and from centres, 1 - 0.5 = 0.5, so a
quarter of each. Adding half a texel moves the sample to texel (1, 1)'s own centre, where linear filtering reads that
texel alone.

@answer
```
void main()
{
    // This pixel's centre is the corner where four of the original's texels meet: one linear sample there is their
    // average, a quarter each (Lesson 28, Steps 2 and 3).
    out_color = texture(u_tex, v_uv);
}
```

The half texel belongs inside the filter, not in the coordinate: the sampler already measures from texel centres
(Lesson 28, Step 2). A coordinate given to it is a position in the picture, and at half size each pixel's centre lands
on a corner of four texels, so one sample averages them. That is how a mip level is made from the one before it
(Lesson 29), and how a bloom chain halves a picture.
