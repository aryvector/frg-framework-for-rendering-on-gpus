# Lesson 29 — Mipmaps and LOD selection
# checks.png, 64 by 64 (a checkerboard of 4-texel squares, 230 and 30 grey), on Lesson 28's floor, 256 by 256, with
# shadertool's mip chain and a linear sampler (linear between levels too). The colours close up, at the horizon and of
# the sky are what texture() gives there (tolerance 3; the sky 2). The six where two mip levels blend are centred on
# the range a correct shader draws on a conformant GPU, tolerance 5: Vulkan lets a GPU snap the LOD's fraction to 4
# bits (mipmapPrecisionBits) and round the 8-bit store up or down, which together put two of these one brightness step
# past what 3 allowed (emulated on the course's GPU, 22 November 2026).
lesson L29 Mipmaps and LOD selection
render size 256 256 time 0.0 geometry quad texture checks.png filter linear

pixel 128 240 rgb 139 139 139 tol 3
title Close up, level 0
why Near the bottom, a texel covers more than a pixel: lambda is below 0, and the level read is 0, the texture itself.
hint Give the sampler the level you work out; below 0 it reads level 0 by itself.

pixel 248 158 rgb 197 197 197 tol 5
title At the right, a little way off
why Here lambda is between 0 and 1: a blend of levels 0 and 1. Level 0 alone, or a level half a step off, is more than 12 brightness steps away.
hint Lambda counts doublings: how many times the texels of level 0 the coordinate moves from one pixel to the next double from 1.

pixel 232 144 rgb 60 60 60 tol 5
title Further off, between levels 1 and 2
why A dark square read at the right blend of two levels.
hint Measure both changes, across and down, of the position in texels of level 0, and keep the larger.

pixel 52 134 rgb 157 157 157 tol 5
title Near the horizon, on the left
why Lambda about 2.6 here, between levels 2 and 3: level 3 and beyond are an even grey, and how much of that grey is in the blend shows here.
hint Take the changes of the position in texels, not of uv: uv's are 64 times smaller, and give a level 6 too low.

pixel 36 156 rgb 55 55 55 tol 5
title On the left, a little way off
why The same distance as the right-hand checks, on the other side. At the sides the change down also moves sideways (the coordinate across is the distance times how far out the pixel is), so the change down is diagonal: its length is about 0.3 of a level more than its larger component.
hint Each change is a 2D step: use its whole length, not its larger component, which can be up to half a level too low.

pixel 16 146 rgb 57 57 57 tol 5
title Further off, at the left edge
why Another blend of levels 1 and 2.
hint The larger of the two lengths, not the smaller.

pixel 8 146 rgb 202 202 202 tol 5
title The light square beside it
why A light square at the same distance: the blend is right for both colours.
hint The level is a count of doublings of rho, not rho itself.

pixel 128 126 rgb 130 130 130 tol 3
title At the horizon, the average
why Far away, the levels read are 3 and above, in which every texel is the average of light and dark squares: 130.
hint Nothing to clamp: the sampler keeps the level within the mip chain.

pixel 128 114 rgb 89 140 217 tol 2
title Just above the horizon, the sky
why Row 114 is the last row above the horizon: (114.5 / 256) * 2 - 1 + 0.1 is just below 0. The sky is chosen there at the end, after the sample, so a missing sky, another blue, or a floor that starts a row too high shows here.
hint The horizon is where FloorUv's below reaches 0, with the same 0.1; above it, the colour is the sky's (0.35, 0.55, 0.85), chosen after the sample.

requires OpImageSampleExplicitLod
title The level is given, not left to the GPU
why textureLod samples at the level you give it.
hint Sample at the level you worked out yourself.

forbids OpImageSampleImplicitLod
title The GPU does not choose the level
why texture() works lambda out itself, from the same derivatives: the checks would pass with your arithmetic wrong.
hint Give the level yourself; do not let the GPU choose it.

forbids OpImageQueryLod
title Nor is the GPU asked for it
why textureQueryLod returns the GPU's own lambda: the arithmetic would be the GPU's again.
hint Work lambda out from dFdx and dFdy.

requires OpDPdx
title The change across is measured
why dFdx gives the change of a value to the next pixel across, which is half of what rho is made of.
hint The change across of the position in texels.

requires OpDPdy
title And the change down
why dFdy gives the other half.
hint The change down of the position in texels.

requires GLSL.Log2
title Lambda is a log2
why One level each time the texels a pixel covers double: lambda is log2 of rho, and log2 is the GLSL call that says so (log(rho) / log(2.0) is the same number, but not this call).
hint Use GLSL's base-2 logarithm by name.

forbids OpBranchConditional
title No if: the sample and its derivatives run for every pixel
why dFdx and dFdy, and a sample whose level comes from them, must run where every pixel of the triangle takes the same path (Lesson 29, Step 8). An if around them compiles to a conditional branch; on the course's GPU it still draws the right picture, so only this check sees it.
hint Work the coordinate, lambda and the sample out for every pixel, and choose the sky at the end between two values already computed.
