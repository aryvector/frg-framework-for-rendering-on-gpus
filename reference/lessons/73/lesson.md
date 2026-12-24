lesson: 73
title: Sparse resources
emoji: 🧩
kind: Engine
time: about two hours: ten minutes of warm-up, thirty of reading, then five steps, three fully tested here.
shape: 4

# Warm-up

One fixit from Lesson 72, about ten minutes. A colleague's test runs a hundred times to catch a missing barrier, and
passes on the bug. Before you open a hint, say what in Lesson 72 saw the missing barrier, and what did not.

@fixit 72a

# Before you start

@outcome
An image at its full size from the first moment, with memory behind only the parts you choose: a sparse image, bound
one tile at a time. First what the course's GPU offers ({os|it cannot bind sparse memory|on Linux it can bind sparse memory}), the tiles of a 1000 by 600
image worked by arithmetic, and the rules a bind must keep. Then `Sparse.cpp`: the tiles of each level, the bind of
each tile, a check of a plan of binds before it is bound, the device's [[layout]], and the bind itself.

**Time:** about two hours. Ten minutes of warm-up, thirty of reading, then five steps. {os|On the course's GPU, Steps
9 to 11 are tested in full, Step 13 in part and Step 12 not at all (Step 2 says why).|All five are tested on the course's GPU.}

@figure route

@labels

# Part 1 · The problem

## Step 1 · An image with no memory yet {background}

**What it is for.** A terrain texture of 16384 by 16384 texels, four bytes each, is 1 GiB. A frame looks at a small
part of it. A sparse image lets a program keep the whole image and pay memory only for the parts in use.

**Where it sits.** Every image so far was one block of memory, bound once, whole, before its first use: Lesson 26's
images allocate and bind in one go. A *sparse image* separates the two. It is made with the create flags
`VK_IMAGE_CREATE_SPARSE_BINDING_BIT` and `VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT`. Then it has its size, its format, its
mip levels (its halvings, Lesson 26), a view and a place in a descriptor, and no memory. The specification:
"After creating a VkImage with VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT, all image subresources are considered unbound"
(the chapter "Sparse Resources", Vulkan-Docs 1.4.357).

One new word: a **tile**. Each level of a sparse image is cut into tiles, all the same size in texels. The
specification calls a tile a *sparse image block*.

A second new word: a **page**. Memory is bound to a tile one page at a time: one tile, one page of a `VkDeviceMemory`.
The call that binds is `vkQueueBindSparse`. It is a queue operation of its own, not a command in a command buffer.

@figure pages

A third word: **resident**. A tile with a page is resident; a tile with none is not. The shader and the descriptor
still see the whole image. Bind the tiles needed now, unbind the ones that are not, and the image never changes.

## Step 2 · Measured: what the course's GPU offers {background}

Sparse images are optional. Each part of them is a device feature ([Lesson 06](lesson:6) chains features into the
device), and the queue that binds must have the ability too. `renders/measure73.cpp`, built with MSVC 19.51 and run
by `renders/make.py` with the validation layer 1.4.357, asks the course's GPU:

@terminal renders/make.out 1-8

The four features:

- `sparseBinding` binds memory to a resource piece by piece.
- `sparseResidencyImage2D` lets a 2D image have tiles with no page.
- `sparseResidencyAliased` lets two tiles share a page (Step 5).
- `shaderResourceResidency` lets a shader ask whether a tile is resident (Step 4).

{os|The course's GPU has none of them, and its one queue family cannot bind sparse memory.|The course's GPU has all four, and its one queue family can bind sparse memory. This is the newer lavapipe that Linux systems have; the one the course uses on Windows has none of them.}

{os|It still answers|It also answers} questions about formats. Asked for the tile of five formats, as a 2D sampled image:

@terminal renders/make.out 9-14

Each tile is 64 KiB of texels. That is the *standard block shape* (`residencyStandard2DBlockShape` 1 above): "All
currently defined standard sparse image block shapes are 64 KB in size" (the chapter "Sparse Resources"). So the fewer
bytes a texel, the more texels a tile: 256 by 256 of one byte, 128 by 128 of four, 64 by 64 of sixteen.

@windows
A device with the sparse features turned on cannot be made here, and so nothing more can be asked. The program's
other six cases, 4 to 9, each bind tiles, so they are not run:

@terminal renders/make.out 15-19 linux same

So on this page nothing binds a real tile. Steps 3 to 7 work from these tile sizes and from the specification. Three
of this lesson's tests need a GPU that binds sparse 2D images: on the course's GPU they are skipped, and say why
(Step 8).
@end
@linux
Then it makes a sparse image, and asks for its tiles. Step 3 works out the same numbers by hand:

@terminal renders/make.linux.out 15-29

Three of this lesson's tests need a GPU that binds sparse 2D images. On Linux they run.
@end

## Step 3 · One image's tiles {background}

A sparse 1000 by 600 `R8G8B8A8_UNORM` image of 10 levels, with Step 2's tile of 128 by 128. Each level is counted from
its own size, halved with a floor of 1, as [Lesson 48](lesson:48#step-9)'s `MipExtent` halves it. Each side over
128, rounded up:

| Level | Texels | Tiles across x down | Tiles |
|---|---|---|---|
| 0 | 1000 x 600 | 8 x 5 | 40 |
| 1 | 500 x 300 | 4 x 3 | 12 |
| 2 | 250 x 150 | 2 x 2 | 4 |
| 3 to 9 | 125 x 75 down to 1 x 1 | 1 x 1 each | 7 |

@figure tiles

1000 over 128 is 7.8, so the last column of level 0 is part full, 104 texels wide. It is still a tile, with a page of
its own: "Any bound partially-used-sparse-blocks must still have their full sparse block size in bytes allocated in
memory" (the chapter "Sparse Resources"). The last row is 88 texels high. From level 3 down, a level is smaller than
a tile and still takes one. In all, 63 tiles; at 64 KiB a page, 4128768 bytes to bind the whole image.

One more word: the **mip tail**. A device may put the levels smaller than a tile into one block, bound as a whole,
not tile by tile. The tail is bound through the image's *opaque range*: the image's memory seen as one flat run of
bytes, where a bind gives a byte offset, `resourceOffset`, instead of a level and texels. The specification: "Binding
the mip tail for any aspect must only be performed using VkSparseImageOpaqueMemoryBindInfo" (the chapter "Sparse
Resources").

A device says, for each image, the first level of its tail. For an image with no tail, this lesson writes that first
level as the level count, 10 here, one past the last level. Step 12 makes a device's answer fit that. The table
above is that case. {os|The course's GPU makes no sparse image, so it cannot be asked. So the tests write these numbers
by hand|It is what the course's GPU answers for this image on Linux: a tail from level 10, of 0 bytes (Step 2). The tests that need no GPU write these numbers
by hand}: this image with no tail, and the same image with a tail from level 3 (Step 9).

`residencyAlignedMipSize`, 0 above, limits which levels may go in the tail. The specification: "If this property is
not reported, only mip levels with dimensions smaller than the imageGranularity member of the
VkSparseImageFormatProperties structure will be placed in the mip tail." With it, a device may also put a level whose
size is not a whole number of tiles in the tail; 1000 is not, so level 0 itself could go there. Two GPU tests bind
tiles of levels 0 and 1, and are skipped, saying why, on a device that puts either in the tail.

## Step 4 · What a shader reads from a tile with no page {background}

A shader reads a sparse image as any other. A tile that is not resident has no texels. What it reads as is the
device's choice, and `residencyNonResidentStrict` (0 on the course's GPU, Step 2) says which choice it makes. The
specification: "If this property is VK_TRUE, access to non-resident regions of resources will be guaranteed to return
values as if the resource was populated with 0; writes to non-resident regions will be discarded." And without it:
"reads of unbound regions of the image will return undefined values. Both reads and writes are still considered safe
and will not affect other resources or populated regions of the image" (the chapter "Sparse Resources").

So the texel alone cannot tell a missing tile from a black one. A shader that must tell them apart asks for a
residency code: GLSL's `sparseTexelFetchARB` (the extension `GL_ARB_sparse_texture2`, and the feature
`shaderResourceResidency`) returns the texel and a code that `sparseTexelsResidentARB` reads as resident or not. One of
this lesson's GPU tests reads every tile of levels 0 and 1 that way. {os|It is skipped on the course's GPU, which has
neither the feature nor sparse images.|On Linux it runs.}

