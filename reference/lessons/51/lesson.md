lesson: 51
title: Compressed formats
emoji: 🧱
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each checked.

# Warm-up

One fixit from Lesson 50, about ten minutes. A colleague's renderer turns shadows off on every machine: before you open
a hint, write down which call it asks about the depth formats, and how many bits that call's answer holds.

@fixit 50a

# Before you start

@outcome
Images stored a block at a time: how compressed formats count their sizes, why the smallest mip levels still take a
whole block, which families every device must have, what is inside a BC1 block, and the rules a copy must keep.
Measured on the course's GPU: the sizes of one picture in five formats, which families it has, 64 random BC1 blocks
read back by a shader beside this lesson's own decoder, and nine copies, each through plain `vkCmdCopyBufferToImage`,
with what the validation layer says. Your FRG gains `Compressed.hpp`'s eight functions: sizes in blocks and bytes,
the block rules of a copy, the families and whether a device has one, and a BC1 block packed and decoded. 10 tests, 4
of which need a GPU.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each
checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A block, not a texel {background}

A compressed format does not store texels one by one. It stores a texel block of them, 4 by 4 for BC and ETC2,
from 4 by 4 up to 12 by 12 for ASTC, in a fixed number of bytes: 8 for BC1, 16 for BC7 and every ASTC block. Lesson 49's
`FormatInfo` has both numbers, `blockExtent` and `blockBytes`. A picture of 1000 by 600, one level and its whole mip
chain, in five formats:

@terminal renders/make.out 1-7

BC1 is 8 times smaller than `R8G8B8A8_UNORM`, half a byte a texel; BC7 4 times, a byte a texel; ASTC's block is always
16 bytes, so its larger blocks trade detail for size, about 36 times smaller at 12 by 12: 35.71 for this picture, whose
1000 is not a multiple of 12. (The ratio column is level 0's; over the whole chain, where the small levels round up
further, ASTC 12 x 12 is 3199588 / 90160 = 35.49.) An image whose sides are not multiples of the block still takes whole
blocks:

@figure blocks

## Step 2 · The smallest levels still take a block {background}

A mip chain halves down to 1 by 1 (Lesson 48's `MipExtent`), but a block cannot be cut. BC1's chain of 16 by 16:

@terminal renders/make.out 8-13

Levels 3 and 4, 2 by 2 and 1 by 1, are 8 bytes each, as level 2 is. The S3TC chapter of the Khronos Data Format
Specification, which the Vulkan specification points to for BC1 to BC3, counts it so: an image of w by h takes ⌈w / 4⌉ ×
⌈h / 4⌉ blocks of the block's size in bytes. So a buffer that fills a whole compressed image is the sum of each level's
blocks, and the offset of each level is the sum of those before it.

## Step 3 · Three families, one promise {background}

Lesson 50, Step 4 showed that a device must support every format of at least one [[family]] of compressed formats:
"The VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT, VK_FORMAT_FEATURE_BLIT_SRC_BIT and
VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT features must be supported in optimalTilingFeatures for all the formats
in at least one of" the three tables, BC, ETC2 and EAC, or ASTC. The ASTC table lists the UNORM and SRGB formats only,
ASTC's LDR ones (low dynamic range: every value from 0 to 1); its HDR formats (high dynamic range: floating-point
values that may go past 1), `_SFLOAT_BLOCK`, are not in it. On the course's GPU:

@terminal renders/make.out 14-21

@figure families

