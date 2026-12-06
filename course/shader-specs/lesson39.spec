# Lesson 39 — A microfacet BRDF
# shadertool's sphere at time 0, the camera at (0, 1.2, 3.5), the light at (4, 2, 0), as in Lesson 35. The BRDF:
# (1 - F) times kAlbedo / pi plus D G F / (4 cos(to L) cos(to V)), with GGX's D, Smith's G in Schlick's form and
# Schlick's F of dot(H, V), times kLight times the cosine to the light, with the constants of Lesson 39. Every colour
# and mean below was measured on the course's software GPU from exactly that (Lesson 39, Step 7, and Lesson 39's
# turn/variants.out). The region's range is 3 levels either side; a correct shader moved it at most 0.5 of a level
# (its stored colour rounded either way) and 0.35 more (its sample a quarter of a pixel away). lesson39-low.spec
# draws the low-poly sphere for the normal left unnormalised.
lesson L39 A microfacet BRDF
render size 256 256 time 0.0 geometry sphere light 4 2 0

pixel 172 107 rgb 141 120 114 tol 8
title The highlight comes from the facets
why At the top of the highlight: D G F / (4 cos cos), with D of a = roughness squared. Without G, 31 too bright in the channel furthest off; without the division by 4 cos cos, 47 too bright; with a = roughness, 78 too dark; with G of V alone, 14 too bright; Lesson 38's lobe at the same roughness, 42 too dark.
hint Are D, G and F all three in the specular part, and is it divided by 4 times the two cosines, kept from reaching 0?

pixel 173 113 rgb 82 61 56 tol 8
title The highlight's edge falls as the facets say
why On the edge of the highlight, where D falls away: without G, 12 too bright; without the division, 18 too bright; with a = roughness, 24 too dark; Lesson 38's lobe, 9 too dark.
hint GGX is written in a, and a is made from the roughness: which, the roughness or its square? Then check D's denominator: what is squared, and where is pi?

pixel 184 118 rgb 62 36 29 tol 8
title The diffuse is the light let in
why Away from the highlight: (1 - F) times kAlbedo / kPi. Without the division by pi, 127 too bright.
hint Lambert's BRDF is the albedo over pi (Lesson 35), and the diffuse is only the light the facets do not reflect.

pixel 165 78 rgb 63 35 28 tol 8
title The upper rim keeps its colour
why Near the top of the sphere's outline, where the eye sees the surface almost edge on: N.V is small, but H.V is not, so Schlick's F of dot(H, V) stays near F0 and the diffuse is still let in. With F of dot(N, V), F there is near 1, the diffuse is taken away and this pixel is (22, 16, 14), 41 too dark in its channel furthest off.
hint Which cosine does Schlick's term take for one light? Think of which facets send the light to the eye (Lesson 38, Step 3), not of how the eye sees the whole surface.

region 169 104 175 110 mean 0.4142 0.4378
title The highlight's core, (169, 104) to (175, 110), has the mean 0.4260 within 3 levels
why The 6 by 6 pixels at the top of the highlight, where D, G and the division are all large. A correct shader moves it little: its colour stored rounded down or up moved it 0.5 of a level, its sample moved a quarter of a pixel 0.34 (measured on the course's GPU); the range allows 3. With the normal not normalised the mean is 0.4020, 6.1 levels darker; with k = (roughness + 1) / 8, the square forgotten, 0.4505, 6.2 levels brighter. Each of the two moves single pixels by only 8 to 11 levels.
hint Two things to look at: is N unit length before any cosine is taken from it (Lesson 09, Step 4), and is k Karis's form for a light, the roughness plus 1, squared, over 8?

requires GLSL.Pow
title Schlick's term is a pow
why Schlick's Fresnel raises (1 - cos) to the fifth power: in this lesson's model it is the only pow.
hint Schlick's term raises one minus the cosine between H and V to the fifth power.
