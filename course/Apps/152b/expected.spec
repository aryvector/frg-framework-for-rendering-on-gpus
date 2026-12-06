# Lesson 152, App B: a floor and two balls under a square lamp and a blue sky, 768 x 256, three panels of one still view,
# 8 frames of one sample a pixel; the 8th frame is captured. Left: the average over time, a white dot at each of four
# sparks. Middle: five a-trous passes guided by depth, normal and the noise each pixel reports, each pass worked from
# tiles in shared memory. Right: where each spark's 1 ended up, on a heat scale, with rings drawn with 4 samples a pixel.
# The expected values are the reference app's on the course's GPU; every mistake named was measured (Lesson 152, Step 6).
lesson L152b Spatiotemporal filtering: filter footprints
render size 768 256 compute
args --width 768 --height 256 --frames 8

region 336 160 376 200 spread 0 0.032
title The filter smooths the orange ball's shadow
why In the middle panel the floor in the orange ball's shadow spreads by 0.0266. With the variance E[x^2] - E[x], or the moments not averaged over the frames, the variance is 0, the guide refuses every tap that differs at all, and it spreads by 0.0435; dividing by the variance, not its root, 0.0362; with the group's pixels taken as 8 x 8 neighbours while the tile is the lattice, 0.0625; with no barrier() between loading the tile and reading it, 0.0369 in each of four runs, a race: another run or another GPU may give another value (measured, Lesson 152, Step 6).
hint Load the whole 12 x 12 tile, then barrier(), then read every tap from it; the group's pixels are lattice + gap x (block x 8 + local).

region 276 10 316 30 mean 0.40 0.55
title Filtering keeps the lit floor's brightness
why The lit floor in the middle panel averages 0.4666. With one point of the tile loaded an invocation, 64 of its 144, or the tile loaded from neighbouring pixels rather than spaced by the gap, the middle panel comes out black, 0.0000 (measured, Lesson 152, Step 6).
hint 64 invocations load 144 points: each loads the points k, k + 64, k + 128 below 144; point (i, j) is the pixel first + gap x (i, j).

region 565 41 572 48 mean 0.26 0.42
title On the lit floor a spark's footprint reaches 12 pixels
why The spark on the lit floor, where the samples scatter, spreads its 1 to the pixels 12 to the right of it: 0.3235 on the heat scale. With the variance 0 (E[x^2] - E[x], or the moments not averaged) the guide keeps it on its own pixel, 0.1986; dividing by the variance, 0.2175; with the sparks summed but not divided by the weights, 0.1997 (measured, Lesson 152, Step 6).
hint Carry the sparks with the colour's own weights: the sum of w x spark over the sum of the weights.

region 609 172 616 179 mean 0 0.10
title The footprint in the shadow stops at the shadow's edge
why The spark in the orange ball's shadow takes its value from the shadow: 20 pixels to its right, where the floor is lit, the heat is 0.0625. Without the brightness guide it spreads onto the lit floor, 0.1457; with the variance not carried from pass to pass, 0.1178; with no barrier() in the tile, 0.1489 in each of four runs, a race (measured, Lesson 152, Step 6).
hint Multiply each tap's weight by exp(-|b_p - b_q| / (4 x sqrt(variance_p) + 1e-4)), and pass on the sum of w^2 x variance over the square of the weights' sum.

region 640 144 648 152 mean 0 0.10
title The footprint beside the teal ball stays out of the orange ball's shadow
why The spark on the floor left of the teal ball does not reach into the darker floor 18 pixels to its left: 0.0569. Without the brightness guide it does, 0.1459; with the variance not carried, 0.1350 (measured, Lesson 152, Step 6).
hint The variance the guide divides by is the variance of the image this pass reads, carried from pass to pass.

pixel 698 151 rgb 129 133 136 tol 12
title The rings' edges are smoothed by 4 samples
why Pixel (698, 151) lies on the edge of a ring over the teal ball: 2 of its 4 samples are inside, and resolved by averaging it is half the ring's white and half the dimmed ball, 129, 133, 136. Drawn with one sample a pixel straight into the image, its one sample is inside and it is the ring's white, 255, 255, 255 (measured, Lesson 152, Step 6). The standard sample locations are assumed (Lesson 45); a GPU without them may cover 1 or 3 samples.
hint ChooseSampleCount, 4 wanted; the image and the pipeline both of 4 samples; MakeResolvingColorAttachment into a single-sample image, mode AVERAGE.
