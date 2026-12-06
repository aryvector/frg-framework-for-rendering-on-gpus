# Lesson 153 — Cooperative matrices
#
# C = A x B: A holds each pixel's 4 x 4 neighbourhood of a 64 x 128 image (8,192 rows of 16, fp16); B holds sixteen 4 x 4 filters
# (fp16); C is fp32. The image shows four of C's columns, one band each: a blur, 0.5 + an x gradient, 0.5 + a y gradient, a sharpen.
# Columns 4 to 15 each pick one value of A: the app checks them for exact equality, which catches a wrong matrix layout. Two paths
# compute C: a portable shader, and cooperative matrices where the device lists 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope.
# Measured on the course's device, which has no cooperative matrices: the portable path within 2.4e-7 of the CPU, all 98,304 layout
# values exact, no validation errors. THE COOPERATIVE PATH FIRST RAN ON AN AMD RADEON RX 9070 XT (see STATUS): its method checks run here; its results
# need a GPU with VK_KHR_cooperative_matrix (docs/STATUS.md).
lesson L153 Cooperative matrices
render size 256 128
methods compute

requires OpCooperativeMatrixMulAddKHR
title The tile is multiplied by the matrix hardware
why One coopMatMulAdd: 16 x 16 x 16 = 4,096 multiply-adds, done by the whole subgroup together.
hint coopMatMulAdd(a, b, c) with coopmat types for A, B and the accumulator.

requires OpCooperativeMatrixLoadKHR
title Tiles are loaded cooperatively
why The subgroup loads a 16 x 16 tile together; each invocation's share of it is the implementation's business.
hint coopMatLoad with the element offset of the tile's first row, a stride of 16, and gl_CooperativeMatrixLayoutRowMajor.

requires OpCooperativeMatrixStoreKHR
title And the result stored the same way
why coopMatStore writes the 16 x 16 tile of C back, row-major, stride 16.
hint coopMatStore(c, buffer, tile x 256, 16, row-major).

pixel 3 3 rgb 41 41 41 tol 1
title Inside a dark square, the blur is the square's value
why 0.25 + the ramp's 0.0095 - 0.1 = 0.1595: every tap of the 4 x 4 box sees the same square. 41 of 255.
hint Wrong here and everywhere: B is read transposed — element (k, n) is at k x 16 + n.

pixel 8 3 rgb 141 141 141 tol 1
title At the square's edge, the blur averages both sides
why The neighbourhood from x = 7 to 10 spans the edge at x = 8: one column dark, three light.
hint A shifted pattern: A's rows are offset — row r starts at element r x 16.

pixel 72 3 rgb 193 193 193 tol 1
title The x gradient finds the vertical edge
why Right half minus left half, over 8: 0.5 + the jump, 193.
hint Near 129: the gradient's taps are the wrong way round, or the filter is not column 1.

pixel 131 8 rgb 191 191 191 tol 1
title The y gradient finds the horizontal edge
why Lower half minus upper half at the edge at y = 8: 191.
hint Near 128: the filter is not column 2.

pixel 200 3 rgb 215 215 215 tol 1
title The sharpen overshoots at the edge
why The inner 2 x 2 weighs 0.5 each, the ring -1/12 each: at an edge it overshoots the light side. 215.
hint Near 141, like the blur: the sharpen's weights are not being used.

region 0 0 64 128 mean 0.49 0.51
title The blur keeps the image's mean
why The box's weights sum to one: the band averages 0.5016.
hint Off: the weights or their sum.
