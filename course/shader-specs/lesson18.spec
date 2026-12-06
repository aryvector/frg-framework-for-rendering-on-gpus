# Lesson 18 — Viewport arrays
lesson L18 Viewport arrays
render size 320 200 time 0.0 geometry quad viewports 2

pixel 80 40 rgb 255 128 0 tol 12
title The left viewport is drawn
why With two viewports bound, the frame is split down the middle and one instance is drawn into each half. If the left half is empty, nothing is reaching that viewport.
hint If it is blue, the two colours are the wrong way round: viewport 0 is the left one, orange. Your fragment shader does not choose the viewport; shadertool's vertex shader writes gl_ViewportIndex from gl_InstanceIndex.

pixel 240 40 rgb 0 128 255 tol 12
title The right viewport is drawn, and differently
why Both halves rendering the same colour would pass a single-pixel check while proving nothing. They must differ. (Which viewport the colour comes from is a later check's business: pixels alone cannot tell gl_ViewportIndex from gl_FragCoord.x.)
hint gl_ViewportIndex is readable in the fragment shader. Use it to choose the colour: 0 is the left viewport, 1 the right.

pixel 152 180 rgb 255 128 0 tol 12
title The boundary is sharp on the left side
why Each viewport carries its own scissor rectangle, so a primitive assigned to one is clipped out of the other. A few pixels before the midpoint must still be entirely the left colour.
hint If this is blue, check which index gets which colour: 0 is the left viewport, orange. The rectangles themselves are shadertool's.

pixel 168 180 rgb 0 128 255 tol 12
title And sharp on the right side
why Taken with the previous check, this pins the split to the midpoint rather than merely somewhere. The wrong colour on either side would mean the viewports overlap, or are not half the width each.
hint If this is orange, check which index gets which colour: 1 is the right viewport, blue. Both viewports are half the width, set by shadertool.

pixel 80 100 rgb 255 255 255 tol 12
title The left viewport has its disc at its own centre
why The same picture is drawn in each viewport, so each has a white disc at its own centre: at (80, 100) on the left.
hint A disc of radius 40 pixels round the viewport's centre, white. v_uv runs from 0 to 1 across the viewport it is in.

pixel 240 100 rgb 255 255 255 tol 12
title The right viewport has its disc at its own centre too
why The same picture is drawn in each viewport, so the right one has its own disc at (240, 100). A disc placed with gl_FragCoord against the framebuffer's centre lands on the split instead, and the right viewport has none here.
hint Measure from the viewport's centre, in the viewport's own pixels. v_uv runs from 0 to 1 across a viewport: what turns that into pixels, and how big is one viewport?

pixel 150 100 rgb 255 128 0 tol 12
title Nothing is drawn where the two viewports meet
why This is where a disc placed by gl_FragCoord against the framebuffer's centre would be: white here means the disc was measured in framebuffer pixels.
hint The disc belongs at each viewport's centre, (80, 100) and (240, 100); the split is at x = 160.

pixel 119 100 rgb 255 255 255 tol 12
title The disc reaches 40 pixels from the centre
why Pixel 119's centre is 39.5 pixels right of the left viewport's centre (and half a pixel below it), inside a radius of 40.
hint The radius is 40 pixels: is the distance you compare with it measured in the viewport's pixels, or in 0-to-1 units?

pixel 80 139 rgb 255 255 255 tol 12
title And 40 pixels down, too
why Pixel (80, 139)'s centre is 39.5 pixels below the left viewport's centre: inside the disc, across and down alike.
hint Are across and down measured in the same unit? In 0-to-1 units they are not: a viewport is 160 pixels across and 200 down.

pixel 120 100 rgb 255 128 0 tol 12
title And no further
why Pixel 120's centre is 40.5 pixels right of the centre: just outside a radius of 40, so the viewport's colour. With the check at 119, this pins the edge to within a pixel.
hint A disc that is too big, or squashed into an ellipse, has its edge in the wrong place: measure in pixels, the same unit across and down.

pixel 80 145 rgb 255 128 0 tol 12
title The disc is round, not squashed
why A viewport here is 160 by 200 pixels, not square. A radius of 0.25 in v_uv units is 40 pixels across but 50 pixels down: an ellipse, and pixel (80, 145), 45.5 pixels below the centre, would be inside it.
hint A circle in 0-to-1 units is an ellipse in pixels, because the viewport is not square: measure the distance in pixels, the same unit across and down.

pixel 110 130 rgb 255 128 0 tol 12
title The disc is a disc, not a square
why Pixel (110, 130)'s centre is 30.5 pixels across and 30.5 down from the centre, 43.1 pixels away: outside a disc of radius 40, but inside a square of half-width 40.
hint A disc is everything closer than 40 to the centre: one distance, not the two axes each compared with 40 on its own.

requires BuiltIn.ViewportIndex
title The fragment shader reads gl_ViewportIndex
why The lesson's point is that the fragment shader learns which viewport it is in. A colour chosen by gl_FragCoord.x against the middle of the picture draws the same two halves here, and the wrong colours as soon as the viewports are laid out any other way. glslang declares the built-in in the compiled shader only when the shader uses it.
hint Choose the colour with gl_ViewportIndex, not with where the pixel is: 0 is the left viewport, 1 the right.

forbids OpImageSampleImplicitLod
title The colours are computed, not sampled
why This lesson is about which viewport a fragment landed in, not about textures.
hint Everything you need is gl_ViewportIndex and v_uv.
