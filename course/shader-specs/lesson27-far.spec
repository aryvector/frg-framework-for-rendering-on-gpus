# Lesson 27, the second spec: the same task three copies on, at time 3, with texels-6x4.png (6 by 4; the texel in
# column i, row j is rgb(16 + 32 i, 16 + 32 j, 96)). Every texel number here is -24 to -1, which the first spec never
# sees, on a texture whose width and height differ and are not 8. Three copies is an odd number, so the copies are
# turned upside down against the time-0 picture: a shader that leaves out the scroll is seen too.
# Every colour is what the GPU's own sampler gives there with REPEAT across and MIRRORED_REPEAT down (Lesson 27).
lesson T27 Texture coordinates and addressing, three copies on
render size 240 240 time 3.0 geometry quad texture texels-6x4.png filter nearest nomips address clamp clamp

pixel 6 229 rgb 16 112 96 tol 2
title Four copies to the left, column -24 is column 0
why Scrolled by u_time = 3, the left edge is column -24 of a texture 6 wide, and repeat makes it column 0; the row there, -5, mirrors to row 3. A wrap that adds n once gives column -18, outside the image.
hint The column's wrap must be right for any negative number, not only for the copy next to the middle one.

pixel 233 9 rgb 176 16 96 tol 2
title Four copies up, row -16 is row 0
why Row -16 of a texture 4 high, mirrored: -16 mod 8 is 0, less 4 is -4, mirror(-4) is 3, and 3 - 3 is 0. The column there, -7, repeats to column 5. A mirror written for one copy each side gives row 15, outside the image.
hint Mirrored repeat repeats every two copies: wrap by twice the height first, for any row number, then mirror.

pixel 233 229 rgb 176 112 96 tol 2
title On a texture 6 by 4, columns wrap by the width and rows by the height
why Column -7 is column 5 and row -5 is row 3. A hard-coded 8 reads column 7, outside a texture 6 wide; the two sizes swapped wrap the column by 4 and the row by 6.
hint Ask the texture its size, and use the width for the column and the height for the row.

pixel 125 125 rgb 112 48 96 tol 2
title Three copies on, the middle of the picture is upside down
why At time 3 the middle of the picture shows the copy three below the original, and an odd copy under mirrored repeat is upside down: row -10 is row 1, where the time-0 picture has row 2 here. A shader that leaves out the scroll draws the time-0 picture.
hint The coordinate moves back by u_time on both axes: the scroll is part of the coordinate, before the floor.
