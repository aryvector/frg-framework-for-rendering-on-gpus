# Lesson 97, App B: a hammered copper ball, its normal stored four ways. The target is 512 x 512 (the default), four
# panels of 256 x 256, each the ball lit from one target: top left x, y, z in 16-bit floats (8 bytes); top right
# x, y, z in 8 bits (4 bytes); bottom left octahedral in 8 bits (2 bytes); bottom right octahedral in 16 bits (4 bytes).
# In each panel, rows 228 to 235 hold the bar of the normal's bytes (16 pixels a byte, from x 8) and rows 240 to 247 the
# bar of the worst angle the packing turns a normal by (200 pixels a degree). The expected colours and means are the
# reference app's on the course's GPU.
lesson L97b Bandwidth compared with a G-buffer: a copper ball, its normal stored four ways
render size 512 512
shader Shaders/pack.frag

requires OpDPdx
title The frame takes the change across
why The ball's mesh brings no tangents: T and B are worked out from how the surface point and its uv change from one pixel to the next across, dFdx, and down. dFdx compiles to OpDPdx; dFdxFine and dFdxCoarse are other instructions.
hint Lesson 33's frame: both derivatives of the world position, and both of uv, with dFdx and dFdy.

requires OpDPdy
title The frame takes the change down
why One step across the screen moves u and v both, so one derivative cannot say where u grows: the change down, dFdy (OpDPdy), gives the second equation.
hint dFdy of the same two things you took dFdx of.

pixel 2 2 rgb 5 8 13 tol 1
title Where the ball is not, the night
why The albedo target was cleared to 0, and the first pass writes an alpha of 1 wherever the ball is. A pixel whose alpha is below 0.5 has no surface: it is the night, (0.020, 0.030, 0.050). Lit all the same, this pixel's normal is the 0 the float target was cleared to, which has no direction: GLSL leaves normalize of a zero vector undefined, and on the course's GPU the pixel comes out black. An albedo of 0 alone would not make it black: the glint is not multiplied by the albedo.
hint show.frag reads the albedo first, and lights only where its alpha says something was drawn.

region 161 131 166 136 mean 0.354 0.454
title T points where u grows
why A dent just right of the ball's middle, in the first panel; this is its wall on the side where u grows. The ball is turned, so u grows to the right and up the screen, not along the screen's x. A frame whose T is the step across the screen tilts this wall's normal the wrong way, and it is drawn brighter (0.526 against 0.404 on the course's GPU). With the dent's normal used as a world direction, with no frame at all, it is far darker (0.103).
hint T is how the surface point moves for a unit of u: it takes both derivatives of the position and both of uv, solved together.

region 159 142 164 147 mean 0.544 0.664
title B points where v grows: the wall that faces the light
why The same dent's wall on the side where v grows. It leans back towards the dent's middle, up and to the left on the screen, where the light is: bright, 0.604. With B the other way round the dent is lit as a bump would be, and this wall is in shadow (0.162).
hint cross(N, T) has two possible directions; the sign of its dot product with dP/dv says which one is where v grows.

region 151 130 156 135 mean 0.171 0.251
title B points where v grows: the wall in shadow
why The opposite wall of the same dent, where v shrinks: it leans away from the light, 0.211. With B the other way round it is the bright one (0.605); lit with the ball's own normal, the dents not used, it is as bright as the copper around it (0.412).
hint The normal to light with is tn.x T + tn.y B + tn.z N, made unit length.

pixel 408 119 rgb 148 99 84 tol 5
title A UNORM target holds 0 to 1: the normal is moved there, and back
why The second panel reads x, y, z from R8G8B8A8_UNORM, which holds numbers from 0 to 1 only. The first pass writes n x 0.5 + 0.5 and the second reads back x 2 - 1. Written without the move, what comes back points elsewhere and this pixel is in shadow (15 10 8); read without it, the glint lands here (255 236 194).
hint A component of a unit vector runs from -1 to 1. What must be done to it before a format that holds 0 to 1 can keep it, and undone after?

pixel 90 324 rgb 184 124 105 tol 5
title Octahedral in 8 bits: two numbers give the normal back
why The third panel reads two numbers from R8G8_UNORM. This pixel's normal is about (0.60, 0.67, 0.44): on the octahedron it is (0.35, 0.39, 0.26), and its x and y are what is stored, moved to 0 to 1. Stored without the division by |x| + |y| + |z|, or read back without being made unit length, the pixel is darker (105 71 60, and 113 76 65).
hint Encode: divide by |x| + |y| + |z|, keep x and y. Decode: z = 1 - |x| - |y|, then normalize.

region 204 378 212 386 mean 0.085 0.185
title Octahedral, the lower half: folded out, and folded back
why Far round the ball to the right, the normal's z is below 0: about (0.88, 0.24, -0.41). There the octahedron's lower half is folded out into the square's corners, and folded back on reading. Without the fold in the encoding the normal is stored as its mirror image with z above 0, and this shadowed wall of a dent is lit (0.476 against 0.135); without the fold in the decoding, 0.310.
hint For z below 0: x becomes (1 - |y|) with x's sign, and y becomes (1 - |x|) with y's sign. The decoding does the same when 1 - |x| - |y| is below 0.

