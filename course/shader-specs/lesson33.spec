# Lesson 33 — Tangent space and normal mapping
# The plane (y = 0, normal (0, 1, 0), uv = ((x + 1) / 2, (z + 1) / 2)) seen from (0, 1.2, 3.5), lit from (3, 4, 2), with
# normalmap.png: a round bump in the middle of a flat map. Lambert in the plane's orange, (0.9, 0.5, 0.3) times
# (0.08 + diffuse) (Lesson 33, Steps 2 and 12). Every colour below was measured on the course's GPU (Lesson 33, Step 3).
lesson L33 Tangent space and normal mapping
render size 256 256 time 0.0 geometry plane texture normalmap.png

pixel 152 128 rgb 232 129 77 tol 6
title The side of the bump that faces the light is brighter
why At uv (0.70, 0.50), the right of the bump: the map's normal leans toward +u, which on this plane is +x, toward the light. With the plane's own normal this pixel is 196 in red; with the map's normal used as a world direction, 155.
hint The map's normal is in tangent space: its x means "the way u grows", not +x of the world. Turn it into the world with the frame of T, B and N before lighting with it.

pixel 103 128 rgb 102 57 34 tol 6
title The side that faces away is darker
why At uv (0.30, 0.50), the left of the bump: the normal leans toward -x, away from the light. 182 in red with the plane's normal, 31 with the map's used as a world direction.
hint T is the direction in which u grows along the surface: dP/du, from the derivatives of v_world and v_uv.

pixel 127 120 rgb 112 62 37 tol 6
title The far side of the bump is darker
why At uv (0.50, 0.30): the normal leans toward -v, which on this plane is -z, away from the light at z = 2. With B = cross(N, T) and no handedness, B points -z, the far side and the near side swap, and this pixel is 210 in red.
hint B must point the way v grows. The cross product of N and T is a direction across T, but it has two possible signs: which way does v grow here, and does that direction agree with it?

pixel 127 136 rgb 204 114 68 tol 6
title The near side is brighter
why At uv (0.50, 0.70): the normal leans toward +v, +z, toward the light. 142 in red with the near and far sides swapped.
hint The same sign as the previous check: the two together pin which way B points.

pixel 178 128 rgb 204 113 68 tol 6
title Outside the bump the surface is unchanged
why At uv (0.92, 0.50) the map is flat, (128, 128, 255), which decodes to (0, 0, 1) and rotates to N itself. With the map's normal used as a world direction, (0, 0, 1) points at the camera, and this pixel is 111 in red.
hint A flat texel decodes to about (0, 0, 1): straight out of the surface. Turned by the frame, it must come out as N itself. If it does not, the map's normal is being used as a world direction.

requires OpDPdx
title The frame comes from the change across
why The plane has no vertex tangents: the frame is worked out from how v_world and v_uv change from one pixel to the next (Lesson 07, Step 4).
hint The plane has no tangents: the frame needs how the point and the coordinate change from one pixel to the next across the screen.

requires OpDPdy
title And from the change down
why Two directions on the screen give two equations, enough to solve for dP/du and dP/dv.
hint And how they change from one pixel to the next down: two directions on the screen give the two equations.
