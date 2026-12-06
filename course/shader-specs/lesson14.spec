# Lesson 14 — Shader optimisation
#
# The colleague's 64 lights on an 8 by 8 grid, drawn by visiting only the four lights round each pixel: the same
# picture, to within one level of 255. The checks read the picture; they cannot time a shader, so its speed is measured
# with shadertool's --bench (Step 11). Values measured from the reference answer on lavapipe; the 64-light original
# draws every one of these pixels the same, and fails only the last check, on floor: it has no corner to round. That
# check is there because ivec2(grid), rounding towards zero, changes no pixel on this grid (measured).
lesson L14 Shader optimisation
render size 320 200 time 0.0 geometry quad

pixel 19 12 rgb 255 66 66 tol 3
title Light 0, top left, is where it was
why Light 0's centre is at (0.0625, 0.0625) of the picture, pixel (19, 12) here, and its colour, from its index 0, is rgb(255, 66, 66). Dark or another colour here means the cell, the centre or the index is worked out wrongly; brighter, that light 0 is counted more than once, as clamping the cell does at the edge.
hint Work out light 0's cell, centre and index by hand and compare. Brighter than expected: is it counted more than once at the picture's edge?

pixel 299 187 rgb 254 77 55 tol 3
title Light 63, bottom right, is there too
why Light 63's centre is at (0.9375, 0.9375), pixel (299, 187). Dark here means cells are skipped before they leave the grid: the last cell is 7, not 6.
hint The grid runs from 0 to 7 in each direction. Is the last cell, 7, kept?

pixel 179 87 rgb 10 141 227 tol 3
title A light in the middle keeps its own colour
why This pixel is at the centre of light 28, cell (4, 3), whose colour from its index is rgb(10, 141, 227). Another colour means the index is built with column and row swapped.
hint The light in a cell has the index the colleague's loop gives it: which of column and row counts in eights?

pixel 42 12 rgb 28 6 8 tol 3
title Between two lights, both still add
why Between lights 0 and 1, closer to light 1, both are near enough to add: rgb(28, 6, 8). Missing light 0 here means the four cells chosen are not the four round the pixel: rounding the pixel's grid position down, after the half-cell shift, gives the centre with the smaller x and y, where rounding to nearest, or leaving out the shift, picks a square one cell off.
hint Are the four cells you visit the four light centres round the pixel? Light centres sit half a cell in from each cell's edge; the corner is the centre with the smaller x and y.

pixel 19 26 rgb 24 2 16 tol 3
title Between two lights in a column, both add too
why Between light 0 and light 8 below it, closer to light 8, both add: rgb(24, 2, 16). The check before this one looks along a row; this one looks down a column. Wrong here means the cells are chosen wrongly in y: the - 0.5 left out of y, round instead of floor, or fewer than four corners visited.
hint The same in y as in x: the half-cell shift, rounding down, and all four corners of the square, down as well as across.

pixel 2 12 rgb 23 6 6 tol 3
title No light beyond the left edge
why At the left edge, beside light 0, only light 0 shines: rgb(23, 6, 6). Brighter here means a cell left of the grid was drawn as a light, or a clamped cell drew light 0 twice. The 64 lights have no light at cell -1.
hint A cell left of the grid has no light. What does your loop do with it?

pixel 19 1 rgb 23 6 6 tol 3
title No light beyond the top edge
why At the top edge, above light 0, only light 0 shines, as at the left edge: rgb(23, 6, 6). Brighter means a cell above the grid was drawn, or light 0 counted more than once; darker or black, that light 0 itself was left out.
hint A cell above the grid has no light either; and light 0 itself must still be added, once.

pixel 317 187 rgb 23 7 5 tol 3
title No light beyond the right edge
why At the right edge, beside light 63, only light 63 shines: rgb(23, 7, 5). Brighter means a cell past 7 was drawn; darker, that light 63 itself was skipped.
hint A cell right of the grid, past column 7, has no light; column 7 itself is the grid's last.

pixel 19 198 rgb 19 14 0 tol 3
title No light beyond the bottom edge
why At the bottom edge, below light 56, only light 56 shines: rgb(19, 14, 0). Brighter means a cell past row 7 was drawn; darker or black, that light 56 itself was skipped: the last row is 7, not 6.
hint A cell below the grid, past row 7, has no light; row 7 itself is the grid's last.

requires GLSL.Floor
title The corner is rounded down, with floor
why The corner is the light centre with the smaller x and y next to the pixel: the pixel's grid position rounded down, also below 0. Turning a float into an int rounds towards zero instead, so -0.4 becomes 0, not -1. On this grid that changes no pixel (measured), because cell -1 has no light and cell 1 is more than a cell away, so only the compiled shader shows it. The colleague's 64-light shader has no corner to round, so it fails this check, and only this one.
hint Which built-in rounds down, for negative numbers too?
