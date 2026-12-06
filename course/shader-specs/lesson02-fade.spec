# Lesson 02, Your turn: a fade from black to orange
lesson T02 Your turn: a fade to orange
render size 256 256 time 0.0 geometry quad

pixel 0 128 rgb 0 0 0 tol 4
title The left edge is black
why The first column is almost no way across the picture, so it gets almost none of the orange.
hint If the left edge has colour, the colour is not scaled by how far across the pixel is: not scaled at all, or scaled by how far down (gl_FragCoord.y). If it is bright at once, the bytes were not turned into 0 to 1.

pixel 255 128 rgb 255 128 0 tol 4
title The right edge is the orange
why The last column is all the way across, so it gets the whole orange, rgb(255, 128, 0).
hint Dim here means the position is divided by more than the picture's width, 256 (Step 3's 800 reaches only 81 of 255). Yellow means the bytes were not turned into 0 to 1, or the position is divided by less than 256, so the scale passes 1 and green climbs past 128 too.

pixel 128 128 rgb 128 64 0 tol 4
title Halfway across is half the orange
why The middle column gets half of each channel: red 128 of 255, green 64. A fade is in proportion, so the halfway pixel is the test of it.
hint Yellow, rgb(255, 255, 0), means 255.0 and 128.0 went in as they are: the picture stores 0 to 1 and clamps the rest. Green 0 means 128 / 255 was worked out in integers, which gives 0. The full orange already here means the position is divided by less than the width, 256.

pixel 64 32 rgb 64 32 0 tol 4
title A quarter of the way across is a quarter of the orange
why Column 64 is a quarter of the way across, so it gets a quarter of each channel: rgb(64, 32, 0), in every row.
hint Too dark means the position is divided by more than the width, 256; too bright, by less. Yellow means the bytes were not turned into 0 to 1, and green 0 that 128 / 255 was worked out in integers. If the top-and-bottom check fails too, the fade runs down the picture.

symmetric y
title The top of the picture matches the bottom
why Every row is the same, so each pixel matches the one as far from the bottom as it is from the top. The check compares the red of each pixel in the left half with the pixel mirrored top to bottom, within 4 levels.
hint If this fails, the colour changes down the picture: it uses gl_FragCoord.y, how far down, where it needs gl_FragCoord.x, how far across.

monotonic 128 r increasing from 0 to 255 rise 240
title Red grows steadily across the middle row
why Along a row, each pixel is a little further across than the one before, so red never drops, and it climbs from 0 to about 255.
hint A red that never changes along the row means the fade runs down, or not at all. One that climbs too little, ending far below 255, is divided by more than the width, 256, like Step 3's 800.

mean 0.22 0.28
title Overall brightness is that of a fade
why On average a pixel is halfway across, so the picture averages half the orange: (127.5 + 64 + 0) / 3 = 63.8 of 255, about 0.25.
hint Far brighter means the colour is not in 0 to 1 (bytes stored as they are clamp to full); far darker means the fade never reaches the full orange.

forbids OpBranchConditional
title The shader contains no branch
why Each pixel's colour is arithmetic on its position: nothing to decide, so the compiled code needs no branch (Step 5).
hint Look for an if you added, for example one that keeps a value at most 1. The picture clamps every channel to 0 to 1 when it stores it.
