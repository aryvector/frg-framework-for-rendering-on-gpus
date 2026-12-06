# Lesson 44 — Transparency and sort order, second edition
# shadertool's quad, 512 by 256, two panels. Three discs, each colour at alpha 0.5, red far, green in the middle, blue
# near, over a black background, composited with Porter and Duff's over in premultiplied form: on the left drawn far
# to near; on the right the green and the blue first drawn into a transparent layer, then the layer over the red over
# black. Every colour below was measured on the course's software GPU from exactly that (Lesson 44, Step 7). The
# check at (128, 153) was added on 11 November: a colour whose coverage stays 0.5 outside its disc passed the other
# five (measured, turn/variants.out).
lesson L44 Transparency and sort order
render size 512 256 time 0.0 geometry quad

pixel 128 128 rgb 32 64 128 tol 8
title Where all three overlap, the nearest counts most
why Drawn far to near, each disc covers half of what is behind it: blue keeps half, green a quarter, red an eighth. Drawn near to far, the same three discs give 128 64 32: over does not commute.
hint Red strongest here: which colour is drawn first? Each over puts its first colour in front of its second, so the one drawn first is the innermost.

pixel 384 128 rgb 32 64 128 tol 8
title A layer drawn first gives the same picture
why The green and the blue drawn into a transparent layer, then the layer over the red: premultiplied over is associative, so the grouping changes nothing. With the straight formula, AlphaBlend's arithmetic, the layer's colour is multiplied by its alpha twice: 32 48 96. A layer that starts opaque hides the red: 0 64 128.
hint Darker here than on the left: what is in a layer is premultiplied already, so is it put over as it is, or multiplied by its alpha once more? Red missing: does the layer start transparent, colour and alpha 0, and does it go over the red, not under it?

pixel 422 115 rgb 0 64 128 tol 8
title Through the layer, two discs over black
why Only the green and the blue cover this pixel, so the layer goes straight over black. The straight formula gives 0 48 96 here too, and green and blue the other way round inside the layer give 0 128 64.
hint Inside the layer the order still counts: which of the two goes in first? And the layer is put over with the same over as everything else.

pixel 128 51 rgb 0 0 128 tol 8
title Over black, a half-covering disc halves its colour
why Premultiplied, blue at alpha 0.5 is 0 0 0.5 with alpha 0.5. Not premultiplied, Over adds the full blue: 0 0 255. Black here means the near disc is not at the top of the panel.
hint Full blue here: is each colour multiplied by its own alpha before it goes into over? Black: is y 0 at the top, and does each panel run from -1 to 1 across and down?

pixel 128 153 rgb 64 128 0 tol 8
title Where only red and green overlap, green counts twice as much as red
why The near disc does not reach this pixel, so it must change nothing here: green over red over black gives 64 128 0. A colour scaled by its coverage only in its rgb keeps alpha 0.5 outside its disc and darkens everything behind it to 32 64 0; red drawn over green gives 128 64 0.
hint Darker here: outside its disc, is a colour nothing at all, alpha included, so that it covers nothing? Red stronger: which disc is drawn first?

requires GLSL.Length
title A disc is a distance from its centre
why Inside the disc is a distance from the centre below the radius: length.
hint Which built-in gives how far a point is from a centre? A squared distance compared with the radius draws discs of another size.
