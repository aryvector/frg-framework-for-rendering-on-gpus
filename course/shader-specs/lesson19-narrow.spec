# Lesson 19 — Subgroup operations, drawn narrow
# The same ramp drawn 32 pixels wide (Lesson 19, Step 10), so each column's red is 8 levels from the next. On the
# course's GPU a quad's four pixels share one subgroup, so the mean gives them one colour; a shader that draws each
# pixel's own x, or a running total, gives each column its own, by 1 or 2 levels at 320 wide and more here. The heading
# is T19: its heading starts "Lesson 19" and it records nothing, so a pass here never hides a failure of lesson19.spec.
lesson T19 Subgroup operations, drawn narrow
render size 32 200 time 0.0 geometry quad subgroups

region 12 100 14 102 spread 0 0.0001
title Every pixel of one quad gets the same colour
why Pixels 12 and 13 of rows 100 and 101 are one quad, and a quad's four pixels are in one subgroup: on the course's GPU four of its 8 lanes, all active, and on any GPU that runs subgroup quad operations in fragment shaders, which work on a quad as four lanes of one subgroup. The mean is one sum over one count, the same number for every lane, so the four pixels get one colour and the brightness spread over them is 0. Drawing each pixel's own x, or a running total, which differs from lane to lane, gives the two columns two colours.
hint Is the number you draw the same for every lane of a subgroup? A reduction gives every lane the same total; a running total does not, and neither does the pixel's own x.
