# Lesson 126, App A: nine stones on a floor in an even sky, drawn as clay from an ambient-occlusion buffer of four
# layers, one a frame, and a bar along the bottom as long as the picture's mean openness. 400 x 250 and 4 frames (the
# args line): the capture is frame 3, the mean of all four layers. The expected values are the reference app's on the
# course's GPU.
lesson L126a Ray queries from compute: pebbles in an even sky
render size 400 250 compute
shader Shaders/ao.comp
args --width 400 --height 250 --frames 4

requires OpRayQueryProceedKHR
title Every ray query is walked through the scene
why A ray query finds nothing until rayQueryProceedEXT walks it through the top level: it would commit nothing, and every pixel would count as open sky. Without any call of it, stage 3 stops here; with the occlusion queries alone left unwalked, the picture is one flat colour (measured, Lesson 126, Step 6).
hint After each rayQueryInitializeEXT, call rayQueryProceedEXT until it returns false.

requires OpRayQueryGetIntersectionInstanceCustomIndexKHR
title The floor is told from a stone by the custom index
why Each instance carries the custom index the app gave it: 0 the floor, 1 a stone. The shader picks the normal by it: up for the floor, away from the centre for a stone.
hint Ask the committed intersection of the camera's query for its instance's custom index.

pixel 30 20 rgb 242 232 217 tol 3
title Open floor, far from every stone, is clay with every ray out
why This pixel is floor far beyond the radius of every stone: all of its rays get out, so it is the clay's lightest colour, (0.95, 0.91, 0.85). With the occlusion rays' tmin 0, a ray can count the floor it starts on as a hit, and the floor turns speckled and darker (measured, Lesson 126, Step 6).
hint The occlusion rays start at the hit point with a least distance of 0.001, not 0.

region 10 10 390 45 spread 0 0.002
title Floor beyond the radius is one even colour
why Every pixel of this band is more than 0.5 from every stone, so a ray of length 0.5 reaches nothing from any of them, whichever its direction: one colour, spread 0. With a radius of 100, rays from far across the floor reach the stones, and the band is no longer even (measured, Lesson 126, Step 6).
hint Each occlusion ray's greatest distance is the radius, 0.5.

region 282 96 292 106 mean 0.40 0.52
title The floor under the floating stone is dark
why This floor lies in the gap under the stone held 0.1 above the floor: most of the sky straight above it is the stone. Cosine-weighted rays favour the directions near the normal, so most are blocked and the mean is about 0.45. Spread evenly over the hemisphere instead, more rays leave sideways through the gap and it comes out at 0.62; with no occlusion rays at all it is open floor's 0.90 (measured, Lesson 126, Step 6).
hint A direction from (u.x, u.y): r = sqrt(u.x), the angle 2 pi u.y, the height sqrt(1 - u.x): more rays near the normal.

region 114 126 124 136 mean 0.88 0.92
title A stone's face is lit by its own normal
why This is the big stone's face, turned towards the camera: its normal points out of the stone and the sky in front of it is open, so it is clay's lightest colour. With the floor's normal, up, for the stones too, half of each ray's hemisphere is inside the stone, and the face comes out at 0.70 (measured, Lesson 126, Step 6).
hint A stone's normal points from its centre, the fourth column of the object-to-world matrix, to the hit point.

region 277 82 285 86 mean 0.60 0.92
title The camera sees the closest surface
why These pixels are the underside of the floating stone. A camera ray ended at its first hit took the floor behind the stone here, which the GPU happened to reach first, and the region came out at 0.35 (measured, Lesson 126, Step 6): a camera must see the closest hit, so its query goes on to the end.
hint The camera's query: gl_RayFlagsOpaqueEXT only, with no gl_RayFlagsTerminateOnFirstHitEXT.

region 152 216 172 228 spread 0.008 1.0
title Each pixel turns its directions by its own rotation
why On the floor near the stones the count changes from pixel to pixel: grain. With the same sixteen directions at every pixel and every frame, neighbouring pixels count the same rays blocked, and this region is one even grey, spread 0.0000 (measured, Lesson 126, Step 6).
hint A rotation of two numbers from 0 to 1, from an integer hash of the pixel's x and y and the frame, added to every ray's point of the square, wrapped by fract.

region 244 132 260 144 spread 0 0.0385
title Four frames' layers are averaged: the grain of 64 rays
why Each frame writes its own layer with its own rotation, and the picture is the mean of all four: 64 rays a pixel, and grain inside 0.0385 here. Read from layer 0 alone, or with every frame turned the same way, it is the grain of 16 rays, 0.0496 (measured, Lesson 126, Step 6).
hint Frame f writes layer f % 4 through a view of that layer; clay.comp adds every layer written so far.

pixel 369 245 rgb 245 158 41 tol 3
title The bar reaches the mean openness: filled before it
why The bar is filled up to the mean openness of the whole picture times its width: here through x = 374 of 400, a mean of about 0.94. A reduction that loses part of its sum (no barrier in the tree, invocations past the edge leaving early, too few steps, groups rounded down) or divides by the invocations instead of the pixels draws it shorter (measured, Lesson 126, Step 6).
hint average.comp: every invocation of the group reaches every barrier(); the strides from 128 down to 1; the groups rounded up; the mean over width x height x 16 x layers.

pixel 381 245 rgb 26 26 31 tol 3
title The bar reaches the mean openness: empty after it
why Past that, from x = 375, the bar is its dark track. A total not cleared each frame, or invocations past the edge bringing every ray open, make it longer (measured, Lesson 126, Step 6).
hint The total is filled with 0 at the start of every frame, and an invocation with no pixel brings 0.
