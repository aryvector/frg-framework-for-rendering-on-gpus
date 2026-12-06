# Lesson 20 — Reading shader assembly, at another size
# The same picture drawn 400 by 200 (Lesson 20, Step 10). lesson20.spec draws one size, 320 by 200, and a size written
# into the shader as numbers passes it; at this size the split moves, and it does not. The heading is T20: it prints
# "Lesson 20" and records nothing, so a pass here never hides a failure of lesson20.spec.
lesson T20 Reading shader assembly, at another size
render size 400 200 time 0.0 geometry quad

pixel 199 100 rgb 128 38 13 tol 3
title At 400 by 200, the last pixel on the left is still warm
why Pixel 199's centre is at uv.x = 199.5 / 400 = 0.499, just left of the middle. A size written in as 320 by 200 puts it at 199.5 / 320 = 0.623, on the right, so it comes out cool.
hint uv has to follow the size the picture is drawn at, which changes with the window: where does your shader get that size?

pixel 200 100 rgb 13 51 127 tol 3
title And the first on the right is already cool
why Pixel 200's centre is at uv.x = 200.5 / 400 = 0.501, just right of the middle: with the check before it, this pins the split to the middle at this size too.
hint The split is at uv.x = 0.5 at any size: left of it the warm colour, from it on the cool one.
