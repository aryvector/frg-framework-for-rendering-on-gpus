# Lesson 46 — Gamma and colour spaces, second edition
# shadertool's quad, 512 by 256, four bands from top to bottom: light from 0 to 1 across, encoded with the sRGB curve;
# 1-pixel black and white stripes, then light 0.5 encoded, then the number 0.5; red to green mixed as light and encoded;
# the same mixed as numbers. Every colour below was measured on the course's software GPU from exactly that (Lesson 46,
# Step 7). Three checks were added on 11 November (measured, turn/variants.out): (0, 32), which the curve without its
# straight line near black passed before, and (84, 96) and (85, 96), which stripes without floor, two pixels wide or a
# solid grey passed. kGreen's blue became 0.2 (it was 0) the same day, so that leaving out Decode, which changed no pixel
# while both colours were made of 0 and 1, now fails the check on band 2's middle: 187 188 89 where 187 188 35 is right.
lesson L46 Gamma and colour spaces
render size 512 256 time 0.0 geometry quad

pixel 0 32 rgb 3 3 3 tol 1
title At light 0.001, the curve's straight line stores 3
why The first column is light 0.00098, below the join at 0.0031308, where the curve is the straight line 12.92 times the light: 0.0126, 3 of 255. The power part alone, without the line, gives 1 here, and the 2.2 shortcut 11.
hint Below light 0.0031308 the curve is not a power at all: is that part there, and does it take over below the join, not above?

pixel 2 32 rgb 15 15 15 tol 3
title Near black, the curve and not the 2.2 shortcut
why Light 0.0049 is stored as 15 by the sRGB curve. pow(x, 1/2.2), the shortcut, gives 23: near black is where the two differ most.
hint 23 here: is the power part the standard's, with its scale and offset, or the shortcut? 1 here: is the light encoded at all before it is written?

pixel 256 32 rgb 188 188 188 tol 3
title Half the light is stored as 188
why Light 0.5 encodes to 0.735: 188 of 255. Written out unencoded it would be 128, which the screen shows as 0.214 of the light.
hint 128 here: the image is _UNORM, so it stores the number written as it is. What turns light into the number for it? Darker than 128: is the power's exponent the right way up?

pixel 84 96 rgb 0 0 0 tol 3
title The stripes: an even column is black
why The first third of the second band is black and white stripes a pixel wide, column by column: column 84 is black. Grey here means the stripe value is not a whole 0 or 1: the column position not rounded down, or a solid grey in place of the stripes.
hint Grey here: is each column's value exactly 0 or 1, from the column's whole number, even or odd?

pixel 85 96 rgb 255 255 255 tol 3
title The stripes: the odd column next to it is white
why Stripes a pixel wide alternate every column, so column 85, next to the black column 84, is white. Black here means the stripes are two pixels wide.
hint Black here: does the stripe change at every column, or only every second one?

pixel 256 96 rgb 188 188 188 tol 3
title A solid half of the light matches the stripes beside it
why Black and white stripes average to light 0.5; the solid that matches them, seen at the picture's own size, is the encoded 0.5, 188, not the number 0.5.
hint 128 here: is the middle third half the light, encoded, or the number 0.5 as it is?

pixel 256 160 rgb 187 188 35 tol 3
title Red and green mixed as light
why Decoded, mixed, encoded again: half and half is 187 188 35 on the course's GPU (187.4 187.7 34.7 worked out exactly). Mixed as stored numbers it is 127 128 26, the dark band below; mixed as light and not encoded again, 127 128 4; mixed without decoding first, 187 188 89: kGreen's blue, the number 0.2, is light 0.033, and taken as light it counts six times its share.
hint 127 128 here: is the mix made of light, and is the light encoded again before it is written? Blue near 89: were the two colours decoded into light before they were mixed?

requires GLSL.Pow
title The curve uses pow
why Above its straight start, the sRGB curve is a power of the light.
hint Which built-in raises a number to a power? The curve's upper part needs one.
