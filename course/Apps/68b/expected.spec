# Lesson 68, App B: a painter's pipeline. The target is 512 x 512 (the default): a position (x, y) of the README's
# table is pixel (512 x, 512 y). 48 sections a stroke. The expected colours are the reference app's on the course's GPU.
lesson L68b Barriers, stages, access masks: a painter's pipeline
render size 512 512 compute

pixel 5 5 rgb 242 232 213 tol 1
title The canvas is cleared
why No stroke reaches pixel (5, 5): it is the canvas, F2E8D5, which only the rendering's load can give it, VK_ATTACHMENT_LOAD_OP_CLEAR with that clear colour. The target starts every frame in UNDEFINED; loaded instead of cleared, it is whatever was there (black on this GPU).
hint The colour attachment's loadOp CLEAR, its clearValue Colour::FromHex(0xF2E8D5).

pixel 264 173 rgb 36 65 139 tol 3
title The first stroke is drawn from the buffer
why Pixel (264, 173) is the middle of stroke 0, the blue one, which no other stroke crosses there: its colour reaches the pixel only through the vertices the compute shader wrote, read by the vertex input at the stride and offsets of Vertex. A vertex read at the wrong stride or offset, or triangles that face away and are culled, leave it another colour or the canvas.
hint Vertex binding 0, stride 32; attributes at 0, 8 and 16; vertex 2i on the stroke's left, 2i + 1 on its right.

pixel 242 296 rgb 157 30 46 tol 3
title The second stroke is drawn too
why Pixel (242, 296) is the middle of stroke 1, the red one, alone there. Each stroke is its own draw, from vertex 2 x 48 x 1 of the bound buffer: a draw from the wrong first vertex, or a strip started one vertex late, whose triangles all face away, leaves it the canvas.
hint vkCmdDraw(cb, 2 x sections, 1, 2 x sections x stroke, 0).

pixel 137 284 rgb 188 133 37 tol 3
title The ribbon has no gaps
why Pixel (137, 284) is in stroke 2, the ochre one, in triangle 47 of its strip: vertices 47, 48 and 49. Drawn as a triangle list, the same vertices make triangles of 45 to 47 and 48 to 50, every other one facing away; no triangle covers this pixel, and it is the canvas.
hint SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP).

pixel 406 412 rgb 31 29 27 tol 3
title The last stroke is the thinnest
why Pixel (406, 412) is the middle of stroke 4, the near-black one, half width 0.025: about 26 pixels across at its middle. Its paint, 23211F, comes from the colour attribute at offset 16 of each vertex.
hint Attribute 2: VK_FORMAT_R32G32B32A32_SFLOAT at offsetof(Vertex, colour).

pixel 94 152 rgb 195 138 39 tol 3
title A later stroke covers an earlier one
why Pixel (94, 152) is where stroke 2, ochre, crosses stroke 0, blue. Within one rendering, draws are drawn in the order recorded: stroke 2 is drawn after stroke 0, so the ochre is on top. Drawn the other way round, the pixel is blue.
hint Draw the strokes in the order 0 to 4 (and 4 to 0 only with --reverse).

pixel 242 416 rgb 43 130 103 tol 3
title The green stroke is over the ochre one
why Pixel (242, 416) is where stroke 3, green, crosses stroke 2, ochre, near their lower ends: stroke 3 is drawn later, so the green is on top.
hint The same order as above: each stroke over the ones before it.
