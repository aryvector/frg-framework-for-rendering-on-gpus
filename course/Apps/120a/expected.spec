# Lesson 120, App A: standing stones on a plain at sundown. The picture is 640 x 360 (the args line); the horizon is
# row 180, the sun's disc is centred near (415, 148) with a radius of 17 pixels, and the five stones stand between
# x 59 and 532, their shadows reaching towards the camera. The expected colours are the reference app's on the
# course's GPU, stored as the sRGB curve encodes the light.
lesson L120a Ray generation and miss: standing stones at sundown
render size 640 360
shader Shaders/sky.rmiss
methods rmiss
args --width 640 --height 360

requires GLSL.Normalize
title The sky makes the ray's direction a unit vector
why A miss shader is handed the direction the ray was traced with, as it was traced: Vulkan does not normalise it. The sky's height and the angle to the sun are both read from it, and both are right only for a direction of length 1.
hint normalize(gl_WorldRayDirectionEXT), before anything reads it.

requires OpDot
title The sun is found by its angle to the ray
why The disc is every direction within 2.2 degrees of the sun's: the cosine of the angle between two unit vectors is their dot product, and the disc is where it is more than cos(2.2 degrees).
hint dot(direction, kSunDirection), against kSunCosRadius.

pixel 320 2 rgb 80 95 151 tol 3
title Looking up, the sky is deep blue
why The top row's rays climb 22 degrees: there the blend has gone most of the way from the horizon's colour to the zenith's.
hint up = sqrt(clamp(direction.y * 2.5, 0, 1)); mix(kHorizon, kZenith, up).

pixel 20 176 rgb 241 166 106 tol 3
title At the horizon, the sky is warm
why Four rows above the horizon, far to the left of the sun, the ray is almost level: the sky is nearly kHorizon.
hint The camera's rays use miss index 0: the sky's record must be the first of the miss region.

pixel 415 148 rgb 243 225 179 tol 2
title The sun's disc
why The ray through the disc's centre points straight at the sun: the miss shader returns kSunColour, (0.90, 0.75, 0.45) in light, stored as 243, 225, 179.
hint Compare the dot product with kSunCosRadius, the cosine of 2.2 degrees: more is inside.

pixel 415 126 rgb 237 195 171 tol 4
title Just outside the disc, the glow
why 22 pixels above the centre is 2.9 degrees from the sun: outside the disc, where the sky's colour is lit by the glow, the dot product to the power 400.
hint kSunCosRadius is a cosine, 0.99926; the glow is kSunColour times 0.6 times the dot product to the power 400, added to the sky.

pixel 600 300 rgb 197 137 87 tol 3
title Sand in the sun
why Nothing stands between this point of the plain and the sun: its shadow ray meets nothing, the shadow miss shader, miss index 1, sets the payload to 1, and the sand gets the sun's light.
hint The shadow ray: miss index 1, payload location 1, and shadow.rmiss writes 1.0 into it.

pixel 230 330 rgb 51 47 47 tol 3
title A stone's shadow on the sand
why This point's shadow ray meets the fourth stone on its way to the sun: no miss shader runs, so the payload keeps the 0 the closest-hit shader set before tracing, and only the sky's light reaches the sand.
hint sunSeen = 0.0 before the shadow ray: in shadow, unless the shadow miss shader says otherwise.

pixel 276 190 rgb 44 50 65 tol 2
title The stone's dark face is stored by the curve, not by 2.2
why The face towards the camera is lit by the sky alone: (0.025, 0.032, 0.053) in light. The sRGB curve stores that as 44, 50, 65. Near black is where the shortcut, the power 1/2.2, differs most from the curve (Lesson 46, Step 2).
hint The ray generation shader encodes each channel before it stores it: 12.92 l up to 0.0031308, 1.055 l^(1/2.4) - 0.055 above.
