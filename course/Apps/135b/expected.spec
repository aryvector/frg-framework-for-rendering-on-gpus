# Lesson 135, App B: a Cornell box lit by a square lamp in its ceiling, drawn in six views of 256 x 256, three across
# and two down: L_e, f (shown times pi), L_i, cos(theta), the lamp's solid angle (shown times 4) and L_o. All six are
# drawn at four samples a pixel and resolved into the target. 768 x 512 (the args line). The expected values are the
# reference app's on the course's GPU.
lesson L135b The rendering equation: a Cornell box, term by term
render size 768 512
args --width 768 --height 512

pixel 128 150 rgb 0 0 0 tol 2
title L_e: nothing but the lamp gives off light
why The first view shows what each surface gives off, L_e. A wall gives off nothing: black. With the emission read from the albedo's bytes of the vertex, every wall gives off light: (191, 172, 134) here (measured, Lesson 135, Step 6).
hint The emission is the vertex's last float, attribute 3, at its own offset in the vertex.

pixel 128 30 rgb 255 230 178 tol 2
title L_e: the lamp gives off its radiance
why The lamp's pixels in the first view are its radiance, (40, 36, 28), over 40: (1, 0.9, 0.7). If the emission never reaches the fragment shader, the lamp is black (measured, Lesson 135, Step 6).
hint box.vert passes the emission on, flat, at location 3.

pixel 275 150 rgb 161 17 13 tol 2
title f: the red wall's BRDF, shown times pi
why The second view shows f times pi, which for a matte surface is its albedo: the red wall's (0.63, 0.065, 0.05). f itself, the albedo over pi, shows pi times darker: (51, 5, 4) (measured, Lesson 135, Step 6).
hint In the view of f, show the albedo: f x pi.

pixel 277 21 rgb 173 99 93 tol 3
title Four samples a pixel, averaged: the edge is half and half
why This pixel lies on the edge between the red wall and the ceiling, which runs at 45 degrees: two of its four samples are red and two white, and the resolve averages them, (173, 99, 93). Drawn at one sample a pixel it is all white, (185, 181, 173); with no resolve into the target, the target is never written and is black (measured, Lesson 135, Step 6).
hint Draw into an image of four samples; make the target its resolve image, with VK_RESOLVE_MODE_AVERAGE_BIT.

pixel 700 240 rgb 0 0 0 tol 2
title L_i: the small ball hides the lamp
why The third view shows L_i, the share of the lamp's points that reach a surface, times the lamp's colour. This floor lies in the small ball's shadow: no point of the lamp reaches it, black. Without the test for the balls, the lamp reaches it whole: (255, 230, 178) (measured, Lesson 135, Step 6).
hint A point of the lamp counts only if it is above the surface's horizon and the segment to it enters no ball.

region 40 496 120 506 mean 0.92 0.945
title cos(theta): the floor faces the lamp
why The fourth view shows the cosine between the normal and the direction to each point of the lamp, averaged: Lambert's cosine law (Lesson 09). The floor near the front sees the lamp high above it, about 0.93. With the direction to the lamp not made unit length, the cosine is multiplied by the distance, and the view turns white (measured, Lesson 135, Step 6).
hint The direction to a point of the lamp is the difference divided by its length.

region 108 394 120 406 mean 0.75 0.77
title cos(theta): the ball's blended normal is unit length
why The three corners' normals are blended across each triangle, and a blend of unit vectors is shorter than 1 between them (Lesson 09): its dot product with the direction to the lamp comes out too small. These pixels of the big ball lie between its corners, where the blend is shortest. Made unit length, their cosine averages 0.76; with the normal used as it arrives, it comes out darker, 0.729 (measured, Lesson 135, Step 6).
hint normalize the normal in the fragment shader, not only in the vertex shader.

region 80 422 92 434 mean 0.05 0.07
title cos(theta): a point of the lamp below the horizon adds nothing
why Near the big ball's shadow line some points of the lamp are below a surface's horizon: their cosine is negative, and the light they would bring cannot arrive from inside the ball. Kept at 0 or above, these pixels average 0.06; counted negative, they cancel part of the points that do arrive, and the region is darker, 0.042 (measured, Lesson 135, Step 6).
hint max(dot(n, l), 0.0).

region 296 496 376 506 mean 0.195 0.215
title The lamp's solid angle: cos(theta') A / r^2, added up
why The fifth view shows the solid angle the lamp covers, seen from each point, times 4. Each of the 16 points of the lamp stands for a sixteenth of its area A, seen at a slant: its cosine at the lamp, over the squared distance. The floor near the front sees about 0.05 steradians. Without the lamp's cosine it comes out 0.220; without the distance squared, 0.933; without the area, white (measured, Lesson 135, Step 6).
hint dw = cos(theta') x (A / 16) / r^2, with cos(theta') the cosine between the lamp's normal, straight down, and the direction from the lamp to the surface.

region 552 496 632 506 mean 0.36 0.39
title L_o: f x L_i x cos(theta) x dw, added up over the lamp
why The sixth view is the rendering equation's answer: what leaves each surface, L_e plus the sum over the lamp's points of f x L x visible x cos(theta) x dw. The floor near the front comes out about 0.375. f without its pi makes it 0.971; the cosine left out, 0.401 (measured, Lesson 135, Step 6).
hint f is the albedo over pi; each point of the lamp adds f x kLamp x visible x cosTheta x dw.

pixel 640 290 rgb 255 255 255 tol 2
title L_o: the lamp sends what it gives off
why The lamp reflects nothing, but L_o is L_e plus what is reflected: the lamp's radiance, far above 1, white. Left out of L_o, the lamp is black in the last view (measured, Lesson 135, Step 6).
hint On the lamp, L_o is its emission.
