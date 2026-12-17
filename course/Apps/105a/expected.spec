# Lesson 105, App A: stippled glass. 512 x 512, one frame. Above (rows 0 to 255), three panes blended far to near;
# below (rows 256 to 511), the same panes stippled: each keeps some of every pixel's four samples, chosen by its sample
# mask, and the depth test orders them. The panes, in pixels of a half: ruby (210, 105), emerald (302, 105), sapphire
# (256, 170), radius 80. The expected colours are worked out sample by sample from the README's numbers, and are the
# reference app's on the course's GPU (within 1).
lesson L105a Coverage and sample masks: stippled glass
render size 512 512
shader Shaders/stipple.frag

requires OpShiftLeftLogical
title The mask is made of bits, one a sample kept
why A sample mask is a set of samples, one bit each, not a number of them: k samples kept is the number whose lowest k bits are set, (1 << k) - 1, turned round to start at the pane's first sample. That needs a shift. A shader that writes the count k itself has no shift in it.
hint (1 << kept) - 1 is the lowest kept bits; shift it left by first, and bring the bits that fall off the top back in at the bottom.

requires GLSL.Floor
title The number of samples kept is the alpha times four plus the dither, rounded down
why kept = floor(alpha x 4 + threshold), with the threshold of the pixel's place in its 2 x 2 block (0.125, 0.625, 0.875 or 0.375). Rounding down after adding the threshold is what lets one alpha keep a different number of samples in neighbouring pixels: rounded to the nearest without the threshold, every pixel of a pane keeps the same number.
hint floor() of alpha * 4.0 plus the threshold, not round().

forbids OpTerminateInvocation
title No discard
why The pane gives up samples through its mask, not by throwing the fragment away. A discard, which glslang up to 15.3 turns into OpTerminateInvocation, throws away every sample of the fragment at once: the pixel is all pane or all backdrop, with no samples in between.
hint Write gl_SampleMask[0], and no discard.

forbids OpDemoteToHelperInvocation
title No demote
why demote, like discard, gives up every sample of the fragment together. The mask is the only way the pane is see-through here. With glslang 15.4 and later (the Vulkan SDK 1.4.357 has 16.4.0), discard itself compiles to OpDemoteToHelperInvocation for Vulkan 1.3, so a discard fails this check instead of the one above.
hint Write gl_SampleMask[0], and no demote.

pixel 40 40 rgb 237 227 204 tol 3
title The backdrop is drawn and resolved into the target
why The backdrop is a checker of squares 32 pixels a side, cream (0.93, 0.89, 0.80) where the square's column plus row is even: (40, 40) is in square (1, 1). Its four samples are all cream, and the resolve averages them into the target when the rendering ends. Without the resolve nothing is written into the target.
hint Draw into the four-sample image and resolve it into the target with MakeResolvingColorAttachment.

pixel 153 161 rgb 92 48 61 tol 3
title The ruby's rim is smoothed: four samples a pixel, averaged
why The ruby's rim crosses pixel (153, 161) at 45 degrees: two of its four samples are inside the disc, ruby blended over slate, (138, 45, 57) each, and two are slate, (46, 51, 64). The resolve averages them: (92, 48, 61) on the reference. Drawn with one sample a pixel, the pixel is all ruby or all slate.
hint The colour image, the depth image and every pipeline at the count ChooseSampleCount gives, 4.

pixel 150 70 rgb 233 132 128 tol 3
title Above, the ruby alone is blended at alpha 0.5
why At (150, 70) only the ruby covers the cream backdrop. Blended with source alpha over one minus source alpha, the colour is 0.5 x ruby + 0.5 x cream, (233, 132, 128). Drawn opaque, it is the ruby's own colour, (230, 38, 51).
hint The blended pipeline's colour attachment with BlendMode::AlphaBlend, and blend.frag's alpha the pane's.

pixel 256 70 rgb 158 119 80 tol 3
title Above, the ruby is over the emerald: drawn far to near
why At (256, 70) the ruby (depth 0.3) and the emerald (0.5) both cover the cream. Over does not commute: drawn far to near, the emerald first and the ruby over it, the colour is (158, 119, 80). Drawn in the list's order, the ruby first, the emerald ends up over the ruby, (86, 176, 89).
hint Sort a copy of the panes by depth, the largest first, before drawing the blended half.

