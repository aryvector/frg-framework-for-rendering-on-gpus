# Lesson 137, App A: one gold ball three times, 768 x 256 (the args line), three square panels of 256. The same
# estimate in each, f x L x cos(theta) / pdf over 64 directions a pixel, with Lesson 39's microfacet model; only where
# the directions come from differs: uniform over the hemisphere (left), cosine-weighted (middle), drawn from the ball's
# own GGX lobe (right). The expected values are the reference app's on the course's GPU, and hold for 20 other seeds
# (Lesson 137, Step 6).
lesson L137a Importance sampling: a gold ball three ways
render size 768 256 compute
args --width 768 --height 256

region 632 170 648 186 spread 0 0.025
title The lobe's directions leave little grain
why Below the ball's centre it reflects the even ground, so neighbouring pixels should agree, and what makes them differ is grain. Directions drawn from the lobe land where the BRDF is large, so every sample brings back nearly the same: the right panel spreads by 0.012 here. With cosine-weighted directions in the right panel too, as the middle panel has, it spreads by 0.053 (measured, Lesson 137, Step 7).
hint In the right panel, draw a facet normal h from GGX's D times its cosine: cos(theta_h) = sqrt((1 - u) / (1 + (a^2 - 1) u)), a the roughness squared, the angle around the normal 2 pi times the next number; the light's direction is the eye's direction reflected about h.

region 604 84 620 100 mean 0.85 0.90
title The lobe's samples are weighed by the lobe's own pdf
why Where the sun is reflected, the right panel averages 0.873 when every sample is divided by the pdf its direction was really drawn with: D(h) cos(theta_h) / (4 (v . h)), the pdf of h turned into the pdf of l. Without the 4 (v . h) it is 0.398; divided by the cosine pdf, white; drawn with a where a squared belongs, 0.517 (measured, Lesson 137, Step 7).
hint The pdf goes with the draw: D of the facet normal times its cosine, over 4 times the cosine between the eye and the facet normal.

region 632 28 648 36 mean 0.185 0.215
title The ball's rim keeps Lesson 39's G
why Near the top of the ball the eye meets it at a slant, where the division by 4 cos cos is by a small number and Smith's G, falling with the cosines, holds it back: the right panel averages 0.202 here. Without G it is 0.405 (measured, Lesson 137, Step 7). F held at F0 gives 0.190, inside the range: gold reflects most of the light at every angle, so this check cannot tell Fresnel's rise.
hint G is G1(n . l) times G1(n . v), each c / (c (1 - k) + k) with k = (roughness + 1)^2 / 8, as Lesson 39 builds it.

region 376 170 392 186 mean 0.145 0.18
title Cosine-weighted samples are divided by cos(theta) / pi
why The middle panel draws cos(theta) as the square root of a uniform number, whose pdf is cos(theta) / pi; divided by that, its mean below the centre is 0.159, as the other panels'. Divided by 1 / pi, every sample keeps a cos(theta) too many and the region is 0.130 (measured, Lesson 137, Step 7).
hint The pdf of a cosine-weighted direction is its own cos(theta) over pi.

region 120 170 136 186 mean 0.145 0.185
title Uniform samples are divided by 1 / (2 pi)
why The left panel draws cos(theta) uniform from 0 to 1, every direction of the hemisphere equally likely: a pdf of 1 / (2 pi), since the hemisphere has 2 pi of solid angle. Its mean below the centre is 0.166; divided by 1 / pi, half that, 0.083 (measured, Lesson 137, Step 7).
hint A hemisphere has 2 pi of solid angle.

region 120 170 136 186 spread 0.05 1
title Every pixel draws its own directions
why With uniform directions one pixel's 64 samples stray a lot: the left panel spreads by 0.070 here, where the ball itself barely changes (the right panel, nearly free of grain, spreads by 0.012). A seed made without the pixel gives every pixel the same directions: 0.008, smooth, and wrong by the same amount everywhere (measured, Lesson 137, Step 7).
hint Each pixel's first state is a hash of its own index, y times the width plus x, mixed with the seed.
