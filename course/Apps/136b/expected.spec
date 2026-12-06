# Lesson 136, App B: a poster, 768 x 320 (the args line), six panels of 128: the same ball under an even sky, estimated
# with 1, 4, 16, 64 and 256 uniform directions a pixel, then the exact answer. Under each, a bar: the root mean square
# error over its panel, measured by a reduction on the GPU, 800 pixels for an error of 1, standing on row 312. The picture
# is written in sRGB. The expected values are the reference app's on the course's GPU, and hold for 20 other seeds
# (Lesson 136, Step 6).
lesson L136b Monte Carlo estimation: noise against samples
render size 768 320 compute
args --width 768 --height 320

region 680 20 728 24 mean 0.69 0.72
title The exact ball is written in sRGB
why The exact answer near the top of the ball is about 0.45 of the light: written as it is, the region is 0.455 bright; through the sRGB curve of Lesson 46, as a display wants, 0.704 (measured, Lesson 136, Step 7).
hint Every colour goes through LinearToSrgb before imageStore: 12.92 l below 0.0031308, else 1.055 l^(1/2.4) - 0.055.

pixel 2 2 rgb 25 29 39 tol 2
title The background is written in sRGB too
why The background is (0.010, 0.012, 0.020) of light, which sRGB stores as (25, 29, 39); stored as it is, (3, 3, 5) (measured, Lesson 136, Step 7).
hint The background goes through the same curve as the balls.

region 552 20 600 24 mean 0.69 0.72
title 256 samples: right on average
why Each sample is (albedo / pi) x sky x cos(theta) / pdf with the pdf 1 / (2 pi): its mean is the exact answer, and the average of 256 is as bright as the exact ball, 0.703. The pdf written 1 / pi halves the light: 0.513; the cosine left out: 0.908 (measured, Lesson 136, Step 7).
hint f = albedo / pi; the sky is 1 above the horizon; cos(theta) = dot(w, n); pdf = 1 / (2 pi); the estimate is the sum divided by the number of samples.

region 40 14 88 38 spread 0.25 0.45
title One sample: grainy
why One uniform direction a pixel: cos(theta) under the sky, or 0 below it, so neighbouring pixels differ by much: spread 0.372 in sRGB. With the pixel left out of its numbers every pixel draws the same directions, and only the ball's shading is left: 0.026 (measured, Lesson 136, Step 7).
hint Each pixel's first state is a hash of its index, mixed with the seed.

region 296 20 344 24 spread 0.045 0.078
title 16 samples: a quarter of the grain of one
why Sixteen samples a pixel spread by a quarter of what one does in light; in sRGB 0.061 here. Every panel taking one sample leaves 0.37 (measured, Lesson 136, Step 7).
hint The panel's samples are 4 to the power of the panel: 1 << (2 x panel).

region 552 20 600 24 spread 0.010 0.026
title 256 samples: a sixteenth of the grain of one
why 256 samples spread by a sixteenth of one sample's in light: 0.017 in sRGB here (measured, Lesson 136, Step 7).
hint The sum is divided by this panel's own count.

region 50 132 78 312 mean 0.52 0.58
title The reduction measures one sample's error
why The bar under the first ball stands rms x 800 pixels high, rms the root mean square of the panel's errors (0 off the ball): 0.210, 168 pixels, region 0.555. A tree that starts at 64 draws 0.428; a tree without barrier() in its loop 0.271 in one run (a race); the root left out 0.212; errors taken after the sRGB curve 0.586 (measured, Lesson 136, Step 7).
hint Sum the panel's squared errors, 256 invocations a group, a tree in shared memory with barrier() after the sums are written and after each step; the root of the sum over the panel's pixels.

region 306 132 334 312 mean 0.215 0.245
title 16 samples: a quarter of the error
why 0.0526, a quarter of 0.210: 42 pixels, region 0.230. One group dispatched, not one a panel, leaves this bar empty: 0.122 (measured, Lesson 136, Step 7).
hint The bar is this panel's own result, rms[panel].

region 562 132 590 312 mean 0.139 0.156
title 256 samples: a sixteenth of the error
why 0.0132, a sixteenth of 0.210: 11 pixels, region 0.150 (measured, Lesson 136, Step 7).
hint The errors are worked out in linear light, before the curve: est minus exact, squared.

region 690 132 718 312 mean 0.11 0.13
title The exact panel has no error
why The exact ball's error is 0 at every pixel, so its bar has no height: region 0.122, the background (measured, Lesson 136, Step 7).
hint The exact panel writes 0 as every squared error; the tree must not start before every sum is in shared memory.
