# Lesson 95, App B: a wall of twelve toys, and one picked. The target is 512 x 512 (the default), and RunApps runs two
# frames: the first frame's ids are read back, and the second frame, the one checked, shows what was under the picked
# pixel, (306, 258) by default: triangle 96 of toy 6, a mirror ball. The tiles are in the row y 484 to 497, 18 pixels
# apart from x = 16; tile k's centre is (23 + 18 k, 490). The expected colours are the reference app's on the course's
# GPU.
lesson L95b The visibility buffer: a wall of toys, and one picked
render size 512 512
shader Shaders/show.frag
args --frames 2

requires OpImageFetch
title The second pass reads the ids with texelFetch
why An id is a whole number in an R32_UINT target, read at the pixel's own texel. texelFetch takes the texel's integer address, and compiles to OpImageFetch. A second pass that reads no id is not showing a visibility buffer.
hint texelFetch of the usampler2D, at the pixel's own integer coordinates, level 0.

forbids OpImageSampleImplicitLod
title An id is fetched, never sampled
why texture() takes a coordinate from 0 to 1 and lets the sampler turn it back into a texel, which lands on the right one only while the target and the screen are the same size (Lesson 94, Step 2). An id one texel off is another triangle's. texture() compiles to an implicit-level sample.
hint texelFetch for the pixel's own id and for the rim's neighbours alike.

pixel 256 20 rgb 19 22 33 tol 2
title Where no toy is, the wall
why No triangle covers this pixel: the first pass leaves the 0 it was cleared to, and the second pass draws the wall, rgb(19, 22, 33). If it is black, the second pass did not run here: its triangle is culled, or does not cover the screen.
hint Read the id first; 0 is the wall. The full-screen triangle needs a pipeline with no culling.

pixel 68 95 rgb 159 53 53 tol 3
title A toy that was not picked keeps its colour
why This pixel is on toy 0, the die at the top left: rgb(159, 53, 53), its colour in this triangle's tone. Toy 0 is not the picked toy, so it is not tinted. If it is, the picked id lost its upper bits on the way back: one byte copied out of the texel's four names toy 0.
hint The picked id is all four bytes of the texel. A pixel is tinted only when its toy is the picked id's toy.

pixel 309 73 rgb 135 17 137 tol 3
title A die shows its front faces
why This pixel is on a front face of toy 2, the die in the top row: rgb(135, 17, 137). There is no depth target, so what makes the front of a toy win is that its back faces are never drawn. With no culling, a back face drawn later covers the front, and this pixel has another triangle's tone.
hint The first pass culls back faces; the meshes' fronts are counter-clockwise.

pixel 333 74 rgb 116 15 117 tol 3
title An id is the toy and the triangle, plus 1
why Another face of toy 2: rgb(116, 15, 117), the toy's colour in the tone of this triangle. The first pass adds 1 so that 0 stays "nothing here", and the second pass takes it off before it splits the number. With the 1 added and not taken off, or taken off and never added, every pixel is shown as the triangle beside its own, in that one's tone.
hint One pass adds the 1 and the other takes it off, before the shift and the mask.

pixel 447 327 rgb 215 128 38 tol 3
title Every command is drawn, each toy in its own place
why This pixel is on toy 11, the last, the mirror ball at the bottom right: rgb(215, 128, 38). Its command is the twelfth of the call, and its firstInstance, 11, is what puts it there and gives it its colour. A call of one command draws toy 0 alone; commands whose firstInstance is 0 draw twelve toys on top of each other at toy 0's place. Either way this pixel is wall.
hint One call, twelve commands, 20 bytes apart. Each command's firstInstance is its toy's number, and the vertex shader reads it as gl_InstanceIndex.

pixel 197 115 rgb 168 30 100 tol 3
title A ball is drawn from the ball's own vertices
why This pixel is on toy 1, a mirror ball: rgb(168, 30, 100). The ball's indices count from the ball's first vertex, which is vertex 24 of the pool, and they start at index 36. A ball's command with a vertexOffset of 0 or a firstIndex of 0 draws something else out of the pool, and this pixel changes.
hint A ball's command: 672 indices from index 36, with 24 added to each.

pixel 306 258 rgb 255 255 255 tol 2
title The picked triangle is white
why This is the picked pixel itself. The id read back from under it is the id of every pixel of its triangle, and the second pass paints those white. If it is not white, the id read back is not the one under (306, 258): the texels come back row after row from the top, 4 bytes each, so the texel starts at byte 4 x (258 x 512 + 306).
hint Rows from the top, each the target's width; 4 bytes a texel; y times the width, plus x. The ids are read after the frame that drew them is submitted.

pixel 323 213 rgb 128 219 219 tol 3
title The picked toy is tinted
why This pixel is on toy 6, the picked toy, in another triangle than the picked one: its colour mixed towards white by 0.45, rgb(128, 219, 219). With nothing picked, or the whole toy painted white, it is another colour.
hint Compare toys for the tint, and whole ids for the white triangle.

pixel 309 184 rgb 255 209 51 tol 3
title The picked toy has a rim of gold
why This pixel is just outside toy 6, within three pixels of it: gold, rgb(255, 209, 51). The rim is drawn where a pixel and a texel three pixels away disagree about belonging to the picked toy: only the ids know where a toy ends.
hint Four places, three pixels away each way, clamped into the target; only when something was picked.

pixel 23 490 rgb 255 209 51 tol 2
title The first tile says something was picked
why Tile 0 is gold when the picked id is not 0. If it is dark here, the id read back was 0: the texel read is not the picked pixel's, or the ids were read before they were drawn.
hint The picked id is pushed to the second pass of the next frame; RunApps checks the second frame.

pixel 77 490 rgb 255 209 51 tol 2
title The toy's tiles read 6: the tile worth 4 is lit
why Tiles 2 to 5 are the picked toy's number, the highest bit first: 0110. This is tile 3, worth 4. If it is dark, the toy read back is not 6: the upper 16 bits of the id did not arrive, or the two passes disagree on where the toy sits in the id.
hint The toy is the picked id less 1, shifted right by 16. Tile k of 2 to 5 shows bit 5 - k.

pixel 167 490 rgb 255 209 51 tol 2
title The triangle's tiles read 96: the tile worth 64 is lit
why Tiles 7 to 14 are the picked triangle's number, the highest bit first: 01100000. This is tile 8, worth 64. Shown lowest bit first, 96 lights other tiles, and this one is dark.
hint The triangle is the picked id less 1, masked with 0xffff. Tile k of 7 to 14 shows bit 14 - k.

pixel 275 490 rgb 41 43 56 tol 2
title The triangle's tiles read 96: the tile worth 1 is dark
why Tile 14 is the lowest bit of the triangle's number, and 96 is even. If it is lit, the tiles show the id as it was read, 393313, with the 1 still on it, or another triangle's number.
hint Take the 1 off the picked id before splitting it, in the tiles as everywhere else.
