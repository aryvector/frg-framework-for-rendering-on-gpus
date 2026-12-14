# fixit.spec - given. The light is at (3, 4, 2): above the ball, to the right, and in front of it.
lesson L09 The light comes from the wrong side
render size 256 256 time 0.0 geometry sphere

pixel 152 109 rgb 255 255 255 tol 12
title The highlight is on the upper right, towards the light
why With the light up and to the right, and the camera in front, the halfway vector lines up with the normal on the upper right of the ball: the white spot belongs there.

pixel 147 77 rgb 210 80 80 tol 12
title The upper side, facing the light, is lit
why This point faces the light: the cosine to the light is high, so the material shows at about full strength.

pixel 100 174 rgb 20 8 8 tol 8
title The lower left, facing away, gets only the ambient light
why This point faces away from the light, so only the ambient tenth of the material reaches it.
