# Lesson 63, App B: a shuffle ripple. 512 x 512; the centre is the middle of pixel (256, 256), so along row 256 the
# pixel (256 + k, 256) and the pixel (256 - k, 256) are both k pixels from it. Left of column 256 the rings as made,
# from column 256 on the rings smoothed. Seed 63: the widths in pixels are 11, 16, 17, 13, 10, 15, 9, 14, 12, 6 ...
lesson L63b Ballot, shuffle, clustered: a shuffle ripple
render size 512 512 compute
shader Shaders/ripple.comp

requires OpGroupNonUniformShuffleXor
title The widths are smoothed with shuffles
why A ring's smoothed width is the sum of the four widths of its quad, gathered by a butterfly of two exchanges, subgroupShuffleXor by 1 and then by 2, which compile to OpGroupNonUniformShuffleXor: no shared memory, no barrier.
hint quad = w + subgroupShuffleXor(w, 1u); then quad += subgroupShuffleXor(quad, 2u). Every invocation takes both shuffles, before any if.

requires OpControlBarrier
title The prefix sum's rounds wait at a barrier
why The radii are a prefix sum over all 64 rings, 8 subgroups here: Lesson 58's rounds in shared memory, where each round reads entries other invocations write. barrier() orders the writes and the reads; it compiles to OpControlBarrier.
hint A barrier after the first write, then in each round: read, barrier, add, barrier. Every one outside any if.

pixel 251 256 rgb 187 238 251 tol 1
title The first ring starts at the centre
why Pixel (251, 256) is 5 pixels left of the centre, in the middle of ring 0 as made (11 pixels wide): a crest. A ring's inner radius is the sum of the widths inside it, which for ring 0 is none: an exclusive prefix sum. The inclusive sum starts ring 0 at 11 pixels, and nothing is drawn nearer than that.
hint The inner radius is the inclusive running total less the ring's own width.

pixel 36 256 rgb 145 188 205 tol 1
title The radii add up all the rings inside
why Pixel (36, 256) is 220 pixels left of the centre: the middle of ring 20 as made, whose inner radius is the sum of 20 widths, 848 quarter pixels. A total whose round reads an entry while another invocation writes it leaves this pixel in no ring, black (measured: no barrier between a round's reads and its writes); one that keeps the ring's own width puts it at another place across a ring. A missing last round, d = 32, does not show here, 20 rings in: the far corner's check catches it.
hint Six rounds, d = 1, 2, 4, 8, 16, 32, each with its two barriers (Lesson 58).

pixel 451 256 rgb 145 189 206 tol 1
title Each smoothed ring is its four's mean
why Pixel (451, 256) is 195 pixels right of the centre, in the middle of smoothed ring 18 (rings 16 to 19 are 6, 11, 13 and 17 pixels as made, 11.75 each smoothed). Rings as made, or each ring averaged with its neighbour only, or a second shuffle of the width instead of the pair's sum, put other rings here.
hint The second exchange shuffles the pair's sum, not the width: after it, all four invocations of a quad hold the same sum of four.

pixel 380 256 rgb 113 151 172 tol 1
title The smoothing holds near the centre too
why Pixel (380, 256) is 124 pixels right of the centre: smoothed ring 10, inner radius 486 quarter pixels, 33 wide.
hint The width written for the right half is the quad's sum, in quarter pixels; the left half's is 4 times the width.

pixel 421 256 rgb 5 26 56 tol 1
title Smoothing keeps each four's total: ring 16 starts at the same radius on both sides
why The four widths of a quad add up to the same whether smoothed or not, so every fourth ring starts at the same radius on both halves: ring 16 at 165 pixels, where the colour is the trough's, (0.02, 0.10, 0.22). A smoothing that changes a quad's total moves it.
hint Shuffle by 1, add; shuffle the sum by 2, add: four widths, each counted once.

pixel 508 508 rgb 17 59 101 tol 1
title The triangle covers the far corner
why One triangle with corners at (-1, -1), (-1, 3) and (3, -1) covers the whole target: every pixel runs the fragment shader once. A triangle of corners -1 and 1 covers only half of it, and leaves the clear's 2E3440 here.
hint Three corners from gl_VertexIndex, counter-clockwise on the screen, so that the builder's default culling of back faces keeps the triangle.
