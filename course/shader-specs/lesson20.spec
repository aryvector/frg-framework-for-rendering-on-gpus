# Lesson 20 — Reading shader assembly
lesson L20 Reading shader assembly
render size 320 200 time 0.0 geometry quad

pixel 80 50 rgb 64 19 6 tol 3
title The left half is warm, and dark near the top
why The left half is vec3(1.0, 0.3, 0.1) times uv.y: a quarter of the way down, a quarter of that colour.
hint If this pixel has the cool colour, the halves have traded places: what does your choice give on the left, and is the edge the first of step's two arguments? Otherwise: the left half is the warm colour (1.0, 0.3, 0.1), scaled by how far down the pixel is.

pixel 80 150 rgb 192 58 19 tol 3
title And brighter lower down
why Three quarters of the way down, three quarters of the colour: the left half grows brighter downwards.
hint If the left half is brightest at the top, its colour is scaled by the wrong one of uv.y and 1 - uv.y.

pixel 240 50 rgb 19 76 191 tol 3
title The right half is cool, and bright near the top
why The right half is vec3(0.1, 0.4, 1.0) times 1.0 - uv.y: a quarter of the way down, three quarters of that colour.
hint The right half is the cool colour (0.1, 0.4, 1.0), scaled by how far up the pixel is, so brightest at the top. If it is the warm colour, the halves have traded places.

pixel 240 150 rgb 6 25 63 tol 3
title And darker lower down
why Three quarters of the way down, a quarter of the colour.
hint If both halves grow the same way, one of the two factors is the wrong way round.

pixel 159 100 rgb 128 38 13 tol 3
title The last pixel on the left is still warm
why Pixel 159's centre is at uv.x = 0.498, just left of the middle.
hint The split is at uv.x = 0.5: left of it the warm colour, from it on the cool one, with no blend between. A soft edge, or a choice that follows uv.x itself, mixes the two here.

pixel 160 100 rgb 13 51 127 tol 3
title The first pixel on the right is already cool
why Pixel 160's centre is at uv.x = 0.502, just right of the middle: the two checks pin the split to the middle of the picture.
hint The choice must be exactly 0 left of the middle and 1 from it on, with nothing in between: is it made from uv.x, and the right way round?

forbids OpBranchConditional
title No branch in the SPIR-V
why The task of Step 10: the same picture with no if. An if becomes OpSelectionMerge and OpBranchConditional in SPIR-V; this check finds the second. A switch becomes OpSelectionMerge and OpSwitch, so it passes this check and the next one catches it.
hint Something is still a branch: an if, or a ?: over two expressions. Work out both colours first, then choose between them with arithmetic.

forbids OpSelectionMerge
title No merge either
why OpSelectionMerge marks where the two sides of an if meet again. mix and step compile to OpExtInst calls into GLSL.std.450, and a ternary between two values to OpSelect: neither has blocks, so neither has a merge.
hint A switch, like an if, leaves a merge. Work out both colours first, then choose between them with arithmetic, as the task asks.
