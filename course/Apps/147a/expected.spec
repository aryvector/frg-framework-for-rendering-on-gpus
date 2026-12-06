# Lesson 147, App A: a camera slides past three balls on a checkered floor, 0.3 to the right and 0.075 up each frame,
# looking at (0, 0.5, 0); the third frame is captured. Four panels of 256 x 256, the render targets half the output's
# size: the frame (top left), its motion vectors (top right), last frame's colour reprojected (bottom left), and each
# pixel's class (bottom right): valid dark green, disoccluded magenta, off-screen amber. The expected values are the
# reference app's on the course's GPU; every mistake named was measured (Lesson 147, Step 6).
lesson L147a Reprojection: where was it last frame?
render size 512 512 compute
args --frames 3

region 388 397 393 402 mean 0.5 0.65
title The floor the red ball hid last frame is disoccluded
why Right of the red ball the camera now sees floor that the ball stood in front of last frame. Last frame's depth at the pixel the motion vector leads to is the ball's, nearer than this floor: disoccluded, magenta, 0.583. With no depth test it comes out valid, 0.250 (measured, Lesson 147, Step 6).
hint Last frame's depth at the pixel the motion vector leads to, against the depth this point had in last frame's view: more than 1% apart is disoccluded.

region 132 397 137 402 mean 0 0.05
title And its history is not used
why A disoccluded pixel has no history of its own: last frame's colour there is the red ball's. The reprojected history stays black there; with no depth test it shows the ball a second time, 0.377 (measured, Lesson 147, Step 6).
hint Take last frame's colour only for a valid pixel.

region 300 470 320 490 mean 0.23 0.27
title The floor finds its history
why Near floor, seen by both frames: last frame stored this point's depth at the pixel the motion vector leads to, to within 1%, so it is valid, dark green, 0.250. Compared to an absolute 0.000001, or with the point's depth in this frame's view, or against this frame's own targets, it comes out disoccluded, 0.556 to 0.583 (measured, Lesson 147, Step 6).
hint The depth to compare with is the point's depth in last frame's view, the w of last frame's clip position; the test is relative, 1% of it; and the depth it is compared with is last frame's target, not this frame's.

region 256 300 261 340 mean 0.6 0.7
title What last frame never saw is off-screen
why The left edge of this frame was outside last frame's picture: its position in last frame is left of pixel 0. Amber, 0.667. With no off-screen test the targets are read outside, and the pixels come out disoccluded, 0.583 (measured, Lesson 147, Step 6).
hint A pixel outside 0 to the targets' width, or height, is off-screen, tested before anything is read there.

region 256 256 512 512 mean 0.266 0.272
title The classes in proportion
why 62,190 valid, 1,422 disoccluded and 1,924 off-screen of 65,536 pixels: a mean of 0.269 for the panel. A position half a pixel off, from the pixel's corner instead of its centre, sends hundreds of pixels to a neighbour: 0.274 (measured, Lesson 147, Step 6).
hint Far off: which class has grown? Last frame's position is the pixel's centre, pixel + 0.5, plus the motion vector.

pixel 346 160 rgb 223 106 128 tol 2
title The red ball's motion vector
why The motion vector is where last frame's camera put the point, less the pixel's centre: last frame's clip position divided by its w, then the viewport transform, x = (width / 2) x_d + width / 2 (Lesson 24). Drawn as 0.5 + motion / 32: on the red ball, about 12.0 pixels right and 2.7 up. Measured from the pixel's corner it is 4 steps of colour off; without the divide by w, or with last frame's matrix not kept, far off (Lesson 147, Step 6).
hint Divide last frame's clip position by its w before the viewport transform, and subtract the pixel's centre, not its corner.

pixel 450 240 rgb 229 70 128 tol 2
title The near floor's motion: across and up
why The near floor's last position is about 12.7 pixels right of this pixel and 7.2 above it. y runs down in the framebuffer as in the image; with y turned over a second time, the motion's green comes out 0 (measured, Lesson 147, Step 6).
hint Last frame's clip position, divided by its w, then half the height times y plus half the height: with no flip of your own, the projection has one.

pixel 480 20 rgb 31 157 128 tol 2
title The wall's motion: the other way
why The far wall moved the other way, as the camera turned to keep the target in view: its last position is about 12.1 pixels left of this pixel. With this frame's matrix given as last frame's, every motion vector is 0, grey (measured, Lesson 147, Step 6).
hint Last frame's camera, not this frame's: the app keeps last frame's view-projection matrix for the next frame.

pixel 260 4 rgb 48 143 128 tol 2
title The targets are half the output's size
why The poster is the four targets, two by two: each is half the output's width and height (Lesson 94), so the motion vectors' panel starts half-way across the output. With targets the output's size, this pixel shows the wall instead (measured, Lesson 147, Step 6).
hint The targets' size from the output's, at a scale of 0.5.
