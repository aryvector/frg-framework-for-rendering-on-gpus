# Lesson 28, the second spec: the same task with texels-6x4.png, 6 by 4 (the texel in column i, row j is
# rgb(16 + 32 i, 16 + 32 j, 96)), so the width and the height differ and neither is 8. The colour is what the GPU's
# own linear filter gives there, with clamp to edge.
lesson T28 Samplers and filtering, a texture 6 by 4
render size 256 256 time 0.0 geometry quad texture texels-6x4.png filter nearest nomips address clamp clamp

pixel 100 100 rgb 75 50 96 tol 1
title On a texture 6 by 4, the blend across uses the width and the blend down the height
why Across, 100.5 / 256 x 6 - 0.5 = 1.8555: red 16 + 32 x 1.8555 = 75.4. Down, 100.5 / 256 x 4 - 0.5 = 1.0703: green 16 + 32 x 1.0703 = 50.3. With the two sizes swapped the channels swap too, rgb(50, 75, 96); a hard-coded 8 gives rgb(101, 101, 96).
hint Ask the texture its size, and use the width across and the height down: for the position, the weights and the clamps.
