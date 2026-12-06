# Lesson 143, App B: Snell's window, from the bottom of a pool, 512 x 288, ray traced with an intersection shader for the
# pool and the balls, 128 paths a pixel, ended by Russian roulette. The expected values are the reference app's on the
# course's GPU, and hold for 8 other seeds (Lesson 143, Step 6).
lesson L143b Total internal reflection: Snell's window
render size 512 288
shader Shaders/shapes.rint
methods rint
args --width 512 --height 288

requires OpReportIntersectionKHR
title The intersection shader reports what it found
why A box is all the bottom level knows of the pool and of each ball: nothing is hit inside it until the intersection shader calls reportIntersectionEXT with the distance it found. Without the call no ray meets anything, and the picture is black.
hint reportIntersectionEXT(t, kind), once the distance and the normal are worked out: for the pool, and for a ball.

region 240 8 280 28 mean 0.64 0.71
title Snell's window: the sky, straight up
why Looking up, every ray meets the surface at less than the critical angle and leaves the water for the sky: 0.6747 here. The surface reported with the floor's kind, the pool's near planes reported, or the pool's normal along the ray: black, 0.0000; the sky looked up along the ray under water instead of the refracted one, 0.7423 (measured, Lesson 143, Step 7).
hint At the surface, from below: eta = 1.33; sin^2(t) = eta^2 (1 - cos^2(i)); the sky along eta d + (eta cos i - cos t) n.

region 232 70 280 84 mean 0.58 0.64
title The window's edge, at 48.8 degrees
why Just inside the edge of the window the sky still comes through, but Fresnel's F rises fast towards the critical angle: 0.6117 here. Glass's index 1.5 in place of water's 1.33 makes the window smaller, 0.2101; F ignored, 0.6538; the path weighted by F as well as chosen with it, 0.5479; the index ratio upside down, 0.7056 (measured, Lesson 143, Step 7).
hint F is the exact Fresnel of Step 1, the average of rs^2 and rp^2, with eta = 1.33 from the water to the air.

region 352 72 392 96 mean 0.135 0.19
title Past the edge, the surface is a mirror
why Past the critical angle no refracted ray exists: the surface reflects everything, and shows the pool and its balls upside down, 0.1617 here. Ended there instead, 0.0090; the index ratio upside down, so that nothing reflects totally, 0.9539. The roulette's mistakes show here too: not divided, 0.1281; stopped after three bounces, 0.1202; divided by the chance of ending, 0.7412 (measured, Lesson 143, Step 7).
hint Where eta^2 (1 - cos^2(i)) is 1 or more, F is 1: reflect, d + 2 cos(i) n, and go on.

region 352 16 384 40 mean 0.64 0.71
title The sun, where the bent rays find it
why Through the window the whole sky is squeezed into a cone of 48.8 degrees: the sun's glow sits where the refracted ray points at it, 0.6733 here. The sky looked up along the ray under water, 0.9537; the index ratio upside down, 0.9552; glass's index, 0.4504 (measured, Lesson 143, Step 7).
hint Look the sky up along the refracted direction, normalised, not along the ray that reached the surface.

region 240 266 288 284 mean 0.243 0.255
title The white ball, its near side found by the intersection shader
why The ball's lower half, lit only by the light the floor sends back up: 0.2477 here; an AMD Radeon RX 9070 XT drew 0.2477 even with the normal written for every report. It needs the nearer root of the quadratic, the normal of length 1, a box round the whole ball, and the normal written only for a report the ray's range lets through. The farther root, 0.2246; the normal not divided by the radius, 0.2364; the boxes 60% of the balls, 0.2411; the normal written for every report, on lavapipe, 0.1686 (measured, Lesson 143, Step 7).
hint t = (-b - sqrt(disc)) / a; return unless t is from gl_RayTminEXT to gl_RayTmaxEXT; normal = (o + t d - centre) / radius; each ball's box from centre - r to centre + r.

region 252 224 284 230 mean 0.32 0.38
title The white ball's top edge, inside its box
why The top of the white ball, at its outline (6 of the region's 192 pixels lie just past it): 0.3483 here; an AMD Radeon RX 9070 XT drew 0.3483 too. Only a box round the whole ball lets the intersection shader run there: with boxes 60% of the balls, the wall behind shows through, 0.1413, on every seed and rounded either way. The normal not divided by the radius fails here too, 0.2792 (measured, Lesson 143, Steps 6 and 7).
hint Each ball's box from centre - r to centre + r, on all three axes: the whole ball inside it.

region 80 264 112 288 mean 0.117 0.15
title Russian roulette keeps the light of the deep bounces
why The floor is lit only through the window, by paths that bounce round the pool many times: 0.1339 here. After three sure bounces each path goes on with the chance p of its throughput's largest channel, at most 0.95, and is divided by p. Not divided, 0.0907; stopped after three bounces, 0.0791; divided by 1 - p, 0.8676; ended when the number is below p, 0.1658 (measured, Lesson 143, Step 7).
hint From the third diffuse bounce on: p = min(the throughput's largest channel, 0.95); a new number at or above p ends the path; otherwise divide the throughput by p.
