# fixit.spec - given. Tiles that stay square on the floor: where the right picture puts them.
lesson L07 The floor tiles bend along a diagonal
render size 256 256 time 0.0 geometry plane

pixel 116 204 rgb 255 217 76 tol 6
title A bright tile in the second row from you
why On a floor seen in perspective, the rows of tiles shrink with distance: the nearest row is 31 pixels tall here, the next 18. This point is in the second row, on a bright tile.

pixel 134 216 rgb 255 217 76 tol 6
title A bright tile in the nearest row, right of the middle
why A tile's edges are straight lines on the floor, so they stay straight on the screen; this point is inside a bright tile.

pixel 66 226 rgb 38 51 128 tol 6
title A dark tile in the nearest row, at the left
why The tiles are evenly spaced on the floor, not on the screen; this point falls in a dark tile.
