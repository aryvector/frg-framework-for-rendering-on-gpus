# Lesson 77, App B: a plaid blurred four ways. The target is 512 x 512 (the default); the picture covers it.
# Panels of 240 x 208 at (8, 8) rows straight, (264, 8) columns straight, (8, 264) rows tiled, (264, 264) columns tiled;
# panel pixel (i, j) is texel (384 + i, 384 + j) of its layer.
lesson L77b Bandwidth as the limit: rows, columns and a tile
render size 512 512 compute
shader Shaders/tiled.comp

requires OpControlBarrier
title The tile is filled before it is read
why Each invocation fills one or two entries of the tile and then reads 17, most of them filled by others. barrier() makes every invocation of the group wait until all have filled theirs, and makes those writes visible (Lesson 57, Step 3); it compiles to OpControlBarrier. Without it a read may find an entry not yet written: on this GPU that showed only in some runs (Lesson 57, Step 4).
hint barrier(), once, between the loop that fills the tile and the loop that reads it, where every invocation reaches it.

pixel 24 9 rgb 60 90 220 tol 1
title Along the rows, a stripe across stays sharp
why Panel pixel (16, 1) is texel (400, 385), in a blue stripe across, 3C5ADC. Averaged along its row, its 17 texels are all that blue: a blur along a row cannot spread a stripe that runs along the row. Blurred along the column instead, it would be spread over 17.
hint The rows' ways push the direction (1, 0): texel p + k × (1, 0) for k from -8 to 8.

pixel 10 18 rgb 76 46 57 tol 1
title Along the rows, a stripe down is spread over 17 texels
why Panel pixel (2, 10) is texel (386, 394): its row from x 378 to 394 holds the white thread at 382, the red stripe at 384 to 387 and 12 texels of cloth. (4 × C83C3C + FFFFFF + 12 × 141828) / 17 is 76.2, 46.1, 57.4.
hint 17 texels, from 8 before to 8 after, added and divided by 17.

pixel 265 24 rgb 200 60 60 tol 1
title Along the columns, a stripe down stays sharp
why Panel pixel (1, 16) of the columns' panel is texel (385, 400), in a red stripe down, C83C3C: its 17 texels up and down its column are all that red.
hint The columns' ways push (0, 1).

pixel 274 10 rgb 42 51 85 tol 1
title Along the columns, a stripe across is spread over 17 texels
why Panel pixel (10, 2) is texel (394, 386): its column from y 378 to 394 holds the yellow thread at 382, the blue stripe at 384 to 387 and 12 texels of cloth: (4 × 3C5ADC + F0DC50 + 12 × 141828) / 17 is 42.4, 51.1, 84.7.
hint The same average, along y.

pixel 38 274 rgb 29 69 78 tol 1
title Through the tile, each texel averages its own 17
why Panel pixel (30, 10) of the rows' tiled panel is texel (414, 394), in the middle of its group (384 to 447): its 17 texels, 406 to 422, hold 8 of the teal band and 9 of cloth, 29.4, 69.2, 77.6. Entry i of the tile is the texel i - 8 along the line from the group's first, and an invocation's own texel is entry k + 8: filled or read at another offset, the average is of other texels.
hint Fill entry i from the group's first texel plus (i - 8) × the direction; average entries k to k + 16.

pixel 10 274 rgb 76 46 57 tol 1
title The rows' tile brings in the 8 texels before its group
why Texel (386, 394), the same as the straight panel's: its group starts at 384, so its row's texels 378 to 383, with the white thread at 382, are in the tile only if the group loads the 8 before it, the halo (Lesson 57, Step 2). An entry never written holds whatever was there.
hint 80 entries: the 8 texels before the group, its 64, the 8 after. Invocation k fills entries k and k + 64.

pixel 68 274 rgb 76 46 57 tol 1
title The rows' tile brings in the 8 texels after its group
why Texel (444, 394): its group ends at 447, and its row's texels 448 to 452, with the red stripe at 448 to 451, come only from the halo after the group.
hint The loop that fills the tile goes on to entry 79, not 71.

pixel 274 294 rgb 62 41 87 tol 1
title Through the tile, the columns average their own 17
why Panel pixel (10, 30) of the columns' tiled panel is texel (394, 414), in the middle of its group (y 384 to 447): its 17 texels, y 406 to 422, hold 8 of the purple band and 9 of cloth, 62.4, 40.9, 87.1.
hint The same tile, along y: the direction (0, 1).

pixel 274 266 rgb 42 51 85 tol 1
title The columns' tile brings in the 8 texels before its group
why Texel (394, 386): its group starts at y 384, so y 378 to 383, with the yellow thread at 382, come only from the halo before it.
hint As along the rows: the 8 texels before the group are entries 0 to 7.

pixel 274 324 rgb 42 51 85 tol 1
title The columns' tile brings in the 8 texels after its group
why Texel (394, 444): y 448 to 452, with the blue stripe at 448 to 451, come only from the halo after the group.
hint Entries 72 to 79 are the 8 texels after the group.

pixel 247 225 rgb 94 129 172 tol 0
title Read straight, each texel is read 17 times
why The reads bar is the shader's own count of texelFetch calls, over the 1048576 texels: straight, every invocation fetches 17, 17825792 in all, a bar of 240 pixels, x 8 to 247. Counted once an invocation, it would be 1 a texel, 15 pixels.
hint Count each texelFetch in the shader; with the push's count 1, add the count to reads[way] with atomicAdd.

pixel 25 481 rgb 94 129 172 tol 0
title Through the tile, each texel is read 1.25 times
why A group reads its 64 texels and 8 on each side once: 80 for 64, 1.25 a texel, 1310720 in all, a bar of 240 × 1.25 / 17 = 17.6 pixels, x 8 to 25. Without a halo it would be 1 a texel, 15 pixels, and the edges of each group wrong.
hint Each of the 80 entries is fetched once, by one invocation.

pixel 26 481 rgb 30 34 42 tol 0
title Through the tile, no more than 1.25 times
why 1.25 reads a texel is the whole saving: each invocation copying the whole tile, 80 fetches each, reads every texel 80 times, more than straight.
hint Invocation k fills entry k, and entry k + 64 when that is below 80: a loop from k, in steps of 64.