@linux Measured on Linux
Two tiles of level 0 were bound, and three were filled: (0, 0) red, (7, 4) green, and (1, 0), which has no page, blue. A
shader then read the centre of each tile. A letter is the colour it read, 0 is black; `+` means resident, `-` not:

@terminal renders/make.linux.out 30-40

Tile (1, 0) has no page, and it read blue all the same: that is what `residencyNonResidentStrict` 0 allows. The
residency code still said "not resident".
@end

## Step 5 · Unbinding, and two tiles on one page {background}

A bind to `VK_NULL_HANDLE`, no memory, unbinds a tile. The specification's page for `VkSparseImageMemoryBind`: "If
memory is VK_NULL_HANDLE, the sparse image blocks are unbound", and of `memoryOffset`, "this value is ignored".

Two tiles may be bound to one page:

@figure aliased

Whether they then hold the same texels has three answers:

- **The `sparseResidencyAliased` feature, and the image made with `VK_IMAGE_CREATE_SPARSE_ALIASED_BIT`**: the
  promise. The feature's devices "are able to use the VK_BUFFER_CREATE_SPARSE_ALIASED_BIT and
  VK_IMAGE_CREATE_SPARSE_ALIASED_BIT flags for resource creation. These flags allow resources to access physical
  memory bound into multiple [[locations]] within one or more sparse resources in a data consistent fashion."
- **The feature, the image made without the flag**: the ordinary rules. "Failure to follow any of the above guidelines
  will require the application to abide by the normal, non-sparse resource aliasing rules. In this case memory cannot
  be accessed in a data consistent fashion." Allowed, and nothing promised.
- **No feature**: the rule against overlapping binds (Step 6) speaks of other resources, and these are two tiles of
  one image. No rule names this case, and nothing is promised either.

(All three from the chapter "Sparse Resources".) The framework counts two tiles on one page a mistake unless the
device has the feature and the image was made with the flag (Step 11).

## Step 6 · The rules of a tile's bind {background}

