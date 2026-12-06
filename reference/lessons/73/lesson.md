lesson: 73
title: Sparse resources
emoji: 🧩
kind: Engine
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then five steps, each tested.

# Warm-up

One fixit from Lesson 72, about ten minutes. A colleague's test runs a hundred times to catch a missing barrier, and
passes on the bug. Before you open a hint, say what in Lesson 72 saw the missing barrier, and what did not.

@fixit 72a

# Before you start

@outcome
An image at its full size from the first moment, with memory behind only the parts you choose: a sparse image, bound
one tile at a time. Measured first, on the course's GPU: what it offers, the tiles of a 1000 by 600 image, what a
shader reads from a tile that is bound and from one that is not, two tiles on one page, and what the validation layer
says when a bind breaks each of its rules. Then `Sparse.cpp`: the tiles of each level, the bind of each tile, a check
of a plan of binds before it is bound (most of its rules the layer let through), the device's [[layout]], and the bind
itself.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then five steps,
each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · An image with no memory yet {background}

Every image so far was one block of memory, bound once, whole, before its first use: Lesson 26's `Image::Create`
allocates and binds in one go. A sparse image separates the two. It is made with `VK_IMAGE_CREATE_SPARSE_BINDING_BIT`
and `VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT`, and then it has its size, its format, its levels, a view and a place in a
descriptor, and no memory at all: "After creating a VkImage with VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT, all image
subresources are considered unbound" (the chapter "Sparse Resources", Vulkan-Docs 1.4.357). Its levels are cut into tiles, all the same size, and each tile is bound to one page
of a `VkDeviceMemory`, or to none, with `vkQueueBindSparse`, a queue operation of its own, not a command in a command
buffer.

@figure pages

A tile with no page is not resident. The image stays whole as far as the shader and the descriptor know, and memory is
spent only on the tiles bound. That is what makes an image larger than the memory a program can spend on it usable:
bind the tiles that are needed now, unbind the ones that are not, and the image never changes.

## Step 2 · Measured: what the course's GPU offers {background}

Sparse images are optional: each part of them is a device feature, and the queue that binds must say it can
(`renders/measure73.cpp`, run by `renders/make.sh`, measured with the validation layer 1.4.357 on lavapipe, which is
llvmpipe, a software GPU, Vulkan 1.4.318: `renders/probe.cpp` asked, and `renders/probe.out` is its answer. What the
program printed is in `renders/make.out`; the specification's words the layer quoted for each VUID went to the error
stream, and are in `renders/words.out`):

@terminal renders/make.out 1-13

The course's GPU has all four features this lesson uses, and its one queue family (`renders/probe.out`: "1 queue families") binds sparse memory. Its tiles have
the standard shape (`residencyStandard2DBlockShape`): each is 64 KiB of texels, so the fewer bytes a texel, the more
texels a tile. 256 by 256 of one byte, 128 by 128 of four, 64 by 64 of sixteen. Two properties matter below:
`residencyAlignedMipSize` 0, which keeps every level at least a tile wide and high out of the mip tail (Step 3), and
`residencyNonResidentStrict` 0, which says the device does not promise what a read of a tile with no memory returns
(Step 4).

## Step 3 · Measured: one image's tiles {background}

A sparse 1000 by 600 `R8G8B8A8_UNORM` image of 10 levels, and what the device says it needs:

@terminal renders/make.out 14-28

@figure tiles

Level 0 is 8 tiles across and 5 down: 1000 over 128 is 7.8, so the last column of tiles is part full, 104 texels wide,
and still a tile, with a page of its own; the last row is 88 texels high. Each level after is counted from its own
extent, halved with a floor of 1 as Lesson 48's `MipExtent` halves it: 500 by 300 is 4 by 3 tiles. From level 3 down,
a level is smaller than a tile and still takes one.

The small levels are where GPUs differ. A device may put every level smaller than a tile into one block, the mip tail,
bound as a whole through the image's opaque range rather than tile by tile. The opaque range is the image's memory seen
as one flat run of bytes: a bind there says where it starts with a byte offset, `resourceOffset`, not with a level and
texels. The specification: "Binding the mip tail for any aspect must only be
performed using VkSparseImageOpaqueMemoryBindInfo" (the chapter "Sparse Resources"). The course's GPU reports none: "from level 10",
which is past the last level, and 0 bytes. So every level here has tiles of its own, 63 of them in all, and 63 pages
of 64 KiB are exactly the 4128768 bytes the memory requirements ask for. The framework still [[handles]] a tail, for the GPUs
that have one; on this one, its tail is checked on numbers only.

Which levels a device may put in the tail is where `residencyAlignedMipSize` comes in. The specification: "If this
property is not reported, only mip levels with dimensions smaller than the imageGranularity member of the
VkSparseImageFormatProperties structure will be placed in the mip tail. If this property is reported the
implementation is allowed to return `VK_SPARSE_IMAGE_FORMAT_ALIGNED_MIP_SIZE_BIT` in the flags member of
VkSparseImageFormatProperties, indicating that mip level dimensions that are not integer multiples of the
corresponding dimensions of the sparse image block will be placed in the mip tail" (the chapter "Sparse Resources"). On a device with
that flag, 1000 is not a multiple of 128, so this image's tail could start at level 0, with no level left to bind tile
by tile. Here the property is 0 and the flags are none (above), so levels 0 to 2, each at least 128 by 128, keep
their tiles whatever the device does with the small ones. Two GPU tests of Step 13 bind tiles. The copy test binds
tiles of level 0 only, and is skipped, saying why, on a device that puts level 0 in the tail. The residency test binds
tiles of levels 0 and 1, and is skipped on a device that puts either in the tail.

## Step 4 · Measured: a few tiles bound, read by a shader {background}

Two tiles of level 0 bound: tile (0, 0), and tile (7, 4), the corner tile, as 104 by 88. Then three copies into level
0: red into tile (0, 0), green into tile (7, 4), and blue into tile (1, 0), which is not bound. A compute shader reads
the centre texel of every tile of level 0 and texel (0, 0) of every other level, with `sparseTexelFetchARB`, which
returns the texel and a code that `sparseTexelsResidentARB` reads as resident or not (GLSL's
`GL_ARB_sparse_texture2`, and the `shaderResourceResidency` feature). Each tile below is what it read, then `+` for
resident, `-` for not:

@terminal renders/make.out 29-39

The two bound tiles read their colours, and say they are resident. Every other tile, and every other level, says it
is not. What a tile that is not resident reads as: 0 for 37 of the 38, and blue for tile (1, 0), the one that a copy
wrote into while it had no memory. On this GPU the copy went somewhere, and came back. That is what
`residencyNonResidentStrict` 0 allows. The specification: "If this property is VK_TRUE, access to non-resident regions
of resources will be guaranteed to return values as if the resource was populated with 0; writes to non-resident
regions will be discarded", and without it, "reads of unbound regions of the image will return undefined values. Both
reads and writes are still considered safe and will not affect other resources or populated regions of the image"
(the chapter "Sparse Resources", Vulkan-Docs 1.4.357; 1.3.275 has the same words). What was seen, at the one texel
read in each tile of level 0, its centre: the blue came back from tile (1, 0), and nothing else was hit: tiles (0, 0)
and (7, 4) kept their red and green, and the other 37 tiles read 0. Of levels 1 to 9 only the residency was printed,
not the texel's value. The layer reported no error, about the copy either; errors are all this program listens for.
So a shader that must tell a missing tile from a black one asks for the residency
code; the texel alone cannot say.

## Step 5 · Measured: unbinding, and two tiles on one page {background}

A tile bound, then bound again to `VK_NULL_HANDLE`; then two tiles bound to the same page, three ways:

@terminal renders/make.out 40-55

