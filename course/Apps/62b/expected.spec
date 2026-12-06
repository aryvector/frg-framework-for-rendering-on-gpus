# Lesson 62, App B: a heat map of occupancy. 8 x 7 tiles of 64 x 64 cells; tile i's diamond is centred at ((i % 8) x 64 + 32, (i / 8) x 64 + 32), its corners 28 pixels from the centre. The ramp's bar spans x = 32.5 (t = 0) to 480.5 (t = 1), rows 464 to 496. RunApps runs 2 frames: the counts must start from 0 every frame.
lesson L62b Subgroups as a technique: a heat map of occupancy
render size 512 512 compute
shader Shaders/occupancy.comp
args --frames 2

requires OpGroupNonUniformIAdd
title Each subgroup adds up its full cells in one operation
why subgroupAdd gives every lane of a subgroup the sum of their values, and compiles to OpGroupNonUniformIAdd for a uint: the subgroup's count of full cells in one operation.
hint The extension GL_KHR_shader_subgroup_arithmetic, required; then subgroupAdd of 1 for a full cell and 0 for an empty one, where every lane reaches it.

requires OpGroupNonUniformElect
title One lane of each subgroup adds its subgroup's count
why Every lane of a subgroup holds the same sum. If each added it, the tile would count every full cell once for each lane of its subgroup: one lane adds it, the one subgroupElect picks (OpGroupNonUniformElect).
hint if (subgroupElect()), then the subgroup's sum into its tile's count.

requires OpAtomicIAdd
title The counts are added to atomically
why Many subgroups add to one tile's count at once, 512 of them on this GPU (64 groups of 8 subgroups). A plain += reads, adds and writes, and two subgroups doing it together lose one of the two sums; atomicAdd (OpAtomicIAdd) makes each add whole.
hint atomicAdd(the tile's count, the subgroup's sum).

pixel 32 32 rgb 80 38 111 tol 2
title A quiet tile has its count
why Tile 0 has 709 full cells of 4096: t = 709 / 4096 = 0.173, between the ramp's first two stops. A brighter colour means its count is too high (each lane adding, or counts left from the frame before); a darker one, too low (a subgroup's running total in place of its sum).
hint Start every count at 0 each frame (vkCmdFillBuffer), with a barrier before the dispatch; each subgroup adds subgroupAdd's sum, once.

pixel 288 352 rgb 247 213 124 tol 2
title The fullest tile has its count
why Tile 44, which holds the middle of the warm spot at (300, 340), has 3828 full cells of 4096: t = 0.935, between the last two stops.
hint The tile of a cell is (y / 64) x 8 + x / 64; a group of 8 x 8 never spans two tiles, so a subgroup's cells are all in one.

pixel 46 18 rgb 53 28 75 tol 8
title The diamonds' edges are smoothed by 4 samples
why Pixel (46, 18) lies on the edge of tile 0's diamond: its middle is on the line, and with the standard sample locations (Lesson 25) 2 of its 4 samples are inside. A GPU whose standardSampleLocations is false may cover 1 or 3, and this check may then fail. Resolved by averaging, the pixel is half the diamond and half the background: 58, 29, 82 on this GPU, which averages an _SRGB image's samples as light; 47, 27, 68 where the stored numbers are averaged (measured with UNORM images: Lesson 62, Step 7, run g05). Vulkan says an implementation "should" convert sRGB samples to linear before averaging, so both are allowed, and both are within this check, each 7 from its middle. Drawn with one sample a pixel, the sample is at the pixel's middle, on the line: this GPU counts it outside, and the pixel is the background, 14, 16, 24.
hint ChooseSampleCount of the image's format, 4 wanted; the image and the pipeline both of 4 samples; MakeResolvingColorAttachment into a single-sample image, mode AVERAGE.

pixel 5 5 rgb 14 16 24 tol 1
title The background is cleared as the colour it is written as
why The background is written 0E1018, sRGB bytes. The images are _SRGB: a clear value is light, and the image stores its encoding. Decoded first, it is stored as 0E1018 again: 14, 16, 24. Given as the bytes, it is encoded on top of its own encoding, and comes out lighter.
hint Each channel through SrgbToLinear before it becomes the clear value.

pixel 144 480 rgb 94 42 126 tol 2
title The bar shows the ramp's second stop at a quarter
why The bar's column 144 is t = (144 - 32) / 448 = 0.25, the second stop, 5E2A7E: 94, 42, 126. Brighter means stored sRGB values were given to the shader as light and encoded again; darker, that light was stored without the curve.
hint Decode each stop on the CPU (SrgbToLinear, each channel); the _SRGB image encodes. Exactly one of each.

pixel 256 480 rgb 194 59 91 tol 2
title The middle of the bar is the third stop
why Column 256 is t = 0.5, the third stop, C23B5B: 194, 59, 91.
hint The piece is int(t x 4), at most 3; the fraction past it mixes the two stops around t.

pixel 312 480 rgb 220 112 78 tol 2
title Between two stops the ramp is mixed in light
why Column 312 is t = 0.625, halfway from the third stop to the fourth. Mixed in light and stored with the curve it is 220, 112, 78; mixed as stored numbers, 218, 102, 76: right at every stop and wrong between them (Lesson 46, Step 4).
hint mix() the stops while they are light; the _SRGB image encodes the result once.
