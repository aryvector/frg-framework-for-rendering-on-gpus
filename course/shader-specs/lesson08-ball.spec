# Lesson 08, Your turn: a chequered ball, from gl_PrimitiveID alone.
# sphere-low is 6 rings of 12 tiles, drawn ring by ring from the top (+y), each tile as two triangles: triangle n is
# tile n / 2, ring tile / 12, sector tile % 12. At time 1.9635 the camera looks at sector 1 (theta 30 to 60 degrees)
# from 45 degrees round, a little above: sectors 11 to 3 show in rings 1 to 3, 0 to 2 in ring 4, and 10 to 4 round the pole.
lesson T08 Your turn: a chequered ball
render size 256 256 time 1.9635 geometry sphere-low

pixel 133 89 rgb 255 255 255 tol 6
title A tile an even number of steps from ring 0, sector 0 is white
why Pixel (133, 89) is in triangle 26: tile 13, ring 1, sector 1. Ring plus sector is 2, even: white.
hint Red here: an even ring plus sector is white and an odd one red, so check which colour is the one for 0. Then the split: how many triangles make a tile, how many tiles make a ring, and is the arithmetic in whole numbers?

pixel 124 100 rgb 255 255 255 tol 6
title The second triangle of a white tile is white too
why Pixel (124, 100) is in triangle 27, the second triangle of the same tile 13 as pixel (133, 89), so the same white.
hint Red here and white at (133, 89): the colour changes from one triangle to the next. Turn the triangle's number into the tile's first, and decide everything from the tile. Red at both: the tile's colour is wrong, as the first check says.

pixel 110 89 rgb 230 51 51 tol 6
title The next tile round the ring is red
why Pixel (110, 89) is in triangle 28: tile 14, ring 1, sector 2. Ring plus sector is 3, odd: red, rgb(0.9, 0.2, 0.2).
hint White here: ring plus sector, 1 + 2 for this tile, is not what decides the colour. Both belong in the sum, and both count tiles, not triangles: the sector is how far round its ring a tile is, and a ring has 12 tiles (the mesh has 13 vertices round a ring, but 12 tiles).

pixel 134 125 rgb 230 51 51 tol 6
title The next tile down is red
why Pixel (134, 125) is in triangle 50: tile 25, ring 2, sector 1, straight below tile 13. Ring plus sector is 3, odd: red.
hint White here: ring plus sector, 2 + 1 for this tile, is not what decides the colour. Both belong in the sum, and both count tiles, not triangles: the ring is how many whole rings of 12 tiles come before this one.

pixel 121 139 rgb 230 51 51 tol 6
title The second triangle of a red tile is red too
why Pixel (121, 139) is in triangle 51, tile 25's second triangle: the same red as pixel (134, 125).
hint No green at all here: the numbers have halves in them. Dividing whole numbers drops the half; dividing floats keeps it, the sum is then no longer 0 or 1, and the mix goes past red. White here: the ring is missing from the sum, as at (134, 125).

pixel 127 73 rgb 230 51 51 tol 6
title A tile of the top cap, ring 0, sector 1, is red
why Pixel (127, 73), next to the pole, is in triangle 3: tile 1, ring 0, sector 1, odd: red. A tile of ring 0 has its two top corners at the pole, one point, and its first triangle uses both, so that triangle has no area and is never seen. It still has its number, 0, 2, 4 and so on, and the count of two to a tile holds.
hint White here: ring 0 is even, so a colour from the ring alone makes the whole cap white; the sum needs the sector too. No green: the floats' halves, as at (121, 139).

region 0 0 128 256 mean 0.120 0.131
title The left half of the picture is as bright as half the chequered ball
why The camera looks at the middle of sector 1, so sectors 0 and 2 sit either side of it with the same colours ring by ring, and each half of the picture holds half the ball, half white and half red: its mean brightness is 0.1257, the same as the right half's (measured). Two means, not a pixel-by-pixel mirror, because a hard edge a fraction of a pixel to one side on another GPU would flip a pixel and fail a mirror check with a correct shader.
hint Darker: too much red, or colours past red. The colour may change between a tile's two triangles, or a sum may keep a half from a float division. Brighter: too much white on this side, from rings and sectors split in the wrong place, so the pattern is not centred on sector 1.

region 128 0 256 256 mean 0.120 0.131
title The right half of the picture is as bright as half the chequered ball
why The same as the left half: sectors 0 and 2 have the same colours ring by ring, so the right half's mean is also 0.1257 (measured).
hint Brighter: too much white on this side, from rings and sectors split in the wrong place (a ring of 6 tiles, or the ring counted in triangles), so the pattern is not centred on sector 1. Darker: too much red, or colours past red, as for the left half.

mean 0.115 0.136
title The picture's mean brightness is a ball half white, half red
why The ball covers 0.175 of the picture, half of it white (1.0) and half red (0.43 averaged over the three channels): 0.126.
hint Much darker: colours past red, from an amount that is not exactly 0 or 1. Check the arithmetic is in whole numbers until the last step.

requires BuiltIn.PrimitiveId
title The pattern comes from gl_PrimitiveID
why The task is a triangle debug view: which tile a pixel is in comes from which triangle it is in, and nothing else.
hint Read gl_PrimitiveID; the shader needs no input from the vertex shader.

forbids OpBranchConditional
title The shader is branch-free
why An int turned into a float and a mix choose the colour with no branch.
hint An if around the colour compiles to a branch, and so may a ?:. glslang (16.4.0 here) branches when a side is built in place, such as vec4(red, 1.0), and chooses without a branch between two plain variables; another version may differ. A number that is exactly 0 or 1 can choose between two colours by arithmetic alone.
