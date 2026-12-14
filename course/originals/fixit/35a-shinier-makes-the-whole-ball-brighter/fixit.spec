# fixit.spec - given. Lesson 35's sphere at time 0 with the light at (4, 2, 0), and Lesson 35's constants. The colours
# are the lesson's model, measured on the course's GPU (Lesson 35, Step 8).
lesson L35 Shinier makes the whole ball brighter
render size 256 256 time 0.0 geometry sphere light 4 2 0

pixel 172 105 rgb 204 181 175 tol 8
title The highlight carries the normalised energy
why At the top of the highlight. With the lobe's factor on the diffuse part too, the diffuse light under the highlight is 1.59 times too bright, and this pixel is 31 brighter in its channel furthest off.
hint The highlight itself is right: what else adds to this pixel?

pixel 159 108 rgb 69 54 50 tol 8
title The highlight fades with the light's cosine
why Where the light falls at a slant. The highlight here is right; the diffuse light under it, times the factor, makes this pixel 20 brighter in its channel furthest off.
hint Look at the diffuse part alone first: the next check.

pixel 185 125 rgb 61 35 28 tol 8
title The diffuse part is albedo over pi
why Away from the highlight: Lambert's BRDF is kAlbedo / kPi, which already sends back exactly the albedo (Lesson 35, Step 2). Times the factor (s + 8) / (8 pi), 1.59 at s = 32, it sends back 1.59 times the albedo: 35 brighter here.
hint Lesson 35, Step 2: what does Lambert's BRDF send back, summed over the hemisphere, before anything multiplies it?
