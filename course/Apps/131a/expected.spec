# Lesson 131, App A: a city of fifteen boxes in an even sky, drawn as clay. One occlusion ray a pixel a frame, added
# to a running sum; the mean filtered by the guides (the surface and its normal). 480 x 320 and 16 frames (the args
# line): the capture is frame 15, sixteen rays a pixel. The expected values are the reference app's on the course's GPU.
lesson L131a Traced ambient occlusion: a clay city
render size 480 320 compute
shader Shaders/trace.comp
args --width 480 --height 320 --frames 16

requires OpRayQueryProceedKHR
title Every ray query is walked through the scene
why A ray query finds nothing until rayQueryProceedEXT walks it through the top level: it would commit nothing, and every pixel would be sky, every occlusion ray open.
hint After each rayQueryInitializeEXT, call rayQueryProceedEXT until it returns false.

requires OpRayQueryGetIntersectionInstanceCustomIndexKHR
title The surface is told by the custom index
why The custom index the app gave each instance names the surface: 0 the ground, k building k. The ground is stored last, so its place in the top level, the instance id, is 15, not 0: read by the place, the ground would be told from a building by 15, not 0, and take a building's normal (by reasoning: this check stops that shader before it runs, Lesson 131, Step 6).
hint Ask the committed intersection of the camera's query for its instance's custom index.

pixel 30 290 rgb 229 219 205 tol 4
title Open ground, far from every building, is clay with every ray out
why This ground is more than the radius, 1, from every building: every ray gets out, every frame, so the running sum is the frames run and the mean is 1, clay's lightest colour. With the occlusion ray's tmin 0, the ray can find the ground it starts on (142, 133, 124); with a radius of 100, buildings far off darken it; with no running sum but the division kept, it is a sixteenth (50, 43, 40); the sum not divided, white (measured, Lesson 131, Step 6).
hint The occlusion ray starts at the hit point with a least distance of 0.001 and a greatest of 1; the sum adds one frame's 0 or 1 to what the frames before left, and the filter divides it by the frames run.

region 276 214 286 222 mean 0.43 0.54
title The ground beside a building darkens with the cosine's share of the sky
why This is ground at the foot of the east wall of building 10, the low one at (1.2, 1.2): the wall hides part of its sky. Cosine-weighted directions, r the square root of u.x and the height the square root of 1 - u.x, make the mean about 0.47. With r = u.x the rays lean towards the normal and it comes out at 0.58; with the direction not turned to stand on the normal, 0.66 (measured, Lesson 131, Step 6).
hint The direction from (u.x, u.y): r = sqrt(u.x), the angle 2 pi u.y, the height sqrt(1 - u.x); then r cos(angle) along the tangent, r sin(angle) along the other direction, the height along the normal.

region 228 88 238 96 mean 0.53 0.60
title A wall facing a tall neighbour is as dark as its cosine says
why This is the east wall of building 1, at (-3.6, -3.6), facing building 2, 4 high, across a street. Cosine-weighted rays favour the directions straight out of the wall, towards building 2, and the mean is about 0.56. Spread evenly over the hemisphere, more rays leave along the wall, up and down the street, and it comes out at 0.66; with every normal up, 0.49 (measured, Lesson 131, Step 6).
hint More rays near the normal: r = sqrt(u.x), the height sqrt(1 - u.x). A building's normal is the face the hit point lies on.

pixel 229 202 rgb 227 218 203 tol 6
title A roof's edge keeps the roof's colour
why This pixel is the edge of building 10's roof, the low one at (1.2, 1.2), where its south wall begins below it in the picture. The roof is open sky, the wall at its foot is dark. The edge-aware filter averages the roof only with the roof: the same building, and a normal whose dot product with its own is at least 0.9. By the building alone, the wall's darkness comes in, (182, 173, 161); so it does with the plain Gaussian filter (measured, Lesson 131, Step 6).
hint A neighbour counts only if its id is the pixel's and the dot product of its normal and the pixel's is at least 0.9.

pixel 290 185 rgb 199 190 178 tol 6
title Where two buildings meet in the picture, neither takes the other's shade
why This pixel is the top of building 11's south wall, and just above it in the picture is building 6's south wall, farther off and darker at its foot. Both face south, so only the id tells them apart. By the normal alone, or with every building given the same custom index, building 6's shade comes in, (141, 133, 125) (measured, Lesson 131, Step 6).
hint A neighbour with another id weighs 0. The app gives each building its own custom index, k.

region 228 278 238 286 spread 0 0.05
title Sixteen frames' rays, filtered: the grain is gone
why This is ground in the street between buildings 14 and 15, part shaded. Each frame adds one ray a pixel, each frame's direction turned by its own rotation, and the filter averages neighbours on the same surface: the spread is about 0.02. With no filter it is 0.0875; with every frame's ray the same, or the last frame alone, 0.074 and 0.077 (measured, Lesson 131, Step 6).
hint The rotation hashes the frame's number with the pixel's x and y; the filter's radius is 3.

pixel 370 120 rgb 199 190 178 tol 6
title The tower stands at (3.6, -1.2), 5 high
why This pixel is the south wall of the tower, building 7 of the table: the cube scaled to 1 x 5 x 1, then moved so that it stands on the ground. Copied row by row instead of column by column, moved first and scaled after, or not lifted by half its height, the tower is not there, and the pixel is open ground (229, 219, 205) (measured, Lesson 131, Step 6).
hint glm keeps a matrix column by column, as AsInstanceDesc wants it; translate(...) * scale(...) scales first; the box's centre at half its height.
