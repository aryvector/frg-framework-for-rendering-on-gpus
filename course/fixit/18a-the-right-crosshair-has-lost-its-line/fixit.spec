# fixit.spec - given. Two viewports, each with a white crosshair at its centre.
lesson L18 The right crosshair has lost its line
render size 320 200 time 0.0 geometry quad viewports 2

pixel 80 40 rgb 255 255 255 tol 12
title The left crosshair has its upright line
why The left viewport's centre is at x = 80, so its upright line runs down the picture there.

pixel 20 100 rgb 255 255 255 tol 12
title And its crossing line
why The crossing line runs across at y = 100, the centre's height.

pixel 240 40 rgb 255 255 255 tol 12
title The right crosshair has its upright line too
why The right viewport's centre is at x = 240 in the framebuffer, 80 in the viewport's own pixels.

pixel 300 100 rgb 255 255 255 tol 12
title And its crossing line
why The crossing line runs across the right viewport at y = 100 too.

pixel 200 40 rgb 0 128 255 tol 12
title Away from the lines, the right viewport is blue
why A crosshair is two thin lines, not a block: most of the viewport keeps its colour.

pixel 40 40 rgb 255 128 0 tol 12
title And the left one orange
why The same, for the left viewport.
