# fixit.spec - given. A fade across the picture, 256 by 64, from the designer's sunset orange (1.0, 0.55, 0.2) to their
# sky blue (0.2, 0.45, 0.85), mixed as light. The colours were measured on the course's software GPU from exactly that
# (Lesson 46).
lesson L46 The fade is dark, and so are its ends
render size 256 64 time 0.0 geometry quad

pixel 2 32 rgb 254 140 56 tol 4
title The left end is the sunset the designer picked
why Near the left end the fade is almost all sunset: the numbers 1.0 0.55 0.2, which are 255 140 51 stored. Light written out as if it were a number comes out 253 67 10, much darker.
hint Lesson 46, Step 1: what is a stored number, and what is light?

pixel 128 32 rgb 190 128 163 tol 4
title Half way, half the light of each
why Mixed as light and encoded, the middle is 190 128 163. Written as light it is 131 55 93.
hint Lesson 46, Step 9: what is done to the mix before it goes into out_color?

pixel 253 32 rgb 58 115 216 tol 4
title The right end is the sky the designer picked
why Near the right end the fade is almost all sky: 0.2 0.45 0.85, stored 51 115 217. Written as light it is 11 44 175.
hint The same fix as the left end.
