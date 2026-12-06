# Lesson 142, App B: a variance poster, 512 x 320, four bands of 128 columns, each a way to end a path in a furnace
# whose every pixel is worth 0.5. In each band 128 rows of estimates, 16 paths a pixel; 128 rows of each pixel's
# standard error, times 4; and a bar, the band's time on the GPU in the frame before, over the longest band's. Three
# frames: the capture is frame 2, whose bars show frame 1's times. The expected values are the reference app's on the
# course's GPU, and hold for 10 other seeds and for a store rounded down or up (Lesson 142, Step 6).
lesson L142b Russian roulette: a variance poster
render size 512 320 compute
args --width 512 --height 320 --frames 3

region 0 0 128 128 mean 0.325 0.35
title Band A, stopped after 4 bounces, leaves a third of the light out
why Every path in band A ends at its fifth wall, wall 4 counted from 0: 0.1 (1 + 0.8 + ... + 0.8^4) = 0.336, a third of the light left out, at every pixel: 0.3373. The mean not divided by the paths, white (measured, Lesson 142, Step 7).
hint Band A ends a path after the light of wall 4, the walls counted from 0; the pixel is the sum of its paths over their number.

region 128 0 256 128 mean 0.49 0.51
title Band B, stopped after 64 bounces, is right
why Band B's paths end at wall 64: 0.5 to six digits, stored as 0.4980, the 8-bit level nearest it. The mean not divided by the paths, white (measured, Lesson 142, Step 7).
hint Band B ends a path after the light of wall 64, the walls counted from 0.

region 256 0 384 128 mean 0.49 0.515
title Band C's roulette is right on average
why Band C plays from wall 0: a new number at or above 0.8 ends the path, and a path that goes on is divided by 0.8. Its mean is 0.5001. Not divided, 0.2779; divided by 0.2, white; ended when the number is below 0.8, 0.1248; every path of a pixel the same numbers, 0.4487 (measured, Lesson 142, Step 7).
hint After the wall's light and throughput x 0.8: a number at or above 0.8 ends the path; otherwise throughput / 0.8.

region 256 0 384 128 spread 0.095 0.13
title Band C's roulette makes noise
why A roulette path's length is random, and so is its light: band C's pixels spread by 0.1128 at 16 paths. Ended at band B's limit instead, no noise at all, 0.0000; every path of a pixel the same numbers, 0.3075 (measured, Lesson 142, Step 7).
hint Band C ends its paths only by the roulette, with no limit beside it; each path of a pixel draws on from the pixel's one stream.

region 384 0 512 128 mean 0.49 0.51
title Band D's roulette is right on average
why Band D's mean is 0.5001. Not divided by 0.8, 0.3863; divided by 0.2, white; ended when the number is below 0.8, 0.3083 (measured, Lesson 142, Step 7).
hint Band D plays the same roulette as band C, from wall 3.

region 384 0 512 128 spread 0.045 0.07
title Band D's three sure bounces halve the noise
why Band D's first three walls are sure: 0.295 of the light comes back with no noise, and its pixels spread by 0.0570, half band C's. With 1 sure bounce, 0.0896; ended at band B's limit, 0.0000 (measured, Lesson 142, Step 7).
hint In band D, play the roulette from wall 3 on, the walls counted from 0.

region 0 128 128 256 mean 0 0.01
title Band A's paths are all alike: no standard error
why In this furnace every path of band A brings back the same light, so its variance is 0 and so is its standard error: 0.0000. Without the mean taken off, the squares alone over n - 1 read 0.3490 (measured, Lesson 142, Step 7).
hint The variance is (the sum of the squares - n x mean^2) / (n - 1), at least 0.

region 256 128 384 256 mean 0.414 0.434
title Band C's standard errors, from each pixel's own paths
why Each pixel works out its own standard error from its 16 paths, the square root of their variance over 16: band C's, times 4, average 0.4226, about 4 x 0.106, close to the 0.1128 its pixels spread by across the band. The variance over n, 0.4092; the standard error not over the square root of n, 0.9888; the mean not taken off, 0.6667; the band ended at a limit, 0.0000 (measured, Lesson 142, Step 7).
hint variance = max(0, (squares - n x mean^2) / (n - 1)); error = sqrt(variance / n); store 4 x error 128 rows below the pixel.

region 384 128 512 256 mean 0.205 0.23
title Band D's standard errors, from each pixel's own paths
why Band D's standard errors, times 4, average 0.2173, about 4 x 0.054. With 1 sure bounce, 0.3398; the standard error not over the square root of n, 0.8035; the mean not taken off, 0.5626 (measured, Lesson 142, Step 7).
hint The same formulas as band C; band D's sure bounces lower its variance.

pixel 243 288 rgb 242 153 38 tol 2
title Band B took the longest: its bar runs to the end
why Band B's paths run 65 walls, the others 5 to 8 on average: band B took the longest in the frame before, and its bar, its time over the longest, runs to the end, to x = 119 of its band. A region ended before it began, no region of the four together, or all four bands in band A's region: the bar is red (measured, Lesson 142, Step 7).
hint Begin each band's region before its dispatch and End it after; region 4 around all four; each share is the band's time over the longest band's.

pixel 264 288 rgb 242 153 38 tol 2
title Band C's time was measured: its bar is orange
why Band C's region was begun and ended, read at the start of the next frame, and ValidateTimings found nothing wrong with it inside region 4's: orange. Its region never ended, or ended before it began, or region 4 never written: red (measured, Lesson 142, Step 7).
hint Read the times at the start of the next frame, before Reset; a band's time is a time when it and region 4's are there and ValidateTimings({band, time}, region 4's) is empty.

pixel 348 288 rgb 20 20 20 tol 2
title Band C's bar ends before three quarters of band B's
why Band C's paths are 5 walls on average to band B's 65; on this GPU its time was well under three quarters of band B's, so its bar is dark grey at x = 92 of its band. Each share taken over the shortest band's time, every bar runs to the end: orange there (measured, Lesson 142, Step 7).
hint Each band's share is its time over the longest time that is a time, at most 1; the bar is share x 112 pixels long.
