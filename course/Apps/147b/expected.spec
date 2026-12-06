# Lesson 147, App B: the same balls, a plain floor and wall, lit by a soft sun and the sky, one random sample a pixel
# each frame; the camera slides 0.05 to the right and 0.0125 up each frame for 24 frames, the last captured. Three
# panels of 256 x 256: Lesson 138's accumulation (left), reprojected with no test (middle), reprojected with the depth
# test (right). The expected values are the reference app's on the course's GPU; every mistake named was measured
# (Lesson 147, Step 6).
lesson L147b Reprojection: ghosts, and the depth test
render size 768 256 compute
args --width 768 --height 256 --frames 24

region 384 154 396 168 mean 0.40 0.49
title With no test, the red ball leaves a ghost
why Right of the red ball the camera now sees floor that the ball stood in front of. Reprojected with no test, those pixels kept the ball's average and add the floor's samples to it a share at a time: the middle panel is 0.444 there, darker and redder than the floor's 0.574 in the right panel. With the depth test in the middle panel too it is 0.574 (measured, Lesson 147, Step 6).
hint The middle panel takes last frame's average wherever the motion vector leads on screen, whatever was there.

region 300 154 310 164 mean 0.25 0.34
title The averages follow the motion vectors
why Inside the red ball, in the middle panel, each pixel adds this frame's sample to the average last frame kept where the motion vector leads, on the ball: 0.292 here. Read at the same pixel instead, the average is of whatever stood there in earlier frames, and the ball is smeared into the floor beside it: 0.391 (measured, Lesson 147, Step 6).
hint Last frame's pixel is where last frame's camera put the point, Lesson 24's divide by w and viewport transform, rounded down: not this pixel.

region 640 154 652 168 mean 0.54 0.61
title The depth test throws the ghost away
why In the right panel the same floor is 0.574: where last frame's depth at the pixel the motion vector leads to is not this point's depth in last frame's view, within 1%, the history is thrown away and the average starts again from this frame's sample. With no test it is the middle panel's 0.444; with the depths compared as stored, z / w, 1% apart, 0.475 (measured, Lesson 147, Step 6).
hint Thrown away means the average is this frame's sample, one frame. Compare depths along the view, not z / w as stored.

region 640 154 652 168 spread 0 0.075
title History thrown away starts again at one frame
why Where the depth test threw the ghost away, the average starts again from that frame's sample, one frame, and every frame after it gets its full share: the floor there spreads by 0.055. With the thrown-away history's frames still counted, every later sample gets a small share and the first sample's noise stays: 0.102 (measured, Lesson 147, Step 6).
hint Thrown away means the sample with frames 1, not the sample with last frame's count.

region 522 215 552 245 spread 0 0.05
title The right panel keeps the floor's history
why Floor seen in every frame keeps its history in the right panel, and its noise falls with the frames averaged: it spreads by 0.035 here. A test that throws good history away leaves it at one sample's 0.171: the stored z turned back as if it ran evenly from near to far, or as if it were reversed depth (measured, Lesson 147, Step 6).
hint The stored depth is z / w, not a distance: turn it back into the depth along the view, n f / (f - z (f - n)), before comparing (Lesson 43).

region 266 215 296 245 spread 0 0.05
title Each frame's share is 1 / (frames + 1)
why The running average gives the new sample 1 / (frames so far + 1), so that every frame counts alike and the noise falls with the frames: 0.035 here, against one sample's 0.171 (Lesson 138). A fixed share of 1/2 stops at 0.104; a share of 1 / frames so far keeps one sample, 0.171 (measured, Lesson 147, Step 6).
hint average + (sample - average) / (frames so far + 1), and the frames counted in the average's fourth channel.

region 10 215 40 245 spread 0.12 1
title Lesson 138's average starts over when the camera moves
why The left panel is Lesson 138's accumulation: its key holds the view-projection matrix, the camera moved every frame, so every frame started over and the floor keeps one sample's noise, 0.171. With the matrix left out of the key the average never starts over: the floor's spread falls to 0.035, an average of frames that each saw another place (measured, Lesson 147, Step 6, run b08).
hint The key's viewProjection must be this frame's matrix: NextAccumulationFrame then resets, weight 1.
