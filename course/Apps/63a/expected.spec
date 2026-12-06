# Lesson 63, App A: a ballot mosaic. 512 x 512, tiles of 16 x 16 pixels (one workgroup each), 4 frames: the capture is
# frame 3, where the three circles have turned 3 x 20 = 60 degrees: red at (325, 216), green at (256, 336), blue at
# (187, 216), each of radius 150. A tile (tx, ty) is checked at its middle pixel, (16 tx + 8, 16 ty + 8).
lesson L63a Ballot, shuffle, clustered: a ballot mosaic
render size 512 512 compute
shader Shaders/mosaic.comp
args --frames 4

requires OpGroupNonUniformBallot
title The hits are counted with a ballot
why A ballot gives every invocation of a subgroup one mask with a bit for each invocation whose point is in the circle: the subgroup's answer in one operation, with no memory. subgroupBallot compiles to OpGroupNonUniformBallot.
hint subgroupBallot(the invocation's hit), once for each circle, taken by every invocation, before any if.

requires OpGroupNonUniformBallotBitCount
title The ballot's bits are counted
why The subgroup's count of hits is the number of bits set in the mask: subgroupBallotBitCount, which compiles to OpGroupNonUniformBallotBitCount (so do its inclusive and exclusive forms, which count only some of the bits).
hint subgroupBallotBitCount(the mask) is the whole subgroup's count, the same in every invocation of it.

requires OpControlBarrier
title The subgroups' counts are shared with a barrier
why A tile is 64 invocations; on this GPU that is 8 subgroups, and no subgroup operation reaches past its own subgroup. Each subgroup's count goes into shared memory, and every invocation must wait at barrier() until all are written before it adds them up (Lesson 57).
hint One invocation of each subgroup (subgroupElect) writes its counts at the subgroup's index; then barrier(), outside any if; then each invocation adds the entries of all gl_NumSubgroups subgroups.

pixel 264 248 rgb 255 255 255 tol 0
title A tile inside all three circles is white
why Tile (16, 15) lies inside all three circles: all 64 of its points hit each, so each channel is 64 / 64, 255. One subgroup alone counts at most its own 8 (32 of 255 here): only the sum over every subgroup of the tile, through shared memory, reaches 64.
hint Add the counts of every subgroup of the tile, gl_NumSubgroups of them, from the shared array, after the barrier.

pixel 472 200 rgb 159 0 0 tol 1
title Each frame pushes its own circles: the red one has turned
why The capture is frame 3, where the circles have turned 60 degrees: the red circle's centre is (325, 216), and tile (29, 12) at its right edge has 40 of 64 points inside it (159 of 255). Circles worked out once, or pushed for another frame, leave this tile black.
hint In ExecuteIteration, work out the three circles for frame.Index() (spin x the index, plus 120 degrees for each circle) and vkCmdPushConstants them into this frame's command buffer.

pixel 200 472 rgb 0 179 0 tol 1
title The second circle reaches the shader whole
why Tile (12, 29) is on the green circle's lower edge, centre (256, 336) in frame 3: 45 of its 64 points are inside (179 of 255). The green circle is the second of the push block, 16 bytes in. This check fails when the circles pushed are not this frame's (measured: frame 0's circles in every frame). A C++ circle of 12 bytes, without its padding, stops earlier, at stage 4: the push range is then 36 bytes, and the shader reads 44.
hint In ExecuteIteration, push CirclesFor(frame.Index()): this frame's circles. Each circle is 16 bytes in C++ as in the shader (a padding float after the radius), 48 bytes for the three.

pixel 40 200 rgb 0 0 159 tol 1
title The third circle reaches the shader whole
why Tile (2, 12) is on the blue circle's left edge, centre (187, 216) in frame 3: 40 of its 64 points are inside (159 of 255). The third circle starts 32 bytes into the push constants; like the second, it is wrong here when the circles pushed are not this frame's.
hint The same as the second circle: this frame's circles, every circle 16 bytes, the push range 48 bytes from offset 0.

pixel 248 88 rgb 135 0 247 tol 1
title Two circles counted in one tile
why Tile (15, 5) is on the upper edges of the red and the blue circle: 34 of its points are in the red, 62 in the blue. Three ballots, one for each circle, each counted on its own.
hint One ballot and one bit count for each circle; the three counts go into the shared entry together.

pixel 392 72 rgb 4 0 0 tol 1
title One hit in a tile is counted
why Tile (24, 4) has exactly one point inside the red circle: one bit, in one subgroup's mask, 1 of 64 (4 of 255). It is counted only if that subgroup's count reaches every invocation of the tile.
hint Every invocation stores the tile's sum, not its own subgroup's count.
