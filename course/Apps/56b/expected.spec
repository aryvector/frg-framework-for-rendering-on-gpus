# Lesson 56, App B: life on a torus. 121 x 121 cells, 4 pixels each, on a 512 x 512 target: the board at (14, 14).
# 65 frames: frame k shows generation k, so the last frame shows generation 64, checked against the CPU's.
lesson L56b The dispatch model: life on a torus
render size 512 512 compute
shader Shaders/life.comp
args --frames 65

requires OpImageWrite
title The next generation is written as a storage image
why The shader's result, the next generation and the picture, can leave it only through imageStore: OpImageWrite in the compiled shader.
hint imageStore(next, the cell, uvec4(age, 0, 0, 0)) and imageStore(picture, the cell, the colour).

pixel 2 2 rgb 46 158 91 tol 1
title The GPU's generation 64 matches the CPU's, cell for cell
why The frame around the board is the verdict of the check the app makes at frame 64: green when every one of the 14641 cells of the GPU's generation 64, read back, has the age the CPU's own run gives it; red when any differs; grey when the check has not run. A count is right exactly or not at all: no tolerance (Lesson 53).
hint At the start of frame 64, ReadBack layer 0 of the state, compare every cell with the CPU's generation 64, and clear the target to 2E9E5B for a match, D62828 for a mismatch, 4C566A before the check.

region 14 14 498 498 mean 0.14 0.18
title The board shows a late generation, not generation 0
why Generation 0 has 30 cells in 100 alive, and its board is bright (a mean brightness near 0.33); by generation 64 the cells have thinned to about one in ten (0.161 here). If each frame does not read the generation the frame before wrote, the board never gets old.
hint Frame k reads layer k % 2 and writes the other: the ring's SlotFor(frame.Index()) picks the descriptor set, one dispatch a frame.

pixel 59 207 rgb 106 76 147 tol 1
title A still life has lived 32 generations or more
why Cell (11, 48) belongs to a block, four cells that never change, and its age has been carried from layer to layer, plus one each generation, for 32 or more: purple. If the shader reads and writes the same layer, cells see neighbours from two generations at once and the board is not Life any more.
hint Two views of the state image, each of one layer: layer 0 and layer 1, never the same one twice. Set 0 reads the view of layer 0 and writes the view of layer 1; set 1 the other way.

pixel 495 131 rgb 215 38 61 tol 1
title The last column of cells is computed
why 121 is not a multiple of 8: 15 groups reach column 119, so a row needs 16, the last with one cell. Cell (120, 29) is red at generation 64: alive 8 to 31 generations. Rounded down, column 120 is never painted (black on this GPU) and never computed.
hint DispatchFor of 121 x 121 for groups of 8 x 8 is 16 x 16.

pixel 151 495 rgb 240 138 75 tol 1
title The last row of cells is computed
why Cell (34, 120), in the last row, is orange at generation 64: alive 3 to 7 generations. Rows are dispatched like columns; rounded down on y, row 120 is never painted.
hint The group count has a y as well as an x, and both round up.
