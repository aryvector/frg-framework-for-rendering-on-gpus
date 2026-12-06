# Lesson 96, App B: a mosaic floor, textured late from one BC1 atlas. The target is 512 x 512 (the default). The floor
# is 40 x 40 tesserae, 1600 of them, each its own four corners and two triangles, 3200 triangles: tessera k is
# triangles 2k and 2k + 1. The expected colours are the reference app's on the course's GPU.
lesson L96b Deferred texturing: a mosaic from an atlas
render size 512 512
shader Shaders/resolve.frag

requires OpImageFetch
title The second pass reads the ids with texelFetch
why An id is a whole number in an R32_UINT target, read at the pixel's own texel. texelFetch takes the texel's integer address, and compiles to OpImageFetch. A second pass that reads no id is not rebuilding from a visibility buffer.
hint texelFetch of the usampler2D, at the pixel's own integer coordinates, level 0.

forbids OpImageSampleImplicitLod
title Nothing is sampled at a level the GPU works out
why texture() works the level out from how fast the coordinate changes between the pixels of a 2 by 2 block, and in a full-screen pass a block can hold two tesserae, or a tessera and the grout. The rates are rebuilt from the pixel's own triangle and given to textureGrad, which compiles to an explicit-level sample.
hint textureGrad(the atlas, the coordinate in the atlas, the rate along x, the rate along y).

pixel 256 40 rgb 41 36 31 tol 2
title Where no tessera is, the grout
why No triangle covers this pixel: the first pass leaves the 0 it was cleared to, and the second pass draws the grout, rgb(41, 36, 31), and reads nothing else for it. If the pixel is black, the second pass did not run here: its triangle is culled, or does not cover the screen.
hint Read the id first; 0 is the grout. The full-screen triangle needs a pipeline with no culling.

pixel 299 204 rgb 146 60 27 tol 30
title The first pass adds 1 to the triangle's number
why This pixel is on a terracotta tessera: rgb(146, 60, 27). The first pass writes gl_PrimitiveID plus 1, so that 0 can mean the grout, and the second pass takes the 1 off. Written without the 1, every pixel rebuilds the triangle before its own, and an even triangle's is the tessera before, here a sky-blue one.
hint Which pass adds the 1, and which takes it off?

pixel 195 276 rgb 137 58 25 tol 30
title The second pass takes the 1 off
why This pixel is on a terracotta tessera: rgb(137, 58, 25). With the 1 left on, the second pass rebuilds the triangle after its own, and an odd triangle's is the next tessera, here a sky-blue one.
hint The triangle is the id less 1.

pixel 270 152 rgb 139 83 49 tol 12
title No seam at a tessera's edge
why A far copper tessera, at its edge beside the grout: rgb(139, 83, 49). Its 2 by 2 block holds grout pixels, which never rebuilt a coordinate. Rates taken with dFdx and dFdy of the rebuilt coordinate read those pixels' values, and the level they ask for is not the tessera's: here the colour comes out a lighter copper. Rebuilt one pixel to the right and one pixel down on the pixel's own triangle, the rates are its own wherever its neighbours are.
hint The rates: the rebuild at the pixel's centre plus (1, 0), and plus (0, 1), less the rebuild at its centre, all on this triangle.

pixel 214 481 rgb 125 72 40 tol 12
title The rates are moved into the atlas with the coordinate
why A near copper tessera: rgb(125, 72, 40), its dark grain still to be seen. In the atlas a stone is a quarter of the width and a quarter of the height: the coordinate moves a quarter as far, and so do its rates. Rates left as the stone's own ask for a level two coarser, and the grain blurs to a lighter copper.
hint Both rates times a quarter, as the coordinate is.

pixel 380 162 rgb 54 88 196 tol 8
title A tessera never shows its neighbour's stone
why A far lapis tessera, at its edge: rgb(54, 88, 196). Its stone sits beside another in the atlas. The linear filter reads the texels round the coordinate, at the coarser of the two levels it blends, and at a stone's edge some of them can be the next stone's: here the colour comes out a darker blue. Kept half a texel of that level inside the stone, the coordinate reads only its own.
hint The level the rates ask for, rounded up and clamped to the atlas's last level; half a texel of it in the atlas's terms; clamp the coordinate that far inside the stone's part of the atlas.

pixel 383 135 rgb 35 153 171 tol 8
title The far tesserae read only levels with one stone to a block
why The farthest turquoise tessera: rgb(35, 153, 171). At level 4, 16 by 16, a stone is one block of 4 by 4 texels. A level below that puts more than one stone in a block, which keeps only two colours and the two between them, and the far tesserae there come out mixed with other stones' colours.
hint The atlas has five levels, 256 down to 16, and no more.

pixel 482 504 rgb 230 188 60 tol 8
title No black that the stone does not have
why A near gold tessera: rgb(230, 188, 60). A BC1 block is read in four colours when its first colour, as a 16-bit number, is larger than its second; otherwise in three and black. With the larger colour second, every texel given the code 3 comes out black, rgb(0, 0, 0) or near it.
hint The two colours: the texels' largest in each channel first, their smallest second.

pixel 229 477 rgb 187 116 74 tol 8
title Each texel of a block takes its own code
why A near copper tessera: rgb(187, 116, 74). A block's 16 codes are for texel 4y + x, row by row. Taken column by column, every block is turned about its diagonal, and the grain with it: here a darker copper.
hint Code k is for the texel k mod 4 across and k / 4 down.

pixel 459 492 rgb 203 153 27 tol 8
title The stones keep their colours
why A near gold tessera: rgb(203, 153, 27). A BC1 colour is R5G6B5: red in the top 5 bits, green in the next 6, blue in the low 5. With red and blue the other way round, gold comes out blue. And the atlas is BC1_RGB_UNORM: its numbers are the colours as painted; read as BC1_RGB_SRGB they would be taken through the sRGB curve, and every stone comes out darker.
hint (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3); the atlas's format is VK_FORMAT_BC1_RGB_UNORM_BLOCK.
