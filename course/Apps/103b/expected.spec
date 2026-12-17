# Lesson 103, App B: a fan of 48 slivers on two maps of 32 x 32 cells, 8 x 8 pixels each, from row 128: the ordinary
# rasterizer's map at x 0 to 255, the conservative one's at x 256 to 511. Cell (x, y) of a map is pixels 8x to 8x + 7
# across from the map's left side, and 128 + 8y to 128 + 8y + 7 down. The fan's hub is at (16.5, 16.5), the centre of
# cell (16, 16); its rim is a square 24 cells across, a point every 2 cells.
lesson L103b Conservative rasterisation: a coverage map of slivers
render size 512 512
shader Shaders/count.frag

requires OpTerminateInvocation or OpDemoteToHelperInvocation
title Emulated, a cell the sliver does not overlap adds nothing
why count.frag writes 1, and the pipeline adds what it writes to the cell: a fragment that returns without writing still blends something in. Only discard stops the add. It compiles to OpTerminateInvocation with glslang up to 15.3, and to OpDemoteToHelperInvocation with glslang 15.4 and later for Vulkan 1.3 (the course machine's, 16.4.0): either passes.
hint When the test says no overlap: discard.

pixel 177 263 rgb 33 89 184 tol 2
title A centre on an edge two slivers share is covered once
why Cell (22, 16) of the left map: its centre lies on the level edge from the hub to (28.5, 16.5), which two slivers share. The specification: exactly one of two triangles that share an edge covers a sample on it. One count, blue; teal means both slivers covered it, the dark background neither.
hint Every sliver's corners come from one list of points: the hub, and the rim's points, each the same float wherever it is used. Nothing is grown or shrunk to close gaps: the rule has none.

pixel 183 281 rgb 33 89 184 tol 2
title A centre on a slanted shared edge is covered once
why Cell (22, 19) of the left map: its centre lies on the edge from the hub to (28.5, 22.5), slope one half, shared by two slivers. The same rule, on an edge that is neither level nor upright.
hint The same as the level edge: the corners as they are, the same floats for both slivers.

pixel 356 225 rgb 250 199 64 tol 2
title Four slivers touch this cell, and it counts four
why Cell (12, 12) of the right map: four slivers overlap its square, and every other sliver is more than 0.41 of a cell away. Its centre lies on the diagonal edge two of them share, so the ordinary rasterizer counts it once. Conservative rasterization makes a fragment for each of the four: yellow. Blue means one count, the ordinary rasterizer's.
hint The right map's draw is conservative: with the GPU's own mode, the pipeline with the conservative state chained; emulated, the same pipeline as the left map's, pushed emulated = 1, so fan.vert grows each sliver and count.frag tests it.

pixel 150 278 rgb 5 8 13 tol 2
title The slivers' edges are drawn as lines
why Pixel (150, 278) has its centre on the edge from the hub to the rim's corner (28.5, 28.5), a diagonal through the centre of every pixel it crosses: both line rules the Vulkan specification writes out (the parallelogram, and Bresenham's diamond-exit rule) cover it, and the course's GPU does. The specification lets a GPU's own line algorithm put a fragment up to one pixel away, so a GPU could miss this pixel with the edges drawn right: look at the picture before you change the code. Not the line's colour otherwise means the edges were not drawn as lines.
hint The wire pipeline: PolygonMode::Line, and fillModeNonSolid required of the device.

pixel 220 267 rgb 33 89 184 tol 2
title Inside a sliver, between its edges, the map shows through
why Pixel (220, 267) is in cell (27, 17) of the left map, 7 pixels from the nearest sliver edge: only a filled triangle reaches it. The line's colour here means the wire pipeline filled the slivers instead of drawing their edges.
hint PolygonMode::Line draws each triangle's three edges, not its inside.
