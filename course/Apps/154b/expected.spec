# Lesson 154, App B: App A's courtyard for less. The target is 768 x 512: the view, 512 x 512, on the left; on the right
# the rate each 8 x 8 tile chose (above, 4 pixels a tile) and the verdict on each patch (below: the floor's 36 as a map
# from above, then the other 12 in a row). Three frames with the planted faults: the capture is frame 2, whose verdicts
# are the check of frame 1's list. The expected colours are the reference app's on the course's GPU with the rates
# emulated. Every view pixel checked is one whose colour the specification pins down on any GPU: the rates are those
# every GPU with the extension must offer (1 x 1, 2 x 1, 2 x 2), each colour depends only on where the fragment's
# centre is, and the pixels are inside tiles of one surface, away from every edge.
lesson L154b Capstone integration: the courtyard for less
render size 768 512
shader Shaders/gbuffer.task
methods task
args --width 768 --height 512 --frames 3 --faults planted

requires OpEmitMeshTasksEXT
title The task shader launches the mesh workgroups
why A task workgroup decides how many mesh workgroups run, with EmitMeshTasksEXT, which compiles to OpEmitMeshTasksEXT: one for each patch it keeps. Without it no mesh workgroup runs and nothing is drawn.
hint EmitMeshTasksEXT(kept, 1u, 1u), once, after the barrier that follows the counting.

requires OpAtomicIAdd
title Each kept patch takes its slot from a count
why Many invocations keep a patch at once: each takes its own slot of the payload, and of the list, with atomicAdd, which returns the count before its own addition and compiles to OpAtomicIAdd. Two invocations reading and adding to the count by hand could take the same slot.
hint payload.ids[atomicAdd(kept, 1u)] = p; and the list's slot from atomicAdd(list.count, 1u).

region 280 400 360 480 mean 0.64 0.68
title The mesh shaders draw every quad of the floor
why Pixels (280, 400) to (359, 479) of the view are the open floor in the sun, drawn by the mesh workgroups of patches 15, 20 and 21: every quad two triangles, (a, b, c) and (a, c, d), whose corners are the patch's grid points. The floor's brightness here is 0.6602; a triangle missing from every quad lets the sky through.
hint Vertex v of a patch is point (v mod (across + 1), v / (across + 1)) of its grid; quad (i, j) has a = j (across + 1) + i, b = a + 1, c = b + across + 1, d = a + across + 1.

pixel 320 440 rgb 182 179 176 tol 3
title Near, every pixel is shaded on its own (1 x 1)
why Pixel (320, 440) is the floor near the camera, in the sun, in a tile whose nearest point is less than 8 m away: code 0, 1 x 1. The pixel takes the grain at its own centre, +1 there (both coordinates even), and is 182, 179, 176. Shaded 2 x 1 or 2 x 2 the grain there is 0.
hint A tile of one surface nearer than 8 m is 0, 1 x 1: the fragment area of 1 x 1 is the pixel itself, and its centre the pixel's centre.

region 320 440 328 448 spread 0.02 1
title Near, the grain is in every pixel
why Pixels (320, 440) to (327, 447) are one tile of the near floor, at 1 x 1: each pixel has its own grain, +1, 0 or -1, and they scatter (0.0323 measured). At a coarser rate they would not.
hint Every tile must be written, and at 1 x 1 every pixel is shaded at its own centre.

pixel 81 128 rgb 200 115 105 tol 3
title Further, two pixels across share one shading (2 x 1)
why Pixel (81, 128) is the red wall in the sun, 8 to 11 m away: code 4, 2 x 1. Its fragment area's centre is on a whole number across, where the grain is 0, and on a pixel's centre down, +1 on this row: the grain is +0.5, and the pixel 200, 115, 105. At 1 x 1 the grain here is 0; at 1 x 2, the width and the height swapped, -0.5.
hint 2 x 1 is a width of 2 and a height of 1: (log2(2) << 2) | log2(1), which is 4. The emulation reads the width from bits 2 and 3 of the code and the height from bits 0 and 1.

pixel 193 121 rgb 195 109 99 tol 3
title Far, each 2 x 2 area is shaded once
why Pixel (193, 121) is the red wall in the sun, more than 11 m away: code 5, 2 x 2. The centre of its fragment area is on whole numbers both ways, where the grain is 0: 195, 109, 99. At 1 x 1 the grain makes it -1 here; at 2 x 1, -0.5.
hint (1 << 2) | 1, which is 5. The fragment area's centre is (floor(position / size) + 0.5) x size.

