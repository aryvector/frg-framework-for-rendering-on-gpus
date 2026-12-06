# Lesson 121, App A: falling leaves. The picture is 640 x 360 (the args line). Nineteen square cards, each with the
# leaf painted on it, against the sky; the nearest card is the large leaf at the lower left, the farthest three are the
# small leaves high in the sky. The expected colours are the reference app's on the course's GPU, stored as the sRGB
# curve encodes the light.
lesson L121a Closest hit and any hit: falling leaves
render size 640 360
shader Shaders/leaf.rahit
methods rahit
args --width 640 --height 360

requires OpIgnoreIntersectionKHR
title The any hit ignores the clear texels
why A card that is not opaque is not a hit by itself: each triangle a ray crosses is handed to the any-hit shader as a candidate, and only ignoreIntersectionEXT, where the leaf's alpha is below one half, lets the ray go on through the card's clear texels.
hint Read the leaf's alpha at the candidate's texture coordinate; below 0.5, ignore the intersection. Otherwise do nothing, and the candidate is a hit.

forbids OpTerminateRayKHR
title And never ends the ray
why terminateRayEXT keeps the candidate and ends the whole traversal at once. Candidates come in no fixed order, so the hit kept would be the first one found, not the nearest: a leaf behind could be drawn in front of the one before it.
hint To keep a candidate, return from the any-hit shader without a call: the traversal goes on and the nearest hit kept wins.

requires GLSL.Log2
title The level is worked out by hand: the power of two of texels a pixel
why A ray tracing shader has no neighbouring pixels, so no derivatives, and textureLod needs the level from the shader. One level for each doubling of the texels a pixel covers: log2 of the texels a pixel at the candidate's distance (Lesson 29).
hint level = log2(gl_HitTEXT x pixel x kTexelsPerUnit), with pixel = 2 kTanHalf / the launch height.

pixel 35 230 rgb 201 216 235 tol 3
title Through the near card's clear corner, the sky
why This pixel is inside the nearest card, beside its leaf, where the texels are clear: the any hit ignores them, nothing stands behind, and the sky's miss shader colours the ray.
hint The card's bottom level must be built not opaque (TriangleMeshDesc's opaque false), the camera's ray traced with gl_RayFlagsNoneEXT, and the hit group must hold the any hit beside the closest hit.

pixel 380 152 rgb 110 163 56 tol 6
title Through another card's clear corner, the leaf behind it
why Here the ray first crosses a card's clear corner; the any hit ignores it, and the ray goes on to a leaf further away, which the closest-hit shader colours.
hint Every card is the same mesh, built once, not opaque: a card that hides the leaf behind it is a card that was never cut.

pixel 344 170 rgb 113 163 61 tol 6
title A leaf's middle, from its own texel
why The closest-hit shader reads the leaf at the hit's texture coordinate: the three corners' coordinates weighted by the hit's barycentric weights, vertex 0's being 1 - bary.x - bary.y. Weights on the wrong corners cut and colour each card in the wrong places.
hint The corners of triangle gl_PrimitiveID are indices[3 gl_PrimitiveID + k]; each vertex is 8 floats, its uv the seventh and eighth.

region 82 234 90 242 spread 0 0.014
title The near leaf, magnified smoothly
why The nearest leaf is read at about level -0.7: each texel covers about 1.7 pixels. A linear filter blends the four nearest texels and softens the leaf's fine chequer; a nearest filter shows each texel as a hard block, and the pixels here scatter three times as much.
hint The sampler: linear filtering for magnification and minification, and linear between levels.

region 294 232 301 240 spread 0 0.045
title A far leaf, read from a coarse level: no shimmer
why This leaf is 12 away, at about level 2.8: a pixel covers seven texels across. A coarse level holds their mean, so the leaf is an even green; read from level 0, each pixel picks a texel or two of the chequer and veins, and the pixels here scatter almost four times as much.
hint textureLod at the level worked out by hand, in both hit shaders, from an image with all 8 levels made and copied.

region 294 232 301 240 mean 0.42 0.50
title A far leaf is there
why Every level of the leaf must hold the mean of the level before it: a level left unwritten, or a level far too coarse (the smallest is the mean of the whole card, alpha below one half), cuts the far leaves away, and only the sky is left here.
hint Copy all 8 levels, each from its own offset in the staging buffer; the level is log2 of the texels a pixel, not the number of texels itself.
