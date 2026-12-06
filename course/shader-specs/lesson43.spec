# Lesson 43 — Depth precision and reverse-Z, second edition
# shadertool's quad, 512 by 256. Left half standard depth, right half reversed, near 0.1 and far 1000; across each half
# the distance d on a log axis, up the picture the separation eps from 1e-8 (bottom) to 0.1 (top). White where the
# float32 depths of d and of d (1 + eps) differ, black where a depth buffer could not tell the two apart. Every colour
# below was measured on the course's software GPU from exactly that (Lesson 43, Step 7). Changed on 11 November
# (measured, turn/variants.out): (40, 180) added, since the distance on a straight axis passed the first three; the
# reversed check moved from (456, 220) to (456, 180), since at (456, 220) the two depths differ by only about one float
# step and a division within Vulkan's 2.5 units in the last place can make them equal (a float32 model of a
# reciprocal 1 ulp off did); at (456, 180) they differ by at least 10 over the 7 by 7 patch. The region check was added with it: a distance
# axis that is not doubled failed only the old (456, 220), by luck of rounding.
lesson L43 Depth precision and reverse-Z
render size 512 256 time 0.0 geometry quad

pixel 244 216 rgb 0 0 0 tol 8
title Far away, standard depth cannot tell them apart
why Near the far plane with a separation of about 1e-7 of the distance, standard depth gives both surfaces the same value: its numbers crowd against 1, where floats are far apart. A linear depth, which is not what a projection gives, would tell them apart here, and so would a separation axis that runs the wrong way up or is not a power of ten.
hint White here: is your depth a constant plus a constant over the distance, as a projection gives? Does the separation grow up the picture, a power of ten, from 1e-8 at the bottom to 0.1 at the top? And is the left half the standard one?

pixel 456 180 rgb 255 255 255 tol 8
title Reversed, a separation of 1e-6 is told apart
why At 136 units, reversed depth puts the far plane at 0, where floats are close together, and gives the two surfaces depths at least 10 float steps apart over the 7 by 7 patch, so a division off by Vulkan's allowed 2.5 units in the last place still tells them apart. Reversing by 1 - standard afterwards keeps standard's rounding and draws this pixel black; so do standard depth in both halves, the halves swapped, a right half that runs on past the far plane, a separation added to the distance instead of scaling it, and a comparison with a tolerance.
hint Black here: does the right half have its own two constants, so that the projection itself gives the small numbers far away, rather than turning standard depth round afterwards? Does the right half start again at the near plane? Is the second surface a fraction of the distance further away? Are the two depths compared exactly, as a depth test compares them?

pixel 40 60 rgb 255 255 255 tol 8
title Near, and far apart, both tell them apart
why Near the camera and with a separation of about 0.2 per cent, any depth mapping gives two different values.
hint Black here: is the pixel white where the two depths differ, and black where they are the same?

pixel 40 180 rgb 255 255 255 tol 8
title Near, standard depth tells apart a separation of 1e-6
why On the log axis this column is 0.43 units away, where standard depth tells apart separations down to about 3e-7 of the distance. On a straight axis from 0.1 to 1000 the same column would be 158 units away, where it needs about 9e-5, and this pixel is black: the near distances get only a few columns of the picture.
hint Black here: does the distance run on a log axis, the same factor for every step across, so that the near distances get as many columns as the far ones?

requires OpFDiv
title Depth comes from a division
why Perspective depth is a constant plus a constant over the distance: the division is what crowds the values.
hint No division in the compiled shader: where does your depth divide by the distance? Divisions of constants alone are worked out by the compiler and leave none.

region 160 120 256 227 mean 0.03 0.25
title Far on the left, standard depth needs large separations
why The right part of the left half is 32 to 980 units away, where standard depth tells apart every separation only above about 3e-5 to 5e-4 of the distance, so the region is mostly black: mean brightness 0.12 on the course's GPU. A distance axis that is not doubled puts this part at 2 to 10 units, where standard depth tells apart separations down to 2e-6 to 4e-6, and the region is mostly white; a linear depth, a separation axis the wrong way up or not a power of ten, and the halves swapped make it brighter too. A separation added to the distance, a tolerance in the comparison and a straight distance axis make it all but black, below 0.03.
hint Mostly white here: does each half run the whole range of distances, the near plane at its left edge and the far plane at its right? Is the depth a projection's, and does the separation grow up the picture? Black here: is the second surface a fraction of the distance further away, and are the depths compared exactly?
