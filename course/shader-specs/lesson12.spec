# Lesson 12 — SIMT execution
#
# Red on the left, blue on the right, blended across the middle 30% of the width with smoothstep (from 0.35 to 0.65),
# and no branch in the compiled shader. The values are the reference answer's on lavapipe, to within 1 level (it draws
# pixel 135 as rgb(226, 60, 89)).
lesson L12 SIMT execution
render size 320 200 time 0.0 geometry quad

pixel 50 100 rgb 255 60 60 tol 12
title The left region is red
why Left of the band, the colour is the first one, rgb(255, 60, 60), unblended. Blue here means the blend runs the wrong way round: mix gives its first argument at 0.
hint Left of the band the blend factor should be 0. Which of your two colours does your blend give at 0?

pixel 270 100 rgb 60 60 255 tol 12
title The right region is blue
why Right of the band, the colour is the second one, rgb(60, 60, 255).
hint Right of the band the blend factor should be 1. Does it reach 1 by 0.65 of the width?

pixel 160 100 rgb 156 60 159 tol 12
title The middle of the band is half red, half blue
why At the middle of the width, the S-curve from 0.35 to 0.65 is very nearly 0.5, so the colour is halfway: about rgb(156, 60, 159). A hard edge, from step, a ternary or an if, puts one colour or the other here instead.
hint Halfway across, the blend factor should be about 0.5. A hard edge gives 0 or 1 here. Is your position the pixel's x divided by the picture's width, as the block gives it?

pixel 135 100 rgb 225 60 90 tol 12
title A quarter of the way into the band, the blend has begun
why Here smoothstep is about 0.15: mostly red, a little blue, rgb(225, 60, 90). Red, or nearly red, means the band starts later than 0.35, or there is no band.
hint A quarter of the way into the band an S-curve has only just begun, about 0.15. Nearly red: is the band narrower than 0.35 to 0.65? Too blue: is it a straight ramp, or a position divided by something other than the width?

pixel 185 100 rgb 87 60 228 tol 12
title Three quarters of the way, it is mostly blue
why Here smoothstep is about 0.86: rgb(87, 60, 228). Together with the two checks before it, this pins the band to 0.35 to 0.65 of the width, to within a few hundredths at each edge.
hint The S-curve is symmetric about the band's middle: three quarters of the way in, it is about 0.86.

monotonic 100 r decreasing from 25 to 295
title The red channel only ever falls, left to right
why A blend from red to blue never brings red back. Red rising somewhere means the blend factor goes down again, from a band written the wrong way round, say.
hint Does your blend factor only ever rise, left to right? A smooth band's edges go in order, the smaller first.

forbids OpBranchConditional
title No conditional branch survives compilation
why This is the measurable heart of the lesson. An if whose condition differs between neighbouring pixels splits a subgroup, so both sides run and every lane pays for both. glslang, which shadertool compiles with, turns an if into an OpBranchConditional (a loop too), so the compiled module shows whether you wrote one.
hint Choose with arithmetic: the built-ins that blend two values and draw an S-curve have no control flow.

forbids OpSelectionMerge
title No switch either
why A switch branches with OpSwitch instead of OpBranchConditional, so the check before this one misses it. An if or a switch compiles to a selection that starts with an OpSelectionMerge, which this check looks for.
hint Choosing between two colours needs neither an if nor a switch.
