# Lesson 27 — Texture coordinates and addressing
# The texture: texels.png, 8 by 8; the texel in column i, row j is rgb(16 + 32 i, 16 + 32 j, 96).
# Drawn at 240 by 240 at time 0, with uv from -1 to 2, so each texel is 10 by 10 pixels and the middle third is the
# texture once. lesson27-far.spec draws the same task three copies on, at time 3, with a texture 6 by 4.
# Every colour below is what the GPU's own sampler gives there with REPEAT across and MIRRORED_REPEAT down (Lesson 27,
# Step 9). The sampler bound here clamps, so a shader that samples with it draws a different picture.
lesson L27 Texture coordinates and addressing
render size 240 240 time 0.0 geometry quad texture texels.png filter nearest nomips address clamp clamp

pixel 85 85 rgb 16 16 96 tol 2
title The middle copy starts with the texture's first texel
why The coordinate (0, 0) is the corner of texel (0, 0), the first texel in memory, which Vulkan puts at the top left. Pixel (85, 85) is in the middle copy's first texel.
hint At time 0 the coordinate runs from -1 to 2 across the picture. The texel is the floor of the coordinate times the size, and the size is the texture's own.

pixel 155 155 rgb 240 240 96 tol 2
title The middle copy ends with the texture's last texel
why Texel (7, 7) covers coordinates 7/8 to 8/8 on both axes. A coordinate scaled by one texel too few or too many lands a texel off here, where the middle looks right.
hint Scale by the texture's size, 8 texels, not 7 and not 9: texel 7 covers 7/8 up to 8/8.

pixel 75 85 rgb 240 16 96 tol 2
title Just left of the middle, across repeats: the last column comes before the first
why Texel column -1 is column 7 under repeat. Clamping gives column 0, and int() in place of floor turns -0.45 into 0 rather than -1, which gives column 0 too.
hint Two things give column 0 here: clamping where repeat was meant, and a conversion to int where floor was meant, since it rounds -0.45 towards zero, to 0.

pixel 165 85 rgb 16 16 96 tol 2
title Just right of the middle, the first column comes again
why Column 8 is column 0 under repeat. Clamping keeps column 7, the edge, smeared across the right third.
hint Under repeat, column 8 is column 0 again: the texel number wraps, not the edge texel held.

pixel 5 85 rgb 16 16 96 tol 2
title At the far left, a whole copy to the left, the first column again
why Column -8 is column 0 under repeat; under mirrored repeat it would be column 7. This is the check that tells the two apart across.
hint Across is repeat, not mirrored repeat: the copy to the left is the right way round.

pixel 85 75 rgb 16 16 96 tol 2
title Just above the middle, down mirrors: the first row again
why Row -1 is row 0 under mirrored repeat, the mirror image of the row below the edge. Repeat gives row 7.
hint Down is mirrored repeat: the copy above is the texture upside down, so the row next to the edge is the edge row itself.

pixel 85 5 rgb 16 240 96 tol 2
title At the top, the last row: the copy above is upside down
why Row -8 is row 7 under mirrored repeat. Clamping gives row 0 and repeat gives row 0, so this is where a missing mirror shows.
hint Work Step 4's mirrored-repeat formula by hand for row -8 of a texture 8 high: which row should come out?

pixel 85 165 rgb 16 240 96 tol 2
title Just below the middle, the last row again
why Row 8 is row 7 under mirrored repeat: the copy below starts with the row it touches.
hint Work the mirrored-repeat formula for row 8: the copy below starts with the row it touches.

pixel 85 235 rgb 16 16 96 tol 2
title At the bottom, the first row: the copy below ends where the texture starts
why Row 15 is row 0 under mirrored repeat. Clamping gives row 7, and so does repeat.
hint Work the mirrored-repeat formula for row 15: the copy below is upside down, so it ends with the first row.

pixel 235 5 rgb 240 240 96 tol 2
title The far corner has both rules at once
why Column 15 repeats to 7 and row -8 mirrors to 7: the two axes are wrapped each by its own rule, as a sampler does.
hint Each axis has its own rule: the column by repeat, the row by mirrored repeat, each after the floor and before the fetch.

requires OpImageFetch
title Every texel is read by number
why texelFetch reads one texel at integer coordinates, with no filter and no address mode: the wrapping is yours.
hint Read the texel by its two numbers, already wrapped into the image, at mip level 0.

forbids OpImageSampleImplicitLod
title Not sampled with texture()
why texture() would wrap with the sampler's own address mode, which here is clamp to edge on both axes: the picture would be the sampler's, not yours.
hint Read by number, not through the sampler.

forbids OpImageSampleExplicitLod
title Nor with textureLod()
why textureLod samples with the sampler as texture() does, and wraps by its address mode in the same way.
hint Read by number, not through the sampler.

forbids OpImageGather
title Nor gathered with textureGather()
why textureGather reads four texels through the sampler, and wraps them by its address mode, clamp here.
hint Read by number, not through the sampler.

forbids OpSMod
title No % on signed integers
why A % on int becomes OpSMod, and GLSL 4.50 (section 5.9) says of %: "Results are undefined if one or both operands are negative." The course's GPU happens to wrap a negative number the way the task wants, so no pixel shows it; only this check does.
hint Make every % work on unsigned values, which cannot be negative: take the remainder of the number's distance from 0, then count back from n for a negative number.

forbids OpSRem
title No signed remainder either
why OpSRem is SPIR-V's other signed remainder. Vulkan 1.4.357 calls its result poison, a value that means nothing, when an operand is negative and maintenance8 is not enabled, as it does OpSMod's. glslang makes OpSMod of %, but another compiler may choose this one.
hint Every % on unsigned values.
