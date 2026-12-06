# Lesson 07 — Interpolation qualifiers and hardware derivatives
lesson L07 Interpolation and derivatives
render size 384 256 time 0.0 geometry quad

pixel 192 128 rgb 255 255 255 tol 6
title The inside of the disc is solid white
why A point well inside the radius is fully inside the disc, so the coverage must reach exactly 1, not merely be bright.
hint The smoothstep's two edges should be about one pixel apart and centred on the disc's edge (d = 0 for a signed distance), not spread across the whole disc.

pixel 6 6 rgb 0 0 0 tol 6
title Outside the disc is black
why Coverage must reach exactly zero outside, or the background picks up a wash that looks like fog.
hint Check the direction of your smoothstep. Getting it backwards inverts the shape.

pixel 262 128 rgb 0 0 0 tol 6
title The disc is round on a picture wider than it is tall
why The checks render 384 by 256. A coordinate that runs 0 to 1 on each axis is stretched across the width, and the disc becomes an oval 192 pixels wide and 128 tall, which covers pixel (262, 128), 70 pixels right of the centre. A round disc, 64 pixels in radius every way, leaves it black.
hint Measure both axes in the same unit: subtract half the resolution from gl_FragCoord.xy, and divide both axes by pc.u_resolution.y.

pixel 256 128 rgb 0 0 0 tol 24
title The edge is one pixel wide
why Pixel (256, 128), on the line through the centre, has its centre half a pixel outside the edge. A band one pixel wide, centred on the edge, has ended there, so it is black. A wider band, a band of a fixed width, or a band moved outward is still grey there.
hint Run the smoothstep from -0.5 * w to 0.5 * w, with w = fwidth(d): half a pixel on each side of d = 0.

pixel 255 136 rgb 105 105 105 tol 24
title The edge is blended, not a staircase
why Pixel (255, 136) sits on the edge, its centre 0.07 pixels outside it, so a band one pixel wide gives it a grey of about 105. A hard edge makes it black, and a band moved outward leaves it almost white.
hint step() or an if gives only 0 or 1. smoothstep(-0.5 * w, 0.5 * w, d) gives the greys in between, along the edge.

symmetric x
title The disc is symmetric about the vertical axis
why A distance measured from the middle of the picture is the same at a pixel and at its mirror image, so the picture mirrors about the vertical line through the centre. If it does not, the centre is off the middle.
hint Measure from the middle: subtract half the resolution from gl_FragCoord.xy (or 0.5 from a 0 to 1 coordinate), and divide both axes by the same number.

mean 0.10 0.174
title The disc covers the area its radius implies
why Area is pi times r squared. For r = 0.25 of the height, on a picture 384 by 256, that is pi / 16 x 256 / 384, about 0.131 of the frame, and a white disc on black averages very nearly that. The bounds catch a radius more than about 13 per cent too small or 15 per cent too large.
hint A radius of 0.25, in a coordinate that runs 0 to 1 across the picture's height, makes a disc half as wide as the picture is tall.

requires OpFwidth
title The edge width comes from a hardware derivative
why fwidth reports how fast a value changes between neighbouring pixels, so the edge stays about one pixel wide however large the shape is drawn. A hardcoded width is right at one size only.
hint Take w = fwidth(d) and run the smoothstep from -0.5 * w to 0.5 * w. The GPU measures w from the 2 by 2 block of pixels it runs together.

forbids OpBranchConditional
title The shader is branch-free
why The task asks for no branch, and smoothstep needs none: it gives a coverage value that changes smoothly. (An if after fwidth is allowed; an if around it would make the derivative undefined, Lesson 07, Step 6.)
hint If you reached for an if to decide inside or outside, smoothstep already answers that question continuously.
