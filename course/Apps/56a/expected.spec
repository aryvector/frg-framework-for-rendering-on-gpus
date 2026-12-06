# Lesson 56, App A: a Mandelbrot postcard. The target is 512 x 512 (the default); the card, 481 x 321, lies at (15, 95).
lesson L56a The dispatch model: a Mandelbrot postcard
render size 512 512 compute
shader Shaders/postcard.comp

requires OpImageWrite
title The card is written as a storage image
why A compute shader has no colour attachment and returns nothing: its one way to give a pixel its colour here is imageStore, which compiles to OpImageWrite.
hint imageStore(card, the pixel's coordinates, a vec4 with alpha 1). The card is declared at set 0, binding 0, rgba8, writeonly image2D.

pixel 5 5 rgb 46 52 64 tol 1
title The table around the card is cleared
why The target starts every frame in UNDEFINED: what it held is gone, and nothing but the app's clear gives the table its colour, 2E3440, stored as it is (the target is UNORM). This GPU happens to give a new image zeros, black; another GPU may give anything.
hint Move the target to TRANSFER_DST_OPTIMAL, clear it with vkCmdClearColorImage to Colour::FromHex(0x2E3440), and only then blit the card onto it.

pixel 15 405 rgb 11 30 63 tol 2
title The strip starts with the palette's first stop
why The strip's first column is t = 0, the first stop, 0B1E3F. Its stored bytes go to linear light on the CPU and come back through the shader's sRGB curve: the same bytes, to within the rounding of a store. This pixel is also the card's first column, at x = 15: a blit to another place moves it.
hint The card goes to ((512 - 481) / 2, (512 - 321) / 2), integer division: (15, 95). The strip's t is the column over the card's width less one, 480.

pixel 135 405 rgb 31 110 140 tol 2
title The palette reaches the shader, stop by stop
why Column 120 of the card is t = 1/4, exactly the second stop, 1F6E8C. A black strip means the buffer the shader reads holds zeros where the stops should be: HostBuffer copies the data it is given when it is made, so stops filled in afterwards never reach it.
hint Fill every field of the View (centre, scale, iterations, the five stops) before HostBuffer copies it.

pixel 255 405 rgb 242 227 179 tol 2
title The middle of the strip is the third stop
why Column 240 of the card is t = 1/2, the third stop, F2E3B3. Brighter means stored sRGB bytes were treated as light and then encoded again; darker, that light was stored without the curve.
hint Decode each stop on the CPU (SrgbToLinear, each channel), encode in the shader just before imageStore. Exactly one of each.

pixel 315 405 rgb 242 196 135 tol 3
title Between two stops the palette is mixed in light
why Column 300 is t = 5/8, halfway from the third stop to the fourth. Mixed in light and then encoded, it is 242, 196, 135; mixed as stored numbers it is 242, 192, 116: right at every stop and wrong between them, which is what Lesson 46 measured.
hint mix() the stops while they are linear (the buffer holds them linear), then encode the result once.

pixel 495 405 rgb 178 58 30 tol 2
title The last column is covered
why 481 is not a multiple of 8: 60 groups reach column 479, so a row needs 61, and the last of them has one column of the card and seven invocations with none. Rounded down, column 480 is never written, and the last stop, B23A1E, is missing from the strip's end.
hint Lesson 55's DispatchFor rounds up: 481 / 8 is 61 groups, 321 / 8 is 41.

pixel 375 415 rgb 242 157 53 tol 2
title The last row is covered
why The card's last row, 320, is the strip's, and column 360 of it is the fourth stop, F29D35. 321 rows need 41 groups of 8; rounded down, 40 groups stop at row 319, and only this check fails.
hint The group count has a y too, and it rounds up as x does.

pixel 315 243 rgb 0 0 0 tol 0
title Inside the set is black
why Pixel (300, 148) of the card is the point -0.2 + 0i, inside the main cardioid: it never escapes, so it is coloured black after the most iterations. Any other colour means the pixel was mapped to another point, or the loop stopped early.
hint The picture is the card's top 297 rows, centred on its pixel (240, 148), 3.2 / 480 units a pixel, y up. A point is inside when it has not escaped after view.iterations steps.

pixel 60 243 rgb 0 0 0 tol 0
title The needle points left
why Pixel (45, 148) of the card is -1.9 + 0i, on the set's needle, which lies along the real axis from -2 to the cardioid. The needle is one pixel thin: if x grows the wrong way, or the middle row is not exactly y = 0, this pixel is blue.
hint x grows to the right in both the card and the plane; the middle row of the picture, 148, is exactly the real axis.
