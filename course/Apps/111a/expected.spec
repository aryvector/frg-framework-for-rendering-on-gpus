# Lesson 111, App A: embers. 512 x 512, 60 frames: the capture is frame 59. The scene is the 480 rows from the top; the
# strip is rows 488 to 503: slot k of the sorted list at x = 2k and 2k + 1, grey by its key's high byte. Seed 111.
# The embers are drawn premultiplied, alpha 0.55 inside three quarters of their radius, over the sky 0B0E1A. The
# expected colours are the reference app's on the course's GPU; each is worked out by hand in its check's why.
lesson L111a GPU sorting and batching: embers
render size 512 512 compute
shader Shaders/sort.comp
args --frames 60

requires OpGroupNonUniformBallot
title Each pass counts its zeros with a ballot
why Each invocation of a subgroup says whether its key's bit is 0; subgroupBallot gives every one of them the same mask, a bit for each zero: the subgroup's answer in one operation, as in Lesson 64's wave sort. It compiles to OpGroupNonUniformBallot.
hint subgroupBallot(zero), taken by every invocation of the group, before any if.

requires OpGroupNonUniformBallotBitCount
title A key's place among its subgroup's zeros is a count of the ballot's bits
why A key whose bit is 0 goes after the zeros before it in its subgroup: subgroupBallotExclusiveBitCount of the mask counts them, and subgroupBallotBitCount gives the subgroup's total for the others to add. Both compile to OpGroupNonUniformBallotBitCount.
hint place among the zeros = subgroupBallotExclusiveBitCount(mask); the subgroup's zeros = subgroupBallotBitCount(mask).

requires OpControlBarrier
title The passes wait for each other
why A pass reads the keys where the pass before put them, through shared memory: every invocation must have written before any reads, and read before any writes again. barrier() makes the whole group wait, and compiles to OpControlBarrier.
hint Two barrier() calls in each pass: after the counts are written, and after the keys are moved.

pixel 48 103 rgb 98 100 157 tol 3
title The near ember is put over the far one
why Ember 0, blue, is 7.8 in front of the eye and ember 1, orange, 9.8, right behind it: here both cover the pixel and no other ember does. Far to near, orange goes over the sky and blue over that: (98, 100, 157). Drawn in the embers' own order, 0 then 1, or sorted near to far, orange ends on top.
hint The draw's instance k must be the ember in slot k of the sorted list, and the key must be small for far: the sort puts small keys first.

pixel 256 370 rgb 93 141 115 tol 3
title The order is sorted again every frame
why Embers 2 and 3 turn together. At frame 0 ember 3 was the nearer; at frame 59 both are behind the axis and ember 3, further out, is the farther, so green ember 2 is put over magenta ember 3 here: (93, 141, 115). An order made from where they started puts magenta on top.
hint The key is made from where the ember is this frame: its angle plus its spin times the frame's number, the same place now[] is given.

pixel 74 103 rgb 145 50 38 tol 3
title An ember alone is put over the sky by premultiplied over
why Inside ember 1 and outside ember 0, only the orange ember covers this pixel, at alpha 0.55: 0.55 x (255, 80, 48) + 0.45 x the sky (11, 14, 26) = (145, 50, 38). Its colour multiplied by alpha twice, added, or not multiplied at all gives another colour.
hint The shader writes the colour times its alpha, and the alpha; the blend is ONE for the source and ONE_MINUS_SRC_ALPHA for what is there: PremultipliedAlpha.

pixel 452 190 rgb 193 162 77 tol 3
title An ember in front of the pillar is put over the stone
why Ember 4, gold, hangs in front of the pillar, whose lit face is (117, 107, 93): 0.55 x (255, 208, 64) + 0.45 x the stone = (193, 162, 77). The pillar is opaque and drawn first, with depth written; the embers come after. Drawn the other way round, the stone covers the ember.
hint Opaque first, depth tested and written; then the see-through embers, depth tested and not written (Lesson 44, Step 6).

pixel 438 258 rgb 117 107 93 tol 3
title The pillar hides the ember behind it
why Ember 5, nearly white, is behind the pillar, 11.7 from the eye where the stone is about 7: the depth test throws away every one of its fragments, and the stone shows as it is, (117, 107, 93). Without the depth test on the embers' pipeline, ember 5 is put over the stone.
hint The embers' pipeline tests depth against what the pillar wrote: SetDepthTest(true, VK_COMPARE_OP_LESS), with the depth image attached.

monotonic 495 r increasing from 0 to 511 rise 100
title The strip is sorted far to near
why Slot k of the sorted list is drawn at x = 2k, grey by its key's high byte, and the key grows as the ember comes nearer: sorted, the strip never darkens from left to right, and from the farthest ember to the nearest it brightens by over 100 levels. A pass that puts the ones first, too few passes, or places counted wrong leave it out of order.
hint Sixteen passes for sixteen bits, bit 0 first; in each, the zeros first in the order they had, then the ones.
