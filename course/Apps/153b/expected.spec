# Lesson 153, App B: a tiny neural network makes a 64 x 64 picture four times larger. The picture is 512 x 512, four
# panels: the input, each pixel drawn 4 x 4 (top left); the network's 256 x 256 (top right); the truth the input was
# averaged from (bottom left); the errors (bottom right): for each of the 64 rows a bar of the nearest pixel's error,
# amber, and one of the network's, cyan, 1,000 pixels a unit of root-mean-square error; below them, the same over the
# whole picture. Every value checked here was measured on the emulated path and is expected on the real one (cooperative
# matrices), which has not been run: the products of halves are exact in fp32, and only the order of the adds should
# differ, far below one level of 255.
# Stage 3 checks the emulated path's shader, upscale.comp.
lesson L153b Cooperative matrices: a tiny neural upscaler
render size 512 512 compute
shader Shaders/upscale.comp

requires OpControlBarrier
title The rows in shared memory are whole before anyone reads them
why Each product reads rows of shared memory that other invocations of the group wrote: invocation i computes the elements i, i + 64, i + 128, ... of the 64 x 16 result, which belong to 16 different pixels. barrier() makes every invocation wait until all 64 have written. The tree that adds the errors up needs one after every step as well.
hint barrier() after the inputs are gathered, after the hidden layer, after the outputs, and in the tree: each where every invocation of the group reaches it. It compiles to OpControlBarrier.

pixel 282 80 rgb 221 221 221 tol 3
title The network sharpens the ring's edge
why Pixel (26, 80) is just inside the ring's outer edge, 235 in the truth. The input is 4 x 4 averages, so the nearest pixel is 181 from x = 24 to 27; the network, from the 16 pixels around, puts the edge back where it was: 221. A product read the wrong way round, the layers swapped, or a row of shared memory read before it was written gives something else.
hint Row k of layer 1 is input k: element (k, j) at k x 16 + j. Layer 1 and its ReLU first, layer 2 second.

pixel 303 190 rgb 84 84 84 tol 3
title The stripes come back from their averages
why Pixel (47, 190) is on the dark side of a stripe's edge, 54 in the truth. Its low-resolution pixel averages it with three light ones: 199. The network, which has learned what edges do, gives 84. Without the ReLU the two layers are one linear map and the edge stays soft.
hint The hidden layer is max(sum, 0.0), rounded to a half, before layer 2 reads it.

pixel 316 281 rgb 51 217 255 tol 3
title Row 8's error is added up whole
why Row 8 of the input crosses the ring and the disc. Its network bar, 1,000 times the square root of its added-up squared error over its 1,024 pixels, is 69 pixels long, so pixel 60 of the bar is lit. More than half of that error is the disc's, in the right half of the row: a tree that starts at the wrong stride, misses a barrier between its steps, or keeps one invocation's error instead of the sum, gives a shorter bar.
hint The tree halves the stride from 32 to 1, adding tree[i + stride] into tree[i] for i below the stride, with barrier() after each step, every invocation reaching it; invocation 0 writes tree[0].

pixel 316 496 rgb 51 217 255 tol 3
title The network's error over the whole picture
why Below the rows, the second level of the reduction: the 64 rows' sums added up and over all 65,536 pixels: the network's error is 0.064, a bar 65 pixels long, so pixel 60 is lit; the nearest pixel's is 0.111.
hint show.comp adds rowError over all 64 rows, then divides by 65,536 pixels before the square root.

pixel 361 466 rgb 255 153 38 tol 3
title The nearest pixel's error over the whole picture
why The amber bar is what the network is measured against: drawing each input pixel as a 4 x 4 block. Its error over the whole picture is 0.111, 111 pixels long, so pixel 105 is lit. Its sum comes from the same tree, in the second number of each invocation's pair.
hint Each invocation's pair is the network's squared error and the input pixel's, against the same 16 pixels of the truth.
