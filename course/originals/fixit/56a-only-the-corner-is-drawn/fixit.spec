# fixit.spec - given. A gradient over the whole 160 x 120 picture: red across, green down, blue 0.
lesson L56 Only the corner is drawn
render size 160 120 compute

pixel 100 60 rgb 159 128 0 tol 4
title The middle of the picture has its gradient
why Pixel (100, 60): red 100 / 160 of 255, 159; green 60 / 120, 128.

pixel 40 100 rgb 64 213 0 tol 4
title The lower left has its gradient
why Pixel (40, 100): red 40 / 160 of 255, 64; green 100 / 120, 213.

pixel 159 119 rgb 253 253 0 tol 4
title The last pixel is drawn
why Pixel (159, 119), the bottom right: red 159 / 160 of 255, 253; green 119 / 120, 253.

requires OpImageWrite
title The shader writes the image
why imageStore is how a compute shader writes a picture.
