# Lesson 102, App A: a cobbled street under one lamp. The target is 512 x 512 (the default); the lamp hangs 260 pixels
# over (300, 228) and its pool of light is 210 pixels in radius. The expected colours are worked out from the README's
# numbers, and the reference app drew them on the course's GPU with the rates emulated. Every pixel checked is one whose
# colour the specification pins down on any GPU: the rates are the ones every GPU with the extension must offer
# (1 x 1, 2 x 1, 2 x 2), and each colour depends only on where the fragment's centre is (gl_FragCoord).
lesson L102a Variable rate shading: a street under a lamp
render size 512 512 compute
shader Shaders/rates.comp

requires OpImageWrite
title The rates are written into the rate image with imageStore
why The rate image is a storage image, and a compute shader writes a storage image with imageStore, which compiles to OpImageWrite. Nothing else writes it: what a new image holds is not defined, so a tile no invocation writes has no rate anyone chose.
hint One invocation for each tile: imageStore(rates, tile, uvec4(code)), the code in the texel's first component.

requires OpImageQuerySize
title The decision asks the rate image's size
why A group of 8 x 8 invocations covers 8 x 8 tiles, and a target whose tiles are not a multiple of 8 across or down leaves invocations past the last tile. imageSize gives the image's size, OpImageQuerySize, and each invocation past it returns before it stores.
hint if (any(greaterThanEqual(tile, imageSize(rates)))) return; at the start of main.

pixel 338 208 rgb 243 205 159 tol 3
title In the lamp's pool, every pixel is shaded on its own (1 x 1)
why Pixel (338, 208) is on a stone near the middle of the pool, where the beam is bright: its tile's code is 0, 1 x 1, and the pixel takes the stone's grain at its own centre, +1 there, 243, 205, 159. Shaded 2 x 1 the grain would be +0.5 (208, 176, 136); 2 x 2, 0 (186, 157, 122).
hint A tile whose brightest point gets at least 0.30 of the lamp's light is 0, 1 x 1. In the fragment shader, a code of 0 makes a fragment area of 1 x 1: the pixel's own centre.

pixel 472 181 rgb 61 55 52 tol 3
title At the edge of the light, two pixels across share one shading (2 x 1)
why Pixel (472, 181) is on a stone in a tile at the edge of the pool, whose brightest point gets between 0.04 and 0.30 of the light: 2 x 1, code 4. Its fragment area's centre is on a whole number across, where the grain is 0, and on a pixel's centre down, where it is -1 on this row: the grain is -0.5, and the pixel 61, 55, 52. At 1 x 1 the grain here is 0 (71, 64, 60); at 2 x 2, 0 (72, 65, 61); at 1 x 2, the width and the height swapped, +0.5 (82, 74, 69).
hint 2 x 1 is a width of 2 and a height of 1: (log2(2) << 2) | log2(1), which is 4. The emulation reads the width from bits 2 and 3 of the code and the height from bits 0 and 1.

pixel 142 6 rgb 27 28 36 tol 2
title In the dark, each 2 x 2 area is shaded once
why Pixel (142, 6) is on a stone far from the lamp, lit by the moonlight alone, in a tile at 2 x 2, code 5. The centre of its fragment area is on whole numbers both ways, where the grain is 0: 27, 28, 36. At 1 x 1 the grain makes it 35, 36, 47; at 2 x 1, 31, 32, 42.
hint Light below 0.04 of the lamp's: (1 << 2) | 1, which is 5. The fragment area's centre is (floor(position / size) + 0.5) x size.

region 288 432 296 440 spread 0 0.005
title In the dark, a stone's pixels are one colour
why Pixels (288, 432) to (295, 439) are all on one stone in the dark, at 2 x 2. Lit by the moonlight alone, a stone is one colour but for its grain, and every fragment area's centre is on whole numbers, where the grain is 0: the 64 pixels do not scatter (0.0007 measured, from rounding). Shaded 1 x 1, the grain scatters them by 0.027.
hint Every tile of the dark must be written as 2 x 2, and every pixel of a fragment area must take the colour worked out at the area's centre.

pixel 464 268 rgb 103 92 84 tol 3
title A tile the light only touches is decided by its brightest point
why Tile (58, 33), pixels 464 to 471 across and 264 to 271 down, is on the right edge of the pool: its corner nearest the lamp gets more than 0.30 of the light, its centre less. The beam never rises as u grows, so the tile's brightest point is the one nearest the lamp, and it decides: 1 x 1, and pixel (464, 268) is 103, 92, 84. Decided by the tile's centre, the tile is 2 x 1 and the pixel 88, 78, 73.
hint The point of the tile nearest the lamp: clamp the lamp's foot to the tile's square, from tile x 8 to tile x 8 + 8, then measure u from there.

pixel 385 357 rgb 51 44 37 tol 3
title The stone's normal is unit length (Lesson 09)
why Pixel (385, 357) is on the slope of a dark stone that faces the lamp (N . L is 0.93), away from its glint: (N . H) to the 32nd is 0.06, and the pixel 51, 44, 37. Without normalize, the dome's normal, (2 x 6 x local / 14^2, 1), is 1.19 long there, and its N . H to the 32nd is 17: the pixel turns white. A dot product is a cosine only of two unit vectors (Lesson 09, Step 7).
hint N = normalize(vec3(2.0 * kDome * local / (kStone * kStone), 1.0)), and L and H normalized too.

pixel 166 300 rgb 195 167 135 tol 3
title The highlight is Blinn's, with the halfway vector (Lesson 09)
why Pixel (166, 300) is on a stone at the left of the pool, at the edge of its glint ((N . H) to the 32nd is 0.66): 195, 167, 135. The highlight is pow(max(N . H, 0), 32) with H halfway between the light and the camera; Phong's reflected vector in its place gives a smaller glint, and this pixel 163, 139, 115.
hint H = normalize(L + V), V = (0, 0, 1): the camera looks straight down.

pixel 257 239 rgb 192 163 122 tol 3
title The highlight is the lamp's colour, added after the stone's (Lesson 09)
why Pixel (257, 239) is in a glint near the lamp: 192, 163, 122. The highlight is the light itself, reflected: it is added to the lit stone, (moonlight + N . L x light) x albedo, and not tinted by the albedo. Multiplied by the albedo it is 121, 100, 75.
hint colour = (moon + max(N . L, 0) x light) x albedo + pow(max(N . H, 0), 32) x light x 0.5.

pixel 298 224 rgb 204 175 131 tol 3
title The beam comes from its 1D image, u from 0 to 1 (Lesson 48)
why Pixel (298, 224) is on the mortar 3.8 pixels from the point under the lamp: u is 0.018, where the beam is at its brightest, and the pixel 204, 175, 131. A 1D image is read at a coordinate from 0 to 1 across its 256 texels; read at u x 256, every point is past the last texel, clamped to it, and the beam there is 0: the pixel is 11, 11, 16.
hint textureLod(beam, distance(p, lamp.foot) / lamp.radius, 0.0).r, in the fragment shader and in the decision alike.
