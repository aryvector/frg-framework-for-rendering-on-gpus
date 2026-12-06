# Lesson 153, App A: a sunset graded four ways at once, as one matrix product. The picture is 512 x 512, four looks of
# the same 256 x 256 scene: as shot (top left), teal and orange (top right), faded film (bottom left), noir (bottom
# right). Each pixel is a row of C = A x B: A its 16 colour terms as halves, B the 16 x 16 matrix of the four looks.
# Every value checked here was measured on the emulated path (the subgroup's lanes) and is expected on the real one
# (cooperative matrices), which has not been run: the products of halves are exact in fp32, and only the order of the
# 16 adds should differ, far below one level of 255. Stage 3 checks the real path's shader, grade_coop.comp, which every GPU compiles and only the real path runs.
lesson L153a Cooperative matrices: a sunset graded four ways
render size 512 512 compute
shader Shaders/grade_coop.comp

requires OpCooperativeMatrixLoadKHR
title The tiles are loaded by the whole subgroup
why A cooperative matrix is held by the whole subgroup together: coopMatLoad compiles to OpCooperativeMatrixLoadKHR, and each lane's share of the 16 x 16 elements is the GPU's choice. A shader that reads the elements one by one is not using the matrix hardware.
hint coopMatLoad, once for the tile of A (16 rows of 16 terms, starting at row 16 x the tile) and once for B, each with the element offset, the row stride 16 and the row-major layout.

requires OpCooperativeMatrixMulAddKHR
title Each tile is graded by one multiply-add
why One coopMatMulAdd does all 16 x 16 x 16 = 4,096 products of the tile and adds them into the accumulator: OpCooperativeMatrixMulAddKHR is the instruction the matrix hardware runs.
hint The accumulator starts at 0.0; coopMatMulAdd takes the tile of A, B and the accumulator, and returns the new accumulator.

requires OpCooperativeMatrixStoreKHR
title The graded tile is stored by the whole subgroup
why The 16 x 16 tile of C goes back to the buffer the picture is drawn from, rows 16 x the tile on, 16 floats a row: coopMatStore compiles to OpCooperativeMatrixStoreKHR. Without the store the tile is graded and thrown away.
hint coopMatStore mirrors the load of A: the accumulator, C's array, the same element offset, stride 16, row-major.

pixel 20 20 rgb 19 27 81 tol 2
title As shot: the sky arrives as halves, unchanged
why Look 0 is the colour itself: column 0 of B has a 1 at term 0 (r) and nothing else, and so on for g and b. Pixel (20, 20) is the sky near the top, (0.074, 0.107, 0.318) as halves: 19, 27, 81. Halves made with the wrong field widths, or a buffer of halves read as 32-bit floats, give other numbers altogether.
hint A half is 1 sign bit, 5 exponent bits and 10 fraction bits (Lesson 49, FloatToSmallFloat with 5 and 10); the shaders declare the buffers' elements as float16_t.

pixel 113 200 rgb 96 56 42 tol 2
title Every subgroup grades its own tile, every lane its share
why Pixel (113, 200) is row 51,313 of C: the second pixel of tile 3,207, which a group's last subgroup grades on a GPU of 8 lanes. It is graded only if that subgroup takes its own tile (the group's number times the subgroups a group, plus its own number) and its lanes take elements lane, lane + S, lane + 2S, ... with S the subgroup's size read from gl_SubgroupSize. Measured: a size written in as 32 leaves it black; so does a tile numbered by the group alone, or lanes numbered by gl_LocalInvocationIndex.
hint The tile is gl_WorkGroupID.x times gl_NumSubgroups plus gl_SubgroupID; the loop starts at gl_SubgroupInvocationID and steps by gl_SubgroupSize. The group count is the tiles over the fewest subgroups a group of 64 can hold.

pixel 432 140 rgb 21 31 76 tol 2
title Teal and orange: the hills' shadows turn teal
why The teal and orange look adds (-0.12, 0.03, 0.14) where the light L is 0 and (0.18, 0.00, -0.16) where it is 1, mixed by L: terms 3 (1) and 7 (L) of look 1. The hills at (176, 140) are dark, L 0.12: as shot 43, 24, 50; here 21, 31, 76.
hint Term 7 is the pixel's light L itself: 0.2126 r + 0.7152 g + 0.0722 b, times 1. Each row of A is r, g, b, 1, then each of those times L, L squared and L cubed.

pixel 406 112 rgb 240 134 78 tol 2
title Teal and orange: the glow turns orange
why At (150, 112), in the sun's glow, L is 0.58: nearer the orange end of the mix, red up and blue down. As shot 227, 130, 87; here 240, 134, 78.
hint B's row is the term and its column the look's channel: element (term, 4 x look + channel), at term x 16 + 4 x look + channel.

pixel 176 396 rgb 62 38 61 tol 2
title Faded film: the blacks are lifted
why Look 2 is a lift (0.10, 0.07, 0.12) from term 3, a gain (0.85, 0.82, 0.62) on r, g and b, and -0.15 times each channel times L squared, terms 8 to 10, which softens the highlights. The dark hills at (176, 140): 43, 24, 50 as shot; 62, 38, 61 here.
hint Terms 8, 9 and 10 are r, g and b times L squared: the powers of L are 1, L, L squared, L cubed, each the one before times L.

pixel 406 368 rgb 145 153 166 tol 2
title Noir: the S-curve of the light, a cold grey
why Look 3 is 3 L squared - 2 L cubed (terms 11 and 15), a smooth S from 0 to 1 that darkens the darks and brightens the lights, tinted 0.92, 0.97 and 1.05. At (150, 112), L 0.58: 0.618 before the tint, 145, 153, 166.
hint Term 11 is L squared times 1 and term 15 L cubed times 1: the fourth term of each power is the plain power of L.
