# fixit.spec - given. Eight groups of 64, each its verdict at (group, 0): rgb(255, 255, 0) when it counted no wrong
# read. The subject is right, so every group must say so.
lesson L71 The detector finds a race that is not there
render size 8 1 compute dispatch 8 1 1

pixel 0 0 rgb 255 255 0 tol 0
title Group 0 counts no wrong read
why The subject has its barrier between the publish and the read: a right detector counts nothing against it.
hint Lesson 71, Step 4: a detector can have a race of its own. Which of its reads can a later write overtake?

pixel 7 0 rgb 255 255 0 tol 0
title Group 7 counts no wrong read
why Every group has its own shared memory and its own count: each must say the same.
hint The same as group 0.

requires OpAtomicIAdd
title The wrong reads are counted atomically
why Lesson 71, Step 4: a plain increment loses counts that come at once.
hint atomicAdd(violations, 1u).

requires OpControlBarrier
title The detector has its barriers
why The subject's and the detector's own.
hint barrier().
