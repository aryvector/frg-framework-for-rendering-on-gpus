# Lesson 58, App A: the brightest star. The target is 512 x 512 (the default); the sky, 484 x 484, lies at (14, 14).
# Two frames: frame 1 checks what frame 0 found, and its capture shows the verdict.
lesson L58a Reductions and prefix sums: the brightest star
render size 512 512 compute
shader Shaders/brightest.comp
args --frames 2

requires OpControlBarrier
title The tree's steps wait for each other
why Each step of the tree reads keys that other invocations wrote in shared memory in the step before. barrier(), which compiles to OpControlBarrier, holds every invocation of the group until all have reached it, so no one reads a key before it is written.
hint barrier() after each invocation writes its own key, and once more at the end of every pass of the tree's loop, outside the if.

pixel 484 155 rgb 255 195 0 tol 2
title The ring is round the brightest star
why The brightest star, brightness 16383, is at (482, 141) of the sky, (496, 155) on the target; this pixel is 12 to its left, on the gold ring. The ring is drawn round whatever pixel the result's key names, so it is here only if the reduction found the largest key of all 234256.
hint The key is the brightness shifted up 18 bits, or'd with the pixel's index y * 484 + x. The tree keeps the larger key at each step; one invocation a group then raises the result with atomicMax.

pixel 99 366 rgb 36 53 88 tol 2
title No ring round the next brightest
why The decoy, brightness 15000, is at (97, 352) of the sky; this pixel is 12 to its left, where a ring would be if the result named the decoy. A reduction that misses the brightest finds the decoy instead, and this pixel turns gold. Its colour here is the Milky Way's, brightness 624.
hint A group's tree must take every key of its 256, and the result must take every group's best: atomicMax, never a plain store, which keeps whichever group wrote last.

pixel 496 155 rgb 255 230 179 tol 2
title The last column of groups is covered
why This is the brightest star's own pixel, (482, 141) of the sky. 484 is not a multiple of 16: 30 groups reach column 479, so a row needs 31, and the last of them has four columns of the sky and twelve columns of invocations with none. Rounded down, the paint shader never writes this column, and the reduction never sees the brightest star.
hint Lesson 55's DispatchFor rounds up: 484 / 16 is 31 groups each way. The invocations past the edge must still reach the reduction's barriers; they bring the key 0.

pixel 5 5 rgb 46 158 91 tol 1
title The GPU's brightest is the CPU's
why The frame round the sky is the verdict of frame 1's check: green when the key frame 0's reduction left in the result equals the key the CPU found by a plain loop over the same sky, red when it does not, grey before any check. Integers: the two must be equal, exactly.
hint Frame k, from 1, reads the result before it records anything: the frame before wrote it, and the framework has waited for its fence. Invalidate, then read the one key through the mapping, and compare it with the CPU's with ==.
