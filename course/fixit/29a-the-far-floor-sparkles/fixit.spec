# fixit.spec - given. Lesson 29's floor with checks.png: the colours the GPU gives there when it chooses the level itself.
lesson L29 The far floor sparkles
render size 256 256 time 0.0 geometry quad texture checks.png filter linear

pixel 128 240 rgb 139 139 139 tol 3
title Close up, level 0
why Near the bottom, a texel covers more than a pixel: lambda is below 0, and the level read is 0, the texture itself.

pixel 248 158 rgb 196 196 196 tol 3
title At the right, a little way off
why Here lambda is between 0 and 1: a blend of levels 0 and 1. Level 0 alone, or a level half a step off, is more than 12 brightness steps away.

pixel 232 144 rgb 58 58 58 tol 3
title Further off, between levels 1 and 2
why A dark square read at the right blend of two levels.

pixel 52 134 rgb 158 158 158 tol 3
title Near the horizon, on the left
why Lambda about 2.6 here, between levels 2 and 3: level 3 and beyond are an even grey, and how much of that grey is in the blend shows here.

pixel 36 156 rgb 53 53 53 tol 3
title On the left, a little way off
why The same distance as the right-hand checks, on the other side. At the sides the change down also moves sideways (the coordinate across is the distance times how far out the pixel is), so the change down is diagonal: its length is about 0.3 of a level more than its larger component.

pixel 16 146 rgb 56 56 56 tol 3
title Further off, at the left edge
why Another blend of levels 1 and 2.

pixel 8 146 rgb 203 203 203 tol 3
title The light square beside it
why A light square at the same distance: the blend is right for both colours.

pixel 128 126 rgb 130 130 130 tol 3
title At the horizon, the average
why Far away, the levels read are 3 and above, in which every texel is the average of light and dark squares: 130.

requires OpImageSampleExplicitLod
title The level is still chosen by the shader
why The terrain's own level choice stays: textureLod, with the level worked out from the derivatives.
hint Keep textureLod; change how rho is worked out.

forbids OpImageSampleImplicitLod
title texture() is not the fix
why The fix is in the colleague's own choice of level, not in handing the choice to the GPU.
