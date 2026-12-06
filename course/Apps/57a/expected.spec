# Lesson 57, App A: a starfield, with a glow. The target is 512 x 512 (the default): the sky's 128 x 128 texels are
# sampled at every pixel, four pixels to a texel. Four stars are always there: white at texel (14, 50), pale yellow at
# (15, 70), blue-white at (19, 83) and white at (127, 76); the checks read around them, where no random star reaches.
lesson L57a Workgroups and shared memory: a starfield, with a glow
render size 512 512 compute
shader Shaders/glow.comp

requires OpControlBarrier
title The tile is whole before anyone reads it
why Each invocation reads 169 entries of the tile, and other invocations of its group wrote 168 of them. barrier() makes every invocation wait until all 256 have written their entries. Without it, an entry may be read before it is written, and on the course's GPU a missing barrier shows in the picture only now and then, so the compiled shader is checked for the barrier itself.
hint barrier() after the loop that fills the tile and before the first read of it, where every invocation of the group reaches it: it compiles to OpControlBarrier.

requires OpImageSampleExplicitLod
title The tile is filled by sampling the sky
why The sky is 128 x 128 and the picture 512 x 512: each entry's colour comes from the sampler, which blends the four texels around the pixel's centre. textureLod at level 0 compiles to OpImageSampleExplicitLod, and so does texture() in a compute shader, where the compiler gives it level 0. texelFetch reads one texel by its number and filters nothing: it compiles to OpImageFetch.
hint textureLod(sky, the pixel's centre over the picture's size, 0.0) for each entry of the tile, not texelFetch.

pixel 55 201 rgb 192 189 210 tol 3
title The sky is filtered, from each pixel's centre
why Pixel (55, 201) is on the edge of the white star at texel (14, 50). Its centre, (55.5, 201.5), is 13.875 texels across and 50.375 down; less half a texel, 13.375 and 49.875, so linear filtering gives the star 0.375 of its weight across and 0.875 down. Nearest filtering gives this pixel texel (13, 50), black, and the glow alone: measured, 108 for 192. The pixel's corner, (55, 201), in place of its centre, moves the weights an eighth of a texel: measured, 157.
hint A sampler with linear filtering; the coordinate is (pixel + 0.5) / the picture's size.

pixel 50 201 rgb 39 36 57 tol 3
title A star glows six pixels around it
why Pixel (50, 201) is 4 pixels left of where the white star at texel (14, 50) starts to show, so the sharp sky there is black: what lights it is the blur, the average of the 13 x 13 pixels around it, of which the star's edge is a few, times the glow. With --glow 0 it is the night alone, 12, 8, 29. The star and every pixel it reaches here are in the same group's tile.
hint The blur is the average of the tile's entries from 6 before to 6 after this pixel, across and down: 169 entries, divided by 169, then times the glow, added to the night and the sharp sky.

pixel 66 281 rgb 99 81 84 tol 3
title The glow crosses into the next group
why Pixel (66, 281) is in the group of columns 64 to 79; the pale yellow star at texel (15, 70) lights pixels 58 to 65, most of them in the group before. Only the tile's halo, the 6 columns before the group, holds them for this group: measured without it, this pixel is 27, 20, 40.
hint The tile starts 6 pixels before the group's first pixel, across and down, and is 28 x 28: the group's 16 and 6 more on each side.

pixel 82 338 rgb 62 69 110 tol 3
title The glow reaches round a group's corner
why Pixel (82, 338) is just past the corner of the group of rows 320 to 335 and columns 64 to 79; the blue-white star at texel (19, 83) is in that corner. Most of what reaches this pixel comes through the tile's corner, the 6 x 6 entries diagonally before the group: measured with a halo of four strips and no corners, 29, 26, 56.
hint Fill all 784 entries of the 28 x 28 tile: one loop over them, the group's 256 invocations taking every 256th entry, fills the corners with the rest.

pixel 0 305 rgb 16 10 34 tol 3
title Past the sky's edge is its edge, not the far side
why The white star at texel (127, 76) is on the sky's right edge. At pixel (0, 305) the sampler reaches half a texel past the left edge, and the halo of the first groups reaches 6 pixels past it. With the address mode clamp to edge, past the edge is the edge column, dark here: the night alone. With repeat, the sampler's default, past the left edge is the right edge, and the star shines on both sides: measured, 197.
hint The sampler's address mode: clamp to edge, on U and V.
