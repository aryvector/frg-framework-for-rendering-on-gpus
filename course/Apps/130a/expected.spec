# Lesson 130, App A: mirror balls. Four balls, chrome, gold, copper and black glass, over a polished checkerboard of
# squares 1 wide, drawn by a ray tracing pipeline of four shaders. Every surface a ray meets sends a mirror ray and shows
# what it sees, as much as Schlick's Fresnel says; at most 4 mirror rays one after another (--bounces). 640 x 360 (the
# args line), the camera at (0, 1.35, 5.4) looking at (0, 0.55, 0). The expected colours are the reference app's on the
# course's GPU.
lesson L130a Traced reflections: mirror balls
render size 640 360 compute
shader Shaders/mirror.rchit
methods rchit
args --width 640 --height 360

requires OpTraceRayKHR
title The mirror balls trace their own mirror rays
why A mirror ball has no colour of its own: what it shows is what a ray in the mirror direction meets. Its closest-hit shader must trace that ray itself, with traceRayEXT, which compiles to OpTraceRayKHR; a shader that only returns the ball's F0 draws flat coloured discs (measured, Lesson 130, Step 6).
hint traceRayEXT(scene, gl_RayFlagsOpaqueEXT, 0xFF, 0, 0, 0, origin, 0.0, reflect(dir, normal), 100.0, 1), the mirror ray's payload at location 1.

pixel 312 128 rgb 55 101 175 tol 4
title The chrome ball shows the sky above it
why The top of the chrome ball faces up: its mirror ray goes up into the sky and comes back blue, times chrome's F0. With the ray mirrored the wrong way, reflect(-dir, normal), it points into the ball, and the ball goes black (measured, Lesson 130, Step 6).
hint reflect(dir, normal), with dir the ray that arrived (gl_WorldRayDirectionEXT) and the normal from the ball's centre, gl_ObjectToWorldEXT[3], to the point.

pixel 178 165 rgb 56 84 68 tol 4
title The gold ball is drawn by the mirror's hit group: the sky in it, tinted gold
why Every ball's instance has binding table offset 1, so its rays run hit record 1, mirror.rchit, which multiplies what the mirror ray saw by gold's F0. With the balls' offset 0 they run the floor's shader and come out checkered; with the hit records the other way round, the floor's and the balls' shaders swap (measured, Lesson 130, Step 6).
hint The balls' instances: sbtOffset 1; the hit region: the floor's group first, the mirror's second; F0 by gl_InstanceCustomIndexEXT - 1.

region 392 178 408 182 mean 0.06 0.10
title The black glass ball shines at its top edge, and only there
why Black glass reflects 4% looking square on, and Schlick's Fresnel raises that towards all of it at a grazing angle: its edge, where you see it side on, shows the sky. With F0 at every angle the edge is as dark as the middle; with the first power of (1 - cos) in place of the fifth, the whole ball turns grey (measured, Lesson 130, Step 6).
hint F = F0 + (1 - F0) x pow(1 - c, 5.0), c = max(dot(-dir, normal), 0.0), each channel; the colour F times what the mirror ray saw.

pixel 620 212 rgb 78 83 97 tol 4
title Far off, the polished floor shows the sky
why A dark square far away is seen at a grazing angle, where Schlick's Fresnel makes the floor reflect most of what it sees: here the sky. With 0.04 at every angle it stays dark (measured, Lesson 130, Step 6).
hint The floor's F = 0.04 + 0.96 x pow(1 - c, 5.0), c = max(dot(-dir, normal), 0.0), and the colour mix(square, what the mirror ray saw, F).

pixel 346 359 rgb 31 33 42 tol 4
title Close up, the floor shows its own dark square
why Looking down at the floor close to the camera, F is small: the dark square shows its own colour and a little of the sky. With the cosine taken against dir instead of the way back to the camera, F is 1 everywhere and this square shows the sky; with the blend the other way round, the floor shows mostly its reflection (measured, Lesson 130, Step 6).
hint c is the cosine between the normal and -dir, the way back to the camera: dir points down into the floor. mix(square, seen, F), F the reflection's share.

pixel 166 248 rgb 68 57 40 tol 4
title The floor shows the gold ball
why Below the gold ball, a dark square shows the ball's reflection: the floor's mirror ray goes up and meets it. Without the floor's mirror ray, or with it mirrored into the floor, the square is plain dark (measured, Lesson 130, Step 6).
hint In floor.rchit, a mirror ray of depth + 1 in reflect(dir, (0, 1, 0)), its colour blended into the square's by F.

pixel 100 330 rgb 207 210 208 tol 4
title The floor is drawn by the floor's hit group
why The floor's instance has binding table offset 0: its rays run hit record 0, floor.rchit, and this light square shows its own colour, a little of the sky over it. With the hit records the other way round, or the hit region made from the miss region's plan, the floor is drawn by other shaders (measured, Lesson 130, Step 6).
hint FillSbt with the hit groups in the order floor, mirror; the hit region from layout.hit by StridedRegion.

region 80 172 90 178 spread 0 0.03
title The floor's mirror rays do not hit the floor they leave
why This dark square, far off, shows the sky evenly. A mirror ray started on the floor itself with tmin 0 sometimes meets the floor again at once, by rounding, and that pixel shows the floor instead of the sky: the square turns to grain (measured, Lesson 130, Step 6).
hint Start the mirror ray at the point moved 0.001 along the normal, with tmin 0.
