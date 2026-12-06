# Lesson 64, App A: falling sparks. 512 x 512, 120 frames: the capture is frame 119. Seed 64: after frame 119 the list
# holds 2577 sparks. The strip at the bottom is the list's 4096 slots, one pixel each, rows 504 to 511, 512 a row:
# slot t at (t % 512, 504 + t / 512). The spark checked is the one at (320, 288), 28 frames old of 111.
lesson L64a Wave-level algorithms: falling sparks
render size 512 512 compute
shader Shaders/sparks.comp
args --frames 120

requires OpGroupNonUniformBallot
title The survivors are counted with a ballot
why Each invocation of a subgroup says whether its spark is kept; subgroupBallot gives every one of them the same mask, a bit for each kept spark: the subgroup's answer in one operation, with no memory and no atomic. It compiles to OpGroupNonUniformBallot.
hint subgroupBallot(keep), taken by every invocation, kept or not, before any if.

requires OpGroupNonUniformBallotBitCount
title Each survivor's place in its subgroup is a count of the ballot's bits
why A kept spark's place among its subgroup's kept sparks is the number of kept invocations before it: subgroupBallotExclusiveBitCount of the mask; the subgroup's total is subgroupBallotBitCount. Both compile to OpGroupNonUniformBallotBitCount, and both count every bit of the mask, however wide the subgroup.
hint slot = subgroupBallotExclusiveBitCount(mask); total = subgroupBallotBitCount(mask).

requires OpAtomicIAdd
title Each subgroup takes its places with one atomic add
why Subgroups run in no order Vulkan promises, so no subgroup knows how many sparks the others keep. One atomicAdd on the written list's count, by one invocation of the subgroup, adds the subgroup's total and returns where its run of places starts: a place no other subgroup was given. It compiles to OpAtomicIAdd.
hint if (subgroupElect()) base = atomicAdd(written.count, total); then every invocation takes the elected one's base with subgroupBroadcastFirst.

pixel 0 504 rgb 255 255 255 tol 0
title The list starts at slot 0
why The strip's first pixel is slot 0 of the list the frame wrote: white when a spark is there and below the count. The first subgroup to reach the atomic gets base 0, and its first kept spark has 0 kept before it: slot 0. Counting the spark's own bit as well (the inclusive count) leaves slot 0 empty, here the sky.
hint The place in the subgroup is the exclusive count: the kept invocations before this one, not counting itself.

pixel 16 509 rgb 255 255 255 tol 0
title No gaps: the last slot below the count holds a spark
why After frame 119, 2577 sparks live, so slots 0 to 2576 must all hold one; slot 2576 is pixel (16, 509). A subgroup whose invocations do not all use the elected invocation's base writes over the start of the list and leaves its own run empty; places counted wrong lose sparks, and the list ends early.
hint The atomic's result reaches only the invocation that made it: subgroupBroadcastFirst(base) gives it to the whole subgroup. One atomic add a subgroup, by the elected invocation, of the subgroup's total.

pixel 17 509 rgb 11 14 26 tol 0
title Nothing past the count: 2577 sparks live
why Slot 2577 is pixel (17, 509): empty, the sky's colour. Every old spark is moved and kept only while its age is below its life and it is above the floor, and the 32 new sparks of each frame are added: after 120 frames that leaves 2577, exactly. A spark written past the count shows red here; a list that keeps the dead, or a count that is not emptied each frame, puts the end further on.
hint Keep an old spark while age < life and its y is above the floor, after moving it; add the frame's 32 new ones, numbered frame x 32 + k.

pixel 320 288 rgb 255 174 86 tol 1
title The sparks drawn are the ones this frame wrote
why A spark 28 frames old of its 111 is at (320, 288) in frame 119, with no other spark within 6 pixels; the frame before, it was at (318, 291), and its disc did not reach this pixel. Its colour is the third of the eight, (250, 160, 60), added onto the sky. Drawn from the list the frame read, not the one it wrote, the picture is a frame late and this pixel is the sky.
hint The frame reads list SlotFor(frame) and writes list SlotFor(frame + 1); the draw reads the written one, binding 1 of the frame's set.

pixel 322 288 rgb 255 174 86 tol 1
title A spark is a disc 5 pixels across
why Two pixels right of the spark's middle is still inside a point of size 5: the vertex shader writes gl_PointSize = 5. A point of size 1 covers only its middle pixel.
hint gl_PointSize = 5.0 for a spark, 1.0 for a pixel of the strip; the device needs the largePoints feature for a size other than 1.

pixel 322 290 rgb 11 14 26 tol 1
title A spark is round: the corners of its square are left out
why A point is drawn as a square; (322, 290) is a corner of the spark's 5 x 5, where gl_PointCoord is (0.9, 0.9), 0.57 from the middle (0.5, 0.5): more than 0.5, so the fragment shader discards it and the sky shows.
hint In the fragment shader: discard when length(gl_PointCoord - 0.5) > 0.5, for a spark only.