pixel 256 128 rgb 149 112 81 tol 3
title Above, all three overlap in the order far to near
why At (256, 128) all three cover the cream: the sapphire first (depth 0.7), then the emerald, then the ruby, each over what is there, (149, 112, 81). In the list's order the farthest ends up on top, (68, 144, 142).
hint Sort by depth, the largest first; draw each pane with its own push.

pixel 150 326 rgb 234 133 128 tol 3
title Below, the ruby keeps two samples of four
why The ruby's alpha is 0.5: 0.5 x 4 = 2, plus any threshold below 1, rounded down, is 2 in every pixel. Its mask is 0011 turned to start at sample 2: 1100. Two samples ruby, two the cream backdrop, averaged: (234, 133, 128).
hint kept = floor(alpha * 4.0 + threshold); the mask (1 << kept) - 1, turned round by first.

pixel 350 326 rgb 88 200 108 tol 3
title Below, the emerald keeps three samples of four
why The emerald's alpha is 0.75: three samples in every pixel, mask 0111 turned to start at sample 1: 1110. Three emerald samples and one cream: (88, 200, 108).
hint (1 << 3) - 1 is 0111: three bits, three samples.

pixel 230 486 rgb 187 193 211 tol 3
title Below, the sapphire's dither keeps one sample in pixel (even, even)
why The sapphire's alpha is 0.375: 1.5 samples. Pixel (230, 230) of the half is at (0, 0) in its 2 x 2 block, threshold 0.125: floor(1.5 + 0.125) = 1. One sapphire sample and three cream: (187, 193, 211). Rounded to the nearest without the dither, 1.5 gives 2 everywhere.
hint The threshold comes from gl_FragCoord's x and y, each mod 2: 0.125, 0.625, 0.875, 0.375 for (0, 0), (1, 0), (0, 1), (1, 1).

pixel 231 486 rgb 138 158 217 tol 3
title Below, the sapphire's dither keeps two samples in pixel (odd, even)
why Pixel (231, 230) of the half is at (1, 0) in its block, threshold 0.625: floor(1.5 + 0.625) = 2. Two sapphire samples and two cream: (138, 158, 217). Across a 2 x 2 block the sapphire keeps 1, 2, 2 and 1 samples: 6 of 16, alpha 0.375 exactly.
hint The same threshold table; the shader runs once a pixel, so the pixel's place decides.

pixel 256 326 rgb 184 124 96 tol 3
title Below, the ruby and the emerald share the pixel by their masks
why At (256, 70) of the half the ruby keeps samples 2 and 3 (mask 1100), the emerald 1, 2 and 3 (1110). Samples 2 and 3 are both panes', and the depth test keeps the nearer, the ruby; sample 1 is the emerald's; sample 0 is cream. Mean: (184, 124, 96).
hint Each pane's mask starts at its own first sample (ruby 2, emerald 1, sapphire 0); the stippled pipeline has the depth test LESS with depth writes.

pixel 256 384 rgb 134 89 102 tol 3
title Below, all three overlap: each sample is its nearest pane's
why At (256, 128) of the half: sample 0 is the sapphire's only, sample 1 the emerald's, samples 2 and 3 the ruby's. Half ruby, a quarter emerald, a quarter sapphire, no backdrop: (134, 89, 102). The panes are drawn nearest first; the depth test makes that order not matter.
hint Depth test LESS with depth writes on, in the stippled pipeline; each pane at its own depth.

pixel 310 426 rgb 38 166 114 tol 3
title Below, the emerald over the sapphire leaves the sapphire its sample 0
why At (310, 170) of the half the emerald keeps samples 1, 2 and 3 and the sapphire, in this pixel, sample 0 alone: three emerald samples, one sapphire, (38, 166, 114). Turned to start at the same sample, the emerald would hide the sapphire completely.
hint The sapphire's first sample is 0 and the emerald's is 1.
