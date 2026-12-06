# Lesson 18 — Viewport arrays, at another size
# The same two viewports drawn 480 by 200, so each is 240 by 200 (Lesson 18, Step 9). lesson18.spec draws one size,
# 320 by 200, and a viewport size written into the shader as numbers passes it; at this size it does not. The heading
# is T18: its heading starts "Lesson 18" and it records nothing, so a pass here never hides a failure of lesson18.spec.
lesson T18 Viewport arrays, at another size
render size 480 200 time 0.0 geometry quad viewports 2

pixel 120 100 rgb 255 255 255 tol 12
title At 480 by 200 the left viewport's disc is at its own centre
why Each viewport is now 240 by 200 pixels, so its centre is (120, 100), half of 240 across and half of 200 down.
hint Where does your shader get one viewport's size from? It has to follow the picture's size, which changes with the window.

pixel 159 100 rgb 255 255 255 tol 12
title The disc still reaches 40 pixels across
why Pixel 159's centre is 39.5 pixels right of (120, 100), inside a radius of 40 pixels.
hint The radius is in the viewport's own pixels at whatever size it is drawn: the scale from v_uv to pixels has to come from the picture's size.

pixel 161 100 rgb 255 128 0 tol 12
title And no further, at this size too
why Pixel 161's centre is 41.5 pixels right of the centre, outside 40. A size written in as 160 by 200 counts the 240 pixels across as 160, so the disc reaches 60 pixels to each side of its centre, not 40, and this pixel comes out white.
hint If this pixel is white, the shader's idea of a viewport's width is smaller than the real one: is it read from the picture, or written in?
