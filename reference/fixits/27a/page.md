kind: debug
title: The blue icon has an orange edge
whose: a colleague's shader

A colleague's icon shader, `icon.frag`, draws one icon of the UI's atlas over the whole picture. The atlas,
`atlas.png`, is 8 by 4 texels: a blue icon of 4 by 4 on the left, its four columns four blues from dark to light, and
an orange one on the right. The shader draws the blue one, with linear filtering "so the icon scales smoothly to any
size", through a sampler that repeats (`shadertool`'s default). Users report a greyish line down both sides of every
blue icon. The checks draw it 64 by 64. Fix `icon.frag`; keep `texture()` and the linear filtering.

@output
The middle of the icon is right. Both side edges are greyish, nearly half their own blue and half orange: rgb(160, 151,
147) on the right, rgb(128, 103, 115) on the left.

@hint1
Lesson 27, Steps 2 and 8: a linear sample reads the two texel centres either side of its coordinate. At the icon's right
edge, s = 4/8, which two columns are they, and whose are they? At its left edge, s = 0, what does the sampler's
address mode make of column -1?

@hint2
At the right edge the two columns are 3, the blue icon's last, and 4, the orange icon's first: the neighbour bleeds
in, and no address mode can stop it, because that edge is inside the texture. At the left edge, column -1 is wrapped
by the sampler's `REPEAT` to column 7, the orange icon's last. A coordinate kept between the centres of the icon's
first and last texels, half a texel in from each edge, reads only the icon's own texels.

@answer
```
void main()
{
    vec2 uv = kIcon.xy + v_uv * kIcon.zw;      // v_uv runs 0 to 1 across the picture
    // Linear filtering reads the two texel centres either side of uv: kept half a texel inside the icon, both are the
    // icon's own (Lesson 27, Step 8).
    vec2 halfTexel = 0.5 / vec2(textureSize(u_atlas, 0));
    uv = clamp(uv, kIcon.xy + halfTexel, kIcon.xy + kIcon.zw - halfTexel);
    out_color = texture(u_atlas, uv);
}
```

Half a texel is `0.5 / size` of the whole atlas, 1/16 across here, because the coordinate is a fraction of the whole
atlas, not of the icon. Clamped, the right edge samples at the centre of column 3 and the left at the centre of column
0: linear filtering there reads that one texel alone. (Half a texel counted in the icon's own size, 0.5 / 4 = 1/8,
would keep the coordinate too far in: the edge would blend the last two blues, and the checks of the edges find it.) The outermost half texel of
the icon is drawn as its edge texel,
stretched a little, which is the price; atlases built for scaling also leave a border of repeated edge texels around
each icon, so the inset costs nothing visible, and mipmaps need that border wider still (Lesson 27, Step 8).
