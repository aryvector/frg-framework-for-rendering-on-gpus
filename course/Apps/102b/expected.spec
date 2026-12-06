# Lesson 102, App B: a foveated mandala. The target is 512 x 512 (the default), its centre (256, 256). Tiles whose
# centre is nearer the target's centre than 100 pixels are 1 x 1, nearer than 180 are 2 x 1, the rest 2 x 2. The
# expected colours are worked out from the README's numbers, and the reference app drew them on the course's GPU with
# the rates emulated. Every pixel checked is one whose colour the specification pins down on any GPU: the rates are
# ones every GPU with the extension must offer at four samples (1 x 1, 2 x 1, 2 x 2), each colour depends only on
# where the fragment's centre is (gl_FragCoord), and the pixels checked inside petals give the same colour wherever
# their fragment area starts.
lesson L102b Variable rate shading: a foveated mandala
render size 512 512
shader Shaders/petal.frag

requires OpImageFetch
title The emulation reads its tile's rate with texelFetch
why Where the GPU does not apply the rates, each pixel reads the code of its tile from the rate image, texel (x / 8, y / 8) exactly, unfiltered: texelFetch, which compiles to OpImageFetch. A filtered read between two tiles would give a code that is neither.
hint texelFetch(rates, ivec2(gl_FragCoord.xy) / 8, 0).r, the rates a usampler2D.

pixel 257 165 rgb 62 134 148 tol 3
title In the middle, every pixel is shaded on its own (1 x 1)
why Pixel (257, 165) is on a teal petal 91 pixels above the centre, in a tile whose centre is nearer than 100: 1 x 1, code 0. It takes the grain at its own centre, -1 there: 62, 134, 148. Shaded 2 x 1 it would be 76, 165, 182; 2 x 2, 90, 194, 214.
hint A tile whose centre is nearer the target's centre than 100 pixels is (0 << 2) | 0. The emulation then shades at the pixel's own centre.

pixel 412 215 rgb 202 152 55 tol 3
title In the middle ring, two pixels across share one shading (2 x 1)
why Pixel (412, 215) is on a gold petal, in a tile whose centre is between 100 and 180 pixels from the target's centre: 2 x 1, code 4. Its fragment area's centre is on a whole number across, where the grain is 0, and on a pixel's centre down, where it is -1: 202, 152, 55. At 1 x 1 and at 2 x 2 the grain is 0 here and the pixel 239, 179, 65 and 240, 180, 65.
hint 2 x 1: (1 << 2) | 0, which is 4: the width's log2 in bits 2 and 3, the height's in bits 0 and 1.

pixel 254 40 rgb 212 74 79 tol 3
title Outside, each 2 x 2 area is shaded once
why Pixel (254, 40) is on a red petal 216 pixels above the centre, in a tile at 2 x 2, code 5. Its fragment area's centre is on whole numbers both ways, where the grain is 0: 212, 74, 79. Shaded 1 x 1 it is 255, 96, 103; 2 x 1, 245, 85, 91.
hint Farther than 180 pixels: (1 << 2) | 1, which is 5.

pixel 136 62 rgb 82 38 59 tol 50
title A petal's edge is a blend of its samples (Lesson 45)
why Pixel (136, 62) is on the edge of a red petal: of its four samples, two are in the petal and two on the ground, and the resolve averages them: about halfway, 82, 38, 59. Drawn at one sample a pixel, or resolved by taking one sample, an edge pixel is all petal (152, 53, 57 here) or all ground (11, 22, 60). The tolerance is wide on purpose: one sample more or less in the petal, on another GPU, still passes.
hint The colour image has four samples, the pipeline's sample count is four, and the rendering resolves it into the target with VK_RESOLVE_MODE_AVERAGE_BIT.

pixel 256 196 rgb 109 235 255 tol 3
title The inner ring is drawn with its own slice: teal, 8 petals (Lesson 32)
why Pixel (256, 196) is on the middle line of the first teal petal, 60 pixels above the centre: the inner ring's slice, colour (0.36, 0.78, 0.86), 8 petals from 14 to 96 pixels out. It is drawn last, bound with the offset of slice 3, 3 x the stride.
hint Draw k binds the set with one dynamic offset, k x stride, and the stride is DynamicStride of the slice's size and minUniformBufferOffsetAlignment.

pixel 287 140 rgb 253 190 69 tol 3
title The middle ring is drawn with its own slice: gold, 12 petals (Lesson 32)
why Pixel (287, 140) is on the middle line of the first gold petal, turned 15 degrees, 120 pixels out: slice 2, colour (0.96, 0.72, 0.26). With another slice's offset this ring takes that slice's colour and shape.
hint The offsets in the order of the draws: the ground 0, the red ring 1 x stride, the gold 2 x stride, the teal 3 x stride.

pixel 256 76 rgb 198 69 74 tol 3
title The outer ring is drawn with its own slice: red, 12 petals (Lesson 32)
why Pixel (256, 76) is on the middle line of the first red petal, 180 pixels above the centre, where no gold petal covers it: slice 1, colour (0.86, 0.30, 0.32).
hint One set, written once with a range of one slice; each draw binds it again with its own offset.
