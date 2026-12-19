# Lesson 152, App A: a floor and three balls under a square lamp and a blue sky, 1280 x 256, five panels of the same view
# from a camera that circles them 2 degrees a frame; the 12th frame is captured. One path-traced sample a pixel a frame;
# left to right: that one frame, the samples averaged over time on the same surface (found by reprojection), Lesson 151's
# a-trous filter guided by depth and normal, the same guided by the noise too, and how many frames each pixel's history
# holds. The expected values are the reference app's on the course's GPU; every mistake named was measured (Lesson 152,
# Step 6).
lesson L152a Spatiotemporal filtering: the denoised path trace
render size 1280 256 compute
args --width 1280 --height 256 --frames 12

region 356 210 416 250 spread 0 0.035
title Averaging over time leaves less grain
why The second panel is each pixel's samples averaged over the frames that saw the same surface: the near floor spreads by 0.0222, against one frame's 0.0604. With every frame replacing the history, it spreads by 0.0604; with last frame's clip position not divided by w, no pixel finds its history and it is 0.0604 too (measured, Lesson 152, Step 6).
hint Mix last frame's average towards this frame's sample by alpha = max(1 / (n + 1), 0.2), n the frames the history holds.

region 868 210 928 250 spread 0 0.013
title The noise-guided filter smooths the floor
why In the fourth panel the near floor spreads by 0.0092. With the variance E[x^2] - E[x], or the moments not averaged over time, the variance is 0 and the guide refuses every tap that differs at all: 0.0222. Dividing by the variance, not its root: 0.0160 (measured, Lesson 152, Step 6).
hint The variance is the mean square less the square of the mean, both averaged over time like the colour; the guide divides by 4 x its square root.

region 936 144 960 152 mean 0.06 0.18
title The noise-guided filter keeps the shadow under the green ball
why Under the green ball, in the fourth panel, the floor is dark: 0.1231. Without the brightness guide the lit floor around it is poured in, 0.3668; with the variance not carried from pass to pass, 0.2880; with no reprojection, a history at the wrong place, 0.2380 (measured, Lesson 152, Step 6).
hint Multiply each tap's weight by exp(-|b_p - b_q| / (4 x sqrt(variance_p) + 1e-4)), and write each pass's variance as the sum of w^2 x variance over the square of the weights' sum.

region 922 150 930 158 spread 0 0.13
title A short history is filtered too
why Floor a ball uncovered in the last three frames has a history of 1 to 3 frames, whose variance says nothing yet: the reference takes it as 1, and depth and normal alone guide the filter there; the floor below the green ball, uncovered in the last frames, spreads by 0.0946. Trusted, a history of one frame has a variance of 0 and one of two or three a rough one: the guide refuses most taps, and that floor stays grainy, 0.1751 (measured, Lesson 152, Step 6).
hint Give the filter a variance of 1 where the history holds fewer than 4 frames.

region 868 210 928 250 mean 0.30 0.42
title Filtering keeps the floor's brightness
why A weighted mean leaves a flat floor as bright as it was: 0.3583 in the fourth panel. With the sum not divided by the weights, the weights do not sum to 1 and the floor comes out 0.0060 (measured, Lesson 152, Step 6).
hint Divide the weighted sum by the sum of the weights actually used.

region 672 144 704 160 mean 0.36 0.45
title Lesson 151's filter, reaching 125 pixels, blurs the green ball's shadow away
why The third panel is Lesson 151's filter: depth and normal see no edge at a shadow, and five passes with gaps 1 to 16 pour the lit floor into the shadow beside the green ball: 0.3890. With taps 1 apart in every pass it reaches 10 pixels each way and the shadow stays, 0.2543; with no normal weight, 0.3228; with a gradient of 0, 0.3299 (measured, Lesson 152, Step 6).
hint Push each pass its gap from Lesson 151's plan, PlanDenoiser's stepWidths, and step the taps by it.

region 564 104 580 120 spread 0 0.017
title Lesson 151's filter smooths the red ball
why A ball's depth changes from pixel to pixel; the depth weight expects the change its gradient explains, and the red ball's side spreads by 0.0103 in the third panel. With a gradient of 0, every tap at another depth counts nothing, and the ball stays grainy: 0.0247 (measured, Lesson 152, Step 6).
hint The gradient is how much depth changes to the next pixel on the same surface: across and down, the smaller of the two sides, the larger of the two directions.

region 688 128 704 144 mean 0.05 0.18
title Lesson 151's filter keeps the floor off the green ball
why The green ball's dark underside meets the floor at nearly the same depth; only the normals tell them apart: 0.1131 in the third panel. With no normal weight the lit floor is poured onto it, 0.2741 (measured, Lesson 152, Step 6).
hint Multiply each tap's weight by max(0, n_p . n_q) to the power 128, the normals decoded from the octahedral guide.

region 448 120 464 136 mean 0.40 0.55
title The history follows the surface: no green trail
why To the right of the green ball, the floor it covered while the camera turned has a history of its own: 0.4669 in the second panel. With no depth test, that floor takes the ball's history and a green trail follows the ball, 0.3431 (measured, Lesson 152, Step 6).
hint Take last frame's history only where the depth stored there is within 1% of the point's depth in last frame's view, the w of its clip position.

region 1120 88 1136 104 mean 0.30 0.50
title Floor the red ball uncovered starts a new history
why Right of the red ball the turn uncovered floor the ball hid: those pixels' histories are short, 0.3949 on the history panel. With no depth test, 0.7333; with no reprojection, 0.6398; with last frame's matrix not kept, 0.6430 (measured, Lesson 152, Step 6).
hint Find last frame's pixel through last frame's view-projection matrix, floor((clip.xy / clip.w x 0.5 + 0.5) x size), and test the depth stored there.

region 1124 200 1204 240 mean 0.725 0.74
title The floor keeps its history
why Floor every frame saw holds a history of 12 frames, full on the ramp: 0.7333. With last frame's clip position not divided by w, 0.2405; with the depth test against this frame's depth, 0.7105 (measured, Lesson 152, Step 6).
hint Divide last frame's clip position by its w before the viewport, and compare the stored depth with last.w, the depth in last frame's view.
