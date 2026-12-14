# fixit.spec - given. Lesson 39's sphere at time 0 with the light at (4, 2, 0), and Lesson 39's constants. The colours
# are the lesson's model, measured on the course's GPU (Lesson 39, Step 7).
lesson L39 The highlight is a smudge
render size 256 256 time 0.0 geometry sphere light 4 2 0

pixel 172 107 rgb 141 120 114 tol 8
title The highlight comes from the facets
why At the top of the highlight. GGX is written in terms of a, the roughness squared: with a = roughness, 0.4 instead of 0.16, the facets spread far wider, and the highlight's top is 78 darker in its channel furthest off.
hint Lesson 39, Step 2: what does GGX's formula take, the roughness or something made from it?

pixel 173 113 rgb 82 61 56 tol 8
title The highlight's edge falls as the facets say
why On the edge of the highlight, where D falls away: with a = roughness the edge is the spread-out lobe's, 24 darker.
hint GGX: a = kRoughness * kRoughness, then D = a^2 / (pi d^2) with d = cosH^2 (a^2 - 1) + 1.

pixel 184 118 rgb 62 36 29 tol 8
title The diffuse is the light let in
why Away from the highlight: (1 - F) times kAlbedo / kPi. Without the division by pi, 127 too bright.
hint (1.0 - F) * kAlbedo / kPi, as in Lesson 38.

requires GLSL.Pow
title Schlick's term is a pow
why Schlick's Fresnel raises (1 - cos) to the fifth power.
hint pow(1.0 - max(dot(H, V), 0.0), 5.0).
