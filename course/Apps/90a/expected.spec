# Lesson 90, App A: a bunny of spheres in meshlets. The target is 512 x 512 (the default). The bunny is eleven spheres,
# 198 meshlets, numbered sphere by sphere; the map in the top left corner has one cell a meshlet, 5 x 5 pixels every 6
# from (12, 12): meshlet m is in column m % 32 of row m / 32, and a row is one task workgroup. The expected colours are
# the reference app's on the course's GPU.
lesson L90a Mesh and task shaders: a bunny of spheres in meshlets
render size 512 512
shader Shaders/bunny.task
methods task

requires OpEmitMeshTasksEXT
title The task shader launches the mesh workgroups
why With a task stage, the draw launches task workgroups, and each of them launches its own mesh workgroups with EmitMeshTasksEXT, which compiles to OpEmitMeshTasksEXT. A task shader that never calls it launches no mesh workgroup.
hint Every invocation calls EmitMeshTasksEXT once, at the end, with the count of meshlets kept, 1 and 1.

requires OpAtomicIAdd
title Each meshlet kept takes a slot of its own
why 32 invocations run at once and several keep their meshlet. atomicAdd on the shared count, which compiles to OpAtomicIAdd, hands each of them a different slot of the payload and leaves the count at the number kept (Lesson 85, Step 3). A plain addition can give two invocations the same slot.
hint The slot is what atomicAdd on the count returns: the count as it was before this invocation added 1.

requires OpControlBarrier
title The workgroup waits before the count is read
why Every invocation reads the count at the launch, so all 32 must have counted first: barrier(), which compiles to OpControlBarrier. Without it, on the course's GPU, each workgroup launched what its first 8 invocations had kept (Lesson 90, Step 5). This check sees that a barrier is there, not that both are.
hint One barrier after the count is set to 0, and one after the meshlets are tested, before the launch.

pixel 393 206 rgb 140 63 34 tol 3
title A triangle has the colour of its own facet
why This pixel is in the second triangle of a square of meshlet 42, on the head. Its colour is the meshlet's tint in the light its facet gets: rgb(140, 63, 34). A colour handed over as a flat output of the vertices is the provoking vertex's (Lesson 22, Step 4), and a meshlet's vertices are shared: this triangle's first vertex is also the first vertex of the triangle to its right, whose colour it would then show. A triangle whose vertices are in the wrong order is culled as a back face, and what shows here is the inside of the head's far side.
hint The colour is a perprimitiveEXT output, written once a triangle, beside its three vertex numbers. The triangles: (a, b, d) and (d, b, c), with a top left, b below a, c below d.

pixel 407 207 rgb 109 49 26 tol 3
title The triangle beside it has its own, darker
why The next square to the right in the same meshlet turns further from the light: rgb(109, 49, 26). With one colour a meshlet, both pixels are the same; with the facet's normal taken from the wrong pair of edges, the light is wrong on both.
hint The normal is the cross product of the edges from the triangle's first point to its second and to its third, in the world, made of length 1. The colour is the tint times 0.25, plus 0.75 of the normal's dot product with kLight where that is above 0.

pixel 493 225 rgb 229 76 76 tol 3
title A meshlet that reaches across the edge of the view is kept
why Meshlet 0, on the body, has its middle past the right edge of the picture and part of itself inside. The test is the bounding sphere against each side of the view, not its centre alone (Lesson 85, Step 2): with the centre alone this meshlet is culled, and a hole opens at the edge of the picture.
hint A sphere is outside a side only when its centre is further out than its radius.

pixel 62 20 rgb 255 219 89 tol 2
title Each task workgroup tests its own 32 meshlets
why This is the cell of meshlet 40, of the head: the second task workgroup's ninth meshlet. That workgroup keeps all 32 of its meshlets, and a full launch is rgb(255, 219, 89). A task shader that takes its invocation's number alone as the meshlet tests meshlets 0 to 31 in every workgroup, and no cell below the first row is lit.
hint The meshlet is the workgroup's number times 32, plus the invocation's number in its workgroup. The workgroup's number is its place in the launch, on both axes.

pixel 26 38 rgb 166 156 108 tol 2
title A task workgroup launches only the meshlets it keeps
why This is the cell of meshlet 130, of the far ear. Its task workgroup, the fifth, keeps 16 of its 32 meshlets and culls the tail's, so it launches 16 mesh workgroups, and a launch of 16 is rgb(166, 156, 108). A launch of all 32, with the culled ones' slots never written or their meshes left empty in the mesh shader, shows here as the colour of a full launch.
hint The launch is the count of meshlets kept, not 32. The cell's colour mixes the README's two colours by the launch's size, gl_NumWorkGroups.x, over 32.

pixel 146 38 rgb 14 17 24 tol 2
title A meshlet outside the view is culled
why This is the cell of meshlet 150, of the tail, which is past the right edge of the picture. No mesh workgroup is launched for it, so nothing draws its cell, and the background shows: rgb(14, 17, 24). If it is lit, the task shader kept a meshlet nobody can see.
hint A meshlet takes a slot only if its sphere reaches into the view.

region 48 48 204 53 spread 0 0.01
title Nothing is drawn past the last meshlet
why Seven task workgroups of 32 are 224 invocations for 198 meshlets. Numbers 198 to 223 are no meshlets, and this strip of the map is their 26 cells: every pixel of it is the background, so its pixels do not scatter at all. An invocation whose number is past the last must keep nothing: Lesson 89, Step 9 warns of it, a launch can hold more than there is work. Without that test the course's GPU drew a meshlet for number 207, out of a sphere the scene does not have.
hint The meshlet's number is tested against the count of meshlets before anything is read for it.
