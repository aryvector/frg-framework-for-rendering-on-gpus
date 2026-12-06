# Lesson 148, App A: a floor and four balls under 1,024 coloured point lights, 768 x 256, three panels of the same view
# from a camera that turns 3 degrees a frame round the middle for 6 frames, then stands still; the 16th frame is
# captured. Left: no reuse, 8 fresh candidates and one shadow ray a pixel. Middle: the same fresh reservoir combined with
# what the same surface kept last frame, found by reprojection. Right: how much history each pixel holds. The expected
# values are the reference app's on the course's GPU; every mistake named was measured (Lesson 148, Step 6).
lesson L148a Temporal reuse: the carousel
render size 768 256 compute
args --width 768 --height 256 --frames 16

region 276 150 316 190 spread 0 0.10
title Temporal reuse leaves less grain
why In the middle panel each pixel's fresh reservoir is combined with what the same surface kept last frame: the near floor spreads by 0.0717. With no temporal reuse it spreads by 0.1209, the left panel's; with the combined count not summed, 0.1599; with the other reservoir weighed without its target here, 0.1515 (measured, Lesson 148, Step 6).
hint Combine the fresh reservoir, then last frame's, with Lesson 145's CombineReservoirs: the light offered with the weight target here x W x M, then the counts added.

region 20 150 60 190 spread 0.10 1
title Without reuse the left panel stays grainy
why The left panel is the comparison: the fresh reservoir alone, 8 candidates and one shadow ray, spreads by 0.1209 there. Shaded with the combined reservoir it spreads by 0.0717; with one stream of random numbers for every pixel, 0.0093 (measured, Lesson 148, Step 6).
hint The left panel shades the fresh reservoir only; each pixel's stream is PixelRng of its own x and y.

region 296 200 416 240 mean 0.21 0.29
title Reuse keeps the floor's brightness
why Combining only changes which light a pixel keeps and how much W weighs it: the middle panel's near floor averages 0.2351. With the combined count not summed it is 0.6357; with the other reservoir weighed without its target here, 0.6382 (measured, Lesson 148, Step 6).
hint The weight of a reservoir combined in is target here x W x count, and the result's count is the two counts added: save the count before UpdateReservoir adds 1.

region 352 200 416 240 spread 0 0.09
title Every frame draws new candidates
why Temporal reuse needs this frame's candidates to be new: the near floor in the middle panel spreads by 0.0711. With the frame left out of the seed, every frame draws the same candidates and the history adds nothing new: 0.1094 (measured, Lesson 148, Step 6).
hint Seed each pixel's stream with PixelRng(x, y, size, frame + 65536 x seed).

region 512 78 520 96 mean 0.40 0.55
title What came into view has no history yet
why The left edge of the right panel was outside last frame's picture while the camera turned: those pixels' counts are low, 0.4701. With no off-screen test they read reservoirs of other rows, 0.6261; with last frame's matrix not kept, 0.6261 (measured, Lesson 148, Step 6).
hint No history on frame 0, nor where last frame's pixel is outside 0 to size; test before anything is read there.

region 604 98 610 112 mean 0.40 0.58
title The floor a ball uncovered starts again
why Beside the big ball on the left, the camera's turn uncovered floor the ball hid last frame: the depth last frame stored there is the ball's, and those pixels start again, 0.5143. With no depth test they keep the ball's history, 0.6261; with no reprojection at all, 0.6261 (measured, Lesson 148, Step 6).
hint Take last frame's reservoir only where the depth stored there is within 1% of the point's depth in last frame's view, the w of its clip position.

region 530 195 560 225 mean 0.60 0.65
title The floor finds its history
why Floor that both frames saw finds its history at last frame's pixel: its count is 128, 16 frames of 8 candidates, 0.6261. With no reprojection, the history read at the same pixel, the floor where the camera turned fastest lost it, 0.4654; with the depth tested against this frame's depth, 0.4654 (measured, Lesson 148, Step 6).
hint Last frame's pixel is floor((clip.xy / clip.w x 0.5 + 0.5) x size) of previousViewProjection x (p, 1); compare with clip.w, last frame's depth.
