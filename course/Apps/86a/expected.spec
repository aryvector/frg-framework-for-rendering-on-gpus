# Lesson 86, App A: a city behind a wall. The target is 512 x 512 (the default). The wall's depth is made into a
# pyramid, 256 x 256 down to 2 x 2; each of the 24 buildings is tested against it; the kept ones are drawn, the culled
# ones are red stripes through the wall; three panels along the bottom show levels 2, 4 and 6 of the pyramid. The
# expected colours are the reference app's on the course's GPU.
lesson L86a Hierarchical depth and occlusion: a city behind a wall
render size 512 512 compute
shader Shaders/pyramid.comp

requires OpControlBarrier
title The tree's steps wait for each other
why Each step of the pyramid's tree reads depths that other invocations wrote in shared memory in the step before. barrier(), which compiles to OpControlBarrier, holds every invocation of the group until all have reached it, so no one reads a depth before it is written.
hint barrier() after each invocation writes its own depth, and once more at the end of every pass of the tree's loop, outside the if.

pixel 446 250 rgb 237 46 36 tol 3
title A house behind the wall is culled
why Building 11 stands behind the wall, right of the gate, and no part of it rises above the wall. At level 5 its rectangle touches four texels, each 64 pixels wide, and every one of them holds only the wall's depth, 0.7677, nearer than the house's 0.8926: it is culled, and drawn as red stripes through the wall. This pixel is on one of its stripes, where no other building's outline falls. The wall's own colour here means the test kept it: it read a level too coarse, whose texels take in the sky above the wall, or the comparison is wrong.
hint The finest level at which the rectangle spans at most two texels each way; culled when the building's nearest depth is greater than the farthest depth read there.

pixel 16 280 rgb 237 46 36 tol 3
title A small shed far behind is culled at a finer level
why Building 18 is small and far, at the left edge of the picture: its rectangle is 29 pixels wide and spans two texels each way already at level 4, where a texel is 32 pixels wide. It is tested there, and culled. This pixel is on one of its stripes. Building 0's outline covers this pixel too: a test that wrongly culls building 0 paints a stripe here as well, so this check tells a kept shed only while building 0 is kept, as it should be.
hint The level is worked out for each building, from its own rectangle: a small one is tested at a finer level than a large one.

pixel 388 95 rgb 169 161 146 tol 3
title A tower that rises above the wall is kept
why Building 4 is 8 high and the wall 5: its top is seen above the wall, where this pixel is. Its rectangle reaches from the sky to the ground, so it is tested at level 7, whose texels each hold the sky's depth, 1.0, the farthest there is: nothing hides it. Another colour here means it was culled: the pyramid keeps the nearest depth of four where it must keep the farthest, or the levels above 3 were never built.
hint Each texel of a level keeps the farthest of the four below it: the largest, with 0 near and 1 far. Levels 4 to 7 come from a second dispatch, which reads level 3.

pixel 218 232 rgb 59 123 124 tol 3
title A house seen through the gate is kept
why Building 8 stands behind the wall, left of the gate, and only its right end is seen through the gate, where this pixel is. At level 5 its rectangle touches four texels; the two on the left hold only the wall, and the two on the right take in the gate, whose far depth keeps it. A test that reads one texel, the rectangle's first, culls it.
hint Read every texel the rectangle touches at its level, from the first to the last, across and down: up to four.

pixel 170 300 rgb 45 84 132 tol 3
title The sentry box in front of the wall is kept
why Building 23 stands in front of the wall: its depth, 0.6753, is nearer than the wall's 0.7677, so the wall cannot hide it. Culled, the comparison is turned round, or the pyramid's texels hold something that is no depth.
hint Culled only when the building's nearest depth is greater than the farthest depth read: 0 is near and 1 is far.

pixel 122 318 rgb 105 102 90 tol 3
title A hidden hall the pyramid cannot prove hidden is kept
why Building 1 is hidden: every pixel it would cover is the wall's. But it is 97 pixels high, and the finest level at which its rectangle spans two texels is level 6, whose texels are 128 pixels wide and take in the sky above the wall. The pyramid's test keeps it: conservative, it may keep what is hidden, and never culls what is seen. This pixel is the wall's, where one of the hall's stripes would be. A stripe here means the test read a finer level than the rectangle allows, or every pixel of the depth buffer: exact, and not the pyramid's test.
hint At most four texels are read, at the finest level where the rectangle spans at most two each way; never a finer one.

pixel 310 105 rgb 104 56 56 tol 3
title The palace, wider than half the picture, is kept
why Building 22 is 306 pixels wide: only at level 7, 2 x 2 texels, does its rectangle span two texels. Every texel there takes in the sky, so it is kept, and this pixel shows it above the wall. A stripe or the sky here means level 7 does not hold the farthest depths: the second dispatch's tree is wrong.
hint The second dispatch is the first one again, with level 3 as its source: its tree makes levels 5, 6 and 7.

pixel 93 427 rgb 255 237 191 tol 3
title Level 2 keeps the gate's top row
why The first panel shows level 2, 64 x 64 texels of 8 x 8 pixels. This texel covers rows 216 to 223 of the picture, inside the gate: its upper rows are the underside of the lintel, and only its lower rows look through the gate, to the far plane. The farthest of them all is 1.0, drawn as the brightest colour. Dark here means a step of the tree did not take all four depths: the one below, or the one below and to the right, was left out.
hint Each step keeps the farthest of four: its own depth and the three a stride away, to the right, below, and both.

pixel 250 423 rgb 255 237 191 tol 3
title Level 4 keeps the top of the gate
why Still the second panel, level 4. This texel covers columns 224 to 255, rows 192 to 223: the lintel, and under it the top six rows of the gate, which look through to the far plane. The farthest of them all is 1.0. That depth reaches level 3, which level 4 is made from, only through all three steps of the tree, each reading what the step before wrote. Dark here means a step read a slot before another invocation had written it: on the course's GPU, that is what a barrier missing after a step of the tree does.
hint barrier() at the end of every pass of the tree's loop, after the if, as well as before the loop.

pixel 244 440 rgb 255 237 191 tol 3
title The second panel shows level 4
why The second panel shows level 4, 16 x 16 texels of 32 x 32 pixels. This texel covers columns 192 to 223, rows 256 to 287: mostly wall, and the left edge of the gate. The farthest depth in it is the far plane's, seen through the gate. Dark here means the panel shows a finer level, where this place is all wall, or the pyramid keeps the nearest depth.
hint The panel reads the pyramid with textureLod at the level it shows; the sampler must not clamp the level to 0.

pixel 382 452 rgb 97 94 91 tol 3
title The third panel shows whole texels of level 6
why The third panel shows level 6, 4 x 4 texels, each 32 pixels of the panel. This pixel is the last but one, across, of the texel that covers columns 0 to 127 and rows 256 to 383 of the picture: the wall, and the ground in front of it. Its farthest depth is the wall's, 0.7677. A lighter colour means the sampler blends this texel with its neighbour, which takes in the gate: a depth blended from two is a depth nothing is at.
hint The sampler's filter is nearest, and so is its mipmap mode: one texel of one level.

pixel 400 452 rgb 255 237 191 tol 3
title Level 6 keeps the gate
why The next texel of level 6 covers columns 128 to 255 and rows 256 to 383: mostly wall, and the left half of the gate. The farthest depth in it is the far plane's, seen through the gate, so it is the brightest colour. Dark here means the pyramid keeps the nearest of four, and the gate is lost.
hint max, not min, in the first read and in every step of the tree.