The course's GPU has the BC [[family]] and nothing else: every BC format has all three features, and no ETC2, EAC or
ASTC LDR format has even one of them. The last three lines look at the other side, the features a compressed format
has beyond the three. BC1's list is the three, the two copy features, and `0x400000000000`, Vulkan 1.4's
`HOST_IMAGE_TRANSFER` ([Lesson 50, Step 3](lesson:50#step-3) met it), which `FormatFeatureNames` writes as a number.
`BLIT_DST`, the feature a blit's destination needs, is on none of the 76 compressed formats of the table. Which [[family]] a device has decides what its textures can be
shipped as: textures for more than one kind of device are needed in more than one [[family]], or in an uncompressed format
as well. This lesson's GPU tests read BC1 because that is what the course's GPU has; on a device
without BC they are skipped.

## Step 4 · Inside a BC1 block {background}

BC1, S3TC's DXT1, is simple enough to read by hand. Its 8 bytes are two colours and 16
two-bit codes:

@figure bc1_layout

The colours are R5G6B5, "the R channel in the high 5 bits, G in the next 6 bits and B in the low 5 bits". The codes
pick, for each texel, one of four colours made from the two: when color0 > color1, the two and two between them,
(2 × RGB0 + RGB1) / 3 and (RGB0 + 2 × RGB1) / 3; otherwise the two, their midpoint, (RGB0 + RGB1) / 2, and black.
"Arithmetic operations are done per component, and BLACK refers to an RGB color where red, green, and blue are all
zero." In `BC1_RGBA` that black is also transparent: alpha is 0.0 when "color0 ≤ color1 and code(x, y) = 3", and 1.0
otherwise. So an encoder chooses the order of the two colours to choose the mode: four colours, or three and a hole.

## Step 5 · Measured: what the GPU decodes {background}

64 random BC1 blocks, 44 of them three-colour (every odd one is made so, and 12 of the even ones are by chance), in an
image of 32 by 32, read back texel by texel by a compute
shader's `texelFetch`, beside this lesson's `DecodeBc1Block`, which works the rule in exact arithmetic:

@terminal renders/make.out 22-31

637 of the 3072 numbers are the same, and none is further than 1.397 of 255 from the exact rule: every number the GPU
read is a whole number of 255ths, so it decodes to 8 bits a component and rounds its own way. The Data Format
Specification gives the rule, not the rounding, and notes "an analysis of the precise conversions performed by a range
of real-world GPU hardware" (Fabian Giesen's). Alpha is exactly the rule's, 1024 of 1024 in each format. So a test of what a GPU decodes allows a little: this
lesson's allows 2 of 255, a choice, wider than the 1.397 the course's GPU needs, and narrow enough that a texel decoded
from the wrong code or the wrong colour shows, unless the block's two colours are almost the same.

## Step 6 · Copies move whole blocks {background}

A copy between a buffer and a compressed image names its region in texels, but must keep to blocks. For
`vkCmdCopyBufferToImage`, "imageOffset.x must be a multiple of the texel block extent width of the VkFormat of
dstImage" (VUID-vkCmdCopyBufferToImage-dstImage-07274), and the same for y and z; the extent must be a multiple too,
unless the region reaches the edge of the level (00207 to 00209); the buffer's row length and image height must be
multiples of the block (09106, 09107), and "bufferOffset must be a multiple of the texel block size" (07975). Nine
copies, each through plain `vkCmdCopyBufferToImage`, beside this lesson's `CopyRegionProblems` (each VUID's last number):

@terminal renders/make.out 32-43

The validation layer (layer 1.4.357, as the second line says, with the test kit's messenger, which returns
`VK_TRUE`: a call the layer reports stops in the layer) objects to the same five regions and passes the same four.
Three things to see in the table:

1. **The last region.** `CopyRegionProblems` names two rules where the layer names one. Both are broken: 6 is not a
   multiple of 4, and 0 + 6 does not reach 10, on the width and on the height alike. The layer reported 00207 alone.
   The test that compares the two asks only whether each objects to a region, not which rules each names.
2. **One more rule, 07738.** It covers every copy: the queue family's `minImageTransferGranularity`, which "has a unit
   of compressed texel blocks for images having a block-compressed format". A queue that does graphics or compute
   "must report (1,1,1)", so for the queues the framework uses, that rule says no more than the block rules do. The
   layer reported it for none of the nine, and `CopyRegionProblems` does not ask the queue family.
3. **Lesson 48's copies keep the rules.** [Lesson 48](lesson:48#step-11)'s `MakeBufferImageCopy` copies whole levels
   from the corner, tightly packed (row length and image height 0). A whole level always reaches its edges, so for a
   colour format its regions keep every rule of offset, extent, row length and image height. The `bufferOffset` is
   the caller's: a sum of whole levels' bytes, as Step 2 counts them, keeps 07975, and a sum that counts the small
   levels in texels does not.

# Part 2 · Where the code goes

## Step 7 · One new file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Formats/Compressed.cpp` (new) | the eight functions of `Compressed.hpp` | 8 to 11 |

`Compressed.hpp` is new and given, with `CompressionFamily`, in `namespace FRG::Formats`. The new file starts as
`frg/src/README.md` shows: the module's `Pch.hpp`, the file's own header and the headers it uses, `using namespace`
lines for `FRG::Core` (for `Result`, `Error` and `NameOf`) and `FRG::Resources` (for `ImageDesc`, `MipExtent` and
`ExtentOf`), then its definitions inside `namespace FRG::Formats`, the module's namespace.

Run `TestEngine.bat 51` (Linux: `./TestEngine.sh 51`) before writing anything. All 10 tests wait, for eight functions:

@terminal sim/step-0.txt 26-41

Six of the tests need no GPU; four need one.

# Part 3 · Build it

## Step 8 · Sizes in blocks and bytes {quick} `VkExtent3D BlockCount(const FormatInfo& format, VkExtent3D extent) noexcept;   VkDeviceSize LevelBytes(const FormatInfo& format, VkExtent3D extent) noexcept;   Core::Result<VkDeviceSize> ImageBytes(const Resources::ImageDesc& desc);`

@job
Three sizes, all counted in blocks (Steps 1 and 2). `BlockCount` says how many blocks of a format cover an extent,
on each of width, height and depth. `LevelBytes` says how many bytes one level of one [[layer]] of that extent takes,
tightly packed. `ImageBytes` says how many bytes the whole image an `ImageDesc` describes takes: every mip level of every
array [[layer]], as one buffer that fills it holds them. `ImageBytes` fails, with `InvalidArgument`, for a format the format
table does not have and for a format that holds depth and stencil together; the other two cannot fail. All three go in
`frg/src/Formats/Compressed.cpp`, a new file.

@idea
1. **Blocks, rounded up.** A block cannot be cut (Step 2), so each of width, height and depth is divided by the
   block's own side and rounded up: 10 texels in blocks of 4 is 3 blocks, not 2.5. The block's sides are the
   `FormatInfo`'s `blockExtent`, which the caller hands in (Lesson 49's table). An uncompressed format's block is
   1 x 1 x 1, so its count is the extent itself: one rule serves every format. Step 1's figure of a 10 x 10 image is
   this rounding.
2. **Bytes, in 64 bits.** A level's bytes are its three block counts multiplied together, times the `FormatInfo`'s
   `blockBytes`. The trap is the size of the numbers: blocks times bytes can pass 4 GiB, a 2D image too (the test's
   32768 x 32768 of `R32G32B32A32_SFLOAT` is 16 GiB). A product of 32-bit numbers wraps without a word before it is
   ever turned into 64 bits, so the product must be a `VkDeviceSize` from its first multiplication.
