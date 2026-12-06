# Lesson 112, App B: a telescope audited. The sky is the top 512 x 384; the panel below it holds two audits, the sky's
# draws at x 0 to 191 and the planted pass's at x 192 to 383, each three rows (vertices, triangles, vertex shader
# invocations) from y 400, 436 and 472, a lamp at x + 8 and two bars from x + 36. RunApps runs 2 frames; frame 1 is
# captured, and shows the statistics of frame 0.
lesson L112b Verifying GPU-driven results: a telescope audited
render size 512 512 compute
shader Shaders/generate.comp
args --frames 2

requires OpControlBarrier
title The three phases are kept apart
why Every star adds to its mesh's count before one invocation sums the counts into ranges, and every range is known before any star takes a slot in it: a barrier() between each two phases, which compiles to OpControlBarrier (Lesson 93, Step 1).
hint barrier() after the counts are set to 0, after the count, and after the prefix sum.

requires OpAtomicIAdd
title Each star counts and takes its slot with an atomic add
why Many invocations add to one mesh's count at once, and many take slots in one range at once: atomicAdd on shared memory gives each its own, and compiles to OpAtomicIAdd.
hint atomicAdd(counts[mesh], 1u) to count; atomicAdd(cursor[mesh], 1u) for the slot, the range's next.

pixel 18 412 rgb 74 222 128 tol 1
title The sky's draws read as many vertices as the CPU says
why The query around the sky's one indirect call counted the vertices input assembly read, and the CPU's own count is each command's vertices times its instances, from Lesson 93's reference: 2820. Equal, the lamp is green. Counted without the instances, or with the query ended before the draw, they differ, red.
hint Expected vertices: the sum over the reference's commands of vertexCount x instanceCount. Begin query 0 before the vkCmdDrawIndirect, end it after.

pixel 18 448 rgb 74 222 128 tol 1
title The sky's draws make as many triangles as the CPU says
why A triangle list makes a triangle of every three vertices: 940 for 2820. Equal, green; expected as many triangles as vertices, red.
hint Expected triangles: the expected vertices over 3. Find each value among the query's with StatisticIndex (Lesson 81, Step 7).

pixel 18 484 rgb 74 222 128 tol 1
title The sky's vertex shader ran at least once a vertex
why Vulkan says a vertex shader "must be executed at least once for each vertex specified by a drawing command", and lets a GPU run it more often: so the audit asks for at least the 2820, not exactly. This GPU ran it 2820 times.
hint The vertex shader's lamp is green when the count is at least the expected vertices.

pixel 210 412 rgb 239 68 68 tol 1
title The planted fault shows in the vertices
why The planted pass is the same generator with one number wrong: mesh 0's commands are one triangle too long, 27 vertices where the four-pointed star has 24. Its query counts 54 vertices more than the CPU says, red. An audit that never plants a fault is green here, and has shown nothing.
hint Audit the planted pass against the same expected numbers as the sky's: it should have drawn the same.

pixel 210 448 rgb 239 68 68 tol 1
title The planted fault shows in the triangles
why 18 more triangles than the 940 expected: one for each four-pointed star in view. Red.
hint The same expected triangles for both audits.

pixel 210 484 rgb 74 222 128 tol 1
title A bound from below says nothing of too much work
why The planted pass ran the vertex shader 2874 times, more than the 2820 vertices due: "at least" holds, and the lamp is green. A lower bound catches work left out, never work added; the vertices and the triangles caught it. Judged exactly, this lamp turns red, and on another GPU, which may run the shader more often, so would the sky's.
hint Exactly for vertices and triangles, at least for the vertex shader: the spec's words, no tighter.

pixel 184 412 rgb 56 189 248 tol 1
title The sky's vertices bar reaches its end
why The bright bar is the measured count over the expected one, 150 pixels for equal: it reaches the end of the dim bar under it. From a query with nothing in it, ended before its draw, it is missing.
hint The bar's length is 150 x measured / expected, rounded, from x = 36.

pixel 187 412 rgb 15 23 42 tol 1
title The sky's vertices bar stops at its end
why Past the dim bar is the panel. A count of both passes in one query, or of every star kept, runs the bright bar on past it.
hint One query a pass: begun just before its vkCmdDrawIndirect, ended just after; reset before either is begun.

pixel 240 176 rgb 147 197 253 tol 1
title The four-pointed star in the middle is drawn
why The star at (240, 176) is mesh 0's, pale blue, kept by the view. Mesh 0's range starts at slot 0. Without the prefix sum every range starts there too, and the ranges' slots are written over by one another: measured, this pixel came out white, another mesh's colour. With each star placed at its own number, nothing is drawn here.
hint Mesh m's firstInstance is the sum of the counts of the meshes before it, and each kept star takes the next slot of its own mesh's range.

pixel 272 176 rgb 253 230 138 tol 1
title The five-pointed star in the middle is drawn
why The star at (272, 176) is mesh 1's, gold. Its range starts after mesh 0's: without the prefix sum every range starts at 0, and mesh 1's command draws mesh 0's stars.
hint run starts at 0 and grows by each mesh's count, in mesh order.

pixel 240 208 rgb 252 165 165 tol 1
title The six-pointed star in the middle is drawn
why The star at (240, 208) is mesh 2's, rose, its range after those of meshes 0 and 1.
hint The same prefix sum: each range starts where the one before it ends.

pixel 272 208 rgb 248 250 252 tol 1
title The eight-pointed star in the middle is drawn
why The star at (272, 208) is mesh 3's, white: the last range, which ends at the list's end.
hint The last mesh's range ends at the list's size, the sum of all four counts.

pixel 16 16 rgb 7 11 26 tol 1
title The star outside the view is not drawn
why The star at (16, 16) is 298 pixels from the view's centre, its circle far outside the view's 150: the generator does not keep it, and the sky is night there.
hint Keep a star when the distance between the centres is at most the view's radius plus the star's.
