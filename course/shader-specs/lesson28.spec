# Lesson 28 — Samplers and filtering
# texels.png, 8 by 8 (texel (i, j) = rgb(16 + 32 i, 16 + 32 j, 96)), drawn once over 256 by 256: 32 pixels a texel.
# Every colour below is what the GPU's own linear filter gives there, with clamp to edge (Lesson 28, Step 10). The
# sampler bound here is nearest, so a shader that samples with it draws 64 flat squares instead.
lesson L28 Samplers and filtering
render size 256 256 time 0.0 geometry quad texture texels.png filter nearest nomips address clamp clamp

pixel 100 100 rgb 101 101 96 tol 1
title Inside the image, both channels are blended
why Pixel 100's centre is at texel position 100.5 / 32 = 3.14 across and down; less half a texel, 2.64: texels 2 and 3 on each axis, with 0.64 of the second. Red is 16 + 32 x 2.64 = 100.5, and the GPU rounds that up to 101; green the same, down.
hint Measure the position from the texel centres, half a texel in; the two texels on each axis are the centre at or before it and the next, and the weight is how far past the first.

pixel 40 210 rgb 41 211 96 tol 1
title Near the left, far down
why Here p is 0.77 past a centre across and 0.08 down: red 40.5, green 210.5. A blend of red alone, or of green alone, passes one of these two channels and fails the other; so does a weight from the wrong axis, because the two weights differ here.
hint Blend across with the x weight, then down with the y weight: four texels, three mixes.

pixel 210 40 rgb 211 41 96 tol 1
title Near the right, high up
why The same with the axes the other way round, 0.08 across and 0.77 down: x and y each have their own texel numbers and their own weight, and a swap of either shows here.
hint If red and green come out wrong together, an x and a y are swapped: in a texel number, a weight, or which texel is top-right and which bottom-left.

pixel 5 100 rgb 16 101 96 tol 1
title The first half texel holds the edge colour
why Within half a texel of the left edge, the left-hand centre is column -1. Clamp to edge makes it column 0, so both texels are column 0, and red is 16 all the way to the edge.
hint Clamp both texel numbers on each axis into the image before they are fetched: a number outside the image must not be fetched (Lesson 27, Step 6).

pixel 250 100 rgb 240 101 96 tol 1
title So does the last
why Past the centre of the last column, the right-hand texel would be column 8: clamped, it is column 7, and red stays 240.
hint The second texel on each axis needs the clamp as much as the first.

pixel 100 5 rgb 101 16 96 tol 1
title The top edge too
why Rows are clamped as columns are: green is 16 above the centre of row 0.
hint Clamp the y of both texel numbers as well as the x.

pixel 100 250 rgb 101 240 96 tol 1
title And the bottom
why Below the centre of row 7, green stays 240.
hint The same clamp, at the other end.

pixel 3 3 rgb 16 16 96 tol 1
title The top-left corner is the first texel
why In the corner both axes clamp, so all four texels are texel (0, 0).
hint Clamp each axis on its own.

pixel 252 252 rgb 240 240 96 tol 1
title The bottom-right corner is the last
why All four texels are texel (7, 7) there.
hint The last texel is one less than the size: that is the clamp's upper end.

requires OpImageFetch
title The texels are read by number
why texelFetch reads one texel with no filtering: the blend is yours.
hint Read each of the four texels by its two numbers, at mip level 0.

requires OpImageQuerySizeLod
title The shader asks the texture its size
why The texel position is the coordinate times the size, so the size must come from the texture: textureSize(u_tex, 0). The checks' texture is square, so this does not prove which axis you used for which.
hint Ask the texture its size at mip level 0, rather than writing 8.

forbids OpImageSampleImplicitLod
title No filtered sample is used
why texture() would sample with the bound sampler, which is nearest here: the picture would be 64 flat squares.
hint Read by number only: no sample through the sampler.

forbids OpImageSampleExplicitLod
title Not even an explicit-level sample
why textureLod samples with the same sampler as texture(), and filters as it does.
hint Read by number only: no sample through the sampler.
