# Lesson 111, App B: a toy box. 512 x 512, one frame. The scene is the 448 rows from the top; the bars are the 64 rows
# under it: command c (material c / 4, shape c % 4) a bar from x = 16 + 41c, 33 wide, standing on row 506, 2 pixels tall
# for each toy it draws. Seed 111: 190 of 256 toys kept. The expected colours are the reference app's on the course's GPU.
lesson L111b GPU sorting and batching: a toy box
render size 512 512 compute
shader Shaders/batch.comp

forbids OpAtomicIAdd
title Each kept toy finds its own slot, with no atomics
why A toy's slot in the sorted list is its rank: the kept toys that come before it, by material, then shape, then number. Each toy works it out alone and writes only its own slot, so the list is the same every frame and toys alike keep the order of their numbers. Slots taken with atomicAdd come in whatever order the invocations reach the counter: not sorted at all. atomicAdd compiles to OpAtomicIAdd.
hint rank = the kept toys k with a smaller key, or the same key and k below this toy's number; then sorted[rank] = this toy.

pixel 3 228 rgb 126 98 35 tol 8
title A toy across the left edge is kept
why Toy 0, a gilt ball of radius 0.7, has its centre 0.35 outside the left plane: half of it is in the picture, at the left edge, where this pixel is. A test of the centre alone culls it. A sphere is culled only when its centre is more than its radius outside a plane.
hint Culled when dot(plane.xyz, centre) + plane.w is less than minus the radius, not less than 0.

pixel 224 332 rgb 71 158 224 tol 8
title The glaze batch's fourth command, the spikes, is drawn
why Toy 1 is a glaze spike at the front; its face towards the sun is the glaze's brightest band, (71, 158, 224). Spikes are shape 3, the last of the glaze batch's four commands: one multi-draw of four, from the glaze's first command. A draw count of 1 draws only the balls.
hint vkCmdDrawIndexedIndirect with the commands of material m from offset m x 4 x 20, a draw count of 4 and a stride of 20.

pixel 129 392 rgb 171 90 60 tol 8
title A clay gem is drawn as clay, at its own place
why Toy 214, a clay gem near the front, is drawn by command 2 (clay, gems) from its run of the sorted list. Its slot holds its number only when the ranks are right: the culled toys not counted, ties broken by number. A wrong first instance, or a run of another key, draws another toy here, or none.
hint Command c's firstInstance is the number of kept toys whose key is smaller than c; the vertex shader takes the toy from sorted[gl_InstanceIndex].

pixel 357 400 rgb 50 111 158 tol 8
title A glaze ball is drawn as glaze, at its own place
why Toy 217, a glaze ball near the front, is drawn by command 4, the first of the glaze batch, with the glaze's pipeline bound. Commands laid out shape by shape, not material by material, draw it inside another material's batch, with another pipeline: another colour.
hint Command m x 4 + s is material m and shape s: each material's four commands next to each other, so one multi-draw takes them.

pixel 297 335 rgb 183 143 51 tol 8
title A gilt spike is drawn as gilt, at its own place
why Toy 200, a gilt spike, is drawn by command 11, the last of the last batch: its run ends the sorted list. A list with a hole or a toy twice, from ranks that are not one a toy, leaves the end of the list wrong.
hint Each kept toy's rank counts the kept toys only, and breaks ties by the toys' numbers: no two toys get the same slot.

pixel 360 464 rgb 242 189 66 tol 0
title The gilt balls' bar counts all 21
why Bar 8, the gilt balls, stands on row 506 and is 2 pixels tall a toy: 21 kept gilt balls make it 42 tall, from row 464, where this pixel is. Toy 0, across the left edge, is one of them: with the radius left out of the test it is culled and the bar is 2 pixels shorter.
hint instanceCount of command c is the number of kept toys whose key is c; the bars' vertex shader reads it from the commands.

pixel 360 463 rgb 16 20 28 tol 0
title The gilt balls' bar counts no more than 21
why One row above the bar's top is the sky: 21 gilt balls are kept of the 23 there are. A culling that keeps everything, or planes that point out, count toys the camera does not see, and the bar grows.
hint The six planes come from the rows of the camera's matrix, each normal pointing in: r3 + r0, r3 - r0, r3 + r1, r3 - r1, r2, and r3 - r2.
