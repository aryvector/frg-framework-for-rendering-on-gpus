# Lesson 09 — Lighting from scratch
#
# Blinn-Phong on a low-poly sphere: ambient 0.1, diffuse, and a specular highlight with exponent 32, material
# (0.8, 0.3, 0.3), white light. Low-poly on purpose: on the fine sphere a missing normalize(N) changes no pixel by
# more than 12 levels (measured), so no check could see it; here the blended normal shrinks to 0.935 between
# vertices, and forgetting to normalise it turns the highlight's centre pink. A pixel on the highlight's rim pins the
# exponent: 24 and 40 both leave its tolerance (measured). A max around the pow, instead of inside it, draws a picture
# identical to the answer's on lavapipe (measured), so no pixel here can tell the two apart.
lesson L09 Lighting from scratch
render size 256 256 time 0.0 geometry sphere-low

pixel 152 109 rgb 255 255 255 tol 12
title The specular highlight is where the light reflects toward the camera
why Blinn-Phong puts the highlight where the halfway vector, between the directions to the light and to the camera, lines up with the normal; with exponent 32 it is a small white spot, here. It stays white only if the blended normal is normalised: without normalize(N) this pixel is rgb(255, 168, 168) (measured). Dull red here means no specular term, or one built from the wrong vectors.
hint Pink here, not white: is every vector made unit length, the blended normal first? Dull red: is there a highlight term at all, made from the halfway vector between the directions to the light and to the camera, each one there minus here?

pixel 147 77 rgb 210 79 79 tol 12
title The lit side has the diffuse colour
why Facing the light, the colour is the material, (0.8, 0.3, 0.3), times the ambient plus the cosine of the angle to the light. Here that sum is about 1.03, giving rgb(210, 79, 79). Much darker means the light is in the wrong place or the normal is wrong.
hint Facing the light, the colour is the material times the ambient plus the cosine of the angle to the light. Too bright: is the halfway vector unit length? Too dark: where are the light's and the camera's positions read from?

pixel 100 174 rgb 20 8 8 tol 8
title The side facing away gets only the ambient light
why Facing away from the light, dot(N, L) is negative and max makes it 0, leaving only the ambient: 0.1 of the material, rgb(20, 8, 8). Bright here means the light direction is wrong, for example the light position read from the wrong member of the block.
hint Only the ambient should reach here. Lit: does your direction to the light point from the surface towards the light, from the block's third member? Black: can your diffuse part go below 0?

pixel 82 163 rgb 20 8 8 tol 8
title The edge facing away keeps its ambient light once the highlight term is added
why Here dot(N, H) is negative, and pow of a negative number is undefined in GLSL: pow(dot(N, H), 32.0) turns this whole pixel black on this software GPU (measured), and another device may give anything at all. A clamp to 0 inside the pow makes the highlight term exactly 0, and the ambient rgb(20, 8, 8) stays. (A max around the pow happens to pass here, but it clamps an undefined result.)
hint Here the highlight's cosine is negative too. What does pow make of a negative number, and where must the clamp to 0 sit so that pow never sees one?

pixel 163 106 rgb 255 174 174 tol 12
title The highlight's rim has the brightness exponent 32 gives
why This pixel is on the highlight's rim: the normal is about 14 degrees from H, and the highlight term is 0.38 of its peak (measured). The exponent decides how fast the highlight falls off, so this pixel pins it: with 32 it is rgb(255, 174, 174); with 24 it is rgb(255, 200, 200) and with 40 rgb(255, 153, 153) (measured), both outside the tolerance. Exponents from 28 to 36 stay within it.
hint The rim's brightness pins the exponent (Step 3's table). A pinker rim means a larger exponent, a smaller spot; a whiter one, a smaller exponent.

mean 0.02 0.08
title The picture's overall brightness is plausible
why The low-poly sphere covers 17.4% of the frame and only its lit side is bright, so the whole picture averages 0.046 (measured). With the ambient term at 1.0 instead of 0.1 it averages 0.107: ambient light drowning the shading. Below 0.02 almost nothing is lit.
hint If the whole sphere is bright, the ambient term is doing all the work. Keep it small, a tenth.

requires OpDot
title Diffuse lighting uses a dot product
why Lambert's cosine law says brightness follows the cosine of the angle between the surface normal and the direction to the light, and for unit vectors that cosine is exactly their dot product.
hint The diffuse part is the cosine between two unit vectors: which built-in gives it in one call?

requires GLSL.Normalize
title Vectors are normalised with the built-in
why The blended normal arriving at a pixel is shorter than 1 between vertices (down to 0.935 on this sphere, measured), and L, V and H must be unit length for their dot products to be cosines. This check sees only that normalize is used somewhere; the highlight check is what catches a missing normalize(N).
hint Every direction here must be unit length for its dot products to be cosines: the normal, and the three directions you make.

requires GLSL.Pow
title The highlight uses pow
why The exponent is what makes the highlight small and sharp rather than a broad glow: the cosine to the 32nd power falls to half about 12 degrees from the peak. This check sees only that pow is used; the rim check is what pins the exponent.
hint The highlight's falloff is a cosine raised to the shininess: the built-in for powers.

forbids OpBranchConditional
title The shader is branch-free
why Clamping a negative dot product to zero is what max is for, with no branch. An if on the light direction would send neighbouring pixels different ways along the line where the surface turns away from the light.
hint Clamp to 0 with the built-in that takes the larger of two numbers, not an if.
