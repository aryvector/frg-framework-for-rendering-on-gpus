# Lesson 38 — Energy conservation and Fresnel
# shadertool's plane at time 0, the camera at (0, 1.2, 3.5), the light at (0, 1, -3): beyond the plane and low, so the
# far part of the plane sends the light back towards the eye at a glancing angle. The BRDF: (1 - F) times kAlbedo / pi
# plus F times (s + 8) / (8 pi) times pow(dot(N, H), s), with Schlick's F of dot(H, V), times kLight times the cosine
# to the light, with the constants of Lesson 38. Every colour below was measured on the course's software GPU
# from exactly that (Lesson 38, Step 7, and Lesson 38's turn/variants.out). Schlick's term written as F0 plus the whole
# fifth power passes every check: it moves no pixel by more than 3 levels in any of 18 scenes measured, too little for
# a check that must pass a correct shader on any GPU (Lesson 38, Step 11's answer says so).
lesson L38 Energy conservation and Fresnel
render size 256 256 time 0.0 geometry plane light 0 1 -3

pixel 126 117 rgb 140 106 96 tol 8
title The glare grows towards a glancing angle
why In the glare, where the light from beyond the plane comes back towards the eye: Schlick's F of dot(H, V) there is 0.16, four times F0. With F0 alone, no Fresnel, this pixel is 40 darker in its channel furthest off; with F of dot(N, V) instead of dot(H, V), 21 brighter.
hint Which angle does Schlick's term take, and is F, rather than F0, on the lobe? The light meets the facets that send it to the eye at the angle between H and the light, which is the angle between H and V (Lesson 38, Step 3).

pixel 142 117 rgb 124 89 79 tol 8
title What the glare sends back, the diffuse does not
why Beside the glare's peak: the light the specular part reflects is taken from the diffuse, which is times (1 - F). Without that, the light reflected is counted twice, as glare and as diffuse: 15 brighter.
hint Is the diffuse part only the light that was let in, the share left once F is reflected, and is it the same F as the lobe's?

pixel 84 117 rgb 86 50 41 tol 8
title The diffuse keeps its colour
why Away from the glare: the diffuse is times (1 - F), not times F. Times F, this pixel is 71 darker.
hint The two parts are weighted against each other: which of them gets F, and which the rest?

requires GLSL.Pow
title The shader uses pow
why The lobe and Schlick's term are both pows. This check cannot tell them apart: it passes on the lobe's pow alone.
hint The lobe raises the cosine to H to the shininess; Schlick's term raises one minus a cosine to the fifth power.