region 184 112 208 136 spread 0 0.005
title Far, the wall's pixels are one colour
why Pixels (184, 112) to (207, 135) are the red wall far away, all at 2 x 2: every fragment area's centre is on whole numbers, where the grain is 0, and the light changes little across them (0.0017 measured). Shaded 1 x 1, the grain scatters them.
hint Every pixel of a fragment area takes the colour worked out at the area's centre, and reads the G-buffer at the pixel there.

pixel 629 73 rgb 217 217 224 tol 3
title An edge is shaded at full rate
why The rate map, top right, 4 pixels a tile: pixel (629, 73) is tile (29, 18), where the red wall meets the white wall, far away. Its 64 pixels hold two surfaces, so it is 1 x 1, light grey, between tiles of 2 x 2: an edge keeps its full rate, or it would show stair-steps.
hint Compare every pixel's surface, the G-buffer's position w, with the tile's first; any that differs makes the tile 0.

pixel 609 61 rgb 140 76 191 tol 3
title Far, a tile of one surface is 2 x 2
why Pixel (609, 61) of the rate map is tile (24, 15), the red wall more than 11 m away: 2 x 2, purple.
hint The tile's nearest point: the smallest distance from the eye over its pixels; 11 m or more is 5.

pixel 553 65 rgb 242 166 51 tol 3
title Between 8 and 11 m, a tile is 2 x 1
why Pixel (553, 65) of the rate map is tile (10, 16), the red wall 8 to 11 m away: 2 x 1, orange.
hint Nearer than 8 m 0; nearer than 11 m 4; else 5.

pixel 256 316 rgb 93 89 104 tol 6
title The light's own ray query: the tall box's shadow on the floor
why Pixel (256, 316) of the view is the floor in the tall box's shadow: the fragment shader's ray query towards the sun meets the box, and only the filtered bounce lights it, 93, 89, 104. Without the shadow ray it is as bright as the floor in the sun.
hint SeesSun in the fragment shader, as App A's direct.comp has it: a ray query from OffsetRayOrigin(point, normal) towards the sun, ended at its first hit.

region 240 228 252 240 mean 0.27 0.33
title The bounce and its filter are App A's
why Pixels (240, 228) to (251, 239) of the view are the white wall in the shadow, lit only by the filtered bounce: 0.2959, App A's 0.2976 but for the grain.
hint App A's bounce.comp and filter.comp, unchanged: their bindings are the same here.

pixel 558 286 rgb 74 222 128 tol 3
title The check: a patch the view sees is kept once (patch 0)
why The verdict map, bottom right: the floor's 36 patches as seen from above, x east and z south. Patch 0, the far left corner, is inside the view: the reference says keep, the list holds it once, and its cell is green.
hint For each patch, count the slots that hold its number; keep and once is kept.

pixel 718 286 rgb 71 85 105 tol 3
title The check: a patch outside the view is culled (patch 5)
why Patch 5 is wholly outside the view's right plane: the reference says cull, the list does not hold it, and its cell is slate.
hint A plane's sum at the patch's middle below minus its radius, on any plane, is cull.

pixel 654 414 rgb 74 222 128 tol 3
title The check: a patch across the view's edge is kept (patch 27)
why Patch 27's middle is outside the view's bottom plane, but its sphere reaches in: it is kept. Tested by its middle alone, it is culled, and the check finds it missing (red).
hint The task shader tests the sphere: the sum at the middle below minus the radius, not below 0.

pixel 686 382 rgb 217 70 239 tol 3
title The check finds the patch kept twice (patch 22)
why With the planted faults, the task shader keeps patch 22 twice: two mesh workgroups draw it, the second hidden by the depth test, and the picture cannot tell. The list holds 22 twice, and the check paints it magenta: a check that asks only whether a patch is in the list, not how many times, misses it.
hint Count the times each number is in the list; two or more is kept twice, whatever the reference says.

pixel 718 446 rgb 253 224 71 tol 3
title The check finds the patch kept though outside the view (patch 35)
why Patch 35 is behind the camera: the reference says cull, but the planted fault keeps it. Its triangles are clipped away and draw nothing; the check sees it in the list, and paints it yellow.
hint Cull and once is kept though culled.

pixel 620 484 rgb 239 68 68 tol 3
title The check finds the patch left out (patch 41)
why Patch 41, the tall box's back face, is inside the view, and the planted fault leaves it out: its front hides it, so the picture is the same. The check sees the reference keep it and the list not hold it: red.
hint Keep and never in the list is missing.
