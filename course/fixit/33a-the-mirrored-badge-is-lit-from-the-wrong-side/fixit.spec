# fixit.spec - given. Lesson 33's plane with decal.png: its left half reads the map as it is, its right half mirrored
# (u' = 1 - u), so a dome at the plane's uv (0.30, 0.50) and its mirror image at (0.70, 0.50). The colours are the
# frame's, from derivatives with the division by det kept (Lesson 33, Step 7), measured on the course's GPU.
lesson L33 The mirrored badge is lit from the wrong side
render size 256 256 time 0.0 geometry plane texture decal.png

pixel 118 128 rgb 228 127 76 tol 6
title The left badge: its right side faces the light
why At the plane's uv (0.42, 0.50), on the badge read as it is: the normal leans to +x, towards the light at x = 3.
hint Whatever is changed for the mirror image must still give this half its frame.

pixel 105 123 rgb 135 75 45 tol 6
title The left badge: its far side faces away
why At the plane's uv (0.30, 0.38): the normal leans to -z, away from the light at z = 2. A sign flipped by hand for the right half shows here.
hint Divide by det rather than flip a sign: det is positive on this half and negative on the other.

pixel 166 128 rgb 232 129 77 tol 6
title The mirror image: its right side faces the light
why At the plane's uv (0.82, 0.50): the mirror image's dome, its right side leaning to +x, towards the light.
hint On the mirror image u' grows to the left, so T, the way u' grows, must point to -x.

pixel 137 128 rgb 133 74 44 tol 6
title The mirror image: its left side faces away
why At the plane's uv (0.58, 0.50): the normal leans to -x, away from the light.
hint dP/du comes out of two equations, and their solution divides by det.

pixel 150 123 rgb 141 78 47 tol 6
title The mirror image: its far side faces away
why At the plane's uv (0.70, 0.38): the normal leans to -z.
hint The handedness is worked out from dP/dv, which needs the same division as dP/du.

pixel 153 133 rgb 215 119 72 tol 6
title The mirror image: its near side faces the light
why At the plane's uv (0.70, 0.62): the normal leans to +z, towards the light. Without the mirroring there is no dome here.
hint Keep the mirroring: the right half reads the map with u' = 1 - u.

requires OpDPdx
title The frame comes from the change across
why The plane has no vertex tangents.
hint dFdx of the position and of the coordinate.

requires OpDPdy
title And from the change down
why Two directions on the screen give the two equations.
hint dFdy of the position and of the coordinate.
