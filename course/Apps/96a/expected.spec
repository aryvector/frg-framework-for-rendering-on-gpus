# Lesson 96, App A: a corridor of tiles, textured late. The target is 512 x 512 (the default). The floor is 4 tiles
# wide and 24 deep, each wall 3 tiles high and 24 deep: 240 tiles, each its own four corners, its coordinate from 0 to 1
# across it. The expected colours and spreads are the reference app's on the course's GPU.
lesson L96a Deferred texturing: a corridor of tiles
render size 512 512
shader Shaders/resolve.frag

requires OpImageFetch
title The second pass reads the G-buffer with texelFetch
why The coordinate, its rates and the place were stored for this pixel, at this pixel's texel of each target. texelFetch reads a texel by its integer address and compiles to OpImageFetch: nothing is filtered, and nothing between two pixels is blended into a coordinate that no tile has.
hint texelFetch of each of the three targets, at the pixel's own integer coordinates, level 0.

forbids OpImageSampleImplicitLod
title Nothing is sampled at a level the GPU works out
why texture() works the level out from how fast the coordinate changes between the pixels of a 2 by 2 block. In a full-screen pass two pixels of a block can be two tiles, and the coordinate jumps from 1 back to 0 between them: the rate says a whole tile in one pixel, and the coarsest level comes back, a seam. textureGrad takes the rates the first pass stored, and compiles to an explicit-level sample.
hint textureGrad(the table's texture, the coordinate, the rate along x, the rate along y), with the stored rates.

pixel 256 40 rgb 63 107 196 tol 3
title Where no tile is, the sky
why No tile covers this pixel: the first pass leaves the 0 its place target was cleared to, and the second pass draws the sky, rgb(63, 107, 196) here, without sampling anything. If the pixel is black, the second pass did not run: its triangle is culled, or does not cover the screen.
hint Read the place first; 0 is the sky, mixed from the zenith to the horizon by the pixel's height.

pixel 400 480 rgb 64 94 153 tol 4
title Each tile wears its own texture
why This pixel is on a near floor tile of material 0, the slate: rgb(64, 94, 153). The tile's corners carry its texture's place in the table, which the allocator gave (the missing material took place 0, so material 0 is at place 1); the first pass stores the place plus 1, so that 0 can mean the sky, and the second pass takes the 1 off. A tile given its material's number, or a place stored without the 1, shows the texture before its own: here the missing material's magenta and black.
hint A tile's place is the one kept when its texture was added. Which pass adds the 1, and which takes it off?

pixel 59 254 rgb 50 122 30 tol 6
title No seam where two tiles meet
why This pixel is on the left wall, on the first texel column of a lime tile, the green of its grid: rgb(50, 122, 30). Its neighbour to the left in its 2 by 2 block is the brick tile before it. Rates taken in the second pass, with dFdx and dFdy of the stored coordinate, see the coordinate jump from 1 to 0 between the two: the rate along x says a whole tile in one pixel, the samples spread across the whole tile, and the pixel comes out pale yellow, the lime's yellow and green blended: a seam along every tile's edge.
hint The rates were taken in the first pass, where a 2 by 2 block is one triangle's: store them, and use the stored ones.

pixel 19 487 rgb 247 242 235 tol 4
title A pixel at a tile's edge reads its own tile's texture
why This pixel is at the near left of the floor, on a white stripe of a candy tile beside a slate one: rgb(247, 242, 235). The index into the table differs from pixel to pixel, and the GPU runs pixels in groups: without nonuniformEXT the compiler may take one pixel's index for the whole group, and here this pixel reads the slate texture, dark blue.
hint materials[nonuniformEXT(index)]: the qualifier, from GL_EXT_nonuniform_qualifier, says the index is not the same across the group.

pixel 315 262 rgb 128 175 160 tol 6
title A far tile reads a coarser level
why Far down the right wall a tile of the teal checker, one texel teal, one cream, covers fewer pixels than texels: each pixel's footprint holds many texels, and only a coarser level, already averaged, gives their colour, rgb(128, 175, 160). Sampled at level 0, the pixel shows the few texels it lands on, darker here.
hint The level comes from the rates: textureGrad with the stored rates, not textureLod at 0.

region 330 160 400 300 spread 0.085 0.115
title The far right wall keeps its lines
why A pixel of the far right wall is long along the wall and short up it: its footprint in the texture is a thin strip. One sample, at the level of the strip's length, averages the plum tiles' thin lines away and leaves pink, and the patch's brightness hardly varies (a spread near 0.04). Several samples along the strip, each at the level of its width, keep the lines: a spread near 0.10. Rates in an 8-bit target lose the small and the negative ones, and the patch is too noisy instead (near 0.14).
hint As many samples as the long side is longer than the short, along the long side, each with the long rate cut by their number. Both rates are stored, at half precision or more.

region 200 290 312 320 spread 0.07 0.12
title The far floor does not shimmer
why Two rows of floor tiles far away: each pixel's footprint is long down the corridor and short across it. Filtered along the right side, the stripes and checkers average to calm colours, a spread near 0.10. Samples spread along the short side, or a vertical rate that is the horizontal one again, read too fine a level along the long side, and the patch is noise: a spread above 0.2.
hint The long side is the longer of the two rates, compared by length; the vertical rate is dFdy, stored beside dFdx.

pixel 191 219 rgb 187 208 75 tol 6
title The samples run along the footprint's long side
why A pixel far down the left wall, on a lime tile: rgb(187, 208, 75), the yellow and the green lines averaged. Its footprint is long along the wall. With the samples spread along the short side, up the wall, each is read from too fine a level along the long side and lands on one green line.
hint Step along the longer rate.

pixel 216 332 rgb 82 114 172 tol 6
title The samples are centred on the pixel
why A pixel of a far slate tile on the floor: rgb(82, 114, 172). The samples are spread along the footprint's long side from half its length before the coordinate to half its length after it. Started at the coordinate itself, they all lie on one side, and the colour is of the texels a little further on, here a darker blue.
hint Sample k of n is at the coordinate plus the step times (k + 0.5 - n / 2).
