# Lesson 105, App B: a meadow path. 512 x 512, one frame. Two hedges of grass run beside the path to the horizon:
# the left one a cut-out (alpha below 0.5 discarded), the right one drawn with alpha to coverage, from one pipeline
# whose alpha-to-coverage switch is dynamic state. The grass is a 128 x 128 texture with all 8 levels. The scene is
# mirrored about the middle, so each check on one hedge has its twin on the other. The expected colours and ranges
# are the reference app's on the course's GPU.
lesson L105b Coverage and sample masks: a meadow path
render size 512 512
shader Shaders/hedge.frag

requires OpImageSampleImplicitLod
title The grass is sampled at the level the GPU chooses
why texture() picks the level from how fast the coordinate changes from pixel to pixel (Lesson 29): level 0 at the near end, small levels at the far end. Sampled at level 0 everywhere (textureLod with 0), the far end reads single texels that jump from blade to gap and back.
hint texture(grass, uv), not textureLod or texelFetch.

requires OpTerminateInvocation or OpDemoteToHelperInvocation
title The cut-out discards
why A cut-out is drawn opaque, with its gaps thrown away: a fragment whose alpha is below 0.5 is discarded (Lesson 44, Step 6). discard compiles to OpTerminateInvocation with glslang up to 15.3, and to OpDemoteToHelperInvocation with glslang 15.4 and later (the Vulkan SDK 1.4.357 has 16.4.0) for Vulkan 1.3: either passes. Without it, the left hedge is a solid band, gaps and all.
hint If the push says cut-out and the texel's alpha is below 0.5: discard.

pixel 10 10 rgb 102 161 235 tol 3
title The sky is drawn and resolved into the target
why Row 10 is near the top: the sky's colour is mixed from (0.85, 0.90, 0.95) at the horizon to (0.38, 0.62, 0.92) at the top, (102, 161, 235) here. All four samples are sky, and the resolve averages them into the target when the rendering ends. Without the resolve nothing is written into the target.
hint Draw into the four-sample image and resolve it into the target with MakeResolvingColorAttachment.

pixel 18 210 rgb 195 217 241 tol 3
title The left hedge's gaps are sky: the cut-out discards them
why At (18, 210) the left hedge's texel is a gap between blades, alpha 0. The cut-out discards it, and the sky behind stays, (195, 217, 241). Not discarded, with alpha to coverage off, the gap is drawn opaque in the grass's colour.
hint Discard where the alpha is below 0.5, for the left hedge.

pixel 493 210 rgb 195 217 241 tol 3
title The right hedge's gaps are sky: alpha 0 keeps no sample
why At (493, 210), the mirror of (18, 210), the right hedge's texel is a gap, alpha 0. With alpha to coverage on, alpha 0 keeps none of the four samples, and the sky stays without any discard. With alpha to coverage off, or the alpha written as 1, the gap is drawn opaque in the grass's colour.
hint Alpha to coverage on for the right hedge, and the texel's own alpha in the colour written.

pixel 53 125 rgb 156 193 238 tol 3
title The left hedge loses a blade's thin tip
why At (53, 125) a blade's tip is thinner than a pixel: the filtered alpha there is below 0.5, so the cut-out discards it and the pixel is sky, (156, 193, 238). Its mirror on the right keeps a share of it.
hint The cut-out's test is alpha below 0.5.

pixel 458 125 rgb 144 190 193 tol 6
title The right hedge keeps a share of the same tip
why At (458, 125), the mirror of (53, 125), the tip's alpha is below 0.5 but not 0: alpha to coverage keeps some of the four samples for the grass, and the sky the rest, averaged (144, 190, 193) on the reference. Cut out, it is all sky.
hint Four samples a pixel, alpha to coverage on for the right hedge, and the alpha written with the colour.

region 212 240 232 254 mean 0.87 0.92
title The far end of the cut-out hedge has gone
why Far down the path each pixel covers many texels, and the GPU reads small levels, each texel the mean of four of the level above: there the alpha is the share of blades, about 0.3, below 0.5 everywhere, and the cut-out discards it all. The box is sky, mean 0.891 on the reference. With one level only, single texels survive: blades and gaps in noise, mean 0.819.
hint All 8 levels, each texel the mean of the four above it, channel by channel; a sampler with linear mipmaps.

region 280 240 300 254 mean 0.70 0.80
title The far end of the right hedge fades instead of vanishing
why The same small levels, alpha about 0.3: alpha to coverage keeps about that share of the samples for the grass, so the far hedge is a haze between grass and sky, mean 0.760 on the reference. With alpha to coverage off it is drawn opaque, dark grass, 0.354.
hint vkCmdSetAlphaToCoverageEnableEXT with VK_TRUE before the right hedge's draw.

region 280 240 300 254 spread 0 0.11
title The far end of the right hedge is a smooth haze, not noise
why Read from small levels, neighbouring pixels see nearly the same alpha and keep nearly as many samples: the spread is 0.072 on the reference. Sampled from one level, each pixel sees a blade or a gap: 0.168.
hint The mipmapped grass, sampled with texture(): the level is the GPU's choice.

region 282 200 332 250 spread 0 0.09
title The middle of the right hedge is smooth too
why From x 282 to 332 the hedge reads small levels; its blades blur into a soft band, spread 0.056 on the reference. With one level, 0.132; drawn opaque, with alpha to coverage off, the band is blades over dark gaps, 0.210.
hint The mipmapped grass, and alpha to coverage for the right hedge.
