# fixit.spec - given. texels.png (8 by 8, texel (i, j) = rgb(16 + 32 i, 16 + 32 j, 96)) copied to 4 by 4 with linear
# filtering: each pixel is the average of the 2 by 2 texels under it.
lesson L28 The half-size copy keeps one texel in four
render size 4 4 time 0.0 geometry quad texture texels.png filter linear nomips address clamp clamp

pixel 0 0 rgb 32 32 96 tol 1
title The first pixel is the average of texels (0, 0) to (1, 1)
why Columns 0 and 1 have red 16 and 48, rows 0 and 1 green 16 and 48: the average is rgb(32, 32, 96).

pixel 3 0 rgb 224 32 96 tol 1
title The last pixel of the first row averages columns 6 and 7
why Red 208 and 240 average to 224.

pixel 1 2 rgb 96 160 96 tol 1
title Inside, columns 2 and 3, rows 4 and 5
why Red (80 + 112) / 2 = 96, green (144 + 176) / 2 = 160.

pixel 3 3 rgb 224 224 96 tol 1
title The last pixel averages the last four texels
why Columns and rows 6 and 7: rgb(224, 224, 96).

requires OpImageSampleImplicitLod
title Still one filtered sample
why The point of the copy is that one linear sample does the averaging of four texels.
hint Keep the single texture() call; change where it samples.

forbids OpImageFetch
title No texels read by number
why Four texelFetch would be the same average at four times the reads.
