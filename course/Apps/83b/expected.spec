# Lesson 83, App B: a city skyline. The target is 512 x 512 (the default), seed 83: 64 buildings and the ground, 65
# commands in one call, nearest first. Entry b of the table is building b; command k is the k-th drawn. The expected
# colours are the reference app's on the course's GPU; the lit ones allow a little for another GPU's arithmetic.
lesson L83b Draw indirect and multi-draw: a city skyline
render size 512 512

pixel 20 20 rgb 30 42 68 tol 1
title The sky is above the city
why glm's projection has y up, and Vulkan's clip space has y down. The viewport turned over (a negative height, Lesson 24) puts the top of the scene at the top of the picture; the target's own viewport draws the city upside down, and this corner is ground.
hint Rasterizer::FlippedViewport of the target's width and height, set with vkCmdSetViewport.

pixel 256 480 rgb 29 31 28 tol 2
title The ground lies in front of the city
why The ground is command 0 of the call and entry 0 of the table: one flat square 600 wide, lit from above. It is drawn only where its depth passes the test against a buffer cleared to 1, the far plane: cleared to 0, nothing is nearer than nothing, and the picture is all sky.
hint The depth attachment's clear value: depth 1.0. The compare operation: VK_COMPARE_OP_LESS.

pixel 470 310 rgb 146 142 135 tol 3
title The one call draws the far buildings too
why This wall is building 48, command 33 of the call (the ground is command 0): 660 bytes into the buffer. One call draws them all only if its drawCount is 65 and its stride 20, and the wall is here, in this colour, only if the command's firstInstance is 48: gl_InstanceIndex then finds the building's place, size and colour in the table.
hint vkCmdDrawIndexedIndirect(cb, the commands' buffer, 0, 65, 20). Each building's command: firstInstance its entry in the table; the vertex shader reads buildings[gl_InstanceIndex].

pixel 277 70 rgb 76 88 104 tol 3
title The tallest spire has its point
why Building 37 is 61 units tall, a spire. Its mesh is the last in the pool: a tower of 36 indices and then the four triangles of the point, 48 indices from index 114, counted from vertex 76. A command that gives it another mesh's indexCount or firstIndex draws the tower without its point, or another shape.
hint Two running sums over the meshes in the pool's order: firstIndex, the indices of the meshes before; vertexOffset, their vertices. indexCount is the mesh's own.

pixel 211 159 rgb 107 110 117 tol 3
title A tower hides the spire behind it
why This pixel is the wall of building 36, command 25. The point of building 28's spire, command 34, lies behind it on the same pixel, and is drawn later. The depth test keeps the nearer of the two whatever the order; without it, or with the depth range the wrong way round, the later or the farther one wins.
hint The pipeline: SetDepthFormat, SetDepthTest(true, VK_COMPARE_OP_LESS), SetDepthWrite(true). The rendering: a depth attachment. The viewport's depths: 0 to 1.

pixel 363 207 rgb 91 96 104 tol 8
title A building's edge against the sky is smoothed
why The right edge of building 38's tower crosses this pixel: two of its four samples are wall, two are sky, and the resolve writes their average. With one sample a pixel it is all sky or all wall.
hint Rasterizer::ChooseSampleCount, wanting 4; a colour image and a depth image of 4 samples; MakeResolvingColorAttachment onto the target; the pipeline's SetSampleCount.