Binding to no memory unbinds: the tile read as not resident after it. Two tiles on one page are one set of texels:
blue copied into tile (1, 0) was read from tile (2, 0) too. The specification: "By default sparse resources have the
same aliasing rules as non-sparse resources", and devices with the `sparseResidencyAliased` feature "are able to use
the VK_BUFFER_CREATE_SPARSE_ALIASED_BIT and VK_IMAGE_CREATE_SPARSE_ALIASED_BIT flags for resource creation. These flags
allow resources to access physical memory bound into multiple [[locations]] within one or more sparse resources in a data
consistent fashion" (the chapter "Sparse Resources"). So the specification gives the three cases two answers, a promise once and nothing promised twice, each for a reason
of its own:

- **The feature, and the image made with the flag** (case 6): the one with the promise. Both tiles read the same
  texels, and the specification says they will.
- **The feature, the image made without the flag** (case 7): the sparse rules fall back to the ordinary ones. "Failure
  to follow any of the above guidelines will require the application to abide by the normal, non-sparse resource
  aliasing rules. In this case memory cannot be accessed in a data consistent fashion" (the chapter "Sparse Resources"). Allowed, and
  nothing promised.
- **No feature** (case 8): the rule against overlapping binds (Step 6) speaks of other resources, and these are two
  tiles of one image. No rule names this case, and nothing is promised either.

In all three, the layer said nothing, and on this GPU the texels were shared just the same. The framework takes the plain
line: two tiles on one page are a mistake unless the device has the feature and the image was made with the flag
(Step 11).

## Step 6 · The rules of a tile's bind {background}

A tile's bind is a `VkSparseImageMemoryBind`: a subresource (the aspect, the level, the layer), an `offset` and an
`extent` in texels, a `memory` and a `memoryOffset` in it. The extent "is the size in texels of the region within the
image subresource to bind", and its valid usage, VUID-VkSparseImageMemoryBind-extent-01108, says "extent.width must
either be a multiple of the sparse image block width of the image, or else (extent.width + offset.x) must equal the
width of the image subresource"; 01110 says the same of the height. That is the cut tile at the edge, 104 wide. The
offset: 01107, "offset.x must be a multiple of the sparse image block width (VkSparseImageFormatProperties::
imageGranularity.width) of the image", and 01109 for y. The memory: 01105, "memory and memoryOffset must match the
memory requirements of the calling command's image", whose alignment is the page, 65536 here. And 01104: "If the
sparseResidencyAliased feature is not enabled, and if any other resources are bound to ranges of memory, the range of
memory being bound must not overlap with those bound ranges". If `memory` is `VK_NULL_HANDLE`, the tile is unbound, and
`memoryOffset` is ignored (all from the specification's page for `VkSparseImageMemoryBind`, Vulkan-Docs 1.4.357; 1.3.275 has the same
words). The list the
binds come in, `VkSparseImageMemoryBindInfo`, adds the level: VUID-VkSparseImageMemoryBindInfo-subresource-01722, "The
subresource.mipLevel member of each element of pBinds must be less than the mipLevels specified in VkImageCreateInfo
when image was created".

