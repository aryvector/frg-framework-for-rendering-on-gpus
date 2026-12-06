# Lesson 33 — Tangent space and normal mapping, on the low-poly sphere
# shadertool's low-poly sphere (6 rings, 12 sectors: Lesson 09's) at time 0, with normalmap.png, lit as lesson33.spec
# lights the plane (Lesson 33, Step 12). On this sphere det is negative and the handedness +1 (Lesson 33, Step 6), the
# other way round from the plane, so a frame without the division by det, or with B's sign assumed, passes
# lesson33.spec and draws this sphere wrong. Its triangles are large, so the blended N and the flat triangles part:
# a missing Gram–Schmidt and a missing normalize at the end show here too. Every value below was measured on the
# course's GPU (Lesson 33, Step 13, and the maintainer's turn/variants.out).
lesson T33 Tangent space and normal mapping, on the low-poly sphere
render size 256 256 time 0.0 geometry sphere-low texture normalmap.png

pixel 115 94 rgb 237 132 79 tol 6
title Where the bump leans toward the light, the sphere is bright
why At uv (0.30, 0.25), on the bump. On this sphere det is negative: without the division by det, dP/du and dP/dv come out pointing against u and v, so do T and B, and this pixel is 18 in red. With B's sign assumed from the plane, 129; with T taken from the change across the screen alone, 80; with the frame's matrix transposed, 220.
hint Think about what det's sign means here, and keep it: on this sphere uv turns the other way on the screen from the plane. Then ask where B's sign comes from: the way v grows, or a habit that suits the plane.

pixel 132 109 rgb 247 137 82 tol 6
title And brighter still a little lower down the bump
why At uv (0.24, 0.32). Without the division by det this pixel is 18 in red; with B's sign assumed, 172; with T from the change across alone, 76.
hint The same causes as the previous check. T is where u grows: on this sphere u grows to the left of the screen, so the step across the screen alone is not it.

pixel 147 177 rgb 18 10 6 tol 6
title Where the bump leans away from the light, the sphere is dark
why At uv (0.20, 0.65), the bump's side that leans away: only the ambient light. With B's sign assumed from the plane, or made up for by negating the map's y, the far and near sides of the bump swap and this pixel is 150 in red. (Without the division by det it stays dark here: the first two checks catch that.)
hint B's sign is +1 on this sphere and -1 on the plane. Work it out from the way v grows at this pixel, and it is right on both.

pixel 152 113 rgb 242 134 81 tol 6
title On the bump's rim, the turned normal is made unit length again
why On the bump's rim the filter blends a steep texel with a flat one, and a blend of two directions is shorter than either: the normal read from the map at this pixel, uv (0.19, 0.35), is 0.92 long. Not made unit length after the turn, it gives a smaller dot product with L, and this pixel is 224 in red, 18 darker.
hint After turning the map's normal into the world, its length is still the blended texels' length, not 1. Lambert's cosine needs 1.

region 124 130 128 148 mean 0.432 0.470
title Where the blended N and the flat triangle part, T is made square to N
why A strip of 4 by 18 pixels where N, blended from the vertices, and dP/du, from the flat triangle, part enough to show. Its mean brightness is 0.441; with T taken as dP/du made unit length, without N's part taken away, 0.422, every pixel of the strip 7 to 9 levels darker in red. On the fine sphere the two are almost square, and no pixel differs by more than 2. The range reaches 0.009 below the answer, about 2.2 levels of mean brightness, and 0.029 above it; measured, the answer's mean is 0.441 with the map's level moved by -1 to +1, read from level 0 alone, and with coarse or fine derivatives (the maintainer's turn/levels.out). The mistakes above the range already fail other checks here.
hint The frame's three vectors must be square to one another. dP/du comes from the flat triangle and N is blended: take away the part of dP/du that lies along N before making it unit length.
