# Lesson 04, Your turn: a ring
lesson T04 Your turn: a ring
render size 256 256 time 0.0 geometry quad

pixel 128 128 rgb 0 0 0 tol 10
title The centre is black
why A ring has a hole: inside its inner circle nothing is lit.
hint A disc lights its centre. Which of your two numbers says "outside the inner circle"?

pixel 204 128 rgb 255 255 255 tol 10
title The ring is white to the right of the centre
why 0.3 from the centre is the middle of the ring: fully lit, in all three channels.
hint Check the radii, and that red, green and blue all get the ring's value.

pixel 51 128 rgb 255 255 255 tol 10
title The ring is white to the left of the centre
why The ring goes all the way round, the same on both sides.
hint If only one side is lit, the distance is measured from somewhere other than (0.5, 0.5).

pixel 128 51 rgb 255 255 255 tol 10
title The ring is white above the centre
why Up and down are the same distance from the centre as left and right.
hint If the top is dark, the y coordinate is not divided the same way as x.

pixel 182 182 rgb 255 255 255 tol 10
title The ring is white on the diagonal too
why A ring is round: on the diagonal, 0.3 from the centre is still on it.
hint A square has its corners further out. Is your distance distance(), or the larger of the two offsets?

pixel 191 128 rgb 0 0 0 tol 10
title Just inside the ring is black
why 0.25 from the centre is inside the inner circle, at 0.28.
hint Too thick a ring reaches in here: check the inner radius.

pixel 217 128 rgb 0 0 0 tol 10
title Just outside the ring is black
why 0.35 from the centre is beyond the outer circle, at 0.32.
hint Too thick a ring reaches out here: check the outer radius.

pixel 209 128 rgb 188 188 188 tol 30
title The outer edge is soft
why At 0.318 from the centre a pixel is part-way through the outer edge's band, 0.315 to 0.325: grey, not white.
hint A hard edge, step() or an if, gives white or black here. The band is Step 3's soft edge, 0.005 either side.

pixel 199 128 rgb 101 101 101 tol 30
title The inner edge is soft
why At 0.279 from the centre a pixel is part-way through the inner edge's band, 0.275 to 0.285.
hint Soften both edges, each with its own smoothstep.

symmetric x
title The picture mirrors left to right
why The ring is centred, so each pixel matches the one opposite it.
hint Check the centre you measure from: (0.5, 0.5).

mean 0.06 0.09
title About 7 per cent of the picture is lit
why The ring's area is pi times (0.32 squared minus 0.28 squared), 0.075 of the picture.
hint Far more means the inside is lit too; far less, a ring too thin or too dark.

requires GLSL.SmoothStep
title The edges use smoothstep
why smoothstep is the soft edge of Step 3, in one word the driver's compiler knows.
hint Each edge is one smoothstep.

forbids OpBranchConditional
title The shader is branch-free
why A per-pixel branch can split a group of lanes, and then both sides run (Lesson 02, Step 5).
hint Two numbers from 0 to 1 combine with arithmetic: no if needed.
