# Lesson 07, Your turn: lines on the floor, one pixel wide near and far.
# Run with Step 1's vertex shader, which draws the plane as a floor running away from you:
#   shadertool --file grid.frag --vert lessons/renders/07/road.vert --check shader-specs/lesson07-grid.spec
# u is v_uv.x, across the floor; v is v_uv.y, from the far edge (0) to the near edge (1). A line is at every eighth.
lesson T07 Your turn: lines on the floor
render size 256 256 time 0.0 geometry plane

pixel 100 225 rgb 38 51 128 tol 10
title The floor between the lines is the dark blue
why Pixel (100, 225) is in the middle of a square near you, far from every line, so the floor's own colour, rgb(0.15, 0.2, 0.5), shows there unmixed.
hint Black here means the floor was not drawn where road.vert puts it: run with --vert lessons/renders/07/road.vert. Yellow means the two colours are the wrong way round in the mix, or the lines are many pixels wide.

pixel 100 211 rgb 214 186 86 tol 24
title A line across the floor, near you, mostly covers its pixel
why The line one square in from the near edge, v = 7/8, crosses the screen at row 211.78. Pixel row 211's centre is 0.28 of a pixel from it, so a line one pixel wide with a soft edge covers it mostly, not fully: rgb(214, 186, 86).
hint Dark blue here: the lines across the floor are missing. Is a line drawn in both directions, and is the distance to the nearest line measured to the line behind the pixel and the one ahead, whichever is nearer? Dimmer than expected: the line is too thin here. Full line colour: the edge is hard (an if, or step) or the line too wide.

pixel 100 213 rgb 38 51 128 tol 24
title Near you, a line has ended 1.7 pixels from its centre
why Pixel (100, 213) has its centre 1.72 pixels below the centre of the line at row 211.78. A line one pixel wide has ended there; a wider one has not.
hint Line colour here: the line is wider than one pixel. A width fixed in squares, wide enough to see far away, is many pixels wide near you, where a square is 31 pixels tall. Measure the distance in pixels, and let the line fade to nothing one pixel from its centre.

pixel 103 160 rgb 252 214 77 tol 24
title Far away, a line still covers its pixel
why Near the far edge a square is about 3 pixels tall, and the line u = 1/8 crosses row 160 at x = 103.63, 0.13 of a pixel from pixel 103's centre: nearly all line. A width fixed in squares is a small fraction of a pixel here, and the line fades out.
hint Dark here: the far lines have faded out, so the width is too small there. A width fixed in squares that looks right near you is a fraction of a pixel far away, where a square is 3 pixels tall (Lesson 07, Step 2). Ask fwidth how many squares one pixel spans, at each pixel. Dark with a width in pixels: the line is not where it should be, drawn on one side of its place only, or bent by noperspective.

pixel 128 240 rgb 147 134 102 tol 10
title The line down the middle makes its pixel half line, half floor
why The line u = 1/2 runs straight down the screen at x = 128.0, the boundary between pixels 127 and 128. Each pixel's centre is half a pixel from it, so each is half line and half floor: mix at 0.5 is rgb(147, 134, 102).
hint Dark blue: along this line v_uv.x changes across the screen and hardly at all down it, so a pixel's width measured down the screen alone is about 0 here; fwidth adds both directions. Full line colour, or nearly: the edge is hard (an if, or step) or the line wider than one pixel.

pixel 194 217 rgb 192 168 91 tol 24
title Beside a slanted line, in a quad's bottom row, the pixel is part line, not a gap
why The line u = 7/8 crosses row 217 at x = 195.13: pixel 194's centre is 0.63 of a pixel left of it and pixel 195's 0.38 right, and the two are in the same 2 by 2 quad. The distance to the line falls towards it on one side and rises on the other, so across the quad it hardly changes: with fine derivatives, as on the course's GPU, fwidth of that distance is 0.43 of fwidth(v_uv * 8.0) at pixel 194 (measured), and divided by it the pixel looks more than twice as far from the line as it is: a gap.
hint Dark blue: which number did you ask fwidth about? It must be one that changes evenly across the floor; the distance to the nearest line turns back at the line. Full line colour: the edge is hard, or the line too wide.

pixel 154 236 rgb 146 133 102 tol 20
title Beside a slanted line, in a quad's top row, the pixel is part line, not a gap
why The line u = 5/8 crosses row 236 at x = 155.13: pixel 154's centre is 0.63 of a pixel left of it and pixel 155's 0.38 right, in the same quad, in its top row. A GPU whose fwidth is coarse may take both differences from the quad's top-left pixel (Vulkan recommends that), so a gap in a quad's bottom row may not show there. At this pixel, in a top row, it shows with fine derivatives and with each of the four ways a coarse fwidth may pair a quad's pixels (emulated).
hint Dark blue: which number did you ask fwidth about? It must be one that changes evenly across the floor; the distance to the nearest line turns back at the line. Full line colour: the edge is hard, or the line too wide.

pixel 190 211 rgb 252 214 77 tol 20
title Where two lines cross, the colour is the line colour
why Pixel (190, 211) is on the line across the floor at row 211.78 and on the slanted line u = 7/8, which crosses row 211 at x = 190.63. Added, the two make about 1.8 there, and mix past 1 goes beyond the line colour: blue drops to 36.
hint Too yellow, with too little blue: the two lines' amounts were added, and past 1 the mix goes beyond the line colour. A pixel on two lines is as much line as its larger share. Darker than the line colour: a line is missing or too thin here.

mean 0.058 0.072
title The picture's mean brightness is the floor's plus thin lines'
why The floor alone in its dark blue averages 0.054 of white over the whole picture; lines one pixel wide add about 0.011.
hint Brighter: lines too wide, or the colours the wrong way round. Darker: lines too thin, or missing.

requires OpFwidth
title The width comes from fwidth
why fwidth says how far the floor's coordinate moves across one pixel, at this pixel, near or far: that is what keeps the lines one pixel wide everywhere.
hint The width of one pixel, measured in squares, is what turns a distance in squares into one in pixels: fwidth gives it. The check looks for plain fwidth: fwidthFine and fwidthCoarse compile to other instructions.

forbids OpBranchConditional
title The shader is branch-free
why smoothstep, max and mix need no branch, and an if around fwidth would make it undefined (Lesson 07, Step 6).
hint If you reached for an if to choose line or floor: the amount of line, from 0 to 1, can choose between the two colours by arithmetic alone.
