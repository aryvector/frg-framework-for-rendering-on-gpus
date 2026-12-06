# Lesson 71, App A: the dropped barrier. A harbour at dusk, 512 x 512, exposed by a light meter, blitted onto the
# 512 x 512 target. The inset at (400, 400) is the meter's view: 16 x 16 squares of 6 pixels, one a tile.
lesson L71a Finding a race on purpose: the dropped barrier
render size 512 512 compute
shader Shaders/meter.comp

requires OpControlBarrier
title The meter's tree waits at its barriers
why Each round of the tree reads entries of shared memory that other invocations wrote in the round before. Only barrier() makes every invocation of the group finish one round before any starts the next, and it compiles to OpControlBarrier.
hint barrier() after the values are put in shared memory, and at the end of every round of the loop, outside the if, where every invocation of the group reaches it.

pixel 100 40 rgb 46 50 90 tol 3
title The exposure comes from the whole picture's mean
why The sky near the top is the scene's light times the exposure, 0.18 / exp(mean), where the mean is the meter's: the sum of log luminance over all 262144 pixels, divided by 262144. A tile summed wrong, a level that adds the wrong values, or a mean divided by anything else moves every pixel of the picture, this one with it.
hint Level 1 adds the 256 tiles' sums in the same tree and divides by 512 x 512. The exposure reads that one number.

pixel 403 403 rgb 52 52 52 tol 2
title The meter's first tile is its own mean
why The inset's top-left square is tile 0, the night sky's darkest corner: exp of the tile's sum over 1024, exposed like the picture. It moves if the tree adds an entry another invocation has not written yet (a barrier missing after the values go into shared memory, or at the end of a round), or if it adds only some of its 256 entries.
hint The tree: the values into shared memory, then barrier(); strides 128, 64, ... 1, each round's add inside if (lane < stride) and its barrier() after the if.

pixel 451 439 rgb 209 209 209 tol 2
title The tile in the sun's glow is its own mean
why Square (8, 6) of the inset is a tile in the sun's glow: bright, so that a tile summed wrong shows as a change of tens of levels, not of a few.
hint Every round of the tree ends with barrier(), outside the if. Invocation i of a tile reads the 2 x 2 pixels at the tile's corner plus 2 x (i % 16, i / 16), and sums them before they go into shared memory.

pixel 493 493 rgb 90 90 90 tol 2
title The last tile is measured
why Square (15, 15) is tile 255, the last group of level 0. Level 0 needs one group a tile, 256 groups; with one fewer, tile 255's sum is never written, the square shows what the buffer held, and the mean is wrong with it.
hint vkCmdDispatch for level 0 is 256 groups along x; for level 1, one group.
