# fixit.spec - given. A bar twice as wide as it is tall, 128 by 64. The light: centre (64, 32), radius 30% of the
# height, which is 19 pixels.
lesson L04 The round light is an egg
render size 128 64 time 0.0 geometry quad

pixel 64 32 rgb 255 0 0 tol 8
title The middle is red
why The light is centred in the bar.

pixel 64 46 rgb 255 0 0 tol 8
title 14 pixels below the middle is inside
why 14 pixels is less than the radius, 19.

pixel 78 32 rgb 255 0 0 tol 8
title 14 pixels to the right of the middle is inside
why A circle is as wide as it is tall: 14 pixels is inside sideways too.

pixel 90 32 rgb 0 0 0 tol 8
title 26 pixels to the right of the middle is outside
why 26 pixels is more than the radius, 19, so it is outside a circle.
