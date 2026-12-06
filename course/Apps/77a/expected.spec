# Lesson 77, App A: one gradient in three formats. The target is 512 x 512 (the default); the picture covers it.
# Rows from the top: R32G32B32A32_SFLOAT (y 16 to 175), R8G8B8A8_UNORM (184 to 343), BC1_RGB_UNORM_BLOCK (352 to 511).
lesson L77a Bandwidth as the limit: one gradient, three formats
render size 512 512 compute
shader Shaders/read.comp

requires OpImageFetch
title The read takes each texel as it is stored
why texelFetch reads one texel by its whole-number coordinates, as the image holds it, with no filtering: what a run then costs is the texel's bytes and the shader's few adds, nothing a sampler adds. It compiles to OpImageFetch; texture and textureLod compile to a sampling instruction instead.
hint texelFetch(source, the texel's coordinates, level 0): 64 of them a cell, each added in as red + green + blue.

pixel 100 82 rgb 34 13 241 tol 1
title The wide row gives the gradient back
why Picture pixel (100, 82) is texel (676, 1064) of the R32G32B32A32_SFLOAT image, where the gradient is 0.1338, 0.0502, 0.9462: stored by the picture as 34, 13, 241. Another colour means a texel's four floats are not red, green, blue and 1, in that order, or the panel reads another texel.
hint 16 bytes a texel: the three floats and 1.0, texel after texel, row after row. In the panel, picture pixel (16 + i, 16 + j) is texel (8 i + 4, 16 j + 8).

pixel 100 250 rgb 34 13 241 tol 1
title The packed row is the gradient rounded to 8 bits
why The same texel in the R8G8B8A8_UNORM image: FloatToUnorm of 0.1338, 0.0502 and 0.9462 with 8 bits is 34, 13 and 241, which the shader reads back as 34/255 and the rest, and the picture stores as they were. Much darker means the bytes were read through the sRGB curve: an image made _SRGB decodes what it reads.
hint R8G8B8A8_UNORM, each channel Formats::FloatToUnorm(value, 8), alpha 255. A UNORM image gives back what it stores, over 255.

region 288 184 496 312 mean 0.49 0.51
title What 8 bits lose is centred on grey
why The loss panel draws 0.5 + 16 times what the format lost, around grey. Rounded to the nearest, a value lands as often a little above as a little below, so the loss averages grey: 0.4997 here. Cut off instead, every value loses up to a 255th, half of one on average, and the panel averages 0.4687.
hint Formats::FloatToUnorm rounds to the nearest (Lesson 49); a cast of value times 255 to a whole number cuts the fraction off.

pixel 215 360 rgb 233 204 60 tol 3
title The BC1 row is made of four-colour blocks
why Picture pixel (215, 360) is texel (1596, 136) of the BC1 image. Its block's two colours are (29, 51, 8) and (28, 50, 7) in their 5, 6 and 5 bits, and its code is 3: with color0 > color1 that is (color0 + 2 × color1) / 3, by Lesson 51's rule 233.1, 203.7 and 60.3 of 255, and this GPU read 233, 204, 60 (it decodes to whole 255ths, within 1.4 of the rule: Lesson 51, Step 5). Packed with the two colours the other way round, the block has three colours and black, and code 3 is the black. A copy that fills only part of the image leaves this texel as the GPU's memory happened to be.
hint color0, the largest of each channel, is packed first: PackBc1Block(color0, color1, codes). 8 bytes a block of 4 x 4, blocks row after row; the copy's extent is the image's, in texels: MakeBufferImageCopy of the image's description gives it.

region 288 352 496 480 spread 0.03 0.09
title What BC1 loses stays within its blocks' colours
why Each texel of a block takes the nearest of the block's four colours, so what BC1 loses is small and even: the loss panel scatters by 0.0655 here. Packed with color0 and color1 the other way round, a block switches to three colours and black, and its codes point at the wrong ones: 0.2216.
hint color0, the largest of each channel, must be packed first: PackBc1Block(color0, color1, codes), color0 > color1 for four colours (Lesson 51, Step 4).

pixel 151 323 rgb 94 129 172 tol 0
title RGBA8's bytes bar reaches a quarter
why The bars are bytes a texel: LevelBytes of the level over its texels, 16 for RGBA32F, 4 for RGBA8, 0.5 for BC1. RGBA8's bar is 448 × 4 / 16 = 112 pixels, x 40 to 151. Taken as a block's bytes over 16 for every format, RGBA8's would be a quarter of a byte, 7 pixels.
hint Bytes a texel: Formats::LevelBytes of FindFormat's FormatInfo and 2048 x 2048 x 1, divided by 2048 × 2048, as a double. An uncompressed format's block is one texel.

pixel 53 491 rgb 94 129 172 tol 0
title BC1's bytes bar reaches a thirty-second
why BC1 is 2097152 bytes for 4194304 texels: half a byte each, a bar of 448 × 0.5 / 16 = 14 pixels, x 40 to 53. Divided as whole numbers, 2097152 / 4194304 is 0, and the bar is gone.
hint Turn the bytes into a double before the division.

pixel 54 491 rgb 30 34 42 tol 0
title BC1's bytes bar stops at a thirty-second
why Half a byte a texel draws 14 pixels and no more. A BC1 block's 8 bytes taken as a texel's would draw 224: a block holds 16 texels.
hint LevelBytes counts blocks (BlockCount, Lesson 51); divide by the texels, not by the blocks.

pixel 23 160 rgb 163 190 140 tol 0
title The wide read summed every texel
why A time means something only if the run did the work: the tile is green when every one of the 65536 sums read.comp wrote matches the CPU's (192 values each, to within 1e-4 a value). A read that skips texels, or leaves cells unread, is fast and wrong, and its tile is red.
hint Each invocation reads all 64 texels of its cell, 8 rows of 8; 256 x 256 cells need 32 x 32 groups of 8 x 8.

pixel 23 328 rgb 163 190 140 tol 0
title The packed read summed every texel
why The same check for the RGBA8 image: the CPU's sums use the bytes it stored, over 255, so they match to within 1e-4 a value. Every sum was made NaN before the first run, so a cell no run wrote cannot pass with another format's sum.
hint Every cell, every texel of it; the sums buffer Invalidated before the CPU reads it.

pixel 23 496 rgb 163 190 140 tol 0
title The BC1 read summed every texel
why The same check for BC1: the CPU's sums decode each block by Lesson 51's rule, and a GPU rounds its decoding its own way, so each value may differ by 2 of 255 (the largest difference of a sum here was 0.5486, of 1.506 allowed).
hint As for the others: all 64 texels of each cell, every cell.
