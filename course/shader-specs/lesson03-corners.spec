# Lesson 03, Your turn: a triangle of your own, both stages
# Run with the learner's own vertex shader:  --file corners.frag --vert corners.vert --check this spec
# The quad drawing mode draws three vertices with no vertex buffer, so a vertex shader that takes its corners from
# gl_VertexIndex draws its own triangle here. The method checks read the fragment shader only.
lesson T03 Your turn: a triangle of your own
render size 256 256 time 0.0 geometry quad

pixel 128 44 rgb 235 10 9 tol 12
title Near the top corner, the triangle is nearly all red
why Pixel (128, 44) is a little below the corner at pixel (128, 32), so its weights are about 0.92 for that corner and 0.04 for each other: nearly the first corner's red.
hint Black here means the triangle is not where it should be: is y -1 at the top (Vulkan), not the bottom (OpenGL), and is each corner p / 128 - 1? Another colour means the colours are not in the order of the positions.

pixel 212 214 rgb 9 235 11 tol 12
title Near the bottom-right corner, it is nearly all green
why Pixel (212, 214) is close to the corner at pixel (224, 224), the second vertex, which carries green.
hint Black here means this corner is not where it should be (p / 128 - 1). Another colour means the colours and the positions are not in the same order: vertex 1's colour is the second entry, like its position.

pixel 44 158 rgb 9 12 234 tol 12
title Near the left corner, it is nearly all blue
why Pixel (44, 158) is close to the corner at pixel (32, 160), the third vertex, which carries blue.
hint Black here means this corner is not where it should be (p / 128 - 1). Another colour means the colours are not in the order of the positions: read both arrays with the same gl_VertexIndex.

pixel 128 138 rgb 86 85 84 tol 8
title The middle of the triangle is a third of each: grey
why Pixel (128, 138) is at the triangle's centre, where the three weights are about a third each, so a third of red, of green and of blue: rgb(86, 85, 84).
hint All red here means the colour was not blended: a flat qualifier gives every pixel the first vertex's colour. Remove it, on both sides.

pixel 174 128 rgb 126 126 3 tol 8
title Halfway along the right edge, it is half red and half green
why Pixel (174, 128) is next to the middle of the edge from the red corner to the green one: half of each, and almost no blue.
hint If this pixel is black, the right edge is in the wrong place; if it is grey or one colour, the blend is not coming from the corners. Another half-and-half mix (cyan, magenta) means the colours are not in the order of the positions.

pixel 200 64 rgb 0 0 0 tol 4
title To the upper right, outside the triangle, is black
why Pixel (200, 64) is outside the triangle, so nothing is drawn there and it keeps the picture's black. An upside-down triangle covers it.
hint Light here means the triangle is upside down: in Vulkan y is -1 at the top of the picture, the opposite of OpenGL.

pixel 64 224 rgb 0 0 0 tol 4
title To the lower left, outside the triangle, is black
why Pixel (64, 224) is below the triangle's lower edge, outside it.
hint Light here means the corners are not where they should be: check each one against p / 128 - 1.

mean 0.07 0.09
title About a quarter of the picture is lit, each pixel a third of white
why The triangle's area is 15,360 of the picture's 65,536 pixels, 0.234 of it. Inside, the three weights add up to 1, so red, green and blue add up to about 255 at every pixel: a third of white. 0.234 times a third is 0.078.
hint Far less means the triangle is too small, off the picture, or dark; far more, that it covers too much or the colours add up to more than 1.

forbids BuiltIn.FragCoord
title The colour comes from the wire, not from the pixel's position
why The point of the task is the blend the rasteriser makes: the fragment shader reads the colour the vertex shader sends, so it has no use for gl_FragCoord.
hint Read the colour from your input, at the location the vertex shader writes it; do not work it out from where the pixel is.
