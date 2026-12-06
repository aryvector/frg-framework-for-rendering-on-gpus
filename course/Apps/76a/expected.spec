# Lesson 76, App A: a map streamed tile by tile. The target is 512 x 512 (the default) and shows the whole map, 2048 x
# 2048 texels: pixel (x, y) shows the texels around (4x + 2, 4y + 2), and tile (tx, ty), 128 x 128 texels, is the 32 x
# 32 pixels from (32 tx, 32 ty). The picture is frame 87, the last of 88. The expected colours are the reference app's
# on the course's GPU.
lesson L76a Residency and streaming: a map streamed tile by tile
render size 512 512
shader Shaders/map.frag
args --frames 88

requires OpImageSparseTexelsResident
title The shader asks whether its texels have memory
why Whether a texel has memory is in the code a sparse read returns, and sparseTexelsResidentARB reads it; that call compiles to OpImageSparseTexelsResident. The colour cannot say: what a read of memory that is not there returns is not defined (Lesson 76, Step 2: 0 on this GPU).
hint The extension GL_ARB_sparse_texture2; int code = sparseTextureLodARB(map, uv, 0.0, texel); then sparseTexelsResidentARB(code).

requires OpImageSparseSampleExplicitLod
title The map is read with its residency code
why sparseTextureLodARB reads the map at the level given and returns the code with the texel; it compiles to OpImageSparseSampleExplicitLod. A plain textureLod returns the texel alone, and the shader cannot tell a missing tile from a dark one.
hint sparseTextureLodARB(map, uv, 0.0, texel): the map has one level, level 0; the texel comes back through the last argument.

pixel 48 48 rgb 23 28 42 tol 1
title A tile that never had memory is drawn as the chart
why Tile (1, 1) is far from the camera's track: no frame ever wanted it, so it never had memory. Its texels read as 0 on this GPU, black; the chart's colour, (0.090, 0.110, 0.165), stored as 23, 28, 42, comes only from the shader's choice when the code says the texel has no memory.
hint If sparseTexelsResidentARB(code) is false, draw the chart, (0.090, 0.110, 0.165); the texel only when it is true.

pixel 48 240 rgb 107 76 23 tol 1
title A wanted tile still waiting for its upload is drawn as waiting
why At frame 87 the camera wants 14 tiles, and four of them have no memory: the frame loads the two nearest, (1, 8) and (1, 9), and the two others, (1, 7) and (2, 10), both wanted for the first time, wait for frame 88 (Lesson 76, renders/trace.out). Its pixels are the waiting colour, (0.420, 0.300, 0.090). Loading every wanted tile at once leaves nothing waiting.
hint At most --uploads (2) tiles load in a frame, the nearest first. In the shader: no memory, and the pixel's tile touches the camera's circle, is the waiting colour.

pixel 400 176 rgb 23 28 42 tol 1
title The tile used longest ago has been evicted
why Tile (12, 5) was wanted from frame 57 to 64 and never again (Lesson 76, renders/trace.out). By frame 87 it is among the least recently used, and loads that needed its page evicted it: unbound, it has no memory, and the shader draws the chart. An eviction that frees the page and leaves the tile bound shows here the texels of whichever tile took the page next.
hint Each tile ChooseEvictions lists: out of the resident list, its page back to the free ones, and a bind of that tile to no memory, MakeTileBind with VK_NULL_HANDLE, in the same batch as the new binds.

pixel 306 205 rgb 33 93 148 tol 3
title The tiles the camera used last are kept
why Tile (9, 6) was loaded at frame 52, and the camera's circle touched it again from frame 74 to 78 (Lesson 76, renders/trace.out). Used then, it is among the most recently used, and the evictions take older tiles: it is still resident at frame 87, water, 33, 93, 148. Nothing loads at all if the budget is not given in bytes.
hint Each frame, before the loads, every resident tile the camera wants gets this frame as its lastUsedFrame. ChooseEvictions takes the budget and the load in bytes: budget x pageBytes, and pageBytes.

pixel 344 307 rgb 30 84 138 tol 3
title Each tile's texels come from its own part of the staging buffer
why Tile (10, 9) was the second of the two tiles loaded at frame 74, after (9, 8) (Lesson 76, renders/trace.out). Its texels start one tile, 64 KiB, into that frame's staging buffer; a copy region whose bufferOffset is 0 copies (9, 8)'s texels into it, and this pixel is sand, not water.
hint Tile i of the frame's loads: bufferOffset = i x 128 x 128 x 4 bytes, the texels of the tiles before it.

pixel 234 265 rgb 221 221 226 tol 3
title Each tile lands at its own place on the map
why Tile (7, 8), the only tile loaded at frame 77 (Lesson 76, renders/trace.out), goes to texel (7 x 128, 8 x 128) of the map. With x and y swapped it goes to tile (8, 7)'s place, and tile (7, 8) is left with whatever its page held: black on this run, where the snow should be.
hint imageOffset = (tile x x tile width, tile y x tile height, 0) in texels; imageExtent one whole tile, 128 x 128 x 1.
