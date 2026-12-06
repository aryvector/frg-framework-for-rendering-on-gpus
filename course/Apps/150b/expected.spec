# Lesson 150, App B: the light that bounced once in a room with a glass ball, 768 x 256, three panels of the same view:
# ReSTIR (one bounce a frame, reused from last frame and from three neighbours); the reference (8 plain bounces a pixel
# a frame, averaged over every frame); and their difference, block by block, with five tiles for Lesson 149's rules.
# The 32nd frame is captured. The expected values are the reference app's on the course's GPU; every mistake named was
# measured (Lesson 150, Step 6).
lesson L150b ReSTIR for indirect light: checked against a reference
render size 768 256 compute
args --width 768 --height 256 --frames 32

region 544 64 736 192 mean 0.486 0.516
title ReSTIR agrees with the reference
why Each 8 x 8 block of the right panel is grey 0.5 plus 12 times ReSTIR's mean over the frames less the reference's: where ReSTIR is right on average, grey. The middle of the panel averages 0.5036. Without the Jacobian it is 0.4800, too dark; with it upside down, 0.6385; with neighbours on another surface taken, 0.4264; with no cap on the count, 1.0000 (measured, Lesson 150, Step 6).
hint Each neighbour's weight is its target here x W x count x J, with J the solid angle its point covers seen from here over the one seen from there; a stored reservoir's count is cut to 20.

region 300 60 340 120 spread 0 0.06
title The reference is smooth
why The middle panel averages 8 plain bounces a pixel a frame over all 32 frames: the back wall spreads by 0.0431. With this frame's bounces alone it spreads by 0.0800 (measured, Lesson 150, Step 6).
hint Add each frame's bounces, and their number, to the pixel's running sum; show the sum over the number.

pixel 532 236 rgb 26 191 64 tol 40
title Tile 0: no reservoir holds a number that is not finite
why The app reads last frame's reservoirs back and runs Lesson 149's ValidateReservoirs on them: no W or sum is NaN or infinite, and tile 0 is green. Without the guard in Finalize, a bounce that met nothing makes W 0 / 0, and the tile is red (measured, Lesson 150, Step 6).
hint W = sum / (count x target kept) only when the count is above 0 and the target kept is above 0; otherwise 0.

pixel 596 236 rgb 26 191 64 tol 40
title Tile 2: every reservoir's point lies on a side of the room
why Every point a reservoir keeps lies on one of the room's five sides, and its header says which, 0 to 4: tile 2 is green. With the side stored one too high, the tile is red; with ValidateReservoirs given 4 sides, the last side's index, not the count of 5, red too (measured, Lesson 150, Step 6).
hint The header keeps the custom index of the side the point lies on, 0 to 4; ValidateReservoirs takes the number of sides, 5.

pixel 628 236 rgb 26 191 64 tol 40
title Tile 3: no reservoir counts more than 20 candidates
why Every stored count is cut to 20, and ValidateReservoirs is given the cap of 20 and the part last frame's results went to: tile 3 is green. With no cap, red; with a cap of 19 given, red; with part 0 checked, whose counts, a capped history and the fresh bounce, reach 21, red (measured, Lesson 150, Step 6).
hint Check the part last frame's results went to, 1 + (f - 1) % 2, with a cap of 20; cut every count to 20 before it is stored there.

region 440 150 450 190 mean 0.40 0.47
title The glass bends the camera's rays
why Through the glass ball the camera sees the room upside down: the reference panel at the ball's right edge averages 0.4379. With the ratio of the indices upside down it is 0.2410; with the normal not turned on the way out, 0.0000; with the rays not bent at all, 0.3671 (measured, Lesson 150, Step 6).
hint At each crossing turn the normal to the side the ray comes from; the ratio is 1 / 1.5 going in and 1.5 coming out.
