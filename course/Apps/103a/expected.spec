# Lesson 103, App A: three thin wires on a grid of 64 x 64 cells, 8 x 8 pixels each on the 512 x 512 target; cell
# (x, y) is pixels 8x to 8x + 7 across, 8y to 8y + 7 down. Each check reads a pixel of one cell at least 3.5 pixels from
# every wire, so the wires drawn over the cells never reach it, and the cells chosen are ones every rule allowed agrees
# on: each triangle overlaps the cell's square shrunk by 0.1 of a cell, or stays more than 0.1 of a cell away from it.
lesson L103a Conservative rasterisation: a thin-wire voxeliser
render size 512 512
shader Shaders/cells.frag
args --frames 2

requires OpAtomicIAdd
title Each touch is counted with an atomic add
why Many fragments add to one cell: every triangle of a wire that touches it, and the triangles of every other wire that crosses it. A plain read, add and write loses an add whenever two of them meet; imageAtomicAdd does all three as one step, and compiles to OpAtomicIAdd.
hint imageAtomicAdd(cells, the cell, 1u shifted left by 8 times the wire): one byte of the cell's count a wire.

pixel 487 119 rgb 129 43 53 tol 2
title A cell the wire crosses away from its centre is counted
why Cell (60, 14): the red wire passes through it without covering its centre, so the ordinary rasterizer makes no fragment there; one of the red wire's triangles overlaps it, so conservative rasterization does, and the cell is red at one count. Dark means no fragment reached it; a brighter red, that a triangle which does not touch it was counted too.
hint With the GPU's own mode: the conservative state, OVERESTIMATE, chained to the rasterization state. Emulated: cells.vert draws a triangle twice the size of the triangle's box, grown by a cell on every side, so that every cell the triangle touches gets a fragment for cells.frag to test.

pixel 396 76 rgb 14 16 23 tol 2
title A cell inside a triangle's box that no wire touches stays empty
why Cell (49, 9) is inside the box of one of the blue wire's slanted triangles, yet 2.11 cells from it. The box alone says they may overlap; an edge's axis separates them. Lit means the test stopped at the box.
hint After the box, each of the triangle's three edges: its inward normal, and the square's corner furthest along it. If even that corner is on the outside, the square is.

pixel 233 177 rgb 47 157 81 tol 2
title The green wire, wound the other way round, is counted too
why The green wire's strip starts on its right-hand side, so its triangles go round the other way from the red and blue wires'. Cell (29, 22) is two of its triangles' only: green at a count of 2. Dark means the test took one winding for granted.
hint Inward depends on which way round the corners go: the sign of the cross product of b - a and c - a. Multiply each edge's normal by it.

pixel 257 183 rgb 205 193 122 tol 2
title Where two wires share a cell, it holds both counts
why Cell (32, 22): two of the red wire's triangles and two of the green wire's touch it, so both bytes of its count are 2, and the colours add to this yellow. One colour alone means one wire's adds overwrote or landed in the other's byte.
hint Each wire adds 1 shifted into its own byte: bits 0 to 7 the red wire's, 8 to 15 the green's, 16 to 23 the blue's.

pixel 47 479 rgb 44 71 144 tol 2
title The cells are counted again from 0 each frame
why The run draws 2 frames. Cell (5, 59) is touched by one of the blue wire's triangles: a count of 1, this darker blue. Brighter means the second frame's adds landed on the first frame's counts.
hint Clear the cells to 0 at the start of every frame, before the cells pass: vkCmdClearColorImage in TRANSFER_DST_OPTIMAL, then the image to GENERAL.

pixel 113 169 rgb 171 53 64 tol 2
title Every triangle of the strip is counted
why Cell (14, 21) is touched by two of the red wire's triangles that a list would not make: a strip of n points makes n - 2 triangles, each sharing two points with the one before. Dark means the strip was read three points at a time.
hint PrimitiveCount and PrimitiveVertices with VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP (Lesson 22): triangle t of a strip is points t, t + 1 and t + 2, the last two swapped when t is odd.

pixel 101 205 rgb 217 160 152 tol 3
title The wire itself is drawn whole, as a strip
why Pixel (101, 205) is inside the red wire's ninth triangle, which a list of its points would never make: the wire's own colour, half see-through, over the red cell under it. The cell's colour alone means the wire was drawn with gaps.
hint The wires' pipeline takes VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, and each wire is one draw of all its points, from its first.
