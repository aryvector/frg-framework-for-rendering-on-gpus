# Lesson 04 spec
lesson L04 Colour from maths
render size 256 256 time 0.0 geometry quad

pixel 2 128 rgb 0 0 0 tol 10
title The left edge is black
why The gradient starts at zero, so the leftmost column must have no red in it.
hint Check what you divide gl_FragCoord.x by, and whether you subtract anything.

pixel 253 128 rgb 255 0 0 tol 10
title The right edge reaches full red
why Dividing by resolution should give very nearly 1.0 at the far edge.
hint gl_FragCoord.x at the last column is 255.5, not 256. Think about what that does to your ratio.

monotonic 128 r increasing
title Red increases left to right along the middle row
why A gradient that dips somewhere means the maths is not a straight ramp.
hint Look for an abs or a fract that folds the value back on itself.

mean 0.15 0.45
title Overall brightness is in the expected range
why A ramp from 0 to 1 in one channel averages near a sixth of full white.
hint If this is far too high, you may be writing the ramp into every channel.

requires OpExtInst
title The shader uses a GLSL built-in
why smoothstep, mix, clamp and length all compile to OpExtInst. They say in one word what you mean, and the driver's compiler knows them.
hint Reach for the built-in rather than writing the interpolation yourself.

forbids OpBranchConditional
title The shader is branch-free
why A per-pixel branch can split a group of lanes, and then both sides run (Lesson 02, Step 5). A ramp needs no branch at all.
hint If you wrote an if to clamp, smoothstep or clamp does the same thing without one.
