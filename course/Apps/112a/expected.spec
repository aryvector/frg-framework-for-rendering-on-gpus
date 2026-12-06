# Lesson 112, App A: a harbour checked. The map is 512 x 512, 6.4 pixels a world unit: a boat at (x, z) is drawn at
# pixel ((x + 40) x 6.4, (z + 40) x 6.4). RunApps runs 3 frames with the faults planted; frame 2 is captured, and shows
# the check of frame 1's list.
lesson L112a Verifying GPU-driven results: a harbour checked
render size 512 512 compute
shader Shaders/cull.comp
args --frames 3 --faults planted

requires OpAtomicIAdd
title Each survivor takes its slot from the count
why Many invocations keep boats at once, and each must write its number in a slot no other takes. atomicAdd on the count gives each the next slot, as Lesson 85, Step 3 measured; it compiles to OpAtomicIAdd.
hint The slot is atomicAdd(count, 1u); write the boat's number there only when the slot is below the list's 400.

pixel 133 320 rgb 239 68 68 tol 2
title The boat left out is found missing
why Boat 6, at (-19.1, 10), is inside the beam: the reference says keep it, and the planted fault leaves it out of the list. Counted 0 times where 1 was due, it is missing, red. Its sphere pokes 0.043 units inside the left plane: a check that allows a guessed tolerance, a twentieth of a unit, calls it too near to say and lets the fault through.
hint Count each boat's appearances in the list, then compare with the reference: Keep and 0 appearances is missing. The band of "either way" is worked out from the arithmetic (10 u times the sum of the terms' sizes), not guessed: here it is a few hundred-thousandths of a unit.

pixel 25 384 rgb 253 224 71 tol 2
title The boat kept though culled is found
why Boat 7, at (-36, 20), has its sphere 19.5 units outside the left plane: the reference says cull it, and the planted fault keeps it. Counted once where 0 was due, it is kept though culled, yellow. A check that only looks for missing boats passes it.
hint Cull and 1 appearance is its own fault: test it, not only Keep and 0.

pixel 256 256 rgb 217 70 239 tol 2
title The boat kept twice is found
why Boat 8, in the middle of the beam, is kept by the test and once more by the planted fault: two slots hold its number. Asked whether it is in the list, the answer is yes and it passes; asked how many times, the answer is 2, magenta, whatever the reference says.
hint Count the appearances, do not stop at the first; any count above 1 is a fault before anything else is asked.

pixel 217 204 rgb 74 222 128 tol 2
title A boat in the beam, kept once, is fine
why Boat 9, at (-6, -8), is well inside every plane and the GPU kept it once: green. The list is in the GPU's own order, so a check that compares it slot by slot with the reference's flags boats that are fine; a count that is never set back to 0 runs on past the last frame's slots, and every boat it kept shows up twice.
hint Count appearances, never compare positions. Each frame, set the count to 0 with vkCmdFillBuffer before the culling adds to it, with a barrier from the fill to the shader.

pixel 83 256 rgb 245 158 11 tol 2
title The boat that touches the beam's edge may go either way
why Boat 0's radius is worked out so that its sphere touches the left plane: its margin is 0 to within the rounding. The GPU sums four float terms and compares the sum with minus the radius; each operation is correctly rounded, up or down, so with the radius counted as a fifth term the sum is off by at most 10 u times the sum of the terms' sizes (u = 2^-24), and inside that band either answer is right: amber. Compared exactly, the reference keeps it; this GPU's rounding culled it, and the check calls a correct culling missing, red.
hint For each plane, work out the margin and the sum of the five terms' sizes in double; the bound is 10 u times that sum. Outside by more than the bound on any plane: Cull. Inside by more than it on every plane: Keep. Otherwise: Either.

pixel 473 192 rgb 74 222 128 tol 2
title A boat whose sphere crosses the edge is kept
why Boat 3's centre, at (34, -10), is 0.94 outside the right plane, but its sphere, radius 1, crosses it: part of it is in the picture, so the culling keeps it, and green says the GPU agrees. A test of the centre alone culls it: missing, red.
hint A boat is culled only when its centre is farther outside a plane than its radius: the plane's sum below minus the radius.

pixel 256 469 rgb 71 85 105 tol 2
title The moth at the lamp is culled by the near plane
why Boat 1 is 0.6 in front of the lamp, radius 0.3: wholly nearer than the near plane, 1 away, so it is culled, grey. Vulkan's depth starts at 0: the near plane is row 2 of the matrix alone. OpenGL's row 3 + row 2 lies elsewhere, and keeps it, green.
hint The six planes, from the rows of the camera's matrix: 3 + 0, 3 - 0, 3 + 1, 3 - 1, 2, and 3 - 2 (Lesson 85, Step 5).

pixel 294 281 rgb 71 85 105 tol 2
title The kite above the beam is culled by the top plane
why Boat 2 flies at height 30 over (6, 4): on the map it is inside the beam, but the lamp looks along the sea and the kite's sphere is 9.4 units above the top plane: culled, grey. Without the top plane the culling keeps it, green: the map cannot tell, the check can.
hint All six planes, the top and the bottom among them; a boat is culled when it is wholly outside any one.

pixel 256 51 rgb 71 85 105 tol 2
title The boat beyond the far plane is culled
why Boat 4, at (0, -32), radius 1, has its sphere 1 beyond the far plane, 64 from the lamp: culled, grey. Without the far plane it is kept, green.
hint The far plane is row 3 - row 2 of the matrix.
