# Lesson 68, App A: a two-pass glow. The target is 512 x 512 (the default); the chain is 256 x 256, so target pixel
# (x, y) shows texel (x / 2, y / 2) of level 0. The ring: centre (128, 112), radius 64; the bar: y = 212 from x = 64
# to 192; the edge tube: x = 6 from y = 40 to 216. The expected colours are the reference app's on the course's GPU.
lesson L68a Barriers, stages, access masks: a two-pass glow
render size 512 512
shader Shaders/glow.frag

requires OpImageSampleExplicitLod
title The glow reads the levels it chooses
why textureLod reads the mip level it is given, and compiles to OpImageSampleExplicitLod. The sign is level 0 and the glow levels 1 to widest: the shader chooses each, as Lesson 29 chose its level by hand.
hint textureLod(chain, uv, 0.0) for the sign; textureLod(chain, uv plus an offset, float(level)) for each read of the glow.

forbids OpImageSampleImplicitLod
title No level is left to the GPU
why texture() lets the GPU choose the level from how fast uv changes across the screen, and compiles to OpImageSampleImplicitLod. Here 256 texels are spread over 512 pixels: the GPU would choose level 0 at every read, and there would be no glow.
hint Every read of the chain is a textureLod, with its level.

pixel 490 30 rgb 18 15 42 tol 2
title The wall far from the sign is dark
why Pixel (490, 30) is texel (245, 15), far from every tube: the wall's light, (0.012, 0.010, 0.030), plus the wall again from each of the 5 glow levels, six times in all, then 1 - exp(-light): 18, 15, 42. A sampler that repeats brings the edge tube's glow round to here from the other side.
hint Clamp the sampler to the edge on both axes; add levels 1 to widest, 5, once each.

pixel 384 224 rgb 199 255 255 tol 3
title The ring is lit
why Pixel (384, 224) is texel (192, 112), on the middle line of the ring (centre (128, 112), radius 64): the sign at level 0 is 4 times the ring's colour there, plus its glow. Another colour means level 0 is not the sign the compute shader wrote, or the glow added to it is not levels 1 to 5 of a chain made level by level.
hint The sign from textureLod at level 0; the glow from Soft of levels 1 to widest; the chain blitted level from the level before.

pixel 388 224 rgb 125 247 251 tol 3
title The tube's edge is smooth
why Pixel (388, 224) falls just over 2 texels outside the ring's middle line, where the tube's light ends: its colour comes from a linear read of level 0 between the lit texels and the dark ones, plus the glow. A nearest filter takes one texel's light whole, and this pixel is another colour.
hint The sampler's filter linear, for magnification and minification alike.

pixel 420 224 rgb 25 52 80 tol 3
title The glow spreads past the ring
why Pixel (420, 224) is 18 texels outside the ring: level 0 holds only the wall here, so its cyan is the glow of the coarser levels, each a blur of the ring. A chain whose levels are not each the mean of the level before, or levels the shader does not read, leaves this pixel the wall's colour or another.
hint Each level blitted from the level just before it, with VK_FILTER_LINEAR; the glow levels 1 to widest.

pixel 256 470 rgb 67 41 46 tol 3
title Under the bar, the widest levels glow
why Pixel (256, 470) is 23 texels below the bar, where only levels 4 and 5, blocks of 16 and 32 texels, still hold its light, each read as the mean of four reads half a texel of that level apart. Levels 0 to 4 in place of 1 to 5, a half texel of level 0 at every level, or a chain not made level by level, change it.
hint Soft(level): half a texel is 0.5 / textureSize(chain, level), that level's own size.

pixel 510 256 rgb 18 15 42 tol 2
title The edge tube's glow stays on the left
why Pixel (510, 256) is at the right edge, on the edge tube's row; the tube is 6 texels from the left edge. With the sampler clamped to the edge, a read past the right edge takes the right edge's texels: the wall. With repeat, the coarse levels' reads there take the left edge's texels too, and the right edge glows magenta.
hint SetAddressMode(ClampToEdge): the sampler builder repeats unless told.
