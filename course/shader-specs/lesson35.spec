# Lesson 35 — Why Blinn-Phong is not physical
# shadertool's sphere at time 0, the camera at (0, 1.2, 3.5), the light at (4, 2, 0): to the right, nearly square
# to the view (81.7 degrees from it, seen from the sphere's centre).
# The BRDF: kAlbedo / pi plus kSpecular times (s + 8) / (8 pi) times pow(dot(N, H), s), times kLight times the cosine
# to the light, with the constants of Lesson 35, Step 12. Every colour below was measured on the course's GPU from
# exactly that (Lesson 35, Step 8).
lesson L35 Why Blinn-Phong is not physical
render size 256 256 time 0.0 geometry sphere light 4 2 0

pixel 172 105 rgb 204 181 175 tol 8
title The highlight carries the normalised energy
why At the top of the highlight: without (s + 8) / (8 pi) the lobe keeps its width and sends back 0.66 of the light instead of about 1, and this pixel is 57 darker in its channel furthest off; with the highlight not weighted by the cosine to the light, 80 brighter.
hint A lobe whose peak is 1 at every width sends back less light the narrower it is. The specular part needs Step 4's factor, which grows with the shininess, on the lobe and inside the BRDF.

pixel 159 108 rgb 69 54 50 tol 8
title The highlight fades with the light's cosine
why Where the light falls at a slant, the cosine to it about 0.4: the highlight's part of the BRDF, times the light arriving, fades with the cosine as the diffuse does. Added outside it, the highlight stays bright here, 49 brighter in its channel furthest off.
hint The highlight is part of the BRDF: the light arriving, and the cosine to the light, weigh it as they weigh the diffuse part, once for both.

pixel 185 125 rgb 61 35 28 tol 8
title The diffuse part is albedo over pi
why Away from the highlight: Lambert's BRDF is kAlbedo / kPi, so that it sends back exactly the albedo (Lesson 35, Step 2). Without the division by pi this pixel is 126 brighter; with the lobe's factor on the diffuse too, 35.
hint Lambert's BRDF must send back exactly the albedo, summed with the cosine over the hemisphere, and that cosine sums to pi. The lobe's factor belongs to the lobe alone.

requires GLSL.Pow
title The lobe is a pow
why The specular lobe is the cosine of the angle between N and H raised to the shininess.
hint The lobe is the cosine between N and H, never below 0, raised to the shininess.
