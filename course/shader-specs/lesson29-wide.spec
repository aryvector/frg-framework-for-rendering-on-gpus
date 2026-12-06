# Lesson 29, the second spec: the same floor with checks-256x4.png, 256 texels across and 4 down (checks.png's two
# greys in squares of 4 texels), with shadertool's mip chain and a linear sampler. Level 0 is so much wider than tall
# that the position moves further across than down from pixel to pixel, so the change across decides the level here.
# The pixel blends two mip levels, so its colour is centred on the range a correct shader draws on a conformant GPU,
# tolerance 5: the GPU may snap the LOD's fraction to 4 bits and round the 8-bit store up (texture() gives 215 here).
lesson T29 Mipmaps and LOD selection, a texture 256 by 4
render size 256 256 time 0.0 geometry quad texture checks-256x4.png filter linear

pixel 128 160 rgb 216 216 216 tol 5
title On a texture 256 by 4, the change across decides
why Level 0 here is 256 texels across and 4 down, so the position moves further across than down from pixel to pixel. A lambda from the change down alone is too low, and reads the sharp squares, 230.
hint Measure both changes, every pixel, and keep the larger of the two lengths.
