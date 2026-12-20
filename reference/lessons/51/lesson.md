lesson: 51
title: Compressed formats
emoji: 🧱
kind: Engine
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps, each checked.
shape: 4

# Warm-up

One fixit from Lesson 50, about ten minutes. A colleague's renderer turns shadows off on every machine: before you open
a hint, write down which call it asks about the depth formats, and how many bits that call's answer holds.

@fixit 50a

# Before you start

@outcome
Images stored a block at a time: how their sizes are counted, which compressed formats every device must have, what is
inside a BC1 block, and the rules a copy into one must keep. The framework gains `Compressed.hpp`'s eight functions:
sizes in blocks and bytes, the block rules of a copy, the families and whether a device has one, and a BC1 block packed
and decoded. 10 tests, 4 of which need a GPU.

**Time:** about two hours. Ten minutes of warm-up, thirty of reading with measurements, then four steps, each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A block, not a texel {background}

A picture of 1000 by 600 texels in `R8G8B8A8_UNORM` takes 2400000 bytes, four a texel. A *compressed format* stores the
same picture in fewer bytes, so a texture costs less memory and less copying. It gives up storing texels one by one: it
stores *texel blocks*, small squares of texels kept together in a fixed number of bytes. [Lesson 49](lesson:49#step-1),
Step 1 named the texel block: in an uncompressed format, one texel's bytes. Lesson 49's `FormatInfo` (given) has two
members for it. `blockBytes` is its size in bytes, which Lesson 49 read as one texel's bytes (Step 11). `blockExtent`,
new here, is its size in texels (1 x 1 x 1 for an uncompressed format).

Vulkan's core compressed formats come in three [[families]]. BC (BC1 to BC7), and ETC2 and EAC, store blocks of 4 by
4 texels; ASTC's blocks go from 4 by 4 up to 12 by 12, and always take 16 bytes. BC1 stores 4 by 4 texels in 8
bytes. The picture in five formats, one level and the whole mip chain (Lesson 26: the picture and its halvings, down to
1 by 1), as this lesson's `LevelBytes` and `ImageBytes` (Step 8) count them:

@terminal renders/make.out 1-7

BC1 is 8 times smaller than `R8G8B8A8_UNORM`, half a byte a texel; BC7 4 times, a byte a texel. ASTC's 12 by 12 block
holds 144 texels in 16 bytes, so the level is 35.71 times smaller, not 36, because 1000 is not a multiple of 12. An
image whose sides are not multiples of the block still takes whole blocks:

@figure blocks

## Step 2 · The smallest levels still take a block {background}

A mip chain halves down to 1 by 1 (Lesson 48's `MipExtent`), but a block cannot be cut. BC1's chain of 16 by 16:

@terminal renders/make.out 8-13

Levels 3 and 4, 2 by 2 and 1 by 1, take 8 bytes each, as level 2 does. Vulkan points to the Khronos Data Format
Specification 1.4.0 for BC1. That specification gives an image of w by h the size ⌈w / 4⌉ × ⌈h / 4⌉ × the block's
bytes (⌈ ⌉ rounds up). So a buffer that holds a whole compressed image is the sum of every level's blocks, and each
level starts where the ones before it end.

## Step 3 · Three families, one promise {background}

[Lesson 50](lesson:50#step-4), Step 4 met the promise: every device has every format of at least one [[family]]. The
specification says "The VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT, VK_FORMAT_FEATURE_BLIT_SRC_BIT and
VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT features must be supported in optimalTilingFeatures for all the
formats in at least one of" three tables: BC; ETC2 and EAC; ASTC LDR. LDR (low dynamic range) means values from 0 to 1.
The table lists ASTC's UNORM and SRGB formats, not its `_SFLOAT_BLOCK` ones, which are HDR (high dynamic range, values
past 1: [Lesson 49](lesson:49#step-4), Step 4). On this machine's GPU, lavapipe (Mesa 25.2.8, `llvmpipe (LLVM 21.1.7,
256 bits)`, which runs on the CPU):

@terminal renders/make.out 14-21

@figure families

This GPU has the BC [[family]] whole and no format of the other two: an ETC2, EAC or ASTC texture cannot even be sampled
here ("0 with any"). The next lines list BC1's features: the three, the two copy features, and `0x400000000000`, a
Vulkan 1.4 bit that `FormatFeatureNames` writes as a number ([Lesson 50](lesson:50#step-3), Step 3).

The last line is about blits. The destination of a blit, a copy that may scale and filter ([Lesson 29](lesson:29),
Step 1), needs `BLIT_DST`. None of the 76 compressed formats of the format table has it: the three families' 54,
ASTC's 14 HDR formats, and 8 PVRTC formats (an extension's, [Lesson 50](lesson:50#step-4), Step 4). So on this GPU no
blit can write a level of a compressed image; this lesson copies each level from a buffer (Step 6).

## Step 4 · Inside a BC1 block {background}

BC1 (S3TC's DXT1) is simple enough to read by hand. Its 8 bytes are two colours and 16 two-bit codes:

@figure bc1_layout

Each colour is a 16-bit number in R5G6B5: "the R channel in the high 5 bits, G in the next 6 bits and B in the low 5
bits" (the Data Format Specification). Red 31 of 31, green 0, blue 0 is `0xF800`. Each texel's code picks one of four
colours made from the two:

| The two colours, as 16-bit numbers | code 0 | code 1 | code 2 | code 3 |
|---|---|---|---|---|
| color0 > color1 | color0 | color1 | (2 × color0 + color1) / 3 | (color0 + 2 × color1) / 3 |
| color0 ≤ color1 | color0 | color1 | (color0 + color1) / 2 | black |

"Arithmetic operations are done per component, and BLACK refers to an RGB color where red, green, and blue are all
zero." In `BC1_RGBA_UNORM_BLOCK` that black is also transparent, alpha 0; every other texel has alpha 1. The order of
the two colours picks the mode, so the mode costs no bits.

## Step 5 · Measured: what the GPU decodes {background}

An image of 32 by 32 holds 64 random BC1 blocks, 44 of them three-colour. A shader's `texelFetch` reads it back
texel by texel (one texel at whole-number coordinates, no filtering), beside this lesson's
`DecodeBc1Block` (Step 11), which works Step 4's table in exact arithmetic:

@terminal renders/make.out 22-31

637 of the 3072 colour numbers are the same, and none is more than 1.397 of 255 from the exact rule: this GPU decodes to
whole 255ths (3072 of 3072) and rounds its own way. Alpha is exactly the rule's, 1024 of 1024. So a test of what a GPU
decodes allows a little. This lesson's allows 2 of 255, wider than the 1.397 measured here. It is narrow enough that a
texel decoded from the wrong code or the wrong colour shows, unless the block's two colours are almost the same.

@details Deeper: other GPUs' rounding
The Data Format Specification's S3TC chapter notes "an analysis of the precise conversions performed by a range of
real-world GPU hardware", Fabian Giesen's. No hardware GPU was measured for this lesson: the numbers above are
lavapipe's.
@end

## Step 6 · Copies move whole blocks {background}

A copy between a buffer and a compressed image names its region in texels, as every copy does. A `VkBufferImageCopy`
holds where in the buffer (`bufferOffset`; `bufferRowLength` and `bufferImageHeight`, 0 for packed tight), which level
and [[layers]] (`imageSubresource`), and where in the image (`imageOffset`, `imageExtent`), as [Lesson 48](lesson:48),
Step 7 showed. For a compressed image, those texels must fall on whole blocks. Nine copies into BC1 images, each
recorded with plain `vkCmdCopyBufferToImage`, beside this lesson's `CopyRegionProblems` (Step 9); each column gives the
last number of each rule's VUID:

@terminal renders/make.out 32-43

The run is set up as the tests set theirs up: the messenger's callback answers `VK_TRUE`, so a call the validation
layer reports stops in the layer (Lesson 10, Step 5). The layer, 1.4.357 as the second line says, objects to the same
five regions as `CopyRegionProblems`, and passes the same four. The rules, for `vkCmdCopyBufferToImage`:

| VUID number | The rule |
|---|---|
| 07274, 07275, 07276 | `imageOffset`'s x, y and z are multiples of the block's width, height and depth |
| 00207, 00208, 00209 | `imageExtent`'s width, height and depth are too, unless the region reaches the edge of the level |
| 09106, 09107 | `bufferRowLength` is a multiple of the block's width, `bufferImageHeight` of its height |
| 07975 | `bufferOffset` is a multiple of the block's bytes, for a format without depth or stencil |

07274's text ends with the rule: "imageOffset.x must be a multiple of the texel block extent width of the VkFormat of
dstImage".
The last region breaks two rules, 00207 and 00208: 6 is not a multiple of 4, and 0 + 6 does not reach 10, across and
down. The layer named 00207 alone; the test that compares the two asks only whether each objects to a region.

[Lesson 48](lesson:48#step-11)'s `MakeBufferImageCopy` copies a whole level from the corner, packed tight. A whole level
reaches its edges, so its regions keep every rule but the offset in bytes, which is the caller's. Whole levels' bytes
added up, as Step 2 counts them, keep 07975; small levels counted in texels do not.

@details Deeper: one more rule, 07738
VUID-vkCmdCopyBufferToImage-imageOffset-07738 asks every copy to respect the queue family's
`minImageTransferGranularity`, which "has a unit of compressed texel blocks for images having a block-compressed
format". A queue that does graphics or compute "must report (1,1,1)", so for the queues the framework uses it says no
more than the block rules do. The layer reported it for none of the nine, and `CopyRegionProblems` does not ask the
queue family. `vkCmdCopyImageToBuffer` has the same block rules under the same numbers.
@end

# Part 2 · Where the code goes

## Step 7 · One new file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Formats/Compressed.cpp` (new) | the eight functions of `Compressed.hpp` | 8 to 11 |

`Compressed.hpp` is given, with `CompressionFamily`, in `namespace FRG::Formats`. The new file starts as
`frg/src/README.md` shows:

- the module's `Pch.hpp`, the file's own header and the headers it uses;
- `using namespace` lines for `FRG::Core` (for `Result`, `Error` and `NameOf`) and `FRG::Resources` (for `ImageDesc`,
  `MipExtent` and `ExtentOf`);
- then its definitions inside `namespace FRG::Formats`.

Run `TestEngine.bat 51` from the `frg` folder before writing anything. All 10 tests wait, for eight functions:

@terminal sim/step-0.txt 27-42

# Part 3 · Build it

## Step 8 · Sizes in blocks and bytes {quick sim=8} `VkExtent3D BlockCount(const FormatInfo& format, VkExtent3D extent) noexcept;   VkDeviceSize LevelBytes(const FormatInfo& format, VkExtent3D extent) noexcept;   Core::Result<VkDeviceSize> ImageBytes(const Resources::ImageDesc& desc);`

Three sizes, counted in blocks (Steps 1 and 2): the blocks that cover an extent, the bytes of one level of one
[[layer]], and the bytes of a whole image. `FindFormat` ([Lesson 49](lesson:49#step-11), Step 11) gives a format's
`FormatInfo`, or null for a format its table has not. An `ImageDesc` ([Lesson 26](lesson:26), Step 16) describes an
image; a new one is 2D, `R8G8B8A8_UNORM`, one level, one [[layer]]. `Result<T>` is Lesson 10's: a value, or an
`Error` with a code and a detail.

```
const FormatInfo& bc1 = *FindFormat(VK_FORMAT_BC1_RGB_UNORM_BLOCK);   // blockExtent 4 x 4 x 1, blockBytes 8
VkExtent3D blocks = BlockCount(bc1, {10u, 10u, 1u});                  // 3 x 3 x 1: 10 texels take 3 blocks of 4
VkDeviceSize level = LevelBytes(bc1, {10u, 10u, 1u});                 // 72: 3 x 3 x 1 blocks of 8 bytes
ImageDesc desc;                                                       // 2D, R8G8B8A8_UNORM, 1 level, 1 layer
desc.format = VK_FORMAT_BC1_RGB_UNORM_BLOCK;                          // BC1 from here on
desc.extent = {16u, 16u};                                             // 16 x 16; its depth stays 1
desc.mipLevels = 5u;                                                  // 16, 8, 4, 2 and 1 across: the whole chain
Result<VkDeviceSize> chain = ImageBytes(desc);                        // 184: 128 + 32 + 8 + 8 + 8, Step 2
desc.arrayLayers = 6u;                                                // six layers, each a whole chain
Result<VkDeviceSize> six = ImageBytes(desc);                          // 1104: 6 x 184
desc.format = VK_FORMAT_D24_UNORM_S8_UINT;
Result<VkDeviceSize> both = ImageBytes(desc);
    // InvalidArgument: "VK_FORMAT_D24_UNORM_S8_UINT holds depth and stencil: each aspect is copied apart,
    //                   in a format of its own"
```

**The contract.** `BlockCount` divides each of width, height and depth by the block's own side, rounded up.
`LevelBytes` is the three counts multiplied together and by `blockBytes`, in 64 bits. `ImageBytes` adds, for each
level, `LevelBytes` of that level's extent times `arrayLayers`.

A level's extent is `MipExtent(ExtentOf(desc), level)` ([Lesson 48](lesson:48#step-9), Step 9: each side halved per
level, never below 1). An uncompressed format's block is 1 x 1 x 1, so the same code serves it. A format with both a
depth and a stencil component is refused, as in the trace: a copy [[moves]] one aspect at a time
([Lesson 49](lesson:49#step-7), Step 7). Further cases:

| Call | Result |
|---|---|
| `BlockCount` of `ASTC_12x10_UNORM_BLOCK`, 13 x 11 x 1 | 2 x 2 x 1: the height, 11, in blocks 10 high |
| `LevelBytes` of `ASTC_12x10_UNORM_BLOCK`, 13 x 11 x 1 | 64: 4 blocks of 16 bytes |
| `LevelBytes` of `BC7_UNORM_BLOCK`, 16 x 8 x 1 | 128 |
| `LevelBytes` of BC1, 1 x 1 x 1 | 8: one whole block |
| `LevelBytes` of BC1, 8 x 8 x 4 | 128: 2 x 2 x 4 blocks, a block being 1 deep |
| `BlockCount` and `LevelBytes` of `R8G8B8A8_UNORM`, 10 x 7 x 3 | 10 x 7 x 3, and 840 |
| `LevelBytes` of `R32G32B32A32_SFLOAT`, 32768 x 32768 x 1 | 17179869184: 16 GiB, more than 32 bits hold |
| `ImageBytes`, `R8G8B8A8_UNORM` 4 x 2, 3 levels | 44: 4 bytes x (8 + 2 + 1) texels |
| `ImageBytes`, 3D `R8_UNORM` 4 x 4 x 4, 3 levels | 73: 64 + 8 + 1, the depth halved too |
| `ImageBytes`, `D32_SFLOAT`, then `S8_UINT`, 16 x 16 | 1024, then 256: one aspect each, sized like any other format |
| `ImageBytes`, `G8_B8R8_2PLANE_420_UNORM` | `InvalidArgument`: `the format table has no VK_FORMAT_G8_B8R8_2PLANE_420_UNORM` |

@byhand
Q: A `BlockCount` that divides without rounding up. What are `blocks` and `chain`?
A: 2 x 2 x 1, and 168: 128 + 32 + 8 + 0 + 0. The two smallest levels are 0 blocks, and the 10 x 10 level loses its edge.
Q: A `LevelBytes` that multiplies in `uint32_t` and turns the product into a `VkDeviceSize` at the end. The 16 GiB case?
A: 0. The product is 2 to the 34, and 32 bits keep only what is below 2 to the 32, without a word.
Q: An `ImageBytes` that sizes every level as level 0. What is `chain`?
A: 640: 5 x 128.
Q: An `ImageBytes` that refuses any format with a depth or a stencil component. `D32_SFLOAT`, 16 x 16?
A: `InvalidArgument`, where the test expects 1024. Only a format with both is refused: one aspect is one format.

**Also required.** For a format `FindFormat` has not, `ImageBytes` returns `InvalidArgument` with `the format table
has no ` and the format's `NameOf` (`Core/VkNames.hpp`, given: it names any `VkFormat`). The tests read the error
codes, not the words: the words are checked only by reading.

**Write** the three functions, in the new file.

@details Need a reminder? Integers that wrap
An unsigned integer keeps only its low bits: a `uint32_t` holds 0 to 4294967295, and a product past that loses the
rest without a word. `VkDeviceSize` is a `uint64_t`. In `a * b * c`, each `*` is worked in the wider of its two
operands' types, from left to right.
@end

@nudge
Which component letters say "depth" and "stencil" in a `FormatInfo`, and how many of its `components` are filled in?

@mine

@seen Two: the block counts, and the sizes of whole images.

## Step 9 · The block rules of a copy {think sim=9} `std::vector<std::string> CopyRegionProblems(const Resources::ImageDesc& image, const VkBufferImageCopy& region);`

`CopyRegionProblems` checks a copy region against Step 6's rules for the image's block, and names every rule it
breaks, one message each, ending with the rule's VUID. A region is plain data, so nothing here calls Vulkan.

```
ImageDesc image;                                                      // 2D, R8G8B8A8_UNORM, 1 level, 1 layer
image.format = VK_FORMAT_BC1_RGBA_UNORM_BLOCK;                        // blocks of 4 x 4 x 1, 8 bytes each
image.extent = {16u, 16u};                                            // 16 x 16: 4 x 4 blocks
VkBufferImageCopy region{};                                           // every member 0
region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};   // colour, level 0, from layer 0, 1 layer
region.imageExtent = {16u, 16u, 1u};                                  // the whole level, from (0, 0, 0)
std::vector<std::string> whole = CopyRegionProblems(image, region);  // empty: every rule kept
region.imageOffset = {2, 0, 0};                                       // x 2: half a block in
region.imageExtent = {6u, 4u, 1u};                                    // 6 x 4: 2 + 6 is 8, short of the edge, 16
region.bufferRowLength = 6u;                                          // the buffer's rows hold 6 texels
region.bufferOffset = 4u;                                             // 4 bytes in: half of a block
std::vector<std::string> four = CopyRegionProblems(image, region);
    // four[0]: "imageOffset.x 2 is not a multiple of the block, 4 x 4 x 1 (VUID-vkCmdCopyBufferToImage-dstImage-07274)"
    // four[1]: "imageExtent.width 6 is not a multiple of the block, 4 x 4 x 1, and does not reach the level's edge, 16
    //           (VUID-vkCmdCopyBufferToImage-dstImage-00207)"
    // four[2]: "bufferRowLength 6 is not a multiple of the block's width, 4
    //           (VUID-vkCmdCopyBufferToImage-bufferRowLength-09106)"
    // four[3]: "bufferOffset 4 is not a multiple of the block's 8 bytes (VUID-vkCmdCopyBufferToImage-dstImage-07975)"
```

**The contract.** One message per broken rule, in the order of Step 6's table:

- offsets x, y, z;
- sizes width, height, depth, each excused when offset plus size is the level's edge;
- row length;
- image height;
- buffer offset, but not for a format with a depth or stencil component.

Empty for a format `FindFormat` has not.

Each axis is measured against its own side of the block, and the edge is that of the level the region names,
`region.imageSubresource.mipLevel`. The other messages have the same words: `imageOffset.y` and `.z`,
`imageExtent.height` and `.depth`, and `bufferImageHeight 6 is not a multiple of the block's height, 4`. Their VUIDs are
`dstImage-07275`, `-07276`, `-00208`, `-00209`, `-bufferImageHeight-09107`. The tests find each
rule by its number followed by `)`; the words before it are checked only by reading. Further cases, BC1 unless
named. A region is given as width x height at its `imageOffset` (x, y); "row length" is `bufferRowLength`, "image
height" `bufferImageHeight`, "offset" `bufferOffset`, and each of these three is 0 when not named:

| The image, and the region | Messages |
|---|---|
| 16 x 16; two blocks, 4 x 8 at (4, 8), row length 8, offset 16 | none |
| 16 x 16; 4 x 2 at (0, 6), z offset 1, image height 6 | 07275, 00208, 09107, in that order; none for z (the block is 1 deep) |
| 10 x 10, 2 levels; the whole level, 10 x 10 | none: it reaches both edges |
| 10 x 10; 2 x 2 at (8, 8) | none: 8 + 2 is the edge |
| 10 x 10; level 1, 5 x 5 | none: level 1's edge is 5 |
| 10 x 10; 6 x 6 at (0, 0) | 00207, then 00208 |
| `ASTC_8x5_UNORM_BLOCK` 16 x 10; 8 x 5 at (8, 5), row length 16 | none: y 5 is measured against the block's height, 5 |
| `ASTC_8x5_UNORM_BLOCK` 16 x 15; 8 x 5 at (0, 0); image height 5, then 8 | none; then 09107 alone |
| `R8G8B8A8_UNORM` 16 x 16; 7 x 1 at (3, 5), row length 9, offset 12; then offset 6 | none; then 07975 |
| `D32_SFLOAT` 16 x 16; 4 x 4 at (0, 0), offset 6 | none: depth's offset has a rule of its own, 07978 (a multiple of 4), which `CopyRegionProblems` leaves to the layer |
| `G8_B8R8_2PLANE_420_UNORM` 16 x 16; the whole level | none: no block to measure against |

@byhand
Q: A version that returns as soon as an offset has broken a rule. What is `four`?
A: One message, 07274's. The test expects all four, in order: one run shows every fault.
Q: A version that checks `size != edge` where the rule says `offset + size`. The 2 x 2 at (8, 8) of 10 x 10?
A: 00207 and 00208: 2 is not 10 and not a multiple of 4. The corner block of the level is refused.
Q: A version that measures the edge on level 0. Level 1, 5 x 5, of 10 x 10?
A: 00207 and 00208: 5 does not reach 10. A whole level 1 is refused, and so is the GPU test's mip chain.
Q: A version that measures y against the block's width. The ASTC region at (8, 5)?
A: 07275: 5 is not a multiple of 8, but the block is 5 high.
Q: A version without the depth exception. `D32_SFLOAT`, offset 6?
A: 07975: 6 is not a multiple of 4, `D32_SFLOAT`'s `blockBytes`.

**Write** `CopyRegionProblems`.

@details Need a reminder? A lambda that captures, and std::to_string
A lambda, `[&](parameters) { body }`, is a small function written inside another, and an `auto` variable can hold it.
`[&]` lets its body use the outer function's variables by reference, so it can add to a list declared before it.
`std::to_string(6u)` is `"6"`; a `const char*` and a `std::string` join with `+` once one of them is a `std::string`.
@end

@nudge
Six of the checks have one of two shapes: an offset, or a size that may reach an edge. What does each shape need to be
given so that one small function serves all three axes?

@nudge
`imageOffset.x` is an `int32_t`, and the block's sides are `uint32_t`. What do you do to the offset before `%` or `+`?

@mine

@seen Four: every block rule, the edge of the level and the order; and on the GPU, a whole BC1 mip chain, sized by
`ImageBytes`, uploaded and copied back the same, each level's region checked by `CopyRegionProblems`.

## Step 10 · The families, and whether a device has one {quick sim=10} `std::vector<VkFormat> FamilyFormats(CompressionFamily family);   bool HasFamily(VkPhysicalDevice physical, CompressionFamily family);`

`FamilyFormats` lists one of Step 3's tables, from the format table. `HasFamily` says whether a device has that
[[family]] as the rule asks. `AllFormats()` ([Lesson 49](lesson:49#step-8), Step 8) is every `FormatInfo` of the table
in a fixed order; each has its `name` as text and says whether it is `compressed`. `QueryFormatFeatures`
([Lesson 50](lesson:50#step-8), Step 8) gives a format's features, `.optimal` those of optimal tiling. `physical` is the
GPU, a `Device`'s `PhysicalHandle()`:

```
std::vector<VkFormat> bc = FamilyFormats(CompressionFamily::Bc);         // 16: BC1_RGB_UNORM_BLOCK first, BC7_SRGB_BLOCK last
std::vector<VkFormat> etc = FamilyFormats(CompressionFamily::EtcEac);    // 10: 6 ETC2, then 4 EAC
std::vector<VkFormat> astc = FamilyFormats(CompressionFamily::AstcLdr);  // 28: 14 UNORM and 14 SRGB, no SFLOAT
bool hasBc = HasFamily(physical, CompressionFamily::Bc);         // true: all 16 have the three features
bool hasEtc = HasFamily(physical, CompressionFamily::EtcEac);    // false: none of the 10 has any of them
bool hasAstc = HasFamily(physical, CompressionFamily::AstcLdr);  // false
```

**The contract.** `FamilyFormats` keeps, in the table's order, each compressed format whose name is the [[family]]'s.
`HasFamily` is true when every one of those formats has all three features of Step 3, `SAMPLED_IMAGE`, `BLIT_SRC` and
`SAMPLED_IMAGE_FILTER_LINEAR`, with optimal tiling.

The names: BC's begin `VK_FORMAT_BC`; ETC2 and EAC's begin `VK_FORMAT_ETC2_` or `VK_FORMAT_EAC_`; ASTC LDR's begin
`VK_FORMAT_ASTC_` and end `_UNORM_BLOCK` or `_SRGB_BLOCK`. So `EAC_R11G11_SNORM_BLOCK` is in the second list,
`ASTC_12x12_SRGB_BLOCK` in the third, and `ASTC_4x4_SFLOAT_BLOCK` in none.

@byhand
Q: A `FamilyFormats` that keeps every name beginning `VK_FORMAT_ASTC_`. How long is `astc`?
A: 42: the 14 HDR formats, `_SFLOAT_BLOCK`, join the 28.
Q: A `HasFamily` that is true when any one format of the [[family]] has the three. What are the three answers here?
A: The same: true, false, false. This GPU has all of BC and nothing of the others, so no test here can tell the two.
Q: A `HasFamily` that asks for any one of the three features. And one that reads `.linear`?
A: The same answers again: here each format has all three or none, and the same with either tiling.

**Also required.** All of the [[family]], all three features, and optimal tiling: the rule asks for each, and the last
two By-hand answers show that this GPU cannot tell the difference. Checked only by reading.

**Write** `FamilyFormats` and `HasFamily`.

@details Need a reminder? starts_with, ends_with, and switch on an enum class
A `std::string_view` has `starts_with("VK_FORMAT_BC")` and `ends_with("_SRGB_BLOCK")`, each `true` or `false`.
A `switch` can pick a branch by an `enum class`'s value; each `case` label writes the type's name before the value's.
@end

@nudge
A format has all three features when its set, AND the three, gives what? And when it gives anything else?

@mine

@seen Seven: the [[families]]; on the GPU, that the device has one and `HasFamily` says which; and the copy rules
agreeing with the validation layer on nine regions, a test that waited for `HasFamily` to know whether BC is there.

## Step 11 · A BC1 block, packed and decoded {think sim=11} `std::array<std::byte, 8> PackBc1Block(uint16_t color0, uint16_t color1, const std::array<uint8_t, 16>& codes) noexcept;   std::array<TexelValue, 16> DecodeBc1Block(std::span<const std::byte, 8> block, bool alpha) noexcept;`

`PackBc1Block` makes a block's 8 bytes from its two colours and 16 codes, laid out as Step 4's figure shows: a test
needs blocks whose texels it knows. `DecodeBc1Block` reads them back as 16 texels, by Step 4's table. A `TexelValue` is
Lesson 49's: `rgba`, four `double`s, red first. `alpha` says the block is `BC1_RGBA`'s, whose black is transparent.

```
std::array<uint8_t, 16> codes{};                                  // every texel code 0
codes[1] = 1u;
codes[2] = 2u;
codes[3] = 3u;                                                    // texels 1, 2, 3: codes 1, 2, 3
std::array<std::byte, 8> red = PackBc1Block(0xF800u, 0x001Fu, codes);   // 00 F8 1F 00 E4 00 00 00
std::array<TexelValue, 16> four = DecodeBc1Block(red, true);
    // red, 0xF800, is the larger number: four colours. four[0] 1 0 0 1 (red); four[1] 0 0 1 1 (blue);
    // four[2] 2/3 0 1/3 1; four[3] 1/3 0 2/3 1
std::array<std::byte, 8> blue = PackBc1Block(0x001Fu, 0xF800u, codes);  // 1F 00 00 F8 E4 00 00 00
std::array<TexelValue, 16> three = DecodeBc1Block(blue, true);
    // three colours and black: three[2] 1/2 0 1/2 1; three[3] 0 0 0 0, black and transparent
std::array<TexelValue, 16> opaque = DecodeBc1Block(blue, false);   // opaque[3] 0 0 0 1: black, opaque
```

**The contract.** Packing: `color0`, then `color1`, each low byte first; then a 32-bit word, low byte first, with
texel i's code in bits 2i and 2i + 1, only its low 2 bits kept. Decoding reads that back and gives texel i at index i,
by Step 4's table in exact `double` arithmetic, with alpha 0 only at code 3 of a three-colour block when `alpha`.

Byte 4, `E4`, is `11 10 01 00` in binary: texel 3's code, 3, in the top two bits, down to texel 0's, 0. Each colour is
R5G6B5: red the top 5 bits over 31, green the next 6 over 63, blue the low 5 over 31. Further cases:

| Call | Result |
|---|---|
| `PackBc1Block(0xF81Fu, 0x07E0u, c)`, `c` codes 1, 2, 6, 3, 7 at texels 0, 1, 2, 4, 15 | `1F F8 E0 07 29 03 00 C0`: 6 counts as 2, 7 as 3 |
| `DecodeBc1Block` of colours `0x07E0` and `0x07E0`, equal, `alpha` true | three-colour: code 3 is 0 0 0 0 |
| `DecodeBc1Block` of `21 << 5` (green 21) and 0, code 0 | green 21 / 63 |
| `DecodeBc1Block` of red and blue, only texel 6 (x 2, y 1) code 1 | texel 6 blue, every other texel red |

@byhand
Q: A `PackBc1Block` that does not keep only a code's low 2 bits. The first further case's bytes 4 to 7?
A: `69 03 00 C0`: the 4 of texel 2's 6 lands in texel 3's bits, so texel 3 gets code 1. (Texel 15's extra bit falls
off the top of the word.)
Q: A `DecodeBc1Block` that decides the mode with `>=`. The two equal colours, code 3?
A: 0 1 0 0, green where black should be: the colour is read as four-colour, (color0 + 2 × color1) / 3, the green
itself, while the alpha rule, `color0 ≤ color1`, still makes it transparent.
Q: A `DecodeBc1Block` that gives alpha 0 at code 3 of a three-colour block, whatever `alpha` says. `opaque[3]`?
A: 0 0 0 0: `BC1_RGB` gets a hole it does not have.
Q: A `DecodeBc1Block` that rounds each component to 8 bits, `std::round(v * 255.0) / 255.0`. `three[2]`'s red?
A: 128 / 255, about 0.502, not 0.5: 127.5 rounds up. The decode test allows 1e-12 and fails; the GPU test, which
allows 2 of 255, passes (renders/mutations.out).

**Also required.** Neither function can fail; both are `noexcept`, as the header declares. A byte read for the word is
turned into a `uint32_t` before it is shifted up by 8, 16 or 24, so byte 7 cannot land in a signed `int`'s top bit.
Checked only by reading.

**Write** `PackBc1Block` and `DecodeBc1Block`.

@details Need a reminder? std::byte, and a span of fixed size
`std::byte` is a byte that is not a number: `std::to_integer<uint8_t>(b)` reads it as one, and `std::byte(n)` makes one
from a number from 0 to 255. `std::span<const std::byte, 8>` [[views]] exactly 8 bytes: the size is part of the type,
so a `std::array<std::byte, 8>` converts to it and a span of another size does not.
@end

@nudge
Where in the 32-bit word do texel i's two bits go, and what has to happen to its code first?

@nudge
The mode is decided once for the block. Which two numbers decide it, and does any texel's code change that?

@mine

@seen All ten: the blocks packed and decoded, and a random BC1 image read back by the GPU to 2 of 255 of
`DecodeBc1Block`.

# Run the tests

## Step 12 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 51
TestEngine.bat 51 upto
```

@tests
BlockCount and LevelBytes count whole blocks, rounded up | blocks and bytes
ImageBytes adds every level of every layer | a whole image's bytes
CopyRegionProblems keeps a copy to whole blocks | each block rule, and the edge
FamilyFormats gives each [[family]] of the required formats | the three tables
PackBc1Block lays out the endpoints and the codes | the 8 bytes
DecodeBc1Block decodes both modes, and the transparent black | the rule
Every device has a compression [[family]], and HasFamily says which | the promise
A BC1 image reads back as DecodeBc1Block says, to 2 of 255 | against the GPU's decoder
A whole BC1 mip chain fits ImageBytes and comes back as it went in | sizes on the GPU
CopyRegionProblems refuses what the validation layer objects to | against Vulkan's checks

**Done when** all 10 pass, and `TestEngine.bat 51 upto` passes too. Four need a GPU, and say they are skipped on a
machine without one. The BC1 tests are skipped, saying why, on a GPU without BC formats, and the last when the
validation layer is not installed.

@details Deeper: how the tests themselves were tested
55 wrong versions of the reference engine's code for this lesson were run, each with one mistake against a rule of
Steps 8 to 11, through `TestEngine.bat 51` (`renders/mutations.py`, `renders/mutations.out`). 52 of them fail at least
one of the 10 tests. 3 pass all 10, and Step 10 says so:

- a `HasFamily` that is true when any one format of the [[family]] has the features;
- one that asks for any one of the three features;
- one that reads linear tiling.
@end

@box At work
This course writes no encoder: choosing two colours and sixteen codes well for each block is a search over many
choices, which texture tools make when the textures are made. The framework's part is what this lesson wrote:

- ask which [[family]] the device has;
- choose the files shipped in it;
- size the upload with `ImageBytes`;
- copy each level whole;
- check what the GPU decodes against a CPU decoder that keeps the specification's rule.
@end

# Going deeper

@details Why BC1 has a transparent black
The mode is chosen by the order of the two colours, so it costs no bits. An encoder that wants four colours puts the
larger number first. One that wants a hole, for a leaf or a fence, puts it second and uses code 3. That suits
textures with cut-outs (Lesson 44): one bit of alpha, on or off, inside the same 8 bytes.
@end

# Where this shows up next

- [Lesson 52](lesson:52) asks before it tests: features, limits and formats, and when to skip.
- [Lesson 53](lesson:53) is about checking results, and choosing tolerances like this lesson's 2 of 255.