A tile's bind is a `VkSparseImageMemoryBind`. It holds a subresource, an `offset` and an `extent` in texels, a
`memory` and a `memoryOffset` in it. The subresource is the part of an image a bind or a barrier names: its aspect,
mip level and array layer ([Lesson 26, Step 5](lesson:26#step-5)). The bind's rules, each a VUID of the 1.4.357
registry:

| VUID | The rule, in the registry's words |
|---|---|
| `VkSparseImageMemoryBind-offset-01107` | "offset.x must be a multiple of the sparse image block width (VkSparseImageFormatProperties::imageGranularity.width) of the image"; 01109 the same for y |
| `VkSparseImageMemoryBind-extent-01108` | "extent.width must either be a multiple of the sparse image block width of the image, or else (extent.width + offset.x) must equal the width of the image subresource"; 01110 the same for the height |
| `VkSparseImageMemoryBind-memory-01105` | "memory and memoryOffset must match the memory requirements of the calling command's image": their alignment is the page (below) |
| `VkSparseImageMemoryBind-memory-01104` | "If the sparseResidencyAliased feature is not enabled, and if any other resources are bound to ranges of memory, the range of memory being bound must not overlap with those bound ranges" |
| `VkSparseImageMemoryBindInfo-subresource-01722` | "The subresource.mipLevel member of each element of pBinds must be less than the mipLevels specified in VkImageCreateInfo when image was created" |

The second row is the cut tile at the edge, 104 wide. In the third, the memory requirements' alignment is the page:
"For all sparse resources the VkMemoryRequirements::alignment member specifies both the binding granularity in bytes
and the required alignment of VkDeviceMemory" (the chapter "Sparse Resources"). One tile's bytes: 65536 with the
standard block shape (Step 2). The last row is the list the binds come in, `VkSparseImageMemoryBindInfo`.

Three things are not among those VUIDs:

- **A tile outside its level.** The specification describes the offset only as "the coordinates of the first texel
  within the image subresource to bind".
- **A page that runs past the end of the memory.** A tile's bind has no VUID for it; 01105 is the nearest. The opaque
  bind of the tail, `VkSparseMemoryBind`, has two: 01101, "memoryOffset must be less than the size of memory", and
  01102, "size must be less than or equal to the size of memory minus memoryOffset".
- **A tile bound twice at once.** `vkQueueBindSparse` takes its binds in batches. A *batch* is one `VkBindSparseInfo`:
  the binds that go to the queue together (Step 13). The specification: "Within a batch, a given range of a resource
  must not be bound more than once" (the chapter "Sparse Resources"). A sentence, not a VUID.

## Step 7 · What a check before the bind must cover {background}

The validation layer judges a bind when `vkQueueBindSparse` is called, and only where the layer is installed. {os|On the
course's GPU no bind can be made, so what the layer 1.4.357 says of a broken bind was not run here. What follows from
Step 6 alone|First what follows from
Step 6 alone}:

@figure rules

Three rules have no VUID, and the framework's own rule of Step 5 has none either. {os|Whether the layer 1.4.357 reports
them anyway could not be run here.|The layer 1.4.370 says nothing of them, as the box below shows.} The framework checks them itself, before the bind, in `ValidateTileBindings`
(Step 11). It checks the page's offset too (01105) and the level (01722), so that a wrong plan is reported with the
tile's name, with or without the layer, before any call. The offset and the extent it leaves to
`MakeTileBind`, which makes them right by construction (Step 10).

A whole 128 by 128 tile at the edge of level 0, at column 7, runs 24 texels past the 1000. It is still valid: 128 is
a multiple of the tile, the first half of 01108. The specification's description of the extent says the same: "The
extent must be a multiple of the sparse image block dimensions, except when binding sparse image blocks along the
edge of an image subresource it can instead be such that any coordinate of offset + extent equals the corresponding
dimensions of the image subresource" (the chapter "Sparse Resources"). Both forms take the same one page, the whole
of it (Step 3's quote). `MakeTileBind` still cuts the tile at the edge, for a reason of its own (Step 10).

@linux Measured on Linux: what the layer says
Eight binds, each in a batch of its own, with the validation layer 1.4.370 on. Seven break a rule:

@terminal renders/make.linux.out 57-81

The layer reports four of the seven. It says nothing of a tile outside the image (9b), a page that runs past the end of
its memory (9g), or a tile bound twice in one batch (9h). In every case the driver answered VK_SUCCESS. Two tiles on
one page without the aliasing feature passed in silence too (cases 7 and 8). `ValidateTileBindings` catches all of them.
@end

# Part 2 · Where the code goes

## Step 8 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/GpuMemory/Sparse.cpp` (new) | the tiles; the binds; the rules; the device's [[layout]]; the bind | 9 to 13 |

`Sparse.hpp` is given, with `TileCoord`, `SparseImageLayout` and `TileBinding`. `Sparse.cpp` starts as every file in
`frg/src` does (`frg/src/README.md`):

- its module's `Pch.hpp`, then `GpuMemory/Sparse.hpp` and `Resources/ImageView.hpp` (for `MipExtent`);
- a `using namespace` line for each other module whose names it uses (`FRG::Core` for `Result`, `FRG::Devices` for
  `Device`, `FRG::Resources` for `MipExtent`);
- then its definitions inside `namespace FRG::GpuMemory`.

Run `TestEngine.bat 73` from the `frg` folder before writing anything. {os|16 tests wait, for eight functions, and three
are skipped on the course's GPU, with the reason beside each|19 tests wait, for eight functions}:

@terminal sim/step-0.txt 4-57

# Part 3 · Build it

## Step 9 · The tiles of each level {quick sim=9} `bool IsInMipTail(const SparseImageLayout& layout, uint32_t level) noexcept;   VkExtent2D TilesInLevel(const SparseImageLayout& layout, uint32_t level) noexcept;   uint64_t TileCount(const SparseImageLayout& layout) noexcept;`

Three counts over a `SparseImageLayout`: the numbers a device gives for one sparse image (Step 12 asks for them).
Step 3's image, written by hand:

```
SparseImageLayout image;
image.extent = {1000u, 600u};    // level 0, in texels
image.mipLevels = 10u;
image.tile = {128u, 128u};       // R8G8B8A8_UNORM's tile on the course's GPU (Step 2)
image.pageBytes = 65536u;        // one tile's memory: 64 KiB
image.mipTailFirstLevel = 10u;   // no mip tail: it would start past the last level
VkExtent2D top = TilesInLevel(image, 0u);    // 8 x 5: 1000 x 600 texels, a part tile counted whole
VkExtent2D next = TilesInLevel(image, 1u);   // 4 x 3: 500 x 300 texels
VkExtent2D last = TilesInLevel(image, 9u);   // 1 x 1: 1 x 1 texel
bool tail = IsInMipTail(image, 9u);          // false: this image has no tail
uint64_t pages = TileCount(image);           // 63: 40 + 12 + 4, and 1 for each of levels 3 to 9
```

**The contract.** `IsInMipTail`: the level is at or past `mipTailFirstLevel`, and below `mipLevels`. `TilesInLevel`:
the level's size from `MipExtent`, each side over the tile, rounded up; `{0, 0}` for a level in the tail, a level at
or past `mipLevels`, or a tile of no width or height. `TileCount`: across times down, added over every level.

Further cases, from the tests. *Tailed* is Step 3's image with a tail from level 3, two pages at 56 pages into the
opaque range; *thin* is 1024 by 16, 11 levels, no tail:

| Call | Result | Why |
|---|---|---|
| `IsInMipTail(tailed, 2u)`, `(tailed, 3u)`, `(tailed, 9u)`, `(tailed, 10u)` | false, true, true, false | the tail is levels 3 to 9; level 10 does not exist |
| `TilesInLevel(tailed, 3u)` | 0 x 0 | the tail is bound whole, not as tiles |
| `TilesInLevel(image, 10u)` | 0 x 0 | no such level |
| `TileCount(tailed)` | 56 | 40 + 12 + 4: levels 0 to 2 only |
| `TilesInLevel(thin, 5u)`, `(thin, 10u)` | 1 x 1, 1 x 1 | level 5 is 32 by 1, never 32 by 0 |

@byhand
Q: A version that divides each side by the tile without rounding up. What is `top`?
A: 7 x 4: the part-full column and row are lost, and their texels never get a page. The test "Level 0 of 1000 x 600 is
8 x 5 tiles" fails.
Q: A version of `TilesInLevel` that forgets to ask `IsInMipTail`. What is `TileCount(tailed)`?
A: 63, not 56: levels 3 to 9 are counted as a tile each, 7 more, where the device expects one block.
Q: A version that halves the level size without a floor of 1. What is `TilesInLevel(thin, 5u)`?
A: 1 x 0: 16 halved five times is 0, and 0 rows of tiles. `MipExtent` stops at 1.
Q: Why count each level from its texels, not by halving the tile count of the level above?
A: Halved and rounded down, level 0's 5 rows give 2 for level 1, which has 3. Halved and rounded up, the counts are
right for this image but not for all. A level 257 texels wide is 3 tiles, the next, 128 wide, is 1, and 3 halved and
rounded up is 2. No test has such a width: checked only by reading.

**Also required.** All three `noexcept`, as the header declares them: a definition without it is refused by MSVC
19.51, "error C2382: 'f': redefinition; different exception specifications". `TileCount` takes each product in 64
bits: two 32-bit counts multiplied can pass 2^32. No test has a product near 2^32 or a tile of no size: both checked
only by reading.

**Write** `IsInMipTail`, `TilesInLevel` and `TileCount`, in the new `Sparse.cpp`.

@details Need a reminder? Division of whole numbers
`a / b` with whole numbers drops the remainder: 1000 / 128 is 7, and 1024 / 128 is 8.
@end

@nudge
1000 / 128 is 7. What can you add to the width before dividing, so that any remainder carries the result up to 8,
and 1024 still gives 8?

@nudge
`MipExtent` takes a `VkExtent3D`. What do you give it, from a [[layout]] whose extent has only a width and a height?

@nudge
`TileCount` adds a count for every level. Which function already gives 0 for the levels it must skip?

@mine

@seen Four of 16 pass: the four counting tests. The rest wait for the binds, the rules and the GPU functions.

## Step 10 · The binds {quick sim=10} `VkSparseImageMemoryBind MakeTileBind(const SparseImageLayout& layout, TileCoord tile, VkDeviceMemory memory, VkDeviceSize memoryOffset) noexcept;   VkSparseMemoryBind MakeMipTailBind(const SparseImageLayout& layout, VkDeviceMemory memory, VkDeviceSize memoryOffset) noexcept;`

A bind speaks texels; a `TileCoord` speaks tiles: its column `x`, its row `y`, and its `level`. `MakeTileBind`
translates one into the other. `MakeMipTailBind` makes the one bind of the whole tail. Neither checks anything: Step
11 does that. `memory` below is a made-up handle, since both functions only copy it:

```
VkDeviceMemory memory = reinterpret_cast<VkDeviceMemory>(uintptr_t(0x1234));   // made up: only copied
VkSparseImageMemoryBind inner = MakeTileBind(image, {1u, 2u, 0u}, memory, 131072u);
    // subresource {COLOR, level 0, layer 0}; offset (128, 256, 0); extent 128 x 128 x 1;
    // memory, memoryOffset 131072
VkSparseImageMemoryBind edge = MakeTileBind(image, {7u, 4u, 0u}, memory, 65536u);
    // offset (896, 512, 0); extent 104 x 88 x 1: what is left of the level from the corner
VkSparseImageMemoryBind off = MakeTileBind(image, {0u, 0u, 0u}, VK_NULL_HANDLE, 65536u);
    // memory VK_NULL_HANDLE, memoryOffset 0: the bind that unbinds tile (0, 0)
```

**The contract.** `MakeTileBind`:

- the colour aspect, the tile's level, layer 0;
- the corner in texels, the column times the tile's width and the row times its height;
- on each side a whole tile, or what is left of the level from the corner, whichever is smaller, 1 deep;
- the memory as given, and its offset as given, or 0 when unbinding.

`MakeMipTailBind`: `resourceOffset` the [[layout]]'s `mipTailOffset`, `size` its `mipTailBytes`, the memory and
offset as given.

The cut extent is exactly the texels the tile has, so the same offset and extent also serve as a copy region. A
copy must stay inside the image (VUID-vkCmdCopyBufferToImage-imageSubresource-07971); the GPU test copies into each
bound tile with its bind's own offset and extent.

Further cases, from the tests:

| Call | Result |
|---|---|
| tile (1, 2) of level 0, tiles of 128 x 64 | offset (128, 128, 0), extent 128 x 64 x 1 |
| tile (3, 2) of level 1 (500 x 300) | level 1, offset (384, 256, 0), extent 116 x 44 x 1 |
| `MakeMipTailBind(tailed, memory, 196608u)` | `resourceOffset` 3670016 (56 pages), `size` 131072 (2 pages), `memory`, `memoryOffset` 196608 |

@byhand
Q: A version that never cuts the edge: always a whole tile. What is `edge`'s extent?
A: 128 x 128 x 1. The bind itself is still valid (Step 7), but a copy with that region would end at texel 1024 of
1000 and break 07971. The test "The last tile of a level is cut where the level ends" fails.
Q: A version that cuts against level 0's size, whatever the tile's level. Tile (3, 2) of level 1?
A: 128 x 128 x 1, not 116 x 44: level 0 has room to spare at texel (384, 256).
Q: Tile (8, 0) of level 0, whose corner, texel 1024, is past the level's edge. What extent?
A: A whole tile, 128 x 128 x 1: there is nothing to cut to, and Step 11 reports the tile. An extent of 0 would break
rules of its own, VUID-VkSparseImageMemoryBind-extent-09388, "extent.width must be greater than 0", and 09389 for the
height. No test makes such a bind: checked only by reading.
Q: A version that keeps `memoryOffset` when unbinding. What does `off` hold?
A: `memoryOffset` 65536. The specification ignores it, but two unbindings of one tile would then be two different
binds; the test "Binding to no memory unbinds the tile" fails.

**Also required.** Both `noexcept`, as in Step 9. Ask whether the corner is inside the level before subtracting: a
`uint32_t` subtraction past 0 wraps round to a huge number.

**Write** `MakeTileBind` and `MakeMipTailBind`.

@details Need a reminder? std::min, and signed offsets
`std::min(a, b)` gives the smaller of two values of one type; both must be `uint32_t` here. `VkOffset3D`'s members are
`int32_t`: a `uint32_t` corner goes in through a cast, `int32_t(x)`.
@end

@nudge
The tile's corner in texels: what do you multiply the column by, and the row?

@nudge
Which level's size decides the cut, and which function gives it?

@mine

@seen Eight of 16 pass: the four binding tests join the counts.

## Step 11 · The rules, checked before the bind {think sim=11} `std::vector<std::string> ValidateTileBindings(const SparseImageLayout& layout, std::span<const TileBinding> bindings, VkDeviceSize memoryBytes, bool aliasingEnabled);`

`ValidateTileBindings` checks a plan before it is bound. A plan is a list of `TileBinding`s, all in one memory object
of `memoryBytes` bytes. Each holds a tile and the offset of its page, or no offset for an unbinding: a
`std::optional`. The list is one batch (Step 6). It returns one line for each rule a binding breaks; empty when the
plan is right:

```
std::vector<TileBinding> plan = {
    {{0u, 0u, 0u}, 0u},              // tile (0, 0) of level 0, on page 0
    {{8u, 0u, 0u}, 65536u},          // column 8: level 0 has columns 0 to 7
    {{2u, 0u, 0u}, 0u},              // page 0 again
    {{0u, 0u, 0u}, std::nullopt},    // tile (0, 0) again, to unbind it
};
std::vector<std::string> problems = ValidateTileBindings(image, plan, 2u * 65536u, false);
    // {"tile (8, 0) of level 0: outside the level, which is 8 x 5 tiles",
    //  "tile (2, 0) of level 0: memoryOffset 0 is tile (0, 0) of level 0's too, and aliasing is not
    //   enabled: the two are not data consistent",
    //  "tile (0, 0) of level 0: listed more than once, and one batch must not bind a range more than
    //   once (vkQueueBindSparse)"}
```

**The contract.** Each binding of the list, in list order, gets one line for each rule it breaks; NAME is "tile (x,
y) of level n":

| Rule broken | The line |
|---|---|
| the level is at or past `mipLevels` | "NAME: the image has N levels (VUID-VkSparseImageMemoryBindInfo-subresource-01722)" |
| the level is in the mip tail | "NAME: level n is in the mip tail, which is bound as a whole (MakeMipTailBind)" |
| x or y is past `TilesInLevel`'s counts | "NAME: outside the level, which is W x H tiles" |
| the same tile (x, y and level) is earlier in the list | "NAME: listed more than once, and one batch must not bind a range more than once (vkQueueBindSparse)" |
| the offset is not a multiple of `pageBytes` (not asked when `pageBytes` is 0) | "NAME: memoryOffset N is not a multiple of the page, P bytes (VUID-VkSparseImageMemoryBind-memory-01105)" |
| the page is not wholly inside the memory | "NAME: its page, at N, does not fit in M bytes of memory" |
| unless `aliasingEnabled`: another tile earlier in the list, with memory, in a level that exists and is not in the tail, has the same offset | "NAME: memoryOffset N is EARLIER's too, and aliasing is not enabled: the two are not data consistent" |

A binding whose level is wrong gets that one line and no more. An unbinding has no page, so only its level and the
list are asked of it. Each "earlier" rule names the first match only, once. Further cases, from the tests:

| Plan | `memoryBytes`, aliasing | Lines |
|---|---|---|
| level 3 of *tailed*, then level 10 | 4 pages, no | the mip tail; then "the image has 10 levels" with 01722 |
| tile (0, 0) at 4096 | 4 pages, no | one: not a multiple of the page, 01105 |
| tile (0, 0) at 65536 | 2 pages, no | none: the page ends exactly at the end |
| tile (0, 0) at 131072; at 65536 in 2 pages less a byte | 2 pages, no | does not fit |
| tile (0, 0) at 0xFFFFFFFFFFFF0000 | 2 pages, no | does not fit |
| tiles (1, 0) and (2, 0), both at 0 | 1 page, yes | none |
| tile (0, 0) twice at 0 | 2 pages, no | one: listed more than once, and no aliasing line |
| tile (0, 0) at 0, then at 65536 | 2 pages, yes | one: listed more than once, aliasing or not |
| tile (0, 0) of level 0 and of level 1 | 2 pages, no | none: two tiles |

@byhand
Q: A version that checks the page with `offset + pageBytes > memoryBytes`. The page at 0xFFFFFFFFFFFF0000?
A: No line. The sum wraps round past 2^64 to exactly 0, which is not above 131072. Asked as the offset against the
size, and then the size less the offset against a page, nothing wraps.
Q: A version that checks an unbinding as a page at offset 0. What does `problems` hold?
A: Four lines: the unbinding of (0, 0) now shares page 0 with tile (2, 0), "tile (0, 0) of level 0: memoryOffset 0 is
tile (2, 0) of level 0's too, ...". An unbinding takes no memory, so it has no page to check.
Q: A version that compares each binding with the later ones too, for aliasing. What does `problems` hold?
A: Four lines: the pair (0, 0) and (2, 0) is said twice, first at (0, 0), naming (2, 0), then at (2, 0).
Q: A version that leaves out "another tile" in the aliasing question. Tile (0, 0) twice at 0?
A: Two lines: listed more than once, and then the tile on the same page as itself.

**Also required.** A tile outside its level is still asked the page rules, so one binding can get several lines.
Each test's binding breaks one rule only, so that is checked only by reading. So is the level question of the
aliasing row: no test has an earlier binding in a bad level on the same page.

**Write** `ValidateTileBindings`, with two small [[helpers]] in an unnamed namespace above it: one that names a tile,
one that says whether two `TileCoord`s are the same tile.

@details Need a reminder? std::optional
`std::optional<VkDeviceSize> o` holds a value or nothing. `if (!o)` asks whether it is empty; `*o` gives the value
inside, and only when there is one. `std::nullopt` is the empty one.
@end

@nudge
After the two level questions, which questions still mean something for an unbinding, and which do not?

@nudge
The page must fit: which subtraction is safe, and what must be asked before it?

@nudge
For two tiles on one page, which bindings of the list do you compare a binding with, so that each pair is said once?

@mine

@seen {os|15 of 16 pass. The one that waits is `BindSparse`'s; the three GPU tests stay skipped.|15 of 19 pass. The four that wait need `QuerySparseLayout` or `BindSparse`; three of them use the GPU.}

## Step 12 · The device's layout {quick sim=12} `Core::Result<SparseImageLayout> QuerySparseLayout(const Devices::Device& device, VkImage image, VkExtent2D extent, uint32_t mipLevels);`

`QuerySparseLayout` asks the device about one sparse 2D image of colour, already made with `extent` and `mipLevels`,
and fills a `SparseImageLayout` with its answers. {os|The course's GPU makes no sparse image, so here it is asked about an
ordinary one|Here it is asked about an
ordinary one, to see it refuse}, made as Lesson 26 makes images:

```
Result<Image> plain = ImageBuilder().SetExtent(1000u, 600u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT).SetMipLevels(10u).Build(device, allocator);
    // an ordinary image of 10 levels, with its memory: no sparse flags
Result<SparseImageLayout> layout = QuerySparseLayout(device, plain->Handle(), {1000u, 600u}, 10u);
    // an error: FeatureUnsupported, "the device reports no sparse memory requirements for the image's
    // colour aspect"
```

Two queries hold the numbers, both about the image already made. `vkGetImageMemoryRequirements` fills a
`VkMemoryRequirements`. `vkGetImageSparseMemoryRequirements`, the usual Vulkan pair for a list (once for the count,
once for the array), gives one `VkSparseImageMemoryRequirements` "for a group of aspects of the image" (the chapter
"Sparse Resources"). For an ordinary image the count is 0, so no entry has the colour aspect.

**The contract.** From the memory requirements: `pageBytes` their alignment, `totalBytes` their size,
`memoryTypeBits` theirs. From the first sparse entry whose aspect mask has `VK_IMAGE_ASPECT_COLOR_BIT`:

- the tile, its `imageGranularity` width and height;
- `mipTailFirstLevel` its `imageMipTailFirstLod`, at most `mipLevels`;
- `mipTailBytes` its `imageMipTailSize` when the tail starts below `mipLevels`, else 0;
- `mipTailOffset` its `imageMipTailOffset`.

`extent` and `mipLevels` as given. No colour entry: `FeatureUnsupported`, with the words above.

The clamp makes "no tail" one value, `mipLevels`, as `IsInMipTail` expects; and a tail of no levels has 0 bytes, as
the header says. {os|On a GPU that binds sparse memory, the|The} test makes a sparse 1000 by 600 image. It expects:

- the extent and the level count back;
- a tile, a page and memory types that are not 0;
- a first tail level at most 10;
- a size at least the tiles' pages and the tail;
- an `R16G16B16A16_SFLOAT` image's tile equal to the device's format properties, width first.

@windows
That test is skipped on the course's GPU.
@end

@byhand
Q: A version that takes the first entry whatever its aspect. What does `layout` hold here?
A: The same error: an ordinary image has no entries at all. On a GPU that binds sparse images, a colour image usually
has one entry, the colour's{os| (not run here)|, as Step 2's had}, and no test makes an image of another aspect: checked only by reading.
Q: A version that answers `InvalidArgument` when no entry has the colour aspect?
A: `layout` holds `InvalidArgument`. No test reaches that answer: checked only by reading.

**Also required.** Nothing is logged: the error goes back in the `Result`. {os|On the course's GPU no test calls
`QuerySparseLayout`, so all of its success path is checked only by reading here.|}

**Write** `QuerySparseLayout`.

@details Need a reminder? The Vulkan pair for a list
`uint32_t n = 0u; vkGetX(..., &n, nullptr);` asks how many. Then a `std::vector` of that size, and
`vkGetX(..., &n, v.data());` fills it.
@end

@mine

@seen {os|Still 15 of 16: `QuerySparseLayout`'s test is skipped on the course's GPU, so nothing new passes.|16 of 19: `QuerySparseLayout`'s own test passes. The other two GPU tests also need `BindSparse`.}

## Step 13 · The bind {quick sim=13} `Core::Result<void> BindSparse(const Devices::Device& device, VkImage image, std::span<const VkSparseImageMemoryBind> tiles, std::span<const VkSparseMemoryBind> mipTail);`

`BindSparse` binds a list of tile binds and a list of tail binds to `image`, on the device's queue, in one batch, and
returns only when the binds are done. {os|On the course's GPU it can do two things: nothing, and refuse.|The GPU tests bind through it. The two cases below show it doing nothing, and refusing on a GPU whose queue cannot bind.}

```
Result<void> nothing = BindSparse(device, VK_NULL_HANDLE, {}, {});   // success: nothing to bind
VkSparseImageMemoryBind tile = MakeTileBind(image, {0u, 0u, 0u}, VK_NULL_HANDLE, 0u);
Result<void> refused = BindSparse(device, VK_NULL_HANDLE, std::span(&tile, 1u), {});
    // an error: FeatureUnsupported, "queue family 0 cannot bind sparse memory"
```

`device.GraphicsQueue()` gives the queue, with its `Handle()` and `FamilyIndex()`;
`vkGetPhysicalDeviceQueueFamilyProperties`, asked about `device.PhysicalHandle()`, lists the families. Binding is a
family's ability: the queue's family must have `VK_QUEUE_SPARSE_BINDING_BIT` (VUID-vkQueueBindSparse-queuetype, "The
queue must support VK_QUEUE_SPARSE_BINDING_BIT operations").

`vkQueueBindSparse` is not ordered against the command buffers on the same queue: "sparse binding operations are not
automatically ordered against command buffer execution, even within a single queue" (the chapter "Sparse
Resources"). So a bind is done when a fence says so. This one is a plain `VkFence` from `vkCreateFence`, not Lesson
15's `Fence` class: it lives inside one call, and `Sparse.hpp` depends only on `Core/Result.hpp` and
`Devices/Device.hpp` (`frg/HEADERS.md`).

**The contract.** Both lists empty: success, with no Vulkan call. A family without `VK_QUEUE_SPARSE_BINDING_BIT`:
`FeatureUnsupported`, "queue family N cannot bind sparse memory". Otherwise:

- the tiles (one `VkSparseImageMemoryBindInfo`) and the tail (one `VkSparseImageOpaqueMemoryBindInfo`) in one
  `VkBindSparseInfo`, a count of 0 for an empty list;
- a new fence given to the bind and waited for at most 5 seconds;
- the fence destroyed on every path.

The answer:

| What happened | The answer |
|---|---|
| `vkCreateFence` failed | `VulkanCallFailed`, "vkCreateFence", and its result |
| `vkQueueBindSparse` failed (no wait then) | `VulkanCallFailed`, "vkQueueBindSparse", and its result |
| the wait gave `VK_TIMEOUT` | `vkQueueWaitIdle` first; then `ErrorCode::Timeout`, "the binds were not done after 5 seconds" |
| the wait failed otherwise | `VulkanCallFailed`, "vkWaitForFences" |
| all succeeded | success |

The rules behind the rows. An empty list is left out because an info's `bindCount` "must be greater than 0"
(VUID-VkSparseImageMemoryBindInfo-bindCount-arraylength, and the same for the opaque info). The fence must be
unsignalled: "If fence is not VK_NULL_HANDLE, fence must be unsignaled" (VUID-vkQueueBindSparse-fence-01113). It is
destroyed only after the bind is done: "All queue submission commands that refer to fence must have completed
execution" (VUID-vkDestroyFence-fence-01120). A timeout is the answer "not yet", not a failed call
([Lesson 15, Step 5](lesson:15#step-5)); 5 seconds keeps a fence that is never signalled from waiting for ever.

@byhand
Q: A version that never asks the family. What does `refused` hold?
A: {os|`VulkanCallFailed`|On a GPU that cannot bind, `VulkanCallFailed`}, naming `vkQueueBindSparse`. The call reaches the layer 1.4.357, which reports
"vkQueueBindSparse(): pBindInfo[0].pImageBinds[0].image is VK_NULL_HANDLE.", and the tests' messenger stops the call.
No test sees it: {os|the GPU tests are skipped before they bind|where the GPU tests run, the family can bind}, and the empty bind returns before the question.
Q: A version without the first question, so that both lists empty go on to the family. What does `nothing` hold?
A: `FeatureUnsupported`, "queue family 0 cannot bind sparse memory": on {os|the course's GPU|a GPU that cannot bind}, the family question refuses
even an empty bind. The test "BindSparse with nothing to bind does nothing, and succeeds" fails{os||
there. On Linux's lavapipe the family can bind, so that test passes, and the mistake shows only elsewhere}.

**Also required.** The empty case asks nothing of Vulkan. The test sees only the answer: a version that reads the
queue families before the empty question, and still returns success for two empty lists, passes it, so "nothing"
is checked only by reading. {os|(A version that refuses before the empty question fails it here, as the second answer
above shows.) On the course's GPU no test reaches the batch, the fence, the wait, the timeout or the destroy. They
are checked only by reading here, and by the two binding tests on a GPU that binds sparse memory.|The two binding tests run the batch, the fence, the wait and the destroy. The timeout is checked only by reading.}

**Write** `BindSparse`.

@details Need a reminder? An array of one as a std::span
`std::span(&tile, 1u)` is a span of one element: the address of one variable and a count of 1. A Vulkan call that
takes a count and a pointer takes the same pair, `1u` and `&info`.
@end

@mine

@seen {os|All 16 pass, and the three GPU tests stay skipped: the course's GPU cannot bind sparse 2D images on its queue.|All 19 pass, the three GPU tests among them.}

# Run the tests

## Step 14 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 73
TestEngine.bat 73 upto
```

@tests
Level 0 of 1000 x 600 is 8 x 5 tiles, each level from its own extent | rounded up
A level smaller than a tile is still one tile | never 0
A level in the mip tail, or past the last, has no tiles of its own | the tail
TileCount counts the tiles of every level outside the tail | 63
A tile's bind starts at its corner and covers a whole tile | in texels
The last tile of a level is cut where the level ends | 104 x 88
Binding to no memory unbinds the tile | unbind
The mip tail is bound whole, at its own offset | the tail's bind
Correct bindings have no problem | no false alarm
A tile outside its level is reported | outside
A level in the mip tail, or past the last level, is reported | the level
A memoryOffset that is not a multiple of the page is reported | 01105
A page that does not fit in the memory is reported | the whole page
Two tiles on one page are reported, unless aliasing is enabled | aliasing
A tile listed twice in one batch is reported | once a batch
BindSparse with nothing to bind does nothing, and succeeds | nothing to bind

Three more need a GPU that binds sparse 2D images{os||, as Linux's lavapipe does}:

| Test | What it proves |
|---|---|
| QuerySparseLayout reports the device's tiles and memory | the device's numbers |
| Bound tiles hold what is copied into them, the cut edge tile too | the binds, by copies |
| A shader finds the bound tiles resident, and the rest not, until they are unbound | residency, with `shaderResourceResidency` too |

**Done when** {os|all 16 pass, the three above are skipped with the reason "the GPU cannot bind sparse 2D images on its
queue"|all 19 pass}, and `TestEngine.bat 73 upto` passes too. {os|On a GPU that binds sparse 2D images, those three run.|}

@details Deeper: how the tests themselves were tested
51 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of Steps 9 to
13, were run through `TestEngine.bat 73` on the course's GPU (`renders/mutations.py`, `renders/mutations.out`). {os|34
fail at least one of the 16 tests. 17 pass all 16. Eight of those break rules that only the three skipped GPU tests
check|41 fail at least one of the 19 tests. 10 pass all 19. Eight of the 41 break rules that only the three GPU tests check}:

- four in `QuerySparseLayout` (the page taken from the size, the tile's width and height swapped, no memory types,
  the extent lost);
- four in `BindSparse` (no wait, no fence given to the bind, the tiles left out of the batch, an empty tail list
  passed in).

{os||One of the 10 is a `BindSparse` that still binds when there is nothing to bind: only a GPU that cannot bind shows it (Step 13). }The other nine are marked "(passes)" and break rules the steps call "checked only by reading":

- in `QuerySparseLayout`, the three parts of the tail, the aspect, and the error code when no entry has the colour
  aspect;
- in `MakeTileBind`, an extent of 0 past the edge;
- in `BindSparse`, the family question, the queue wait after a timeout, and the timeout's error code.
@end

@box At work
Sparse images are how virtual texturing is done:

- one very large texture for a whole terrain or world;
- a feedback pass that records which tiles and levels the frame sampled;
- a streamer that binds those tiles and unbinds the ones not seen for a while.

Step 1's 1 GiB terrain is 16384 tiles of 64 KiB (arithmetic); a frame that needs as many
tiles as Step 3's whole image, 63, holds 4128768 bytes of it.
@end

# Where this shows up next

- [Lesson 74](lesson:74) is the streaming allocator.
