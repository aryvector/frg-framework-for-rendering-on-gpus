# fixit.spec - given. A menu over a sky, 256 by 256: a white panel at alpha 0.6 and an opaque orange button on it,
# drawn into a transparent layer, then the layer over the sky. The colours were measured on the course's software GPU from
# exactly that, with premultiplied over throughout (Lesson 44).
lesson L44 The panel is darker than designed
render size 256 256 time 0.0 geometry quad

pixel 50 80 rgb 173 194 235 tol 8
title The panel lightens the sky behind it
why A white panel at alpha 0.6 over the sky: 0.6 of white and 0.4 of the sky, 173 194 235. Put over with the layer's colour multiplied by its alpha a second time, it is 112 133 173: a dull grey-blue, darker than designed.
hint Lesson 44, Step 4: what is in a layer drawn with over, straight colour or premultiplied?

pixel 128 128 rgb 255 128 0 tol 8
title The button is its own colour
why The button is opaque: whatever is behind it, the pixel is orange.
hint This one passes: alpha 1 hides the difference.

pixel 128 20 rgb 51 102 204 tol 8
title Outside the menu, the sky is as it is
why Where the layer is transparent, colour 0 and alpha 0, it changes nothing.
hint This one passes.
