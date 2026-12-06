# Lesson 34 — Parallax and height mapping, on the plane
# shadertool's plane at time 0, seen from (0, 1.2, 3.5), with height.png, drawn as lesson34.spec draws the cube
# (Lesson 34, Step 12). On the plane T is +x, B is +z and N is +y, and the handedness is -1 (Lesson 33, Step 6): on
# every face the cube shows it is +1, so a frame without it, or a frame fixed to the cube's front face, passes
# lesson34.spec and draws this plane wrong. Every colour below is the 32-step march's, measured on the course's GPU;
# the 512-step march gives the same colour at both pixels (the maintainer's turn/extra.out).
lesson T34 Parallax and height mapping, on the plane
render size 256 256 time 0.0 geometry plane texture height.png

pixel 66 143 rgb 178 115 89 tol 6
title On the plane, the bricks are raised along v the right way
why At uv (0.07, 0.83), a brick near the left edge. Here cross(N, T) points against the way v grows: without the handedness, B points -z, the shift along v turns round, and this pixel is 104 in red.
hint B must point the way v grows. Lesson 33's frame works its sign out from dP/dv; on this plane it is -1, on every face of the cube +1.

pixel 78 128 rgb 178 115 89 tol 6
title On the plane, the frame is the plane's own, not the cube's front face's
why At uv (0.09, 0.51), on a brick. A frame written in for the front face, T = +x and B = +y, puts B along N here: V's part out of the surface is counted twice and its part along v not at all, and this pixel is mortar, 49 in red.
hint Each surface has its own frame: work T and B out from the derivatives, as Lesson 33 did, and they are right on the plane and on every face of the cube.
