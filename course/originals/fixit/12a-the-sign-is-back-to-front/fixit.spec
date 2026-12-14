# fixit.spec - given. Warm on the left of 0.4 of the width, cool from there on, and no branch.
lesson L12 The sign is back to front
render size 320 200 time 0.0 geometry quad

pixel 40 100 rgb 242 140 51 tol 6
title The left of the sign is warm
why The sign is warm, rgb(242, 140, 51), on the left of 0.4 of the width.

pixel 280 100 rgb 51 115 230 tol 6
title The right of the sign is cool
why From 0.4 of the width on, the sign is cool, rgb(51, 115, 230).

pixel 127 100 rgb 242 140 51 tol 6
title Just left of the edge is still warm
why Pixel 127's centre is at 0.398 of the 320-pixel width, just left of 0.4.

pixel 128 100 rgb 51 115 230 tol 6
title Just right of the edge is cool
why Pixel 128's centre is at 0.402 of the width, just right of 0.4: the edge has not moved.

forbids OpBranchConditional
title Still no branch
why The colleague removed the if on purpose: two colours are cheap to choose with arithmetic (Lesson 12, Step 4).

forbids OpSelectionMerge
title No switch either
why A switch would bring a branch back as well.
