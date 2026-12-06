# Lesson 136, App A: two Monte Carlo estimates side by side, 512 x 256, averaged over 16 frames (the args line). Left:
# 4 darts a pixel a frame at the unit square; a pixel shows the share inside the quarter circle, pi / 4 = 0.785 on
# average. Right: a ball of radius 1 floating at height 2 over a floor, 4 cosine-weighted occlusion rays a pixel a
# frame; a pixel shows the share of its rays that meet nothing. The expected values are the reference app's on the
# course's GPU, and hold for 20 other seeds (Lesson 136, Step 6).
lesson L136a Monte Carlo estimation: darts for pi, rays for a ball's shade
render size 512 256 compute
shader Shaders/converge.comp
args --width 512 --height 256 --frames 16

requires OpRayQueryProceedKHR
title Every ray query is walked through the scene
why A ray query commits nothing until rayQueryProceedEXT walks it through the top level: every camera ray would meet nothing and the right half would be all sky.
hint After each rayQueryInitializeEXT, call rayQueryProceedEXT until it returns false.

region 8 120 136 248 mean 0.775 0.795
title The darts land inside the quarter circle pi / 4 of the time
why A dart is a point (x, y) with x and y uniform from 0 to 1; it lands inside the quarter circle when x squared plus y squared is below 1, and the circle covers pi / 4 of the square, so the share of darts inside is pi / 4 = 0.785 on average, the region's brightness. Testing x + y below 1, the triangle under the diagonal, gives 0.5 (measured, Lesson 136, Step 7).
hint Two random numbers a dart, one for x and one for y; inside means x * x + y * y < 1; the estimate is the darts inside over the darts thrown.

region 8 120 136 248 spread 0.045 1
title Every pixel throws its own darts
why After 16 frames of 4 darts a pixel holds 64, and two pixels' averages differ by chance: the spread of 64 darts, sqrt(0.785 x 0.215 / 64) = 0.051. A seed made without the pixel gives every pixel the same darts, every pixel the same average, and a spread of 0 (measured, Lesson 136, Step 7).
hint Each pixel's first state is a hash of its own index, y times the width plus x, mixed with the frame's seed.

region 8 120 136 248 spread 0 0.058
title Sixteen frames are averaged, each with new darts
why One frame of 4 darts spreads by sqrt(0.785 x 0.215 / 4) = 0.205; the running mean of 16 frames of new darts spreads by a quarter of that, 0.051. Showing this frame's estimate alone, or the same seed every frame, leaves 0.203; a running mean that weighs each new frame by one half leaves 0.118 (measured, Lesson 136, Step 7).
hint The mean after frame k is the mean before plus (this frame's estimate minus the mean before) over k + 1; the frame's seed is the CPU generator's next number, a new one every frame.

region 376 163 392 170 mean 0.73 0.78
title The floor under the ball is three quarters open
why Seen from the floor right under its centre, a ball of radius 1 at height 2 hides (1/2) squared = 1/4 of the cosine-weighted hemisphere, so 3/4 of cosine-weighted rays meet nothing; the region, around that point, averages 0.755. Uniform directions counted 1 or 0 give 0.870; rays only 1 long give 1: nothing is that near (measured, Lesson 136, Step 7).
hint Cosine-weighted directions about the normal, each counted 1 when it meets nothing within 1000 and 0 when it meets something; the estimate is the count over the rays.

region 372 80 396 90 mean 0.48 0.535
title The ball's front, at its middle, is half open
why Where the ball faces the camera, the floor, stretching to the horizon, hides the lower half of the hemisphere and nothing hides the upper half: 1/2 of the cosine-weighted rays escape; the region averages 0.507. A normal taken from the floor's origin, not the ball's centre, tilts upwards and the region comes out 0.676 (measured, Lesson 136, Step 7).
hint The ball's normal is the hit point minus the ball's centre, (0, 2, 0), made unit length.

region 300 236 470 254 mean 0.96 1
title The open floor near the camera does not shade itself
why Far from the ball almost every ray from the floor escapes: 0.973 here. A ray that starts exactly on the floor can meet the floor's own triangle at once; started from Lesson 129's OffsetRayOrigin it cannot. From the hit point itself, or with the floor one square of 1000 whose corners' coordinates are 500, the floor shades itself (measured, Lesson 136, Step 7).
hint Start each occlusion ray at OffsetRayOrigin(p, n); the floor is MakePlane of 1000 in 100 squares a side, so the triangles near the ball have small coordinates.
