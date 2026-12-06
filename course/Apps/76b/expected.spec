# Lesson 76, App B: a stained-glass floor streamed level by level. The target is 512 x 512 (the default). The picture is
# frame 8, the last of 9: levels 2 to 10 have memory, 0 and 1 have none. The horizon is at row 102; the bar's cell k is
# the 22 x 18 pixels from (16 + 26k, 16). The expected colours are the reference app's on the course's GPU.
lesson L76b Residency and streaming: a stained-glass floor streamed level by level
render size 512 512
shader Shaders/floor.frag
args --frames 9

requires OpImageSampleExplicitLod
title The floor is read at a level the shader chooses
why textureLod takes the level from the shader, and compiles to OpImageSampleExplicitLod. Only a level the shader chooses can be clamped to the levels that have memory.
hint textureLod(glass, floorUv, max(wanted, residency.firstResident)).

forbids OpImageSampleImplicitLod
title No read leaves the level to the GPU
why texture() lets the GPU choose the level from the derivatives, and compiles to OpImageSampleImplicitLod. Near the camera it would choose level 0, which has no memory at frame 8: what it reads there is not defined (Lesson 76, Step 2: 0 on this GPU, black).
hint Every read of the glass is a textureLod, with the clamped level.

requires OpDPdx
title The level comes from the change across
why The level a pixel wants is log2 of the larger change of its texel position to the next pixel, across or down (Lesson 29, Steps 2 and 7): dFdx compiles to OpDPdx.
hint texel = floorUv x vec2(textureSize(glass, 0)); the change across is dFdx(texel).

requires OpDPdy
title The level comes from the change down
why The change down, dFdy, compiles to OpDPdy. On this floor the change down is the larger almost everywhere: without it the level is too fine.
hint rho = max(length(dFdx(texel)), length(dFdy(texel))).

requires GLSL.Log2
title The level is the change's power of two
why One level for every doubling of the texels a pixel covers: the level is log2 of rho, GLSL.std.450's Log2. rho itself as the level is far too coarse.
hint wanted = log2(rho).

pixel 53 25 rgb 41 46 66 tol 1
title Level 1 has no memory at frame 8
why The levels arrive one a frame, the coarsest first: level 10 at frame 0, level 2 at frame 8, level 1 at frame 9. At frame 8 the bar's cell for level 1 is dark, (0.16, 0.18, 0.26). Lit, every level arrived at once.
hint The levels due by frame f are the last min(11, (f + 1) x levels_per_frame); cell k is lit when k is at least firstResident.

pixel 79 25 rgb 250 219 115 tol 1
title Level 2 has arrived by frame 8
why At frame 8 the eighth level from the coarsest, level 2, arrives, and the bar's cell for it is lit, (0.98, 0.86, 0.45). Dark, the levels came a frame late.
hint (f + 1) x levels_per_frame levels are due at frame f, not f x levels_per_frame: frame 0 already brings one.

pixel 300 480 rgb 181 32 49 tol 1
title The glass is stored as R5G6B5
why Pixel (300, 480) is inside a cell of glass B22234 (178, 34, 52), drawn from level 2 by the clamp. Stored as R5G6B5 its red is 22 of 31, green 8 of 63, blue 6 of 31: read back, 181, 32, 49. Red and blue swapped, or the bytes of another format, give another colour.
hint Formats::EncodeTexel(VK_FORMAT_R5G6B5_UNORM_PACK16, {r, g, b, 1}) for every texel: red in the top 5 bits.

region 0 400 512 512 mean 0.32 0.36
title The near floor is drawn from the finest level there is
why The rows from 400 down want levels from 0 to 0.74 (worked out from FloorUv across each whole row, not measured), and at frame 8 levels 0 and 1 have no memory. Clamped to level 2 they show the glass, a little blurred: the mean brightness is 0.339. Read where they want, they read memory that is not there: 0 here, black.
hint textureLod at max(wanted, firstResident); firstResident is the finest level with memory, pushed every frame after the frame's arrivals.

region 0 130 512 150 spread 0.045 0.065
title Far away, the floor reads coarse levels
why Rows 130 to 149 are far: a pixel covers dozens of texels, and the level it wants, from 5.6 to 7.6 (worked out from FloorUv across each whole row, not measured), holds their mean (Lesson 29, Step 1). Read at too fine a level, or from levels that are not means, the cells flicker from pixel to pixel and the brightness scatters more than 0.065.
hint Each level the mean of the four texels of the one before; the level wanted from the larger of the two changes, through log2.