region 162 430 170 438 mean 0.234 0.334
title The fold swaps x and y
why Low on the ball the normal is about (0.99, -0.10, -0.04): just in the lower half. Its fold takes x to 1 - |y| and y to 1 - |x|. With x taken to 1 - |x| and y to 1 - |y| the point lands in another corner of the square, the normal that comes back points away from the light, and this patch is nearly black (0.043 against 0.284).
hint In the fold each of the two numbers is made from the other one's size.

pixel 346 324 rgb 183 124 105 tol 5
title Octahedral in 16 bits: the same ball
why The fourth panel reads the same two numbers from R16G16_UNORM. This is the pixel the third panel's check reads, a panel to the right: the same normal, and the same colour within a level.
hint One encoding, written to two outputs.

region 460 378 468 386 mean 0.085 0.185
title Octahedral in 16 bits: the lower half too
why The same patch as the third panel's fold check, in the fourth panel: z below 0, folded out and back.
hint The fourth target's two numbers are the third's, kept in more bits.

pixel 108 232 rgb 250 204 76 tol 2
title The first target's bar: 8 bytes
why The bytes bar is 16 pixels a byte, from x = 8. R16G16B16A16_SFLOAT is four components of 2 bytes: 8 bytes a texel, 128 pixels. This pixel is 100 pixels along. Counting components in place of bytes gives 4, and the bar ends at 64.
hint Formats::FindFormat(format)->blockBytes is the bytes of one texel.

pixel 48 488 rgb 26 26 36 tol 2
title The third target's bar stops at 2 bytes
why R8G8_UNORM is 2 bytes a texel: the bar is 32 pixels, and this pixel, 40 along, is the track. Two numbers stored in an R8G8B8A8_UNORM target take 4 bytes, and the bar runs on to 64.
hint Octahedral needs two components. Which 8-bit format has exactly two?

pixel 312 488 rgb 250 204 76 tol 2
title The fourth target's bar: 4 bytes
why R16G16_UNORM is two components of 2 bytes: 4 bytes, 64 pixels, and this pixel is 48 along. A fourth target of R8G8_UNORM ends the bar at 32: the same bytes as the third, and the same 8 bits.
hint Sixteen bits a number, two numbers.

pixel 334 244 rgb 242 89 76 tol 2
title x, y, z in 8 bits: the worst angle is 0.38 degrees
why The angle bar is 200 pixels a degree. Over 100000 directions, each rounded as an 8-bit UNORM holds it (Lesson 49's FloatToUnorm and UnormToFloat) and read back, the worst is 0.3777 degrees: the bar is 76 pixels, 0 to 75 along, and this pixel is 70 along. Rounded to 16 bits instead, the worst is 0.0015 degrees and the bar is one pixel.
hint The bits given to FloatToUnorm and UnormToFloat are the bits of the format's component.

pixel 346 244 rgb 26 26 36 tol 2
title x, y, z in 8 bits: the bar stops at 0.38 degrees
why Past 76 pixels the track shows: this pixel is 82 along. A conversion that cuts the fraction off, where the format rounds to the nearest, doubles the worst angle (0.7585 degrees), and the bar runs over this pixel.
hint FloatToUnorm rounds to the nearest; the number it is given is the component moved to 0 to 1.

pixel 200 500 rgb 26 26 36 tol 2
title Octahedral in 8 bits: the bar stops at 0.93 degrees
why Two 8-bit numbers turn a normal by 0.9269 degrees at worst: a bar of 186 pixels, 0 to 185 along, and this pixel is 192 along. A measurement whose own encoding leaves the fold out gets normals of the lower half back as their mirror images, a worst angle near 180 degrees, and a bar across the whole track.
hint The measurement encodes and decodes on the CPU exactly as the two shaders do.

pixel 264 500 rgb 242 89 76 tol 2
title Octahedral in 16 bits: an angle too small for acos
why The worst angle of two 16-bit numbers is 0.0036 degrees, and its bar is its first pixel alone, this one. The angle comes from atan2 of the cross product's length and the dot product, in doubles. From acos of the dot product in floats it is 0: the cosine of 0.0036 degrees differs from 1 by 2 parts in a thousand million, less than a float can hold, and the bar is gone.
hint Near 0, the angle is in the cross product's length; the dot product is 1 to more digits than a float has.

pixel 16 244 rgb 26 26 36 tol 2
title 16-bit floats: the bar stops at 0.02 degrees
why Three 16-bit floats turn a normal by 0.0215 degrees at worst: a bar of 5 pixels, and this pixel is 8 along. A 16-bit float has a sign bit, 5 bits of exponent and 10 of mantissa; converted as if it had no sign, every negative component comes back 0, the worst angle is nearly 90 degrees, and the bar crosses the whole track.
hint FloatToSmallFloat and SmallFloatToFloat take the exponent's bits, the mantissa's bits, and whether there is a sign.
