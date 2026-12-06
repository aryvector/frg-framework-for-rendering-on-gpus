# Lesson 83, App A: a field of houses. The target is 512 x 512 (the default). Plot p of the 12 x 12 field is column
# p % 12, row p / 12: the 32 x 32 pixels from (16 + 32 column, 16 + 32 row). The census: three bars 24 pixels wide from
# x = 420, 452 and 484, each standing on row 400 and 3 pixels tall for each house of its kind. Seed 83: 49 cottages, 32
# barns, 11 towers. The picture is frame 1, the second of 2: the counts must start again from 0 every frame.
lesson L83a Draw indirect and multi-draw: a field of houses
render size 512 512 compute
shader Shaders/zoning.comp
args --frames 2

requires OpAtomicIAdd
title Each house is added to its kind's count atomically
why The invocations run at the same time, and several add to the same count. atomicAdd reads the count, adds one and writes it as one step, and returns the count before: a slot no other house of that kind gets. A read and then a write lets two invocations read the same count: one house is lost, and two plots go to one slot. atomicAdd compiles to OpAtomicIAdd.
hint uint slot = atomicAdd(commands[kind].instanceCount, 1u); the count before the add is this house's place in its kind's list.

pixel 432 254 rgb 217 100 74 tol 1
title The census counts all 49 cottages
why The first bar is 3 pixels tall for each cottage in the first command's instanceCount, the number the zoning pass wrote and the cottages' draw read. The 49th cottage is rows 253 to 255. Grass here means fewer were counted: plots no invocation zoned.
hint 144 plots in groups of 64 are 3 groups: DispatchFor rounds up. The plot is gl_GlobalInvocationID.x, which runs on from group to group.

pixel 432 251 rgb 123 160 91 tol 1
title The census counts no more than 49 cottages
why Row 251 would be a 50th cottage. This is the second frame: if the counts are not set back to 0 before each frame's zoning pass they double. They also grow when invocations past the 144th plot zone plots that do not exist.
hint Each frame, before the dispatch: vkCmdFillBuffer of 4 bytes of 0 at each command's instanceCount. In the shader: return when the plot is 144 or more.

pixel 464 305 rgb 181 131 90 tol 1
title The census counts all 32 barns
why The second bar is the second command's instanceCount: the 32nd barn is rows 304 to 306. Seven of the barns stand on the last sixteen plots, the ones a dispatch rounded down never reaches.
hint The groups: DispatchFor of 144 for groups of 64, which is 3, not 144 / 64.

pixel 464 302 rgb 123 160 91 tol 1
title The census counts no more than 32 barns
why Row 302 would be a 33rd barn: counts carried over from the frame before, or barns counted on plots past the 144th.
hint The fills before the dispatch, and the bounds check in the shader.

pixel 496 368 rgb 143 168 200 tol 1
title The census counts all 11 towers
why The third bar is the third command's instanceCount: the 11th tower is rows 367 to 369. The towers stand in the middle of the field, plots 52 to 90: a dispatch of one group zones only plots 0 to 63, and finds four of them.
hint vkCmdDispatch of the groups DispatchFor gave: 3, 1, 1.

pixel 496 365 rgb 123 160 91 tol 1
title The census counts no more than 11 towers
why Row 365 would be a 12th tower. No tower stands past the 144th plot, so only counts that were not set back to 0, or plots zoned more than once, put a bar here.
hint The fills, every frame; and the plot from gl_GlobalInvocationID, not gl_LocalInvocationID.

region 16 16 400 400 mean 0.4746 0.4766
title Every house has a plot of its own
why The field holds 92 houses on 92 plots, and its mean brightness is 0.4756. Each kind's list of plots starts at its command's firstInstance: 0, 144 and 288. With every firstInstance 0 the three kinds write into one list of 49 slots; each slot keeps one plot, so at most 49 plots get a house (which ones depends on the order the invocations happened to run in). More grass shows, and the field is brighter: 0.4825 on the course's GPU.
hint Command k: firstInstance k x 144. The shader: plots[commands[kind].firstInstance + slot] = plot. The vertex shader: plots[gl_InstanceIndex].

pixel 137 21 rgb 216 210 196 tol 1
title A barn has its silo
why Plot 3 holds a barn, and this is its silo, the barn's third strip. It is there only if the barns' command names the barn's vertices: its vertexOffset is 14, the cottage's vertices before it in the pool. With a vertexOffset of 0 the barns are drawn from the cottage's vertices, and a cottage has no silo.
hint vertexOffset counts vertices, not indices: the vertices of the houses before this one in the pool.

pixel 153 160 rgb 95 120 152 tol 1
title A tower shows its west face
why Plot 52 holds a tower, and this is its west face, the last three of the tower's 14 indices, a strip of their own. It is there only if the towers' command names the tower's part of the pool: firstIndex 32, the indices of the two houses before it, indexCount 14, vertexOffset 28.
hint firstIndex counts indices, vertexOffset counts vertices: two running sums over the houses in the pool's order.

pixel 151 286 rgb 217 100 74 tol 1
title A cottage's north roof is one flat colour
why Plot 100 holds a cottage; this pixel is on its north roof, close to the ridge. The ridge's two vertices carry the south face's colour, so the north face is one colour only if each triangle takes the colour of its provoking vertex, unblended: flat. It is also covered by other triangles when the strips are not cut at the restart index.
hint flat on the colour, in the vertex shader's output and the fragment shader's input. The pipeline: SetPrimitiveRestart(true).

pixel 160 292 rgb 168 67 47 tol 1
title A cottage's south roof takes the south colour
why In a strip, triangle i takes the colour of vertex i. The south face is triangles 2 and 3 of the roof's strip, so its colour sits on vertices 2 and 3, the two on the ridge, not on the south eave's.
hint Six vertices: north eave, ridge, south eave. Vertices 0 and 1 carry the north colour, 2 and 3 the south colour; 4 and 5 provoke nothing.

pixel 153 276 rgb 123 160 91 tol 1
title A strip ends at the restart index
why This pixel of plot 100 is grass: north of the cottage's roof, between it and the plot's corner. With primitive restart off, 0xFFFF is not the end of a strip but an index like any other, far past the last vertex, and what a GPU reads there is not defined: on the course's GPU each strip ran on into the next, across this pixel.
hint The index buffer holds 0xFFFF between two strips, the restart index of 16-bit indices; the pipeline draws triangle strips with SetPrimitiveRestart(true).

pixel 36 378 rgb 74 74 74 tol 1
title The last row of plots is zoned
why Plot 132, the first of the last row, holds a cottage: this is its chimney. Plots 128 to 143 belong to the third group of 64; with 144 / 64 = 2 groups they are never zoned.
hint DispatchFor rounds the groups up: 3.

pixel 25 416 rgb 123 160 91 tol 1
title Nothing is built past the last plot
why Three groups of 64 are 192 invocations, 48 more than there are plots. Invocation 144 would zone a plot in a thirteenth row, and KindOf gives it a barn: its roof would be here, below the field.
hint The shader's first lines: uint plot = gl_GlobalInvocationID.x; if (plot >= kPlots) return;
