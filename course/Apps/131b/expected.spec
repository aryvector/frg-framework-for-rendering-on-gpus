# Lesson 131, App B: four stone balls on a cobbled floor in an even sky. Sixteen occlusion rays a pixel about the
# normal the cobbles' normal map gives; the open directions added up, the bent normal; a tree in shared memory takes
# each tile's mean, drawn as a needle and a dot. 528 x 336 (the args line), so that the last column and the last row of
# tiles are cut short. The expected values are the reference app's on the course's GPU.
lesson L131b Traced ambient occlusion: bent normals in a courtyard
render size 528 336 compute
shader Shaders/ao.comp
args --width 528 --height 336

requires OpRayQueryProceedKHR
title Every ray query is walked through the scene
why A ray query finds nothing until rayQueryProceedEXT walks it through the top level: it would commit nothing, and every occlusion ray would be open.
hint After each rayQueryInitializeEXT, call rayQueryProceedEXT until it returns false.

requires OpRayQueryGetIntersectionInstanceCustomIndexKHR
title The floor is told from a ball by the custom index
why Each instance carries the custom index the app gave it: 0 the floor, 1 a ball. The shader maps the floor's normal and takes a ball's from its centre by it.
hint Ask the committed intersection of the camera's query for its instance's custom index.

pixel 48 48 rgb 122 244 125 tol 6
title An open tile's needle stands straight up
why This tile is open floor far from every ball. Its cobbles lean every way, so their bent normals average to straight up, (0, 1, 0), and the dot is (0.5, 1, 0.5) times the tile's openness, about 0.96: (122, 244, 125). Read as stored, without times 2 less 1, the map leans every normal and the dot is (154, 214, 155); a tree missing a barrier, or strides from 64, loses part of the sum and the dot darkens (measured, Lesson 131, Step 6).
hint The map's colour times 2 less 1, turned by T, B and N; the tree's strides from 128 down to 1, a barrier() after every step.

pixel 144 208 rgb 89 179 113 tol 6
title In front of the big ball the bent normal leans away from it
why This tile is floor just in front of the big ball. Its rays that get out leave forward, away from the ball, so the tile's mean bent normal leans towards +z, and its dot's blue is 113. Added up as the normal, or with every traced direction added whether it got out or not, the lean is lost: blue 91 or 89 (measured, Lesson 131, Step 6).
hint Add a direction to the sum only when its ray got out, and add the direction itself, d, not the normal.

pixel 336 208 rgb 86 206 96 tol 6
title Beside the small ball the bent normal leans away from it
why This tile is floor to the left of the ball at (1.6, 0.5), and a little behind it: its open sky lies to the left, so the mean bent normal leans towards -x, and its dot's red is 86. With the normal added in place of the open directions it is 103 (measured, Lesson 131, Step 6).
hint The sum of the open directions points along the bent normal; the tile's mean is that sum over all its pixels, made of length 1.

pixel 520 176 rgb 122 243 125 tol 6
title A tile cut short by the picture's edge is averaged over its own pixels
why The picture is 528 wide: the last column of tiles is 16 pixels wide, not 32. Its openness is its open rays over its 512 pixels times 16; over a whole tile's 1024 pixels it is half, (61, 122, 62). An invocation of it with no pixel that returns before the barriers left it white here, (255, 255, 255); with the groups rounded down the cut tiles are never written, every tile's index moves, and it is (105, 191, 113) (measured, Lesson 131, Step 6).
hint The count of a tile is its width inside the picture times its height inside it; an invocation with no pixel brings 0 and reaches every barrier(); the groups rounded up.

region 183 290 189 296 mean 0.63 0.70
title A cobble is lit on the lamp's side
why These pixels are the left side of a cobble near the camera, whose mapped normal leans to -x, towards the lamp on the left. With the map's x along B and its y along T, they come out at 0.44; with the map in an sRGB format, its numbers turned as colours, 0.48 (measured, Lesson 131, Step 6).
hint The map's x along T, (1, 0, 0), the way u grows; its y along B, (0, 0, 1), the way v grows; the map's format UNORM.

region 209 280 215 286 mean 0.35 0.42
title A cobble is dark on the far side from the lamp
why These pixels are the right side of the same cobble, towards its back, whose mapped normal leans away from the lamp. With B taken as cross(N, T), (0, 0, -1), the cobble's front and back swap and they come out at 0.54; read without times 2 less 1, 0.46 (measured, Lesson 131, Step 6).
hint B is the way v grows, here (0, 0, 1): cross(N, T) points the other way on this floor (Lesson 33, Step 6).

region 152 174 162 180 mean 0.13 0.21
title The big ball's underside stands on its own normal
why These pixels are the lower front of the big ball, facing down towards the floor: half of their hemisphere is floor, and they are dark, about 0.165. With the floor's normal, up, for the balls too, their rays leave upwards and the region is 0.38 (measured, Lesson 131, Step 6).
hint A ball's normal points from its centre, the fourth column of the object-to-world matrix, to the hit point.

region 182 196 192 202 mean 0.31 0.39
title The floor beside the big ball is in its shade
why This floor is 0.9 from where the big ball touches it: much of its sky is the ball, and it is dark, about 0.35. With no occlusion ray traced, every direction above the floor open, it is 0.46; with the rays' tmin 0, they find the floor they leave, and it is 0.15 (measured, Lesson 131, Step 6).
hint Each of the sixteen rays is walked through the scene from the hit point, least distance 0.001, greatest 0.8; open only if it commits nothing.