3. **Which format is it?** `ImageBytes` is given an `ImageDesc`, not a `FormatInfo`, so it looks the format up:
   `FindFormat` (`FormatTable.hpp`, given with [Lesson 49](lesson:49#step-8)) gives the format's `FormatInfo`, or null
   when the table has no such format (a YCbCr format with planes, say). Null means there is no block to count with:
   the function returns an `InvalidArgument` error, which a `Result` holds in place of the size
   ([Lesson 10](lesson:10)).
4. **One aspect at a time.** A format with both a depth and a stencil component has no one size for "the whole
   image": a copy [[moves]] one aspect at a time, each in a format of its own ([Lesson 49](lesson:49#step-7)). So it is
   `InvalidArgument` too. The `FormatInfo` says which components a format has: each of its first `componentCount`
   `components` has a `name` letter, D for depth and S for stencil among them. Depth alone, or stencil alone, is one
   aspect in one format, and is sized like any other format.
5. **Every level of every [[layer]].** The whole image is a sum: for each mip level, the bytes of that level's own,
   smaller extent, times the number of [[layers]], since every [[layer]] holds every level. `ExtentOf` gives the `ImageDesc`'s
   size as one `VkExtent3D`, and `MipExtent` the size of one level of it, each side halved per level and never below 1
   ([Lesson 48](lesson:48#step-9), both in `ImageView.hpp`). A level smaller than a block still takes a whole one:
   `LevelBytes` (station 2) already counts it so.
6. **What cannot fail, and what is said when something does.** `BlockCount` and `LevelBytes` only do arithmetic on
   what they are given; the header declares them `noexcept`, and the definitions say the same. The tests read an
   error's code, not its words: naming the format, and why it has no size, is what makes the message useful.
   `NameOf` of a `VkFormat` (`Core/VkNames.hpp`, given; [Lesson 05, Step 16](lesson:5#step-16) streams formats with
   it) gives the format's name, such as `"VK_FORMAT_BC1_RGB_UNORM_BLOCK"`, as a `std::string_view`, or an empty one for
   a value it does not know.

@plan
1. In `frg/src/Formats/Compressed.cpp`, a new file, `BlockCount`: for each of width, height and depth, divide the
   extent's side by the same side of the format's `blockExtent`, rounded up; return the three counts as a
   `VkExtent3D`.
2. `LevelBytes`: take `BlockCount` of the format and the extent. Multiply the three counts together and by the
   format's `blockBytes`, starting from a `VkDeviceSize` so that every multiplication is done in 64 bits; return the
   product.
3. `ImageBytes`: look the description's format up with `FindFormat`. If it gives null, return `InvalidArgument`, with
   `"the format table has no "` followed by the format's `NameOf`.
4. Walk the format's components. If one is named D and one is named S, return `InvalidArgument`, naming the format and
   saying that each aspect is copied apart, in a format of its own.
5. Start a 64-bit total at `0u`. For each mip level, from 0 to one less than the description's level count: the
   level's extent is `MipExtent` of `ExtentOf` of the description at that level; add its `LevelBytes`, times the
   description's [[layer]] count, to the total.
6. Return the total.

@rules
each of width, height and depth is divided by the block's own width, height and depth, and rounded up | the header; Step 2: a block cannot be cut; and the Data Format Specification's S3TC chapter (Step 1's figure): the texels past the edge are stored, "irrelevant and undefined". The test counts BC1 10 x 10 as 3 x 3 x 1 blocks, ASTC 12 x 10 on 13 x 11 as 2 x 2 x 1 (11 texels of height in blocks 10 high: 2, where the block's width, 12, would give 1), and `R8G8B8A8_UNORM` 10 x 7 x 3 as 10 x 7 x 3. Rounding down, or dividing the height by the block's width, fails it (renders/mutations.out).
the depth is counted too | a level of a 3D image is its depth divided by the block's depth, rounded up, blocks deep, and a BC block is 1 deep: the test expects BC1 8 x 8 x 4 to take 128 bytes, 2 x 2 x 4 blocks of 8. Counting the depth as 1 fails it (renders/mutations.out).
`LevelBytes` is the three block counts multiplied together, times `FormatInfo::blockBytes` | the header: "its blocks times FormatInfo::blockBytes". An uncompressed format's block is 1 x 1 x 1 (Lesson 49's table), so the same function gives width x height x depth x bytes a texel. The test expects 72 bytes for BC1 10 x 10, 8 for BC1 1 x 1, 128 for BC7 16 x 8, 64 for ASTC 12 x 10 on 13 x 11, 840 for `R8G8B8A8_UNORM` 10 x 7 x 3. Leaving out `blockBytes` fails it, and two tests more (renders/mutations.out).
the product is a `VkDeviceSize` from its first multiplication | the test's 32768 x 32768 of `R32G32B32A32_SFLOAT` is 16 GiB, 2 to the 34, and the test expects exactly 17179869184; a `uint32_t` product wraps without a word (to 0, here). Multiplying in 32 bits and converting at the end fails it (renders/mutations.out).
`ImageBytes` adds, for each of `desc.mipLevels` levels, the bytes of `MipExtent(ExtentOf(desc), level)` | the header ("every level"), and Lesson 48's sizes: the level's own extent, the depth halved too, never below 1. A level smaller than a block still takes a whole one (Step 2): the test expects BC1 16 x 16 with 5 levels to be 184 bytes, 128 + 32 + 8 + 8 + 8, not 128 + 32 + 8 + 2 + 0.5; a 3D `R8_UNORM` image of 4 x 4 x 4 with 3 levels to be 64 + 8 + 1; and `R8G8B8A8_UNORM` 4 x 2 with 3 levels, one [[layer]], to be 4 bytes x (8 + 2 + 1) texels, 44. Every level sized as level 0, or the last level left out, fails it and the GPU's mip chain test (renders/mutations.out).
each level's bytes are multiplied by `desc.arrayLayers` | the header: "every level of every [[layer]]". The test expects the 5-level BC1 image with 6 [[layers]] to be 6 x 184 bytes; leaving the [[layers]] out fails it (renders/mutations.out).
a format the table has not is `InvalidArgument` | the header: "InvalidArgument for a format FindFormat does not have". There is no block to count with. The test asks for `G8_B8R8_2PLANE_420_UNORM` and reads the code. Letting it through uses the null pointer, and the test run stops there (renders/mutations.out).
a format with both a depth and a stencil component is `InvalidArgument` | the header: "or for a combined depth-stencil format, whose aspects are copied apart" (Lesson 49, Step 7). The test asks for `D24_UNORM_S8_UINT` and reads the code: letting it through fails it, and so does refusing it as `NotSupported` (renders/mutations.out).
depth alone, or stencil alone, is sized like any other format | the header refuses only the combined formats: one aspect in one format has a size. The test expects 1024 bytes for `D32_SFLOAT` 16 x 16 and 256 for `S8_UINT` 16 x 16; refusing a format with either component fails it (renders/mutations.out).

@checks

@hint
`FindFormat` (given with Lesson 49) gives a format's `FormatInfo`, or null; its `blockExtent` and `blockBytes` are the two numbers
of Step 1. `MipExtent` and `ExtentOf` are Lesson 48's, in `ImageView.hpp`; `NameOf` gives a format's name for a
message. Whether a format holds depth or stencil is in its components: each of the first `componentCount` entries of
`components` has a `name`, `'D'` or `'S'` among them. To round up in whole numbers, add the block's size less one
before dividing. Start the product with `VkDeviceSize{...}` of the first count, so that every multiplication after it
is done in 64 bits.

@pseudo
BlockCount(format, extent):
    up(texels, block) = (texels + block - 1) / block
    return { up(extent.width,  format.blockExtent.width),
             up(extent.height, format.blockExtent.height),
             up(extent.depth,  format.blockExtent.depth) }

LevelBytes(format, extent):
    b = BlockCount(format, extent)
    return VkDeviceSize(b.width) * b.height * b.depth
           * format.blockBytes             (64 bits from the start)

ImageBytes(desc):
    f = FindFormat(desc.format)
    if f is null:
        return Error(InvalidArgument,
                     "the format table has no " + the format's name)
    if one of f's components is 'D' and one is 'S':
        return Error(InvalidArgument, f's name + " holds depth and
            stencil: each aspect is copied apart, in a format of its own")
            (one line: broken here only to fit)
    total = 0
    for each level from 0 to desc.mipLevels - 1:
        total += LevelBytes(f, MipExtent(ExtentOf(desc), level))
                 * desc.arrayLayers
    return total

@mine

@seen Two: the block counts, and the sizes of whole images.

## Step 9 · The block rules of a copy {think} `std::vector<std::string> CopyRegionProblems(const Resources::ImageDesc& image, const VkBufferImageCopy& region);`

@job
Say every rule of Step 6 that a copy region breaks for the image `image` describes: one message for each broken rule,
naming the value, the block and the rule's VUID, in a fixed order; an empty list when the region keeps them all. Only
the block rules are checked. A format the format table has not has no block to check against, so it breaks none here.
In `Compressed.cpp`, after Step 8's functions.

@idea
1. **Which block?** `FindFormat` (given with Lesson 49) gives the image's `FormatInfo`, or null for a format the table
   has not: the YCbCr formats with planes, which 07975 also leaves out. Null has no block to check against, so the
   answer is "no problems", given at once, before anything reads through the null pointer.
2. **Which edge?** A region names one mip level, its `imageSubresource.mipLevel`, and the edge that matters is that
   level's, not level 0's: level 1 of a 10 x 10 image is 5 x 5, so its edge is at 5. `MipExtent` of `ExtentOf`
   ([Lesson 48](lesson:48#step-9)) gives the level's extent, as in Step 8.
3. **One question per rule, each on its own.** Each of Step 6's rules is one question about one number, asked against
   the block: is this offset a whole number of blocks in? Is this size a whole number of blocks? So the function is a
   row of checks, each adding its message, and none returns early: a region can break four rules at once, and the
   caller should hear all four, in the header's order. The figure is that order.
4. **Each axis against its own side.** The x offset and the width are measured against the block's width, y and the
   height against its height, z and the depth against its depth: an ASTC block of 8 x 5 is not square. Two small
   [[helpers]], one for an offset and one for a size, each given the axis's name, the numbers and the VUID, keep the six
   checks to six short lines. The offsets are `int32_t` and the block's sides `uint32_t`, so an offset is turned into
   a `uint32_t` before it is divided or added to a size.
5. **The edge excuses a cut block.** A size that is not a whole number of blocks is still allowed when the offset
   plus the size reaches the level's edge on that axis: a level that is not a multiple of the block ends in cut
   blocks, and those are copied as far as the edge (Step 6, 00207 to 00209). A size that is a whole number of blocks
   is always allowed.
6. **The buffer's side.** `bufferRowLength` is measured against the block's width and `bufferImageHeight` against its
   height; 0 means tightly packed ([Lesson 48](lesson:48#step-11)), and 0 is a multiple of everything. `bufferOffset`
   counts bytes, so it is measured against `blockBytes`, and not at all for a format with a depth or a stencil
   component, which has a rule of its own (07978). An uncompressed format goes through the same checks: its block is
   1 x 1 x 1, so only the offset in bytes can break a rule.
7. **Messages a person can act on.** Each names the value and the block, and ends with the rule's VUID in brackets,
   `vkCmdCopyBufferToImage`'s: `vkCmdCopyImageToBuffer` has the same rules with the same numbers, and one name keeps
   the message short. The tests find each rule by its number followed by `)`, and read nothing else.

@figure copy_flow

@plan
1. Make an empty list of messages. Look the image's format up with `FindFormat`; if it gives null, return the empty
   list.
2. Keep the format's `blockExtent`, and the level's extent: `MipExtent` of `ExtentOf` of the image, at the region's
   mip level. Make the block's text once: its width, height and depth, with `" x "` between them.
3. For x, y and z of the region's `imageOffset`, measured against the block's width, height and depth: if the offset,
   as an unsigned number, is not a multiple of the side, add a message naming the axis, the offset and the block, and
   ending with its VUID: 07274, 07275, 07276.
4. For width, height and depth of the region's `imageExtent`: if the offset plus the size is not the level's edge on
   that axis, and the size is not a multiple of the block's side, add a message naming the axis, the size, the block
   and the edge, ending with 00207, 00208, 00209.
5. If `bufferRowLength` is not a multiple of the block's width, add a message ending with 09106's VUID. If
   `bufferImageHeight` is not a multiple of the block's height, add one ending with 09107's.
6. Walk the format's components. If none is named D or S, and `bufferOffset` is not a multiple of the format's
   `blockBytes`, add a message ending with 07975's VUID.
7. Return the list.

@rules
the checks come in this order: `imageOffset` x, y, z (07274, 07275, 07276); `imageExtent` width, height, depth (00207, 00208, 00209); `bufferRowLength` (09106); `bufferImageHeight` (09107); `bufferOffset` (07975) | the header's order ("In this order"). The test breaks four rules in one region (x 2, width 6, row length 6, offset 4, of BC1) and expects four messages, 07274, 00207, 09106 and 07975, in that order, and two (00207 then 00208) for 6 x 6 of a 10 x 10 image. The extents' messages put before the offsets' fail it (renders/mutations.out).
every broken rule gets its own message, and none stops the others | the header: "Every rule ... breaks ..., one message each". One message a run would mean one fix a run; the test above counts the messages. Returning once the offsets have found a problem fails it (renders/mutations.out).
each message ends with the rule's VUID in brackets: `(VUID-vkCmdCopyBufferToImage-dstImage-07274)`, `-dstImage-07275`, `-dstImage-07276`, `-dstImage-00207`, `-dstImage-00208`, `-dstImage-00209`, `-bufferRowLength-09106`, `-bufferImageHeight-09107`, `-dstImage-07975` | the header names each message's VUID; the tests find each rule by its number followed by `)`. The words before it are not read: they are checked only by reading them. A wrong number (07974 for 07975) fails the test (renders/mutations.out).
an offset is measured against the block's side on its own axis: x against the width, y against the height, z against the depth | the header: "a multiple of the block's width, height, depth". The block need not be square: the test's ASTC 8 x 5 region at (8, 5) of a 16 x 10 image breaks nothing, and y 5 measured against the width, 8, would. A z offset of 1 breaks nothing for a block 1 deep. Measuring y against the width fails it, and so does not checking x (renders/mutations.out).
a size that is not a whole number of blocks breaks 00207 (00208, 00209) only when the offset plus the size does not reach the level's edge on that axis | 00207: where "the sum of imageOffset.x and extent.width does not equal the width of the subresource specified by imageSubresource, extent.width must be a multiple of the texel block extent width". The test copies the whole of a 10 x 10 BC1 level, and its corner, 2 x 2 at (8, 8), and expects nothing; 6 x 6 at (0, 0) reaches neither edge. A size that is a whole number of blocks is always allowed: ASTC 8 x 5 at (0, 0) of a 16 x 15 image is 5 high, not to the edge, and breaks nothing. Ignoring the edge, measuring it from 0 rather than from the offset, not checking the sizes, or measuring the height against the block's width, each fails it (renders/mutations.out).
the edge is that of the mip level the region names, `MipExtent(ExtentOf(image), region.imageSubresource.mipLevel)` | the header: "unless the region reaches the edge of the mip level". The test copies level 1 of a 10 x 10 image whole, 5 x 5, and expects nothing; level 0's edge fails it, and the GPU's mip chain test (renders/mutations.out).
`bufferRowLength` is a multiple of the block's width, and `bufferImageHeight` of its height; 0 passes | the header (09106, 09107). 0 means tightly packed (Lesson 48, Step 11), and 0 is a multiple of everything. The test expects 09106 for a row length of 6 in BC1, 09107 for an image height of 6, nothing for an image height of 5 with ASTC 8 x 5, and only 09107 for 8. Not checking either, or measuring the image height against the width, fails it (renders/mutations.out).
`bufferOffset` is a multiple of `FormatInfo::blockBytes`, unless a component of the format is D or S | the header: "which does not apply to depth or stencil formats"; 07975's own words: "If dstImage does not have either a depth/stencil format or a multi-planar format"; a depth or stencil image's offset has a rule of its own, "a multiple of 4" (07978). The test expects 07975 for an offset of 4 in BC1 (8 bytes a block) and of 6 in `R8G8B8A8_UNORM` (4 bytes), and nothing for an offset of 6 in `D32_SFLOAT`. Not checking, measuring against 4, or not exempting depth, each fails it (renders/mutations.out).
an uncompressed format is checked by the same code | the header: the rules are "for the image's texel block", and an uncompressed format's block is 1 x 1 x 1, so only `bufferOffset` can break a rule. The test's `R8G8B8A8_UNORM` region at (3, 5), 7 x 1, row length 9, offset 12, breaks nothing, and an offset of 6 breaks 07975: returning early for an uncompressed format fails it (renders/mutations.out).
a format the table has not gives an empty list, without reading its `FormatInfo` | the header: "A format FindFormat does not have breaks no rule here". The test asks for `G8_B8R8_2PLANE_420_UNORM`; reading through the null pointer stops the whole test run, not one test (renders/mutations.out).

@checks

@hint
`FindFormat` (given with Lesson 49), and `MipExtent` and `ExtentOf` (Lesson 48), as in Step 8; the region's level is
`region.imageSubresource.mipLevel`. `std::to_string` turns each number into text. `imageOffset`'s members are
`int32_t` and the block's sides `uint32_t`: turn the offset into a `uint32_t` before taking a remainder or adding it to
a size. Two small lambdas, one for an offset and one for a size, each taking the axis's name, the numbers and the VUID,
keep the six checks to six short lines.

@pseudo
f = FindFormat(image.format)
if f is null: return no problems
block = f.blockExtent
level = MipExtent(ExtentOf(image), region.imageSubresource.mipLevel)
blockText = "4 x 4 x 1"            (the block's width x height x depth)

for x, y, z, with the block's width, height, depth, VUIDs 07274-07276:
    if offset % side != 0:
        "imageOffset.x 2 is not a multiple of the block, 4 x 4 x 1
         (VUID-vkCmdCopyBufferToImage-dstImage-07274)"
        (each message is one line: broken here only to fit)
for width, height, depth, with the level's edge, VUIDs 00207-00209:
    if offset + size != edge and size % side != 0:
        "imageExtent.width 6 is not a multiple of the block, 4 x 4 x 1,
         and does not reach the level's edge, 16
         (VUID-vkCmdCopyBufferToImage-dstImage-00207)"
if bufferRowLength % block width != 0:
    "bufferRowLength 6 is not a multiple of the block's width, 4
     (VUID-vkCmdCopyBufferToImage-bufferRowLength-09106)"
if bufferImageHeight % block height != 0:
    the same, "bufferImageHeight ... the block's height ..."
    (VUID-vkCmdCopyBufferToImage-bufferImageHeight-09107)
if no component is 'D' or 'S' and bufferOffset % f.blockBytes != 0:
    "bufferOffset 4 is not a multiple of the block's 8 bytes
     (VUID-vkCmdCopyBufferToImage-dstImage-07975)"
return every message, in that order

@mine

@seen Four: every block rule, the edge of the level, and the order; and on the GPU, a whole BC1 mip chain, sized by
`ImageBytes`, uploaded and copied back the same, each level's region checked by `CopyRegionProblems`.

## Step 10 · The families, and whether a device has one {quick} `std::vector<VkFormat> FamilyFormats(CompressionFamily family);   bool HasFamily(VkPhysicalDevice physical, CompressionFamily family);`

@job
`FamilyFormats` lists the formats of one [[family]]'s table in the specification (Step 3), in the order of the format
table: 16 for BC, 10 for ETC2 and EAC, 28 for ASTC's LDR formats. `HasFamily` says whether a physical device has that
[[family]] the way Step 3's rule asks: every one of its formats with all three of the rule's features, with optimal
tiling. Neither returns an error: `HasFamily`'s answer is yes or no. In `Compressed.cpp`.

@idea
1. **A [[family]] is a list from the format table.** `AllFormats()` (`FormatTable.hpp`, given with
   [Lesson 49](lesson:49#step-8)) is every format of the table in a fixed order, each a `FormatInfo` with its `name`
   as text and whether it is `compressed`. The table keeps no [[family]] of its own (vk.xml's `compressed` attribute is
   not in it), so the name decides: `FamilyFormats` is a [[filter]] over the table, in its order.
2. **The names of each [[family]].** BC's names begin `VK_FORMAT_BC`; ETC2 and EAC's begin `VK_FORMAT_ETC2_` or
   `VK_FORMAT_EAC_`; ASTC's begin `VK_FORMAT_ASTC_`, and only those that end `_UNORM_BLOCK` or `_SRGB_BLOCK` are in
   the table that makes a [[family]] whole (Step 3): the HDR ones, `_SFLOAT_BLOCK`, are left out. A helper in an
   unnamed namespace that answers "is this name in this [[family]]?" with a `switch` keeps the [[filter]] to one loop.
   Asking that the format is `compressed` as well costs nothing, and keeps the list to the kind of format the tables
   are about.
3. **What a device has, format by format.** `QueryFormatFeatures` ([Lesson 50](lesson:50#step-8)) gives a format's
   features on a physical device, as three sets of `VkFormatFeatureFlags2` bits: `linear`, `optimal` and `buffer`.
   Textures are optimal, and the rule names optimal tiling, so `optimal` is the set read.
4. **All three features, on every format.** The rule asks for `SAMPLED_IMAGE`, `BLIT_SRC` and
   `SAMPLED_IMAGE_FILTER_LINEAR` together: a format has them when its set AND the three equals the three ("not zero"
   would only say it has one). And the rule is about the whole list (Step 3): a device with three BC formats does not
   have the BC [[family]], and a renderer cannot count on the other thirteen. So `HasFamily` walks `FamilyFormats` and
   gives up at the first format short of a feature: "all of them" is "none missing". The figure is that loop.
5. **Why these three, and not `BLIT_DST`.** They are what it takes to sample a texture, filtered, and to blit from it
   (into an uncompressed image, say). None makes a compressed image a blit's destination: that is `BLIT_DST`, which no
   compressed format's table asks for, and which the course's GPU gives none of the table's 76 compressed formats
   (Step 3's measurement). So a compressed texture's mip levels are
   not made by blits: they are encoded with the texture, offline, and copied in whole.

@figure has_family

@plan
1. In an unnamed namespace, write a helper that takes a format's name and a [[family]], and answers with a `switch` on
   the [[family]]: `Bc`, whether the name begins with `"VK_FORMAT_BC"`; `EtcEac`, whether it begins with
   `"VK_FORMAT_ETC2_"` or `"VK_FORMAT_EAC_"`; `AstcLdr`, whether it begins with `"VK_FORMAT_ASTC_"` and ends with
   `"_UNORM_BLOCK"` or `"_SRGB_BLOCK"`. After the `switch`, answer `false`.
2. `FamilyFormats`: for each `FormatInfo` of `AllFormats()`, in order, keep its format when it is `compressed` and the
   helper says its name is in the [[family]]. Return the kept formats.
3. `HasFamily`: put the three bits the rule needs, `VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT`,
   `VK_FORMAT_FEATURE_2_BLIT_SRC_BIT` and `VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT`, into one set.
4. For each format of `FamilyFormats` of the [[family]]: ask `QueryFormatFeatures` about the physical device and the
   format, and take its `optimal` set. If that set lacks any of the three bits, return `false`.
5. After the loop, return `true`.

@rules
a format belongs to a [[family]] by its name: `Bc`, names that begin `VK_FORMAT_BC`; `EtcEac`, names that begin `VK_FORMAT_ETC2_` or `VK_FORMAT_EAC_`; `AstcLdr`, names that begin `VK_FORMAT_ASTC_` and end `_UNORM_BLOCK` or `_SRGB_BLOCK` | the header: "The formats of [[family]]'s table in the specification's Required Format Support", 16, 10 and 28 (the enum's comments). The course's format table keeps only whether a format is compressed, not the registry's own attribute for it (vk.xml's `compressed="BC"`, `"ETC2"`, `"EAC"`, `"ASTC LDR"` and others), so the name decides; the 1.3.275 registry's vk.xml, which the format table is generated from, gives the same counts by its attribute: 16 BC, 6 ETC2 and 4 EAC, 28 ASTC LDR. The 1.4.357 registry's also marks 20 3D ASTC formats (`VK_FORMAT_ASTC_3x3x3_UNORM_BLOCK_EXT` and the others ending `_BLOCK_EXT`) "ASTC LDR": they are not in the specification's table, nor in the course's format table, and the name rule would leave them out anyway. The test checks the three counts, and that every format listed is compressed. Losing BC7, or EAC, fails it (renders/mutations.out).
not the HDR ASTC formats, `_SFLOAT_BLOCK` | Step 3: the table that makes a [[family]] whole lists ASTC's UNORM and SRGB formats only. The test checks that `ASTC_4x4_SFLOAT_BLOCK` is not in the list and `ASTC_12x12_SRGB_BLOCK` is. Letting the HDR ones in, or leaving the SRGB ones out, fails it (renders/mutations.out).
in the order of `AllFormats()` | the header: "in the order of the format table". The test expects BC's list to begin with `BC1_RGB_UNORM_BLOCK` and end with `BC7_SRGB_BLOCK`; the list built back to front fails it (renders/mutations.out).
`HasFamily` is true only when every format of `FamilyFormats(family)` has all three of `SAMPLED_IMAGE`, `BLIT_SRC` and `SAMPLED_IMAGE_FILTER_LINEAR` | the header: "every format of [[family]] as the specification asks of a [[family]] it supports". The GPU test works out the same answer from the formats for each of the three [[families]], expects `HasFamily` to agree, and expects at least one to be true; asking about the BC list whatever the [[family]] fails it (renders/mutations.out). But the course's GPU has every BC format with all three features and no ETC2/EAC or ASTC LDR format with any of them (Step 3's measurement, renders/make.out), so two mistakes give the same answers here and pass every test: asking that any one format of the [[family]] has the features, and asking that a format has any one of the three features rather than all (measured: the tests were run with the reference changed each way, and passed, renders/mutations.out). Both are checked only by reading it.
the features read are those of optimal tiling | the header: "with optimal tiling"; textures are optimal. This GPU cannot show the difference: a `HasFamily` that read the linear features passed every test here (measured: the tests were run with the reference changed that way, renders/mutations.out), and Lesson 50, Step 4 measured linear tiling with the same features as optimal for 209 of the table's 215 formats. Checked only by reading it.

@checks "CopyRegionProblems refuses what the validation layer objects to" judges Step 9's function, but starts passing
here: it asks `HasFamily` whether BC is there first. It is skipped without the validation layer, and on a GPU without BC.

@hint
`AllFormats()` (given with Lesson 49) is the format table; a `FormatInfo`'s `name` is a `std::string_view`, which has `starts_with`
and `ends_with`. `QueryFormatFeatures(physical, format).optimal` is Lesson 50's, a `VkFormatFeatureFlags2`, so the
three bits are the `VK_FORMAT_FEATURE_2_` ones. A format has all three when its features AND the three equal the three;
"not zero" would only say it has one. A helper in an unnamed namespace that answers "is this name in this [[family]]?"
with a `switch` keeps `FamilyFormats` to one loop.

@pseudo
InFamily(name, family):                     (an unnamed namespace)
    Bc:      name starts with "VK_FORMAT_BC"
    EtcEac:  name starts with "VK_FORMAT_ETC2_" or "VK_FORMAT_EAC_"
    AstcLdr: name starts with "VK_FORMAT_ASTC_"
             and ends with "_UNORM_BLOCK" or "_SRGB_BLOCK"

FamilyFormats(family):
    for each f of AllFormats(), in order:
        if f.compressed and InFamily(f.name, family): keep f.format
    return the kept formats

HasFamily(physical, family):
    need = SAMPLED_IMAGE | BLIT_SRC | SAMPLED_IMAGE_FILTER_LINEAR
           (the VK_FORMAT_FEATURE_2_ bits)
    for each format of FamilyFormats(family):
        if QueryFormatFeatures(physical, format).optimal
           lacks any bit of need:
            return false
    return true

@mine

@seen Seven: the [[families]]; on the GPU, that the device has one and `HasFamily` says which; and the copy rules agreeing
with the validation layer on nine regions, a test that waited for `HasFamily` to know whether BC is there.
What this GPU cannot test: it has every BC format with all three features and no ETC2/EAC or ASTC LDR format with any
of them (Step 3's measurement), so a
`HasFamily` that asked for any one format of the [[family]], not all, or for any one of the three features, would give
the same answers here and still pass. On a device with part of a [[family]], only "all of them" says no.

## Step 11 · A BC1 block, packed and decoded {think} `std::array<std::byte, 8> PackBc1Block(uint16_t color0, uint16_t color1, const std::array<uint8_t, 16>& codes) noexcept;   std::array<TexelValue, 16> DecodeBc1Block(std::span<const std::byte, 8> block, bool alpha) noexcept;`

@job
`PackBc1Block` makes the 8 bytes of a BC1 block from its two colours and its 16 texels' codes, laid out as Step 4's
figure shows. `DecodeBc1Block` goes the other way: from the 8 bytes, the 16 texels as numbers, red, green, blue and
alpha, by the Data Format Specification's rule in exact arithmetic; `alpha` says whether the block is `BC1_RGBA`'s,
whose black is transparent. Neither can fail. A packer is here because a test needs blocks whose texels it knows:
`PackBc1Block` makes them from two colours and 16 codes, which is also how an encoder writes its answer. In
`Compressed.cpp`.

@idea
1. **Packing is bit [[layout]].** The two colours are 16-bit numbers, stored low byte first; the 16 codes go into one
   32-bit word, texel i = 4y + x in bits 2i and 2i + 1, stored lowest byte first (Step 4's figure). Only a code's low
   2 bits count: a larger number would [[spill]] into the next texel's bits.
2. **Decoding reads the same [[layout]] back.** The colours and the word come back exactly as `PackBc1Block` writes them.
   Each byte is turned into an unsigned 32-bit number before it is shifted up by 8, 16 or 24. Left alone, a byte
   becomes a signed `int` first, and byte 7 shifted up by 24 lands in that `int`'s sign bit whenever it is 0x80 or
   more. C++20, which the course builds with, defines that shift; the standards before it did not define it fully.
   Unsigned, the arithmetic is plain bits under every standard.
3. **The colours as numbers.** Each colour is R5G6B5: red the top 5 bits over 31, green the next 6 over 63, blue the
   low 5 over 31. One small helper that turns a 16-bit colour into three `double`s serves both colours.
4. **One decision for the block: its mode.** It comes from comparing the two colours as 16-bit numbers, not as
   colours: four colours when color0 > color1; three and black otherwise, equal colours included. It costs no bits:
   the order of the two colours is the choice. The figure is the decode, from this decision on.
5. **Each texel's code picks a colour, component by component.** Codes 0 and 1 are the two colours; codes 2 and 3 are
   the thirds in four-colour mode, the midpoint and black in three-colour mode. Worked in `double`, exactly as the
   Data Format Specification writes the rule, never rounded to 8 bits: each GPU rounds its own way (Step 5), and a
   test allows for that, not the decoder.
6. **Alpha, at one code of one mode.** Alpha is 1 everywhere but at code 3 of a three-colour block in `BC1_RGBA`,
   whose black is transparent; the two formats share their blocks, so the caller says which it has, with `alpha`.
7. **What the header fixes.** The result is 16 of Lesson 49's `TexelValue`, R, G, B, A as a shader reads them, texel
   4y + x at index 4y + x. The block comes as a `std::span<const std::byte, 8>`: a block is exactly 8 bytes, the size
   is in the type, and a span of another size does not convert to it. Both functions are `noexcept`, as the header
   declares: bits and arithmetic on what they are given cannot fail.

@figure decode_flow

@plan
1. `PackBc1Block`: start a 32-bit word at `0u`. For each texel i of the 16, take the low 2 bits of its code and put
   them into the word at bit 2i.
2. Return the 8 bytes: `color0`'s low byte, then its high byte; `color1`'s low byte, then its high byte; then the
   word's four bytes, lowest first.
3. `DecodeBc1Block`: read `color0` from bytes 0 and 1, and `color1` from bytes 2 and 3, the low byte first; read the
   word from bytes 4 to 7, byte 4 the lowest.
4. Unpack each colour into three `double`s: red, the top 5 bits over `31.0`; green, the next 6 over `63.0`; blue, the
   low 5 over `31.0`.
5. For each texel i of the 16, its code is the 2 bits of the word at bit 2i. For each of red, green and blue: code 0
   gives colour 0's component, code 1 colour 1's. If `color0` is greater than `color1`, code 2 gives two thirds of
   colour 0's and one third of colour 1's, and code 3 one third and two thirds. Otherwise code 2 gives the mean of the
   two, and code 3 gives `0.0`.
6. The texel's alpha is `0.0` when `alpha` is true, `color0` is not greater than `color1`, and the code is 3;
   otherwise it is `1.0`.
7. Return the 16 texels, texel i at index i.

@rules
`PackBc1Block`'s bytes: 0 and 1 are `color0`, low byte first; 2 and 3 are `color1`, low byte first; 4 to 7 are the code word, lowest byte first | the header: "color0 and color1 ... little-endian, then ... a little-endian 32-bit word" (Step 4's [[layout]]). The test packs `0xF81F` and `0x07E0` and expects bytes 0 to 3 to be `1F F8 E0 07`. color0 high byte first, or color0 written twice, fails it (renders/mutations.out).
texel i's code, i being 4y + x, goes into bits 2i and 2i + 1 of the word | the header: "texel (x, y) in bits 2 (4y + x) and 2 (4y + x) + 1". The test packs codes 1, 2, 6, 3 and 7 into texels 0, 1, 2, 4 and 15 and expects bytes 4 to 7 to be `29 03 00 C0`; the codes taken in reverse order fail it (renders/mutations.out).
only the low 2 bits of a code count | the header: "only its low 2 bits are used". The test gives texel 2 the code 6 and texel 15 the code 7; unmasked, the 4 of 6 lands in texel 3's bits, and the test fails (renders/mutations.out).
`DecodeBc1Block` reads the colours and the word back as `PackBc1Block` writes them | the header describes a block's 8 bytes once, at `PackBc1Block`; the decode test makes every block it decodes with `PackBc1Block`, so the two must agree, and the pack test fixes the [[layout]]. The colours read the other way round, or the word read high byte first, fails it and the GPU test (renders/mutations.out).
each colour is R5G6B5: red the top 5 bits over 31, green the next 6 over 63, blue the low 5 over 31 | the header: "red c >> 11 over 31, green over 63, blue over 31"; Step 4: "the R channel in the high 5 bits, G in the next 6 bits and B in the low 5 bits". The test expects a green of 21 to decode to 21 / 63. Red and blue swapped, or green over 31, fails it and the GPU test (renders/mutations.out).
the mode is decided by the two colours as 16-bit integers: four colours when color0 > color1; three and black otherwise, equal colours included | the header: "When color0 > color1 ... Otherwise". Two colours can differ in red and green the other way round, so the numbers decide, not a colour. The test decodes a block whose two colours are equal and expects code 3 to be black, alpha 0; deciding by `>=` fails it (renders/mutations.out).
four colours: code 0 is colour 0, 1 is colour 1, 2 is (2 × colour 0 + colour 1) / 3, 3 is (colour 0 + 2 × colour 1) / 3, each component on its own | the header, and Step 4's rule. The test's red-then-blue block expects code 2 to be red 2/3, blue 1/3, and code 3 red 1/3, blue 2/3; the two thirds swapped fail it and the GPU test (renders/mutations.out).
three colours: code 2 is (colour 0 + colour 1) / 2, and code 3 is black, 0 in all three | the header, and Step 4's rule; the test's blue-then-red block expects code 2 to be 0.5 and 0.5, code 3 all zero. A white in place of the black fails it and the GPU test (renders/mutations.out).
alpha is 0 only when `alpha` is true, the block is three-colour and the code is 3; every other alpha is 1 | the header: "black, with alpha 0 when alpha (BC1_RGBA) and 1 when not (BC1_RGB). Every other alpha is 1". The test expects alpha 1 for every texel of a four-colour block, 0 for code 3 of a three-colour block with `alpha`, 1 for its code 2, and 1 for code 3 without `alpha`. Each of three mistakes, alpha 0 without `alpha`, alpha 0 at code 3 of a four-colour block, and alpha always 1, fails it (renders/mutations.out).
texel i of the result is texel 4y + x | the header: "texel 4y + x"; the order of the codes. The test sets the code of texel 6, (2, 1), alone, and expects only texel 6 to be blue; the texels decoded in reverse order fail it (renders/mutations.out).
the numbers are exact, in `double`, never rounded to 8 bits | the header: "In exact arithmetic, as the Khronos Data Format Specification writes it"; Step 5: each GPU rounds its own way, so the CPU side keeps the rule, and a check allows the rounding. The decode test allows 1e-12 for the mixed colours and compares black and every alpha exactly; the GPU test allows 2 of 255 for red, green and blue, and 1e-6 for alpha. Rounding each component to 8 bits fails the decode test (renders/mutations.out).

@checks

@hint
`std::to_integer<uint8_t>(block[i])` reads a byte as a number, and `std::byte(n)` makes a byte from a number from 0
to 255. Turn each byte into a `uint32_t` before shifting it up by 8, 16 or 24. A small `unpack(colour)` lambda
that returns three `double`s serves both colours. A `TexelValue`'s components are its `rgba` array, red first.

@pseudo
PackBc1Block(color0, color1, codes):
    bits = 0
    for each texel i of 16: bits |= (codes[i] & 3) << 2i
    return the 8 bytes:
        color0 & 0xFF, color0 >> 8, color1 & 0xFF, color1 >> 8,
        then bits's four bytes, lowest first

DecodeBc1Block(block, alpha):
    c0 = byte 0 | byte 1 << 8;    c1 = byte 2 | byte 3 << 8
    bits = bytes 4 to 7, byte 4 the lowest
    unpack(c) = { (c >> 11) / 31.0, ((c >> 5) & 63) / 63.0,
                  (c & 31) / 31.0 }
    rgb0 = unpack(c0);  rgb1 = unpack(c1)
    for each texel i of 16:
        code = (bits >> 2i) & 3
        for each of R, G, B, with a from rgb0 and b from rgb1:
            code 0: a                code 1: b
            if c0 > c1:  code 2: (2a + b) / 3   code 3: (a + 2b) / 3
            otherwise:   code 2: (a + b) / 2    code 3: 0
        alpha: 0 if alpha and c0 <= c1 and code is 3, else 1
    return the 16 texels

@mine

@seen All ten: the blocks packed and decoded, and a random BC1 image read back by the GPU to 2 of 255 of
`DecodeBc1Block`.

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 51)
TestEngine.bat 51
REM this lesson and every one before it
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

**Done when** all 10 pass, and `TestEngine.bat 51 upto` passes too. Four need a GPU; on a machine without one they are
skipped, and say so. The BC1 tests are skipped, saying why, on a GPU without BC formats, and the last when the
validation layer is not installed.

@box At work
This course writes no encoder: choosing two colours and sixteen codes well for each block is a search over many
choices, which texture tools make when the textures are made. The framework's part is what this lesson wrote:
ask which [[family]] the device has, choose the files shipped in it, size the upload with `ImageBytes`, copy each level
whole, and check what the GPU decodes against a CPU decoder that keeps the specification's rule.
@end

# Going deeper

@details Why BC1 has a transparent black
The mode is chosen by the order of the two colours, so it costs no bits: an encoder that wants four colours puts the
larger number first, and one that wants a hole, for a leaf or a fence, puts it second and uses code 3. That suits
textures with cut-outs (Lesson 44): one bit of alpha, on or off, inside the same 8 bytes.
@end

# Where this shows up next

- [Lesson 52](lesson:52) asks before it tests: features, limits and formats, and when to skip.
- [Lesson 53](lesson:53) is about checking results, and choosing tolerances like this lesson's 2 of 255.
