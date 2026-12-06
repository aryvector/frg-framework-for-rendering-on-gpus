# Lesson 126, App B: a map, seen from straight above, of hills lit by a lamp at (-0.1, 0.75, 0.15); a yellow dot in a
# white ring marks the lamp. Lit ground is coloured by its height and its slope, ground the lamp cannot see is in
# shadow's blue, and a bar over the first eight rows is as long as the share of texels that see the lamp. 420 x 252
# (the args line): neither side is a multiple of the shader's group, 8. Two frames: the count must start again each
# frame. The expected colours are the reference app's on the course's GPU.
lesson L126b Ray queries from compute: a lamp over hills
render size 420 252 compute
shader Shaders/visibility.comp
args --width 420 --height 252 --frames 2

requires OpRayQueryProceedKHR
title Every ray query is walked through the scene
why A ray query finds nothing until rayQueryProceedEXT walks it through the top level: no downward ray would find the ground. Without any call of it, stage 3 stops here (measured, Lesson 126, Step 6).
hint After each rayQueryInitializeEXT, call rayQueryProceedEXT until it returns false.

requires OpGroupNonUniformIAdd
title Each subgroup adds up its lit texels in one operation
why subgroupAdd gives every lane the sum of the subgroup's values: one operation in place of a loop or of one atomic a texel. Without it, stage 3 stops here (measured, Lesson 126, Step 6).
hint Every lane, before any branch: subgroupAdd of its 0 or 1.

requires OpGroupNonUniformElect
title One lane of each subgroup adds its subgroup's count
why Every lane holds the same sum: if each added it, the total would be the subgroup's size times too large, 8 times on the course's GPU. Without subgroupElect, stage 3 stops here (measured, Lesson 126, Step 6).
hint Inside an if of subgroupElect().

requires OpAtomicIAdd
title The counts are added to the total atomically
why Many subgroups add to one number at once. With +=, two of them can read the same old total, and one count is lost. With +=, stage 3 stops here (measured, Lesson 126, Step 6).
hint atomicAdd(lit.texels, sum).

pixel 203 134 rgb 255 219 76 tol 3
title The lamp is drawn where it is
why The lamp is at x -0.1, z 0.15, at texel (203, 134) of the map: the yellow dot. With the lamp's height and z swapped in the push constants, the dot, and every shadow, move (measured, Lesson 126, Step 6).
hint The push constants' first three floats are the lamp's x, its height and its z, in that order; texel (x, y) is at (-3.5 + (x + 0.5) t, -126 t + (y + 0.5) t), with t = 7 / 420.

pixel 216 136 rgb 118 160 81 tol 4
title Flat ground next to the lamp is lit
why This texel is low ground just beside the lamp, facing it: lit, (0.45 + 0.55 x the cosine) of its colour. With the shadow ray's tmin 0, the ray finds the ground it leaves and this texel is in shadow; with the normal pointing down, the ground faces away from every light (measured, Lesson 126, Step 6).
hint The ray towards the lamp starts at the ground point with a least distance of 0.001; the normal is cross(z step, x step).

pixel 30 200 rgb 45 54 48 tol 4
title Behind a hill, the lamp is hidden
why This texel is low ground on the far side of the hill at (-2.3, 1.2), seen from the lamp: the ray towards the lamp hits the hill, and the texel keeps only shadow's blue share of its colour. With the shadow query never walked, it commits nothing and every texel is lit (measured, Lesson 126, Step 6).
hint A second query from the ground point towards the lamp, walked to the end, no farther than the lamp: in shadow if it commits anything.

pixel 131 101 rgb 175 160 126 tol 10
title A hillside facing the lamp sees it, past nothing
why This texel is high on the hill at (-1.4, -0.5), at a height of 0.69, just below the lamp's 0.75, and facing it: lit. A ray towards the lamp that goes on past it, to a distance of 100, keeps climbing, meets the taller hill at (1.5, 0.8) beyond the lamp, and puts this hillside in shadow (measured, Lesson 126, Step 6).
hint The query towards the lamp ends at the lamp: its greatest distance is the distance to it, along a normalised direction.

pixel 239 4 rgb 255 219 76 tol 2
title The bar reaches the share of lit texels: filled before it
why 61144 of the 105840 texels see the lamp, 0.578 of them: the bar is filled up to x = 242. A count that loses texels (subgroupInclusiveAdd, whose elected lane holds only its own value; the groups rounded down) draws it shorter (measured, Lesson 126, Step 6).
hint subgroupAdd, not subgroupInclusiveAdd; the group counts rounded up, so that every texel is counted.

pixel 247 4 rgb 20 23 36 tol 2
title The bar reaches the share of lit texels: empty after it
why Past 0.578 of the width the bar is its dark track. A count not cleared each frame doubles by the second frame; invocations past the map's edge that are counted add texels that are not on the map (measured, Lesson 126, Step 6).
hint The count is filled with 0 at the start of every frame; an invocation outside the map returns before it counts.

pixel 419 120 rgb 59 79 40 tol 4
title The last columns are traced
why 420 is not a multiple of 8: 52 groups reach column 415, so a row of the map needs 53. With the count rounded down, columns 416 to 419 are never written, and what they hold is not defined (measured, Lesson 126, Step 6).
hint DispatchFor of 420 x 252 for groups of 8 x 8 is 53 x 32.

pixel 200 251 rgb 70 103 50 tol 4
title The last rows are traced
why 252 is not a multiple of 8 either: 31 groups reach row 247, and rows 248 to 251 need a 32nd. This texel is lit ground at the bottom edge.
hint The group count has a y as well as an x, and both round up.
