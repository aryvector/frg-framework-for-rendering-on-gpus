# Lesson 148, App B: a floor and three blocks under 64 coloured lamps, seen from straight above, 1024 x 256, four
# panels; the second of 2 frames is captured. First: no reuse, 8 fresh candidates and one shadow ray a pixel. Second
# and third: each pixel's reservoir combined with 16 neighbours' within 16 pixels, chosen by random numbers, then by a
# scrambled Sobol set. Fourth: the poster of where the neighbours fall, and the share of them taken, counted a subgroup
# at a time. The expected values are the reference app's on the course's GPU; every mistake named was measured
# (Lesson 148, Step 6).
lesson L148b Spatial reuse: sixteen neighbours
render size 1024 256 compute
args --width 1024 --height 256 --frames 2

region 436 20 496 80 spread 0 0.12
title Sixteen neighbours leave less grain
why The second panel combines each pixel's reservoir with up to 16 neighbours': the floor there spreads by 0.0870. With the neighbours counted but never combined it spreads by 0.1518; weighed without their target here, 0.2824 (measured, Lesson 148, Step 6).
hint Combine the pixel's own reservoir, then every neighbour taken, with Lesson 145's CombineReservoirs.

region 436 20 496 80 mean 0.16 0.26
title A neighbour's lamp is weighed by its target here
why A neighbour's lamp is a sample of the neighbour's distribution; only this point's target says what it is worth here: the second panel's floor averages 0.2039. Weighed by the neighbour's W and count alone it is 0.5056; with the counts not summed, 0.5903 (measured, Lesson 148, Step 6).
hint The weight is the lamp's target at this pixel's point x the neighbour's W x its count; then the counts add.

region 455 115 461 165 mean 0.195 0.30
title The floor beside a block is not darkened
why A block's top sees only the lamps above it. Offered to the floor beside it, its reservoir counts candidates that could never have been the low lamps the floor needs: the floor right of the middle block averages 0.2319 with the height test, 0.1612 without it (measured, Lesson 148, Step 6).
hint Take a neighbour only when its stored height is within 0.05 of this pixel's.

region 896 0 1024 128 mean 0.265 0.275
title Sobol neighbours fill every square once
why The first 16 points of a Sobol set, scrambled, put one neighbour in each 8 x 8 square of the 32 x 32 window: every square green, 0.2695. With the second dimension the first's they fall in only 4 of the 16 squares, 0.2230; with the scramble's bit reversals left out, 0.3053 (measured, Lesson 148, Step 6).
hint SobolDimension0 and SobolDimension1 of k, each through OwenScramble with its own seed, reversing the bits before the permutation and after.

region 768 128 896 256 mean 0.12 0.155
title Each pixel scrambles its own points
why The bottom left cell shows the Sobol neighbours of 16 pixels together: each pixel's own scramble spreads them, 0.1367. Unscrambled, every pixel takes the same 16 offsets, and the 16 pixels' dots fall on 16 places, 0.0898 (measured, Lesson 148, Step 6).
hint Scramble with seeds of the pixel's own: seedX = PcgHash of its pass-1 stream's start, seedY = PcgHash(seedX).

region 904 160 1016 184 mean 0.52 0.55
title Each subgroup's count is added once
why The random bar shows the share of the neighbours offered that were taken: 0.5351. With every invocation adding its subgroup's sum both bars are full, 0.5830; with one invocation adding only its own count, 0.2445; with the counters not filled with 0 each frame, full, 0.5830 (measured, Lesson 148, Step 6).
hint subgroupAdd each count; then, only in the invocation subgroupElect chooses, atomicAdd the sums; and fill the counters with 0 at the start of every frame.

region 904 200 1016 224 mean 0.58 0.61
title Neighbours on another surface are not taken
why The Sobol bar counts the neighbours taken: 0.5923. With neighbours on another surface taken too it is 0.6243; unscrambled, 0.5643 (measured, Lesson 148, Step 6).
hint A neighbour is taken when it is inside the view, is not the pixel itself, and its height is within 0.05 of this pixel's.
