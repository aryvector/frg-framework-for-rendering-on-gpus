# Lesson 13 — Occupancy and registers
#
# Eight soft lights on a ring, added up one at a time: one value live through the loop, the sum, and no array of
# terms kept until the end. Values measured from the reference answer on lavapipe. The picture is 200 by 200, not
# 256: a shader that divides by 256 instead of u_resolution draws its lights in the wrong place.
lesson L13 Occupancy and registers
render size 200 200 time 0.0 geometry quad

pixel 169 100 rgb 255 204 127 tol 8
title The first light, at angle 0, is at full brightness
why This pixel's centre is 0.0035 from the light's centre, (0.85, 0.5) of the picture: the light's term is 0.9985 there, nearly 1, the other lights add almost nothing, and about 1 times the light's colour (1.0, 0.8, 0.5) is rgb(255, 204, 127). Dark here means the position is not divided by u_resolution, the light is not where the task puts it, or the loop starts at 1. White means light 0 was counted twice: a loop to i <= 8 passes angle 360 degrees, which is light 0 again.
hint Dark here: is your position a fraction of the picture, both ways at once, and does the loop start at light 0? White: is light 0 counted twice, the loop going on to 8?

pixel 149 149 rgb 255 204 128 tol 8
title The second light, 45 degrees round, is there too
why All eight lights are added, so the second one is as bright as the first. Dark here means the loop stopped after one light.
hint Does the loop go on past the first light, adding each light's term?

pixel 29 100 rgb 255 204 127 tol 8
title The light opposite the first is there
why Light 4, at angle 180 degrees, sits at (0.15, 0.5). Dark here means only part of the ring is drawn: the loop stops early, or the step between lights is not 45 degrees.
hint 45 degrees per light, in radians: does each light's angle grow by a quarter of pi?

pixel 149 50 rgb 255 204 127 tol 8
title The last light, 315 degrees round, is there
why Light 7, the last of the eight, sits at (0.7475, 0.2525), above and to the left of light 0. Dark here means the loop stops before its eighth pass: i < 8, not i < 7.
hint Count the loop's passes: lights 0 to 7 are eight.

pixel 159 124 rgb 59 47 30 tol 6
title Between two lights, both add
why Halfway between the first two lights they give about 0.12 and 0.11 here, and the sum is 0.23: rgb(59, 47, 30). Keeping only the brightest term, with max, gives about half that; counting light 0 twice gives more.
hint Between two lights both shine. Is each term added to the sum, or does it replace the sum, or compete with it?

pixel 100 100 rgb 0 0 0 tol 4
title The middle, far from every light, is dark
why The middle is 0.35 from every centre, where each term is exp(-14.7), far below one level of brightness.
hint Each term should be tiny 0.35 from its light: e to the minus 120 times the squared distance, measured in fractions of the picture.

requires GLSL.Exp
title The falloff uses exp
why A Gaussian falloff, exp of minus the squared distance, is what makes each light a soft round spot.
hint The soft falloff is e raised to a power: which built-in is that?

forbids OpTypeArray
title No array of terms waits to be added
why Keeping every term until the end holds eight values at once; adding each as it is made holds one, the sum. On a GPU every value held at once is a register in every lane, and registers decide how many groups fit (occupancy). This checks the shader as written, and it sees only an array: eight separate floats, or two vec4s, hold eight values just the same and pass it. The compiler may remove the array itself, and lavapipe's did, but a check cannot rely on that.
hint Each term is used once, by the sum. Add it on the line that makes it, and nothing waits to be added.