Three things are not among those VUIDs. A tile outside its level has none: the page only describes the offset as "the
coordinates of the first texel within the image subresource to bind". A page that runs past the end of the memory has
no VUID of its own in a tile's bind either; 01105, the memory requirements, is the nearest. The opaque bind,
`VkSparseMemoryBind` (the tail's, Step 3), has two about the end of the memory: 01101, "memoryOffset must be less than the size of memory", and
01102, "size must be less than or equal to the size of memory minus memoryOffset". And `vkQueueBindSparse` adds a rule
for each batch of binds it is given (a batch is one `VkBindSparseInfo`: the binds that go to the queue together,
Step 13): "Within a batch, a given range of a resource must not be bound more than once"
(the chapter "Sparse Resources"). That one is a sentence of the specification, not a VUID.

## Step 7 · Measured: each rule broken {background}

One batch each, in a new device, with the validation layer 1.4.357 on. This program's messenger only prints what the
layer says and lets every call go on, so each bind below was made even when the layer reported it. Seven break a rule;
one, 9c, keeps to the rules and is here because it looks as if it might not:

@terminal renders/make.out 56-80

@figure rules

Every batch was accepted, `VK_SUCCESS`, and of the seven that break a rule the layer reported four: an offset off a
tile's corner (01107), an extent that is neither a tile nor reaching the edge (01108), a `memoryOffset` of 4096, not a
multiple of the page (01105), and a page that starts at the end of the memory. For that last one it named
VUID-VkSparseMemoryBind-memoryOffset-01101, "memoryOffset must be less than the size of memory": a rule of the opaque
bind, which the layer applied to a tile's bind (Step 6). It said nothing of a tile outside the image, of a page that
starts inside the memory and runs past its end, or of a tile bound twice in one batch; nor, in Step 5, of two tiles on
one page without aliasing. Each of those four went through with no message and no crash.

Under the tests it is different for the four it reported (9a, 9d, 9e, 9f): the tests' messenger stops a call the
layer reports, so `vkQueueBindSparse` fails. That was measured on another of the layer's reports, an empty list's
`bindCount` (Step 13; `renders/keep/bindsparse_an_empty_tail_list_passed.txt`: "got: an error: vkQueueBindSparse"). It
was not run for these four, and what is bound after a stopped call was not checked. The four it said nothing of (9b,
9g, 9h, and Step 5's two tiles on one page) give the tests' messenger nothing to stop. So the framework checks them itself, before the
bind: `ValidateTileBindings`, Step 11, with the offset off the page as well, since the layer sees it only where the
layer is installed, and then only when the bind is called. The offset and the extent, `MakeTileBind` makes right by
construction, Step 10.

9c, a whole 128 by 128 tile at the edge, runs 24 texels past the 1000 of level 0, and is valid: 128 is a multiple of
the tile, which is the first half of 01108. The description of the extent says the same: "The extent must be a
multiple of the sparse image block dimensions, except when binding sparse image blocks along the edge of an image
subresource it can instead be such that any coordinate of offset + extent equals the corresponding dimensions of the
image subresource" (the chapter "Sparse Resources"). At the edge, both forms are allowed, and both take the same one page. `MakeTileBind`
still cuts the tile at the edge, for a reason of its own (Step 10).

# Part 2 · Where the code goes

## Step 8 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/GpuMemory/Sparse.cpp` (new) | the tiles; the binds; the rules; the device's [[layout]]; the bind | 9 to 13 |

`Sparse.hpp` is given, with `TileCoord`, `SparseImageLayout` and `TileBinding`. Run `TestEngine.bat 73` (Linux:
`./TestEngine.sh 73`) before writing anything. All 19 tests wait:

@terminal sim/step-0.txt 3-44

# Part 3 · Build it

## Step 9 · The tiles of each level {quick} `bool IsInMipTail(const SparseImageLayout& layout, uint32_t level) noexcept;   VkExtent2D TilesInLevel(const SparseImageLayout& layout, uint32_t level) noexcept;   uint64_t TileCount(const SparseImageLayout& layout) noexcept;`

@job
Three counts over a `SparseImageLayout`, the numbers the device gives for one sparse image (Step 12 asks for them; the
tests also write [[layouts]] by hand). `IsInMipTail` says whether a level is in the mip tail; `TilesInLevel`, how many
tiles across and down cover a level, `{0, 0}` when the level has no tiles of its own; `TileCount`, how many tiles the
whole image has outside the tail, which is how many pages binding all of it would take. They are the first functions
of the new file `frg/src/GpuMemory/Sparse.cpp`. No Vulkan call, and nothing can fail.

@idea
1. **A new file of the GpuMemory module.** `frg/src/GpuMemory/Sparse.cpp` starts as `frg/src/README.md` shows for every
   `.cpp`: the module's `Pch.hpp`, then the headers whose names it uses; a `using namespace` line for each other module
   it uses (Core for `Result`, Devices for `Device`, Resources for `MipExtent`); and every definition inside
   `namespace FRG::GpuMemory`, the module of `Sparse.hpp`.
2. **Is a level in the tail?** The tail starts at `mipTailFirstLevel`, and with no tail that is `mipLevels` (Step 3).
   So "at or past the tail's first level, and below the level count" answers both cases, and a level that does not
   exist is in no tail.
3. **Each level from its own texels.** `MipExtent` ([Lesson 48](lesson:48#step-9), declared in
   `Resources/ImageView.hpp`) gives a level's extent from the image's, halved with a floor of 1. Count from that, never
   by halving the tile count of the level before. Halved and rounded down, the 5 rows of level 0 give 2 for level 1,
   which has 3 (Step 3). Halved and rounded up, the counts are right for every level of this image, and wrong for
   others: a level 257 texels wide is 3 tiles of 128, the next level is 128 texels, which is 1 tile, and 3 halved and
   rounded up is 2. No test has such a width, so that case is checked only by reading it.
4. **A part tile is a tile.** Each side over the tile, rounded up: the part-full column at the edge of level 0, 104
   texels wide, still takes a page of its own (Step 3).
5. **No tiles where there is nothing to cut.** A level past the last does not exist. A level in the tail has no tiles
   of its own: the tail is one block of memory, bound whole (Step 3), so counting its levels as tiles would bind them
   twice. And a tile of no width or height would be a division by 0. All three give `{0, 0}`.
6. **The whole image.** `TileCount` adds across times down for every level, and `TilesInLevel` already gives 0 for the
   tail: the result is how many pages binding all of it takes. Two 32-bit counts multiplied can pass 2^32, so each
   product is taken in 64 bits. Nothing here calls Vulkan and nothing can fail, which is why the header declares all
   three `noexcept`.

@plan
1. Make `frg/src/GpuMemory/Sparse.cpp`, started as `frg/src/README.md` shows: the module's `Pch.hpp`, then
   `Sparse.hpp` and `ImageView.hpp` (for `MipExtent`); a using line for each of Core, Devices and Resources;
   then the module's namespace, `FRG::GpuMemory`, around everything below.
2. `IsInMipTail`: true when the level is at or past the [[layout]]'s `mipTailFirstLevel` and below its `mipLevels`.
3. `TilesInLevel`: if the level is at or past `mipLevels`, or `IsInMipTail()` says it is in the tail, or the tile's
   width or height is 0, return 0 by 0. Otherwise take `MipExtent` of the [[layout]]'s extent, with a depth of 1, at that
   level, and return its width over the tile's width and its height over the tile's height, each rounded up.
4. `TileCount`: a `uint64_t` from 0; for every level below `mipLevels`, add the count across times the count down that
   `TilesInLevel()` gives, the product taken in 64 bits; return the sum.
5. All three `noexcept`, as the header declares them.

@rules
`IsInMipTail`: the level at or past `mipTailFirstLevel`, and below `mipLevels` | a level that does not exist is in no tail; with no tail, `mipTailFirstLevel` is `mipLevels` (Step 3). The test's hand-written tail starts at level 3 of 10: levels 2 and 10 are not in it, 3 and 9 are; the measured [[layout]] has no tail, so its level 9 is not. Each half is caught (renders/mutations.out, "tail: at the first level not counted", "tail: past the last level counted").
`TilesInLevel`: `{0, 0}` for a level at or past `mipLevels`, for a level in the tail, and for a tile of no width or height | the header: "{0, 0} for a level in the mip tail, or at or past mipLevels"; the tail is bound whole (Step 3), and counted as tiles its levels would be bound twice. The test expects `{0, 0}` for level 3 of the tailed [[layout]] and level 10 of the measured one; both are caught ("tiles: tail levels counted", "tiles: past the last level counted"). A tile of no size would divide by 0; no test has one, so that part is checked only by reading it.
otherwise: the level's extent from `MipExtent`, then each side over the tile, rounded up | the header: "the level's extent (MipExtent: halved with a floor of 1) over the tile, each rounded up". Rounded up: Step 3, the part-full last column is a tile, with its own page. The tests expect 8 by 5, 4 by 3 and 2 by 2 for levels 0 to 2 of 1000 by 600; 1 by 1 for levels 3 and 9; and, for a 1024 by 16 image, 1 by 1 at level 5 (32 by 1, not 32 by 0) and at level 10. Caught: "tiles: rounded down", "tiles: level 0 extent always", "tiles: halved without a floor".
`TileCount`: for every level, across times down, added, in 64 bits | the header: "the tiles of every level outside the mip tail". Step 3 measured 63 tiles, 4128768 bytes; the test expects 63 for the measured [[layout]] and 56 (40 + 12 + 4) for the tailed one. Level 0 alone is caught ("count: level 0 only"). Two 32-bit counts multiplied can pass 2^32, so the product is taken in `uint64_t`; no test has a product near 2^32, so that is checked only by reading it.
all three `noexcept` | the header declares them so, and C++ requires a definition to match its declaration: g++ refuses one without it ("has a different exception specifier": `renders/noexcept.cpp`, two lines, and what g++ said of it, `renders/noexcept.out`; MSVC was not run).

@checks

@hint
`MipExtent` is Lesson 48's (Step 9), declared in `ImageView.hpp`; it takes a `VkExtent3D`, so give it the [[layout]]'s
extent with a depth of 1. Rounding up an integer division is `(a + b - 1) / b`. `TileCount` can call `TilesInLevel`
for every level and let it give `{0, 0}` for the tail.

@pseudo
IsInMipTail(layout, level):
    level >= mipTailFirstLevel and level < mipLevels

TilesInLevel(layout, level):
    if level >= mipLevels, or IsInMipTail(level),
       or tile.width == 0, or tile.height == 0:  return {0, 0}
    texels = MipExtent({extent.width, extent.height, 1}, level)
    return { texels.width over tile.width, rounded up,
             texels.height over tile.height, rounded up }

TileCount(layout):
    count = 0 (64 bits)
    for each level below mipLevels:
        t = TilesInLevel(layout, level)
        count += t.width * t.height        (as uint64_t)
    return count

@mine

@seen

## Step 10 · The binds {quick} `VkSparseImageMemoryBind MakeTileBind(const SparseImageLayout& layout, TileCoord tile, VkDeviceMemory memory, VkDeviceSize memoryOffset) noexcept;   VkSparseMemoryBind MakeMipTailBind(const SparseImageLayout& layout, VkDeviceMemory memory, VkDeviceSize memoryOffset) noexcept;`

@job
`MakeTileBind` makes the `VkSparseImageMemoryBind` for one tile: which subresource, where its corner is in texels, how
large it is, and which memory at which offset; `VK_NULL_HANDLE` as `memory` makes the bind that unbinds the tile.
`MakeMipTailBind` makes the `VkSparseMemoryBind` for the whole mip tail, through the image's opaque range (its
memory as one run of bytes, Step 3). Neither
checks anything (Step 11 does that); they make exactly what they are asked for.

@idea
1. **Texels, not tiles.** A bind speaks texels and a `TileCoord` speaks tiles, so the job is a translation (Step 6).
   The corner is the tile's column times the tile's width and its row times the tile's height: always a multiple of
   the tile, as 01107 and 01109 ask.
2. **The size: a tile, cut at the edge.** `MipExtent` ([Lesson 48](lesson:48#step-9)) gives the level's size, from the
   [[layout]]'s extent. Inside the level a tile is whole; at the edge it is cut to what the level has left from the
   corner. Both forms are valid there (Step 7, 9c); the cut one is chosen because it is exactly the texels the tile
   has, so the same offset and extent also serve as a copy region.
3. **A corner past the edge.** Such a tile is outside its level, with nothing to cut to: it gets a whole tile, and
   Step 11 reports it. The question comes before the subtraction, because a `uint32_t` subtraction past 0 wraps round
   to a huge number.
4. **Which texels: the subresource.** The colour aspect, the tile's level, layer 0: the framework's sparse images are
   2D images of colour (the header, at `QuerySparseLayout`), and the tests' images have one layer.
5. **The memory.** As given; its offset as given too, but 0 when the memory is `VK_NULL_HANDLE`, which unbinds the
   tile: the specification ignores the offset then (Step 6), and 0 makes two unbindings the same bind.
6. **The tail is not a level.** It is one block of the image's opaque memory range (Step 3): `MakeMipTailBind` fills a
   `VkSparseMemoryBind` with the [[layout]]'s tail offset and size, and the memory and offset it is given. Neither
   function checks anything: they make exactly what they are asked for, and Step 11 judges a plan.

@plan
1. `MakeTileBind`: the level's size is `MipExtent` of the [[layout]]'s extent, with a depth of 1, at the tile's level. The
   corner in texels: the tile's x times the tile's width, its y times the tile's height.
2. Start from a zeroed `VkSparseImageMemoryBind`. Its subresource: `VK_IMAGE_ASPECT_COLOR_BIT`, the tile's level,
   layer `0u`. Its offset: the corner, as signed numbers, and 0 deep.
3. Its extent's width: if the corner is inside the level's width, the smaller of the tile's width and the level's
   width less the corner; otherwise the tile's width. The height the same way, from the height; a depth of 1.
4. Its memory: as given. Its memory offset: 0 when the memory is `VK_NULL_HANDLE`, otherwise as given. Return it.
5. `MakeMipTailBind`: a zeroed `VkSparseMemoryBind` whose resource offset is the [[layout]]'s `mipTailOffset`, whose size is
   its `mipTailBytes`, and whose memory and memory offset are as given. Return it.
6. Both `noexcept`, as the header declares them.

@rules
the subresource: the colour aspect, the tile's level, layer 0 | the framework's sparse images are 2D images of colour (`QuerySparseLayout`'s comment in the header), and the tests' have one layer. The test reads all three back; the level lost is caught ("bind: level lost").
the offset: the tile's column times the tile width, its row times the tile height, 0 deep, in texels | the header: "its offset is the tile's corner in texels"; Step 6: a tile's corner is a multiple of the tile (01107). The test expects tile (1, 2) at texel (128, 256) with 128 by 128 tiles, and at (128, 128) with tiles of 128 by 64. Caught: "bind: offset in tiles", "bind: y from the width".
the extent: on each side, the tile, or what is left of the level from the corner, whichever is smaller; 1 deep. The level's size is `MipExtent` of the tile's level | the header: "a whole tile, cut where the level ends (a 1000-wide level's last tile is 104 wide)". Step 7: at the edge both the whole tile and the cut one are valid (01108), and both take one page. The cut one is exactly the texels the tile has, so it also serves as a copy region: the GPU test copies into each bound tile with the bind's own offset and extent, and a copy must stay inside the image (VUID-vkCmdCopyBufferToImage-imageSubresource-07971). With the edge not cut, the layer 1.4.357 reports that copy: "pRegions[1].imageOffset.x (896) + extent.width (128) exceeds imageSubresource width extent (1000)" (`renders/keep/bind_edge_not_cut.txt`). The tests expect 128 by 128 by 1 for tile (1, 2), 104 by 88 for tile (7, 4) of level 0, and 116 by 44 for tile (3, 2) of level 1 (500 by 300), at texel 384. Caught: "bind: edge not cut", "bind: edge cut by level 0".
a corner at or past the level's edge gets the whole tile | such a tile is outside its level, and has no texels to cut to; Step 11 reports it. A whole tile, not an extent of 0, because 0 breaks rules of its own: VUID-VkSparseImageMemoryBind-extent-09388, "extent.width must be greater than 0", and 09389, "extent.height must be greater than 0". No test makes one: an extent of 0 there passes every test ("bind: a tile past the edge has no extent (passes)"), so this is checked only by reading it.
`memory` as given; `memoryOffset` as given, or 0 when `memory` is `VK_NULL_HANDLE` | the header: VK_NULL_HANDLE "unbinds the tile"; the offset is ignored then (Step 6), and 0 makes two unbindings the same bind. The test passes `VK_NULL_HANDLE` with 65536, and expects a null memory and 0; the offset kept is caught ("bind: offset kept when unbinding").
`MakeMipTailBind`: `resourceOffset` the [[layout]]'s `mipTailOffset`, `size` its `mipTailBytes`, then `memory` and `memoryOffset` as given | the header: "The bind of the whole mip tail ... through the image's opaque range"; Step 3, the tail is one block of the image's opaque memory, not texels of a level. The test, on the hand-written tail, expects 56 pages as the offset, 2 pages as the size, and its memory and offset back. Caught: "tail bind: offset 0", "tail bind: a page".
both `noexcept` | as in Step 9: the header declares them so, and a definition must match its declaration.

@checks

@hint
`MipExtent` (Lesson 48) gives the level's size. The offset is a `VkOffset3D` of `int32_t`, so cast the texel
corner. `std::min` picks the smaller of the tile and what is left; ask whether the corner is inside the level before
subtracting, since `uint32_t` subtraction past 0 wraps round.

@pseudo
MakeTileBind(layout, tile, memory, memoryOffset):
    level = MipExtent({extent.width, extent.height, 1}, tile.level)
    x = tile.x * layout.tile.width;  y = tile.y * layout.tile.height
    bind = zeroed VkSparseImageMemoryBind
    bind.subresource = { COLOR aspect, tile.level, layer 0 }
    bind.offset = { x, y, 0 }
    bind.extent = { if x < level.width:
                        min(tile.width, level.width - x)
                    else tile.width,
                    the same for y and the height, depth 1 }
    bind.memory = memory
    bind.memoryOffset = 0 if memory is VK_NULL_HANDLE,
                        else memoryOffset
    return bind

MakeMipTailBind(layout, memory, memoryOffset):
    { resourceOffset = layout.mipTailOffset,
      size = layout.mipTailBytes, memory, memoryOffset }

@mine

@seen

## Step 11 · The rules, checked before the bind {think} `std::vector<std::string> ValidateTileBindings(const SparseImageLayout& layout, std::span<const TileBinding> bindings, VkDeviceSize memoryBytes, bool aliasingEnabled);`

@job
`ValidateTileBindings` checks a plan of tile bindings before it is bound: a list of `TileBinding`s, each a tile and
the offset of its page in one memory object of `memoryBytes` bytes, or no offset for an unbinding. It returns one line
for each rule a binding breaks, in the order of the bindings, each naming the tile and the rule; empty when the plan is
right. `aliasingEnabled` says whether two tiles may share a page. No Vulkan call.

@idea
1. **What it checks, and why.** Most of these are the rules the layer let through in Step 7 (its figure lists them),
   with the framework's own rule of Step 5, two tiles on one page, and the offset off the page, which the layer reports
   only where it is installed; two more come first, about the level. Each binding
   is asked a short series of questions, in order, and each broken rule is one line that starts with the tile's name,
   so that the person reading the list knows which tile and which rule.
2. **Two small [[helpers]].** In an unnamed namespace above the functions: one that names a tile, "tile (x, y) of level
   n", and one that says whether two `TileCoord`s are the same tile, the same x, y and level.
3. **The level first.** A level that does not exist (01722), or one in the tail (bound whole, Step 3;
   `IsInMipTail`, Step 9, says true or false), makes every other question about that binding meaningless: one line,
   and on to the next binding.
4. **The tile in its level, then the list.** `TilesInLevel` (Step 9) gives how many tiles across and down the level
   has: a tile at or past either count is outside. The checks after it still run: a tile outside its level can break
   the page rules as well, and each mistake is its own line. Then the earlier bindings: one with the same tile means
   the tile is listed twice, and one batch must not bind a range twice (Step 6). An unbinding is asked both questions:
   it is a bind too, to no memory.
5. **The page, for a binding with memory.** A `TileBinding`'s offset is a `std::optional`: empty is an unbinding,
   which takes no memory, so its questions end here. Otherwise the offset must be a multiple of `pageBytes` (01105;
   not asked when `pageBytes` is 0, since a remainder by 0 is undefined behaviour), and the whole page must fit in the
   memory. That is asked as the offset against the size, and then the size less the offset against a page; never as
   the offset plus a page, a sum that can wrap past 2^64 and look small.
6. **Two tiles on one page.** Unless aliasing is enabled: an earlier binding of another tile, with memory, in a level
   that exists and is not in the tail, at the same offset. One line naming both tiles, said once, at the second of the
   pair. A tile listed twice is the rule of station 4, not aliasing: it would read as a tile sharing a page with
   itself.
7. **Two lines carry a VUID.** The level past the last (01722) and the offset off the page (01105). The other five have
   none to give: the tail level and the tile listed twice break sentences of the specification (Steps 3 and 6), not
   VUIDs; the tile outside its level and the page past the end of the memory have no VUID in a tile's bind (Step 6);
   and two tiles on one page break the framework's own rule (Step 5).

@plan
1. In an unnamed namespace above the functions: a function that names a `TileCoord` as "tile (x, y) of level n", and
   one that says whether two are the same tile.
2. `ValidateTileBindings`: an empty list of lines. Go through the bindings in order, each with its index.
3. If its level is at or past `mipLevels`: the line "NAME: the image has N levels
   (VUID-VkSparseImageMemoryBindInfo-subresource-01722)", N the level count; on to the next binding.
4. If `IsInMipTail()` says its level is in the tail: "NAME: level n is in the mip tail, which is bound as a whole
   (MakeMipTailBind)"; on to the next binding.
5. Take `TilesInLevel()` of its level. If its x is at or past the count across, or its y at or past the count down:
   "NAME: outside the level, which is W x H tiles". Go on either way.
6. Look through the earlier bindings for one with the same tile. At the first: "NAME: listed more than once, and one
   batch must not bind a range more than once (vkQueueBindSparse)", and stop looking.
7. If the binding has no memory offset, on to the next binding.
8. If `pageBytes` is not 0 and the offset is not a multiple of it: "NAME: memoryOffset N is not a multiple of the
   page, P bytes (VUID-VkSparseImageMemoryBind-memory-01105)".
9. If the offset is above `memoryBytes`, or `memoryBytes` less the offset is below `pageBytes`: "NAME: its page, at N,
   does not fit in M bytes of memory".
10. If aliasing is enabled, on to the next binding. Otherwise look through the earlier bindings for the first that is
    another tile, has a memory offset equal to this one, and is in a level below `mipLevels` and not in the tail:
    "NAME: memoryOffset N is EARLIER's too, and aliasing is not enabled: the two are not data consistent", EARLIER the
    earlier tile's name; and stop looking.
11. Return the list.

@rules
every line starts with the tile's name, "tile (x, y) of level n" | a list of problems is read by a person: which tile, and which rule. The tests look for "tile (8, 0) of level 0", "tile (0, 3) of level 1" and "tile (0, 5) of level 0", each in its own line, in the order of the bindings; a name without its level is caught ("valid: names without the level").
a level at or past `mipLevels`: "Name: the image has N levels (VUID-VkSparseImageMemoryBindInfo-subresource-01722)", and nothing more about that binding | the header's first rule. The test, with tile (0, 0) of level 10, expects exactly one line for it, with "10 levels" and "01722". Caught: "valid: level past the last not checked".
a level in the mip tail: "Name: level n is in the mip tail, which is bound as a whole (MakeMipTailBind)", and nothing more about that binding | the header: "a level in the mip tail (it is bound as a whole, with MakeMipTailBind)". The test, with level 3 of the tailed [[layout]], expects one line with "mip tail", and two lines in all for its two bindings. Caught: "valid: tail not checked".
a tile at or past `TilesInLevel` across or down: "Name: outside the level, which is W x H tiles"; the next checks still run | the header: "a tile outside its level (x or y at or past TilesInLevel)"; the layer said nothing of tile (8, 0) of an 8-tile-wide level (Step 7, 9b). The header: "An unbinding is checked for its tile". The test expects three lines for (8, 0) of level 0, (0, 3) of level 1 and the unbinding of (0, 5) of level 0, and the words "outside the level". Caught: "valid: outside, x only", "valid: outside, one past allowed", "valid: unbinding skips the tile check". Each of the three breaks one rule only, so a binding that stopped at this line would pass too: "the next checks still run" is checked only by reading it.
the first earlier binding of the same tile (same x, y and level), binding or unbinding: "Name: listed more than once, and one batch must not bind a range more than once (vkQueueBindSparse)", once | the header: a batch "must not bind a range more than once", and an unbinding is checked "for a tile listed twice"; one call of `BindSparse` is one batch (Step 13), and the layer said nothing of it (Step 7, 9h). The test expects exactly one line, "tile (0, 0) of level 0: listed more than once", for a tile bound twice at one offset; the words "more than once" for one bound at two offsets with aliasing enabled, and for one bound and then unbound; and nothing for tile (0, 0) of levels 0 and 1, which are two tiles. Caught: "valid: a tile twice not checked", "valid: an unbinding twice not checked", "valid: a tile twice called aliasing".
an unbinding (no `memoryOffset`) is checked no further | it takes no memory, so it has no page to check. Checked as a page at offset 0, the unbinding of (0, 5) shares page 0 with tile (8, 0), and the test's three lines become four: caught ("valid: an unbinding checked as page 0").
a `memoryOffset` that is not a multiple of `pageBytes`: "Name: memoryOffset N is not a multiple of the page, P bytes (VUID-VkSparseImageMemoryBind-memory-01105)" | 01105 asks for the image's memory requirements, whose alignment is the page. The layer 1.4.357 reported an offset of 4096 (Step 7, 9a), but only where it is installed, and only when the bind is called; this line comes before the bind, and names the tile. The test expects exactly one line, with "01105". Caught: "valid: page multiple not checked". A `pageBytes` of 0 skips this check, since a remainder by 0 is undefined behaviour; no test has one.
a page that does not fit: the offset above `memoryBytes`, or `memoryBytes` minus the offset below `pageBytes`: "Name: its page, at N, does not fit in M bytes of memory" | the header: "memoryOffset + pageBytes above memoryBytes". Step 7: the layer reported a page that starts at the end of the memory (01101 asks only that the offset be less than the size), not one that starts inside it and runs past it. The test expects no line for a page at 65536 in two pages, and "does not fit" for one at 131072, for one at 65536 in two pages less a byte, and for one at 0xFFFFFFFFFFFF0000. Caught: "valid: start only".
`memoryBytes - offset`, after the offset is checked against the size, never `offset + pageBytes` | the sum can wrap past 2^64 and look small; the difference, after the offset is checked against the size, cannot. The test's last offset plus a page wraps round to 0 exactly. Caught: "valid: sum that wraps".
unless `aliasingEnabled`: the first earlier binding of another tile, with a `memoryOffset` equal to this one, in a level that exists and is not in the tail: "Name: memoryOffset N is Name's too, and aliasing is not enabled: the two are not data consistent", the second name the earlier tile's, once | the header: "unless aliasingEnabled (the sparseResidencyAliased feature, and the image made with VK_IMAGE_CREATE_SPARSE_ALIASED_BIT), a memoryOffset an earlier binding of another tile already has"; only then are two tiles on one page data consistent (Step 5). The test expects exactly one line for tiles (1, 0) and (2, 0) on page 0, naming "tile (2, 0) of level 0" and "tile (1, 0) of level 0's too", and none with aliasing enabled. Caught: "valid: aliasing always allowed", "valid: aliasing never allowed", "valid: unbindings alias". No test has an earlier binding in a bad level on the same page, so "in a level that exists and is not in the tail" is checked only by reading it: that binding was reported by the level rule already.
each pair reported once, at its second binding | the header: "an earlier binding". Compared with the later bindings too, every pair would be said twice: caught ("valid: aliasing against later bindings too").

@checks

@hint
Two small [[helpers]] in an unnamed namespace, above the functions, make the lines short: `Name(tile)`, the words
"tile (x, y) of level n", and `SameTile(a, b)`, the same x, y and level. `TilesInLevel` and `IsInMipTail` are Step 9's.
`TileBinding::memoryOffset` is a `std::optional<VkDeviceSize>`: an empty one is an unbinding. `continue` and `break`
carry the "nothing more about it" and the "once".

@pseudo
in an unnamed namespace:
    Name(t) = "tile (" + t.x + ", " + t.y + ") of level " + t.level
    SameTile(a, b) = same x, same y, same level

ValidateTileBindings(layout, bindings, memoryBytes, aliasing):
    problems = empty
    for each binding b, i its index:
        if b's level >= mipLevels:
            "Name: the image has N levels
             (VUID-VkSparseImageMemoryBindInfo-subresource-01722)"
            next binding
        if IsInMipTail(b's level):
            "Name: level n is in the mip tail, which is bound as a
             whole (MakeMipTailBind)"
            next binding
        tiles = TilesInLevel(b's level)
        if b.x >= tiles.width or b.y >= tiles.height:
            "Name: outside the level, which is W x H tiles"
        if an earlier binding has the same tile (the first one):
            "Name: listed more than once, and one batch must not bind
             a range more than once (vkQueueBindSparse)"
        if b has no memoryOffset: next binding
        at = b's memoryOffset
        if pageBytes != 0 and at is not a multiple of pageBytes:
            "Name: memoryOffset at is not a multiple of the page,
             P bytes (VUID-VkSparseImageMemoryBind-memory-01105)"
        if at > memoryBytes or memoryBytes - at < pageBytes:
            "Name: its page, at N, does not fit in M bytes of memory"
        if aliasing: next binding
        the first earlier binding e that is another tile, has a
        memoryOffset equal to at, a level below mipLevels and not
        in the tail:
            "Name: memoryOffset at is Name(e)'s too, and aliasing is
             not enabled: the two are not data consistent"
    return problems
(each line is one string; the breaks above are only for the page)

@mine

@seen

## Step 12 · The device's layout {quick} `Core::Result<SparseImageLayout> QuerySparseLayout(const Devices::Device& device, VkImage image, VkExtent2D extent, uint32_t mipLevels);`

@job
`QuerySparseLayout` asks the device about one sparse 2D image of colour, already made with `extent` and `mipLevels`,
and fills a `SparseImageLayout` with its answers: the tile, the page, the memory the whole image would take, the memory
types it can use, and where the mip tail is. When the device reports nothing for the colour aspect, the answer is
`FeatureUnsupported`.

@idea
1. **Every number from the device.** The tile depends on the format and the GPU (Step 2): a [[layout]] typed in is right on
   one GPU at most. Two queries hold the numbers, both about the image already made.
2. **The ordinary memory requirements.** `vkGetImageMemoryRequirements` fills a `VkMemoryRequirements`: its alignment
   is the page (every offset must be a multiple of it, 01105, Step 6), its size the memory of every tile and the tail,
   and its memory type bits the types that memory may be allocated from.
3. **The sparse memory requirements.** `vkGetImageSparseMemoryRequirements`, the usual Vulkan pair for a list (once
   for the count, once for the array), gives one entry for each group of aspects of the image ("Each structure describes the sparse memory requirements
   for a group of aspects of the image", the chapter "Sparse Resources"). These images are colour, so the
   entry whose aspect mask has the colour bit is the one: its `imageGranularity` is the tile, and its tail's first
   level, size and offset place the tail.
4. **"No tail" as one value.** This GPU says the tail starts at level 10 of 10 (Step 3). Clamped to `mipLevels`, "no
   tail" is one value, as `IsInMipTail` (Step 9) expects; and the tail's bytes are 0 when there is none, as the
   header's `SparseImageLayout` says.
5. **When the device cannot say.** No entry for the colour aspect: the header's answer is `FeatureUnsupported`, in the
   `Result`; otherwise the `Result` holds the filled [[layout]]. Nothing is logged, here or in `BindSparse` (Step 13):
   the error goes back in the `Result`.

@plan
1. Ask `vkGetImageMemoryRequirements` about the image, with the device's `Handle()`.
2. Ask `vkGetImageSparseMemoryRequirements` for the count, size a `std::vector` of `VkSparseImageMemoryRequirements`
   to it, and ask again for the entries.
3. For each entry: skip it unless its format properties' aspect mask has `VK_IMAGE_ASPECT_COLOR_BIT`. For the first
   that has it, fill a `SparseImageLayout`: the extent and the level count as given; the tile, the entry's
   `imageGranularity` width and height; the page, the memory requirements' alignment; the total, their size; the
   memory types, their memory type bits; the tail's first level, the smaller of the entry's `imageMipTailFirstLod`
   and the level count; the tail's bytes, the entry's `imageMipTailSize` when that first level is below the level
   count, and 0 otherwise; the tail's offset, the entry's `imageMipTailOffset`. Return the [[layout]].
4. After the loop: return an `Error` with `ErrorCode::FeatureUnsupported` and "the device reports no sparse memory
   requirements for the image's colour aspect".

@rules
the image's memory requirements (`vkGetImageMemoryRequirements`): their alignment is `pageBytes`, their size `totalBytes`, their `memoryTypeBits` the [[layout]]'s | the header: `pageBytes` is "one tile's memory, and the alignment of every memoryOffset", `totalBytes` "the memory requirements' size"; Step 6, 01105 asks for the memory requirements. The test expects a page and memory types that are not 0, and a size at least the tiles' pages and the tail; the GPU tests allocate their memory with a type from `memoryTypeBits`. Caught: "query: page from the size", "query: no memory types".
the sparse memory requirements (`vkGetImageSparseMemoryRequirements`), the count first, then the array; the first entry whose `formatProperties.aspectMask` has the colour aspect | the header: "a sparse 2D image of colour". The course's GPU reports one entry, the colour's (Step 3: "sparse requirements: 1"), so taking the first whatever its aspect passes every test here ("query: any aspect (passes)"): the aspect check is checked only by reading it.
`extent` and `mipLevels` as given | the queries do not report them; the test expects 1000 by 600 and 10 back. Caught: "query: extent lost".
the tile: the entry's `imageGranularity`, width and height | the header: "the tile, in texels: imageGranularity". The test checks the tile of an `R16G16B16A16_SFLOAT` image against the device's own format properties, width first (128 by 64 on the course's GPU, Step 2). Caught: "query: tile swapped".
`mipTailFirstLevel`: the entry's `imageMipTailFirstLod`, but at most `mipLevels`; `mipTailBytes`: its `imageMipTailSize` when the tail starts below `mipLevels`, else 0; `mipTailOffset`: its `imageMipTailOffset` | the header: `mipTailFirstLevel` is "mipLevels when there is no tail", `mipTailBytes` "0 when there is no tail". Step 3: this GPU says 10 for an image of 10 levels, no tail. On this GPU all three give the same numbers whether they are written or not ("query: tail not clamped (passes)", "query: tail bytes always (passes)", "query: tail offset lost (passes)"), so they are checked only by reading them (Step 14).
no colour entry: `FeatureUnsupported`, "the device reports no sparse memory requirements for the image's colour aspect" | the header's answer for a device that cannot say. No test reaches it ("query: no colour entry, another code (passes)"): checked only by reading it.

@checks The test needs a GPU that can bind sparse 2D images: on a machine without one it is skipped, and says why. What you see now is from the course's GPU, which can.

@hint
Both queries are the usual Vulkan pair for a list: call once with a null array for the count, size a
`std::vector<VkSparseImageMemoryRequirements>`, call again. The tile is in `formatProperties.imageGranularity`, a
`VkExtent3D`; the [[layout]]'s `tile` is a `VkExtent2D`. `std::min` does the clamp.

@pseudo
memory = vkGetImageMemoryRequirements(device, image)
all = vkGetImageSparseMemoryRequirements(device, image)
      (the count, then the array)
for each entry r of all:
    if r.formatProperties.aspectMask lacks COLOR: next
    layout.extent = extent;  layout.mipLevels = mipLevels
    layout.tile = { r.formatProperties.imageGranularity.width,
                    r.formatProperties.imageGranularity.height }
    layout.pageBytes = memory.alignment
    layout.totalBytes = memory.size
    layout.memoryTypeBits = memory.memoryTypeBits
    layout.mipTailFirstLevel = min(r.imageMipTailFirstLod, mipLevels)
    layout.mipTailBytes = r.imageMipTailSize
                          if mipTailFirstLevel < mipLevels, else 0
    layout.mipTailOffset = r.imageMipTailOffset
    return layout
return Error(FeatureUnsupported, "the device reports no sparse memory
             requirements for the image's colour aspect")

@mine

@seen

## Step 13 · The bind {quick} `Core::Result<void> BindSparse(const Devices::Device& device, VkImage image, std::span<const VkSparseImageMemoryBind> tiles, std::span<const VkSparseMemoryBind> mipTail);`

@job
`BindSparse` binds a list of tile binds and a list of mip tail binds to `image`, on the device's queue, in one
batch, and returns only when the binds are done. Its failures: the queue's family cannot bind sparse memory
(`FeatureUnsupported`), the binds were not done after 5 seconds (`Timeout`), or a Vulkan call failed
(`VulkanCallFailed`). With nothing to bind, it does nothing and succeeds.

@idea
1. **Nothing to bind, nothing to do.** A frame that changes no tile still calls it, so with both lists empty it returns
   success at once, before any Vulkan call.
2. **Can this queue bind sparse memory?** Binding sparse memory is a queue family's ability, not every queue's
   (Step 2). `device.GraphicsQueue()` gives the queue, with its `Handle()` and `FamilyIndex()`;
   `vkGetPhysicalDeviceQueueFamilyProperties`, asked about `device.PhysicalHandle()`, lists the families; the queue's
   family must have `VK_QUEUE_SPARSE_BINDING_BIT`, or the answer is `FeatureUnsupported`.
3. **One batch.** Every bind of one call goes in one `VkBindSparseInfo`: the tiles in one
   `VkSparseImageMemoryBindInfo` of the image, the tail in one `VkSparseImageOpaqueMemoryBindInfo`. Then one fence and
   one wait cover them all; and a batch binds a range once at most (Step 6), which is why Step 11 reports a tile
   listed twice. A list that is empty is left out, with a count of 0, not passed in empty: an info's bind count must
   be above 0.
4. **"Bound" means a fence said so.** `vkQueueBindSparse` is a queue operation, not a command (Step 1), and it is not
   ordered against the command buffers on the same queue. So the function makes a fence of its own, unsignalled,
   gives it to the bind, and waits for it before it returns: then "done" is true when it returns. It is a plain
   `VkFence` from `vkCreateFence`, not Lesson 15's `Fence` class: it lives inside this one call, and this file uses
   nothing of the Sync module (`frg/HEADERS.md` lists what `Sparse.hpp` depends on: `Core/Result.hpp` and
   `Devices/Device.hpp`).
5. **A wait that always ends.** At most 5 seconds. A fence that is never signalled (left out of the bind call, a
   one-argument slip) would make a wait without a limit wait for ever (reasoning: that was not run here); with a
   limit, that slip is a failing test with a reason. Only a bind that was accepted is waited for.
6. **The fence: never destroyed in use, always destroyed.** After a timeout the bind may still be running, so the
   queue is waited idle first; then the fence is destroyed, on every path.
7. **The answer, decided last.** After the fence is gone: a failed bind first, since then there was no wait; then a
   timeout, which is `ErrorCode::Timeout`, the answer "not yet", not a failed call
   ([Lesson 15, Step 5](lesson:15#step-5)); then any other failed wait.

@figure bind_flow

@plan
1. If both lists are empty, return success.
2. Take the family index of the device's graphics queue. List the queue families with
   `vkGetPhysicalDeviceQueueFamilyProperties` on the device's `PhysicalHandle()`: the count, then the array. If the
   family is not in the list, or lacks `VK_QUEUE_SPARSE_BINDING_BIT`, return an `Error` with
   `ErrorCode::FeatureUnsupported` and "queue family N cannot bind sparse memory".
3. Fill a `VkSparseImageMemoryBindInfo` with the image and the tile binds, a `VkSparseImageOpaqueMemoryBindInfo` with
   the image and the tail binds, and a `VkBindSparseInfo`, its `sType` set, pointing at both, with a count of 1 for
   each list that has binds and 0 for one that is empty.
4. Make a fence with `vkCreateFence`, unsignalled. If that fails, return `ErrorCode::VulkanCallFailed` naming
   `vkCreateFence`, with its result.
5. Call `vkQueueBindSparse` on the graphics queue's `Handle()` with the one batch and the fence, and keep its result.
6. If the bind succeeded, wait for the fence with `vkWaitForFences`, for at most 5 seconds (5 000 000 000
   nanoseconds), and keep that result; with no wait, keep success.
7. If the wait gave `VK_TIMEOUT`, call `vkQueueWaitIdle` on the queue. Then destroy the fence with `vkDestroyFence`.
8. If the bind failed: `ErrorCode::VulkanCallFailed` naming `vkQueueBindSparse`, with its result. If the wait gave
   `VK_TIMEOUT`: `ErrorCode::Timeout`, "the binds were not done after 5 seconds". If the wait failed otherwise:
   `ErrorCode::VulkanCallFailed` naming `vkWaitForFences`. Otherwise success.

@rules
both lists empty: success at once, with no Vulkan call | the header: "Nothing to bind is no call, and success". The test calls it with a null image and two empty lists on the test kit's ordinary device, and expects success and no message from the layer. Calling `vkQueueBindSparse` with no binds also succeeds and costs a fence and a wait ("bindsparse: nothing to bind still binds (passes)"), so the "no call" is checked only by reading it.
the queue is `device.GraphicsQueue()`; its family, from `vkGetPhysicalDeviceQueueFamilyProperties`, must have `VK_QUEUE_SPARSE_BINDING_BIT`, or the answer is `FeatureUnsupported`, "queue family N cannot bind sparse memory" | VUID-vkQueueBindSparse-queuetype: "The queue must support VK_QUEUE_SPARSE_BINDING_BIT operations" (Vulkan-Docs 1.4.357); the header: "FeatureUnsupported when the queue's family cannot bind sparse memory (VK_QUEUE_SPARSE_BINDING_BIT)". The GPU tests skip a GPU whose queue cannot, before they call this, so the check left out passes every test ("bindsparse: the queue family not asked (passes)"): checked only by reading it.
all the binds of one call are one batch: one `VkBindSparseInfo`, the tiles in one `VkSparseImageMemoryBindInfo` of the image, the tail in one `VkSparseImageOpaqueMemoryBindInfo` of the image | the header: "in one batch"; a batch binds a range once at most (Step 6), which is why Step 11 reports a tile listed twice. With the tiles lost, the residency test fails ("bindsparse: tiles lost").
`imageBindCount` 0 when there are no tiles, `imageOpaqueBindCount` 0 when there is no tail | each info's `bindCount` must be greater than 0 (VUID-VkSparseImageMemoryBindInfo-bindCount-arraylength, and VUID-VkSparseImageOpaqueMemoryBindInfo-bindCount-arraylength): an empty list is left out of the batch, not passed in it empty. Every GPU test binds tiles and no tail. With the empty tail list passed, the layer 1.4.357 reports it in both binding tests, "vkQueueBindSparse(): pBindInfo[0].pImageOpaqueBinds[0].bindCount must be greater than 0." (the second of the two VUIDs); the tests' messenger stops the call, and both tests fail with the error "vkQueueBindSparse" ("bindsparse: an empty tail list passed"; that run's whole output is `renders/keep/bindsparse_an_empty_tail_list_passed.txt`).
the binds are done when it returns: the bind signals a fence of its own, made new and unsignalled, and the function waits for it; a failed `vkCreateFence` is `VulkanCallFailed`, naming `vkCreateFence` | the header: "a fence waited for, so the binds are done when it returns"; the specification, "sparse binding operations are not automatically ordered against command buffer execution, even within a single queue" (the chapter "Sparse Resources"). Unsignalled: VUID-vkQueueBindSparse-fence-01113, "If fence is not VK_NULL_HANDLE, fence must be unsignaled". Without the wait, the two tests that copy into or read the tiles fail ("bindsparse: not waited"). No test makes the fence fail: that answer is checked only by reading it.
the wait always ends: at most 5 seconds (`5'000'000'000` nanoseconds), and only when the bind was accepted | the header: "Timeout when the fence is not signalled after 5 seconds". A wait of `UINT64_MAX` for a fence that is never signalled never ends: with the fence left out of `vkQueueBindSparse`, such a wait would not return (reasoning: not run here); with the 5 seconds, the two binding tests fail with a reason, "the binds were not done after 5 seconds" ("bindsparse: no fence given"; `renders/keep/bindsparse_no_fence_given.txt`). Every bind of the tests finished inside it on the course's GPU: none of them timed out. When the bind itself failed, mine does not wait.
the fence is destroyed before the function returns, on every path, and never while the bind may still use it: after a timeout, the queue is waited idle first (`vkQueueWaitIdle`) | the header: "the queue is then waited for, so the fence is never destroyed in use". `vkQueueBindSparse` "is a queue submission command" (the specification's chapter "Sparse Resources"), so VUID-vkDestroyFence-fence-01120 applies: "All queue submission commands that refer to fence must have completed execution". Only the run with the fence left out reaches the timeout, and there the fence was never given to the bind, so the wait for the queue passes every test ("bindsparse: no queue wait after a timeout (passes)"): it, and the order of the wait and the destroy, are checked only by reading them.
the results are decided after the fence is gone, the bind's first: a failed bind is `VulkanCallFailed`, "vkQueueBindSparse", with its result; then `VK_TIMEOUT` is `ErrorCode::Timeout`, "the binds were not done after 5 seconds"; any other failed wait is `VulkanCallFailed`, "vkWaitForFences" | the header: "Timeout when the fence is not signalled after 5 seconds ...; the Vulkan error otherwise". `Timeout`, not `VulkanCallFailed`: Lesson 15, Step 5, `VK_TIMEOUT` is the answer "not yet", not a failed call. The bind is checked first: when it failed, there was no wait. No test reads which code a timeout gives ("bindsparse: a timeout as a failed call (passes)"): checked only by reading it.

@checks Two of the three tests need a GPU that can bind sparse 2D images, and the residency test the `shaderResourceResidency` feature too; the third needs only a GPU. On a machine without them they are skipped, and say why. With the fence left out of `vkQueueBindSparse`, the two binding tests fail after `BindSparse`'s 5 seconds, with "the binds were not done after 5 seconds" (`renders/keep/bindsparse_no_fence_given.txt`). What you see now is from the course's GPU, which has all of it.

@hint
`device.GraphicsQueue()` gives `Handle()` and `FamilyIndex()`; `device.PhysicalHandle()` is the physical device
for the family query. The three bind infos are plain structures: `VkSparseImageMemoryBindInfo` and
`VkSparseImageOpaqueMemoryBindInfo` are `{image, count, pointer}`, and `VkBindSparseInfo` has an `sType`. The fence is
a raw `VkFence` here, made with `vkCreateFence` and destroyed with `vkDestroyFence`: keep the results of the bind and the
wait in two variables, and decide what to return only after the fence is gone.

@pseudo
if tiles and mipTail are both empty: return success
family = device.GraphicsQueue().FamilyIndex()
families = vkGetPhysicalDeviceQueueFamilyProperties(physical device)
if family is not listed, or lacks SPARSE_BINDING:
    return Error(FeatureUnsupported,
                 "queue family N cannot bind sparse memory")
imageBinds  = { image, tiles.size(), tiles.data() }
opaqueBinds = { image, mipTail.size(), mipTail.data() }
info = { sType,
         imageBindCount = 0 if no tiles else 1, &imageBinds,
         imageOpaqueBindCount = 0 if no tail else 1, &opaqueBinds }
fence = vkCreateFence(unsignalled)
    on failure: return Error(VulkanCallFailed, "vkCreateFence", r)
bound = vkQueueBindSparse(queue, 1, &info, fence)
waited = if bound is VK_SUCCESS:
             vkWaitForFences(fence, wait all, 5'000'000'000 ns)
         else VK_SUCCESS
if waited is VK_TIMEOUT: vkQueueWaitIdle(queue)
vkDestroyFence(fence)
if bound failed: return Error(VulkanCallFailed, "vkQueueBindSparse",
                              bound)
if waited is VK_TIMEOUT:
    return Error(Timeout, "the binds were not done after 5 seconds",
                 waited)
if waited failed: return Error(VulkanCallFailed, "vkWaitForFences",
                               waited)
return success

@mine

@seen

# Run the tests

## Step 14 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 73)
TestEngine.bat 73
REM this lesson and every one before it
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
QuerySparseLayout reports the device's tiles and memory | on the GPU
Bound tiles hold what is copied into them, the cut edge tile too | on the GPU
A shader finds the bound tiles resident, and the rest not, until they are unbound | residency
BindSparse with nothing to bind does nothing, and succeeds | no call

**Done when** all 19 pass, and `TestEngine.bat 73 upto` passes too. Four need a GPU: three of them a GPU that can bind
sparse 2D images, and the residency test the `shaderResourceResidency` feature too; on a machine without them they are
skipped, and say so. The course's GPU has no mip tail, so the tail is tested on a [[layout]] written by hand (`Tailed` in
the test file), not on a device: `IsInMipTail`, `TilesInLevel`, `TileCount`, `MakeMipTailBind` and
`ValidateTileBindings` are checked against it. `QuerySparseLayout`'s handling of a tail is not tested at all: on this
GPU the clamp to `mipLevels`, the 0 bytes when there is no tail and the tail's offset give the same numbers whether
they are written or not. Nor were the GPU tests' skips for a tail at level 0 or 1 ever taken here: they were run only
on a GPU without a tail.

Of 51 small changes to the reference implementation's code for this lesson, 41 were caught by these tests
(`renders/mutations.py`, `renders/mutations.out`, run with the validation layer 1.4.357 on lavapipe, under the tests'
messenger, which stops a call the layer reports). Each line there counts 23 tests, not 19: the run also compiles the 4
tests of `TestCraft.cpp`, and `renders/keep/unchanged.txt` is the run with nothing changed, "23 of 23 passing". The ten
not caught change
nothing the tests can see on the course's GPU, and each is a rule above marked "checked only by reading it":

- `QuerySparseLayout`'s tail handling, three of them: the tail not clamped to `mipLevels`, its bytes kept when there is
  no tail, its offset lost. This GPU has no tail.
- `QuerySparseLayout` taking the first entry whatever its aspect: this GPU reports one entry, the colour's (Step 3:
  "sparse requirements: 1").
- `QuerySparseLayout` giving another error code when there is no colour entry: no device here lacks one.
- `MakeTileBind` giving a tile past the edge an extent of 0: no test makes such a tile's bind.
- `BindSparse` with nothing to bind calling `vkQueueBindSparse` with no binds, which succeeds; it costs a fence and a
  wait.
- `BindSparse` not asking whether the queue's family can bind sparse memory: the GPU tests skip a GPU that cannot,
  before they call it.
- `BindSparse` after a timeout: the queue not waited idle, and the timeout returned as a failed call. Only the run with
  the fence left out reaches a timeout, and no test reads its code.

Two of the caught ones fail with a reason of their own, and the run goes on to its summary: `memoryTypeBits` left 0
fails the GPU tests at the check that a memory type was found ("QuerySparseLayout's memoryTypeBits allows no memory
type", `renders/keep/query_no_memory_types.txt`), and the fence left out of `vkQueueBindSparse` fails them after
`BindSparse`'s 5 seconds ("the binds were not done after 5 seconds", `renders/keep/bindsparse_no_fence_given.txt`).

@box At work
Sparse images are how virtual texturing is done: one very large texture for a whole terrain or world, a feedback
pass that records which tiles and levels the frame sampled, and a streamer that binds those tiles and unbinds the
ones not seen for a while. The checks here are the ones such a streamer runs on every batch of binds, because a bind
the layer lets through shows up only as the wrong texels, far from the code that made it.
@end

# Where this shows up next

- [Lesson 74](lesson:74) is the streaming allocator.
