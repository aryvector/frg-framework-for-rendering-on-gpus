lesson: 26
title: Images, samplers and layouts
emoji: 🖼️
kind: Engine
time: about three and a half hours, in two or three sittings: the warm-up and Steps 1 to 15 (images, layouts, barriers), then Steps 16 to 27 (images and samplers made for real, two more barriers, a read-back). Step 15 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 25, about fifteen minutes. A colleague's mouse picking selects two triangles at once on the
line between them: before you change anything, find what it does with a centre exactly on an edge, and what the GPU
does.

@fixit 25a

# Before you start

@outcome
Images: their memory, the layouts they [[move]] between, and the barriers that [[move]] them. Then images made for real, with
a view, borrowed images, and samplers checked against Vulkan's rules and the device. Last, two tools later lessons use
often: a memory barrier whose two halves you name, and an image read back to the CPU in one call.

**Time:** about three and a half hours, in two or three sittings. First the warm-up and Steps 1 to 15 (images,
layouts, barriers), then Steps 16 to 27 (images and samplers made for real, two more barriers, a read-back). Step 15
is a good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · An image is not a buffer {background}

**What it is for.** A texture a shader reads, the picture a draw writes into, a depth [[buffer]]: each is an *image*.
[Lesson 18, Step 5](lesson:18#step-5) called an image Vulkan's object for a picture the GPU draws into or reads.
[Lesson 11, Step 1](lesson:11#step-1) said that, like a buffer, it has no memory of its own: device memory is bound to it.

**Where it sits.** A buffer is bytes in a row. An image is a grid of *texels*: a texel is one element of an image, as
a pixel is one element of the screen. Six facts describe an image, one at a time:

- Its *format* says what one texel's bytes mean. `VK_FORMAT_R8G8B8A8_UNORM` is four bytes, red, green, blue and alpha,
  each 0 to 255 standing for 0 to 1. `VK_FORMAT_D32_SFLOAT` is one 32-bit float, a depth. (Formats in full:
  [Lesson 49](lesson:49).)
- Its *extent*: a width and a height (and a depth, for a 3D image).
- Its {{mip levels|mip-chain|mip chain,mip level,mip levels|An image's full-size picture and its halvings, each level half the width and height of the one before (rounded down), to 1 x 1: what a texture seen from far away is read from.}}:
  the full picture, then each halving, down to 1 x 1. A 16 x 16 image has five: 16, 8, 4, 2, 1. A texture seen from
  far away is read from a small level ([Lesson 29](lesson:29) is how one is chosen).
- Its [[array layers]]: Lesson 18, Step 5's word for several same-sized pictures in one image, such as the six faces
  of a cube map.
- Its *usage*: the list of things it will be used for (copied into, sampled, drawn into). Vulkan refuses any other use.
- Its *tiling*: OPTIMAL, the default, lets the driver arrange the texels as it likes; LINEAR keeps rows one after
  another.

**One image, by its bytes.** A 4 x 4 `R8G8B8A8_UNORM` image cleared to blue and copied into a buffer on the course's
GPU gives 64 bytes, four for each of its 16 texels:

| Texel | Byte 0 (red) | Byte 1 (green) | Byte 2 (blue) | Byte 3 (alpha) |
|---|---|---|---|---|
| (0, 0), the first | 0 | 0 | 255 | 255 |
| every other one | 0 | 0 | 255 | 255 |

Since only the driver knows an OPTIMAL arrangement, an image asks it how much memory it needs, and at what alignment,
as a buffer does (Lesson 15, Step 3). On the course's GPU:

@terminal renders/make.out 1-9

Read the first two columns. A 1 x 1 image of one byte asks for 256 bytes. A 16 x 16 image of 4-byte texels asks for
1024, exactly its size. With its four smaller levels it asks for 2304, more than the 1364 bytes of its texels
(1024 + 256 + 64 + 16 + 4). The rest of each line is Step 9's.

A second difference is the
{{layout|image-layout|image layout,layout,layouts|How an image's memory is arranged for what is about to be done with it: written by a copy, sampled, drawn into, presented. Each mip level and layer of an image is in one layout at a time, and a barrier moves it to the next.}}.
Each mip level and [[layer]] of an image is in one layout at a time, chosen for what is done with it next:

- `TRANSFER_DST_OPTIMAL` to be written by a copy
- `TRANSFER_SRC_OPTIMAL` to be read by one
- `SHADER_READ_ONLY_OPTIMAL` to be sampled
- `COLOR_ATTACHMENT_OPTIMAL` to be drawn into

A just-made image is `UNDEFINED`, its contents meaning nothing yet (or `PREINITIALIZED`, for a LINEAR image the CPU
fills first: Step 16). Every command that uses an image names the layout it expects, and the image must be in it.

@figure upload

## Step 2 · A barrier says what must wait for what {background}

**What it is for.** A GPU may run the commands of a command buffer at the same time, and finish them in any order,
unless something orders them. (A *command buffer*, [Lesson 15, Step 4](lesson:15#step-4): a list of commands written
down for the GPU; a queue runs it, and a fence tells the CPU when it has finished.) The specification
(1.4.357) says "In the absence of explicit synchronization or implicit ordering guarantees, action commands may overlap
execution or execute out of order". So a copy out of an image may start while the copy into it is still writing.

**Where it sits.** A
{{barrier|barrier|barrier,barriers|A command between two others that makes the second wait for the first: which stages must finish (and whose writes be made available), which stages must wait, and, for an image, the layout it moves from and to.}}
is a command recorded between two others that makes the second wait for the first. The barrier that [[moves]] an image
to its next layout is the same command: one barrier says both.

**One image, by numbers.** 256 texels are copied into an image, the image is [[moved]] to `TRANSFER_SRC_OPTIMAL`, and
the texels are copied out again. Three runs, each with a different barrier in the middle:

- the framework's (this lesson's)
- one that names no source
- one that names the copy's stage but not its write

With the validation layer as every test so far has run it:

@terminal renders/make.out 13-18

All three give back every texel, and the validation layer says nothing: of a barrier, it checks only the layouts. Now
with
{{synchronization validation|sync-validation|synchronization validation|A part of the validation layer, off by default, that tracks the reads and writes the GPU's commands make (a shader's only with a setting on, in layer 1.4.357) and reports a hazard where nothing orders two of them, even when the result comes out right.}}
switched on:

@terminal renders/make.out 19-24

The two short barriers are *hazards*: write after write. A layout change may write the image, so the layer treats it as
a write, and nothing ordered it after the copy's write. The texels came back right anyway, by the way the course's GPU
happened to schedule the work; a GPU that overlaps the two may read half-copied data. On this machine synchronization
validation is the only way to see the bug, so this lesson's GPU tests of barriers turn it on.

Every `renders/make.out` block on this page comes from the maintainer's measuring program, run on the course's GPU
with validation layer 1.4.357. That GPU is Mesa's lavapipe on Windows 11 (`llvmpipe (LLVM 21.1.7, 256 bits)`, a
software GPU on the CPU). Each `validation:` line is the name the layer gives its message. Two messengers
matter. The tests' own stops each call the layer reports: the layer skips it, and it returns
`VK_ERROR_VALIDATION_FAILED_EXT`. FRG's own, the one an app has, lets the call go on. The program uses FRG's, so
every command runs as written, unless its line says the tests' messenger is on:

@terminal renders/make.out 106-106

@details Deeper: what synchronization validation tracks
[Lesson 109, Step 2](lesson:109#step-2) measured what layer 1.4.357 tracks. It always tracks the accesses a command
makes itself (a copy, a fill, an attachment's load and store). It tracks the reads and writes a shader makes only with
its setting `syncval_shader_accesses_heuristic` on. The tests turn it on whenever they turn synchronization validation
on, and so does the framework's `App` ([Lesson 37](lesson:37#step-14)). None of this page's hazards is a shader's
access, so the setting should not change them; they were measured with it on.
@end

## Step 3 · The two halves of a barrier {background}

@figure halves

The figure is one barrier between a copy in and a copy out. Its words, one at a time:

- A *stage* is one part of the GPU's work: TRANSFER for copies, the shader stages, COLOR_ATTACHMENT_OUTPUT where a
  draw writes its picture.
- An *access* is one kind of read or write at a stage: TRANSFER_WRITE, SHADER_READ.
- A write is *available* once it has left the GPU's caches for memory, and *visible* to a later access once that
  access is sure to read it ([Lesson 68](lesson:68) has both in full).
- The *source half* names the stages that must finish before the barrier, and the writes among them to make available.
- The *destination half* names the stages that must wait until after it, and the accesses that must see those writes.

The barrier here is *synchronization2*'s, Vulkan 1.3's second form of the barrier commands (`vkCmdPipelineBarrier2`
and the structures whose names end in 2), which the framework's devices enable. For a layout change, both halves
follow from the layouts: an image in `TRANSFER_DST_OPTIMAL` was last written by a copy, and an image going to
`TRANSFER_SRC_OPTIMAL` is next read by one. So the framework works the masks out from the two layouts, in one table,
which `ComputeBarrierMasks` (Step 13) is:

| Layout | As the source: last used by (stage, access) | As the destination: next used by (stage, access) |
|---|---|---|
| `UNDEFINED`, `PREINITIALIZED` | NONE, NONE | not allowed |
| `COLOR_ATTACHMENT_OPTIMAL` | COLOR_ATTACHMENT_OUTPUT, COLOR_ATTACHMENT_WRITE | COLOR_ATTACHMENT_OUTPUT, COLOR_ATTACHMENT_READ and WRITE |
| `DEPTH_ATTACHMENT_OPTIMAL`, `DEPTH_STENCIL_ATTACHMENT_OPTIMAL` | EARLY_ and LATE_FRAGMENT_TESTS, DEPTH_STENCIL_ATTACHMENT_WRITE | EARLY_ and LATE_FRAGMENT_TESTS, DEPTH_STENCIL_ATTACHMENT_READ and WRITE |
| `SHADER_READ_ONLY_OPTIMAL` | VERTEX_, FRAGMENT_ and COMPUTE_SHADER, NONE | the same three stages, SHADER_READ |
| `DEPTH_READ_ONLY_OPTIMAL`, `DEPTH_STENCIL_READ_ONLY_OPTIMAL` | EARLY_ and LATE_FRAGMENT_TESTS and the three shader stages, DEPTH_STENCIL_ATTACHMENT_WRITE | the same five stages, DEPTH_STENCIL_ATTACHMENT_READ and SHADER_READ |
| `TRANSFER_SRC_OPTIMAL` | TRANSFER, NONE | TRANSFER, TRANSFER_READ |
| `TRANSFER_DST_OPTIMAL` | TRANSFER, TRANSFER_WRITE | TRANSFER, TRANSFER_WRITE |
| `PRESENT_SRC_KHR` | COLOR_ATTACHMENT_OUTPUT, NONE | COLOR_ATTACHMENT_OUTPUT, NONE |
| any other (`GENERAL` among them) | ALL_COMMANDS, MEMORY_WRITE | ALL_COMMANDS, MEMORY_READ and WRITE |

The stages are a graphics queue's: a queue without graphics has no VERTEX_SHADER or fragment tests, and the framework
[[moves]] images on its graphics queue only.

## Step 4 · Why the table says what it says {background}

Five rows need a reason each. The *fragment tests* are where the GPU compares each pixel's depth with what the depth
image holds (EARLY_ when it can do that before the fragment shader, LATE_ when it cannot). *Rendering* is the stretch
of a command buffer whose draws write into images named as *attachments* (Lesson 21: the images a draw writes into).
[Lesson 36](lesson:36) records it in full.

**A read has nothing to make available.** An image last sampled or copied from leaves no write behind, so the source
access is NONE. The stage is still named, so the reads finish before the layout changes under them.

**A colour attachment is read as well as written.** Rendering that loads what is there (`VK_ATTACHMENT_LOAD_OP_LOAD`),
or blends with it, reads it. A barrier into `COLOR_ATTACHMENT_OPTIMAL` with only the write in its destination access,
then rendering that loads, with synchronization validation:

@terminal renders/make.out 27-30

**Depth is written at two stages.** A draw writes depth at EARLY_FRAGMENT_TESTS or LATE_FRAGMENT_TESTS, whichever the
GPU uses, and rendering stores the attachment at its end, at LATE_FRAGMENT_TESTS. So a barrier after depth was drawn
must wait for both:

@terminal renders/make.out 31-34

The layer's message names the write it found unordered: the image "was previously written at the end of the render
pass instance (vkCmdEndRendering) by the attachment storeOp", at `VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT`.

**A depth image that is only read is read two ways.** In the two read-only depth layouts, a later pass may test
against it and a shader may sample it (a shadow map). So both halves name the fragment tests and the three shader
stages. As the source the row names a write all the same: rendering that stores the attachment
(`VK_ATTACHMENT_STORE_OP_STORE`) writes it at LATE_FRAGMENT_TESTS even in a read-only layout. The table cannot know
which store was used. A wait too many after sampling, never one too few.

**Presenting is waited for by a semaphore.** A *semaphore* is a signal from one piece of GPU work to another
([Lesson 36](lesson:36) teaches it with the swapchain, the images a window shows). The frame's submit signals one when
its work is done, and the present waits on it. A barrier into `PRESENT_SRC_KHR` names no access, because the present
makes the image visible itself. It names COLOR_ATTACHMENT_OUTPUT, the stage the frame wrote the image at, which keeps the
change before the semaphore's signal, whether the signal is at COLOR_ATTACHMENT_OUTPUT or ALL_COMMANDS
([Lesson 36, Step 7](lesson:36#step-7)).

@details Deeper: the specification's note on this barrier
The specification (1.4.357, its chapter on presenting) has a note: "When transitioning the image to the appropriate
layout, there is no need to delay subsequent processing, or perform any visibility operations (as vkQueuePresentKHR
performs automatic visibility operations). To achieve this, the dstAccessMask member of the VkImageMemoryBarrier
should be 0, and the dstStageMask parameter should be VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT." In synchronization2's
terms that destination stage is NONE: BOTTOM_OF_PIPE is "equivalent to VK_PIPELINE_STAGE_2_NONE in the second scope".
[Lesson 36, Step 7](lesson:36#step-7) ran that destination of NONE, and layer 1.4.357 reported nothing. That is enough
when the semaphore is signalled at ALL_COMMANDS, as FRG's frames are. ALL_COMMANDS is "all operations performed by all
commands". So the signal's first scope holds every command before it, the barrier's layout change among them. A
program that signals at COLOR_ATTACHMENT_OUTPUT needs the change ordered before that stage, so the table names
COLOR_ATTACHMENT_OUTPUT, which is right with either signal. The layer's silence is not what shows it; the
specification's text is.
@end

**UNDEFINED names nothing to wait for.** That is right only when nothing earlier still uses the image: a new image,
or one whose last use a fence has already waited for. Twice in one command buffer, the framework's barrier from
`UNDEFINED` and a clear, with synchronization validation:

@terminal renders/make.out 93-94

An image used again is [[moved]] from the layout it is really in, which names what used it last. Lesson 37 measures the
common case, a render target cleared every frame with several frames in flight.

## Step 5 · The whole image, through the right aspect {background}

A barrier names which part of the image it [[moves]]: a range of mip levels and array [[layers]], and an *aspect*, colour,
depth or stencil. A depth format's image is used through its depth aspect, a format with depth and stencil through
both. An image of five mip levels [[moved]] with level 0 only, then cleared on every level:

@terminal renders/make.out 35-39

Levels 1 to 4 are still `UNDEFINED`, one error each, at the submit. Each message reads "expects VkImage ...
(subresource: aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, mipLevel = 1, arrayLayer = 0) to be in layout
VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED". {os|Layer 1.4.357 files it
under `VUID-vkCmdDraw-None-09600`, a draw's rule, although the command is a clear.|Layer 1.4.370 files it
under `VUID-vkCmdClearColorImage-imageLayout-00004`, the clear's own rule.} `ImmediateSubmit` returns
`ValidationFailed`, its answer when the layer reported an error during the submit
([Lesson 15, Step 16](lesson:15#step-16)). A depth image [[moved]] through the colour aspect:

@terminal renders/make.out 40-41 linux 40-42

The wrong aspect is reported at the barrier itself{os||, under two rules}. The forgotten levels are reported only when something uses them,
often far from the barrier that forgot them. So the framework's usual barrier covers every level and [[layer]]
(`VK_REMAINING_MIP_LEVELS`, `VK_REMAINING_ARRAY_LAYERS`), and the aspect comes from the format (`AspectFromFormat`,
Step 12).

@details Deeper: the submit itself, under each messenger
Under FRG's messenger, which lets the call go on, the same commands submitted by hand get `VK_SUCCESS` (0) from
`vkQueueSubmit2`, and 0 from `vkQueueWaitIdle` after it, on the course's GPU:

@terminal renders/make.out 101-101

Under the tests' messenger the layer skips that submit instead.
@end

## Step 6 · What the CPU reads back {background}

On the course's GPU, the CPU gets the GPU's writes whether or not the barrier this step is about was recorded, and
synchronization validation does not report it missing:

@terminal renders/make.out 25-26

That barrier is the first link of Lesson 16, Step 4's chain, which makes the GPU's writes readable by the CPU:

- a memory barrier from the writes' stage to `VK_PIPELINE_STAGE_2_HOST_BIT` with `VK_ACCESS_2_HOST_READ_BIT`,
  recorded after the writes
- then the fence and the CPU's wait on it
- then, in memory that is not coherent, the invalidate

A fence alone says the work has run, not that its writes are visible to the CPU, and coherent memory removes the
invalidate, not the barrier. This lesson writes it, `RecordHostReadBarrier` (Step 15). No test here can see it
missing: only the test of `MakeHostReadBarrier`'s fields checks it. That a GPU with caches of its own needs it is the
specification's word, not a measurement.

## Step 7 · Views {background}

An image whose usage is only copies (`TRANSFER_SRC` and `TRANSFER_DST`), and a view of it made by hand under FRG's
messenger:

@terminal renders/make.out 10-12

Shaders and attachments never use an image directly, but through an
{{image view|image-view|image view,view,views|How a shader or an attachment sees an image: which format, which type (2D, a 2D array, a cube), which mip levels and layers, which aspect, and which channel each channel reads.}}.
A view names its *type* (2D, a 2D array, a cube, 3D), its format, and which levels, [[layers]] and aspect it sees. Its
*swizzle* says which channel each of its channels reads. An image made only for copies can have no view. The driver of
the course's GPU made one anyway (0 is `VK_SUCCESS`), and only the layer said it was invalid. With the tests'
messenger on, the call is skipped, returns -1000011001, `VK_ERROR_VALIDATION_FAILED_EXT`, and makes no view:

@terminal renders/make.out 97-98

So `Image::Create` makes one view of the whole image, only when the usage allows one, and `View()` is null otherwise.
One view type needs the device's help: a `CUBE_ARRAY` view needs Vulkan 1.0's `imageCubeArray` feature
(`VUID-VkImageViewCreateInfo-viewType-01004`), which the framework turns on only when asked (Step 21).

## Step 8 · Layers, and gl_Layer {background}

Lesson 18 described [[layers]] and `gl_Layer`, the built-in a vertex shader writes to send a primitive to one [[layer]], and
left the drawing to this lesson. An image of two array [[layers]] has a 2D array view; rendering into it with
`VkRenderingInfo::layerCount` 2 lets the vertex shader pick each primitive's [[layer]]. That needs Vulkan 1.2's
`shaderOutputLayer` (Lesson 18, Step 3's table), which `DeviceBuilder::SetViewportIndexFromVertex` turns on. A
triangle with `gl_Layer = 1`, both [[layers]] copied out:

@terminal renders/make.out 42-78

Layer 0 is as it was cleared; the triangle is in [[layer]] 1 only.

## Step 9 · Memory: bufferImageGranularity {background}

[Lesson 11](lesson:11#step-1)'s allocator puts many resources into one *memory block* (one large `vkAllocateMemory`
it hands out in ranges), and Lesson 11 said what it does not do: keep a buffer and an image apart. Vulkan requires a
linear resource (a buffer, or a LINEAR image) and an OPTIMAL image in one block to sit on different pages of
`bufferImageGranularity` bytes:

@figure granularity

The allocator knows nothing of tiling, so the image keeps the rule itself, in `ImageMemoryShape` (Step 18). On the
course's GPU a page is 64 bytes (Step 1's second line), and every image already asks for whole pages of 64. At a
granularity of 1024 (an example; the course's GPU has no such page), the last two columns of Step 1's
measurement change:

@terminal renders/make.out 3-9

The 1 x 1 image's 256 bytes become a page of 1024; the LINEAR image keeps its own.

## Step 10 · Samplers, and one more feature {background}

Two samplers made by hand under FRG's messenger, on the course's GPU:

@terminal renders/make.out 79-92

A
{{sampler|sampler|sampler,samplers|A small object that says how a shader reads an image: the filter (nearest or linear), how mip levels blend, what happens past the edge, the level-of-detail range, comparison. It holds no image data, so a few samplers serve every texture.}}
says how a shader reads an image. It holds no image data, so a few serve every texture. Its settings, one at a time:

- The *filter*: Nearest takes the texel a coordinate falls in; Linear blends the nearest four.
- The *mipmap mode*: Nearest reads one mip level; Linear blends the two nearest.
- The *address mode*: what a coordinate past the edge reads. Repeat wraps round; ClampToEdge reads the edge texel.
- The *LOD range*: the mip levels it may read, `minLod` to `maxLod`.
- *Comparison*: the texel is compared with a value, and the answer returned, as a shadow map is read.
- *Anisotropic filtering*: more reads along a texture seen at a glancing angle, so it stays sharp. It is a device
  feature, `samplerAnisotropy`, with a limit, `maxSamplerAnisotropy` (16 here).
- *Unnormalised coordinates* (`unnormalizedCoordinates`): coordinates in texels, 0 to the width, instead of 0 to 1.
  Vulkan has six rules for them, VUIDs 01072 to 01077 (a VUID is the specification's name for one rule, Lesson 03).

Address modes are [Lesson 27](lesson:27)'s; filters, mip levels and anisotropy [Lesson 28](lesson:28)'s. Above, each
sampler was created anyway, and the layer named the rule. With the tests' messenger on, both calls are skipped, and no
sampler is made:

@terminal renders/make.out 95-96

@terminal renders/make.out 99-100

On the course's GPU nothing stopped either sampler without the layer, so `SamplerBuilder::Build` refuses both, naming
the setter, as `GraphicsPipelineBuilder::Build` refuses the features of Lessons 23 to 25.

# Part 2 · Where the code goes

## Step 11 · Four files, and the order {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Resources/Image.cpp` (new) | the barriers, the image's description and view, its memory, `Image`; at the end, `ReadBack` | 12 to 20, 26 |
| `frg/src/Devices/Device.cpp` (yours, from Lesson 25) | two setters, and two rows in Lesson 23's table of Vulkan 1.0 features | 21 |
| `frg/src/Resources/Sampler.cpp` (new) | the sampler's description, its rules, `Sampler` | 22 to 24 |
| `frg/src/Sync/Sync.cpp` (yours, from Lesson 15) | `RecordMemoryBarrier`, `MakeBufferBarrier`, `RecordBufferBarrier` | 25 |

The two new files start as `frg/src/README.md` shows:

- the module's `Pch.hpp`
- the file's own header and the headers it uses
- a `using namespace` line for each other module it names (`FRG::Core`, `FRG::Devices`, and in `Image.cpp`
  `FRG::GpuMemory`)
- the definitions inside `namespace FRG::Resources`

The barriers come first: they are free functions, tested on images made by hand before the framework's `Image` exists.
Run `TestEngine.bat 26` before writing anything. All 34 tests wait:

@terminal sim/step-0.txt 4-13

@terminal sim/step-0.txt 75-82

The list goes on: 70 functions. Four more come in the steps, which nothing the tests call reaches yet: `Image::Create`
and `Sampler::Create`, which only the builders call, and the image's two deleters. Seventy-four in all.

Every GPU trace on this page ran on the course's GPU with validation layer 1.4.357, under the tests' messenger. In
them, as the tests' kit gives each GPU test:

- `instance` and `device` are an `Instance` and the `Device` made from it
- `allocator` is Lesson 11's `MemoryAllocator`
- `pool` is a `CommandPool` on the graphics queue's family

Steps 14, 15, 25 and 26 have synchronization validation on. `MakeBuffer(size, usage)` is Lesson 15's helper (a
`BufferBuilder` with that size and usage, host-cached memory, then `Build` and `Value()`). `Words(buffer, n)` reads
the first `n` 32-bit words of a host-visible buffer.

# Part 3 · Build it

## Step 12 · Mip chains and aspects {quick sim=12} `uint32_t MipLevelCount(VkExtent2D extent) noexcept;   VkImageAspectFlags AspectFromFormat(VkFormat format) noexcept;`

The first code in the new `Image.cpp`. `MipLevelCount` says how many levels a full chain has (Step 1);
`AspectFromFormat` says through which aspect an image of a format is used (Step 5). Neither calls Vulkan.

```
uint32_t a = MipLevelCount({1000u, 1000u});   // 10: 1000, 500, 250, 125, 62, 31, 15, 7, 3, 1
uint32_t b = MipLevelCount({1024u, 256u});    // 11: the longer side, 1024, sets the length
uint32_t c = MipLevelCount({1u, 1u});         // 1: the image itself
VkImageAspectFlags d = AspectFromFormat(VK_FORMAT_D32_SFLOAT);          // DEPTH
VkImageAspectFlags e = AspectFromFormat(VK_FORMAT_D24_UNORM_S8_UINT);   // DEPTH | STENCIL
VkImageAspectFlags f = AspectFromFormat(VK_FORMAT_R8G8B8A8_UNORM);      // COLOR
```

**The contract.** The chain is the image plus one level per halving of the longer side, rounded down, until it is 1.
Depth formats give DEPTH, those with depth and stencil both bits, `S8_UINT` STENCIL, any other format COLOR.

Further cases:

| Call | Answer |
|---|---|
| `MipLevelCount({256u, 1024u})` | 11 |
| `MipLevelCount({1920u, 1080u})` | 11 |
| `MipLevelCount({2u, 1u})`, `MipLevelCount({3u, 1u})` | 2 each |
| `AspectFromFormat` of `D16_UNORM`, `X8_D24_UNORM_PACK32` | DEPTH |
| `AspectFromFormat` of `D16_UNORM_S8_UINT`, `D32_SFLOAT_S8_UINT` | DEPTH \| STENCIL |
| `AspectFromFormat(VK_FORMAT_S8_UINT)` | STENCIL |
| `AspectFromFormat(VK_FORMAT_R32_SFLOAT)` | COLOR |

@byhand
Q: A version starts from the shorter side. What does it give for `{1024u, 256u}`?
A: 9 (256, 128, 64, 32, 16, 8, 4, 2, 1), where it should be 11: the long side's last levels are missing.
Q: A version halves while the side is above 0, not above 1. What does it give for 1000, and for 1 x 1?
A: 11 and 2: one level too many, a 0 x 0 level that cannot exist.
Q: A version leaves `S8_UINT` out of its list. What does it return for it?
A: COLOR, the default: a stencil image would then be [[moved]] through the colour aspect, the mistake Step 5 measured for a depth image.
Q: `MipLevelCount({1u, 1000u})`?
A: 10: the longer side sets it, whichever of the two it is.

**Write** `MipLevelCount` and `AspectFromFormat`, in the new `Image.cpp`, inside `namespace FRG::Resources`.

@details Need a reminder? Several case labels, one return
In a `switch`, `case A: case B: return x;` gives `x` for both A and B: a label with no statement of its own falls
through to the next. `default:` takes every value no label names.
@end

@mine

@seen Three: the mip and aspect tests.

## Step 13 · The barrier table {think sim=13} `BarrierMasks ComputeBarrierMasks(VkImageLayout oldLayout, VkImageLayout newLayout) noexcept;`

Step 3's table, as a function. A `BarrierMasks` holds the four masks (`srcStage`, `srcAccess`, `dstStage`,
`dstAccess`) and `valid`; made with no arguments it is not valid, every mask NONE (`Image.hpp` gives those defaults).

```
BarrierMasks up = ComputeBarrierMasks(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    // valid. source: TRANSFER, TRANSFER_WRITE. destination: the three shader stages, SHADER_READ
BarrierMasks draw = ComputeBarrierMasks(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    // valid. source: the three shader stages, NONE. destination: COLOR_ATTACHMENT_OUTPUT,
    // COLOR_ATTACHMENT_READ | COLOR_ATTACHMENT_WRITE
BarrierMasks same = ComputeBarrierMasks(VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL);
    // valid. source: ALL_COMMANDS, MEMORY_WRITE. destination: ALL_COMMANDS, MEMORY_READ | MEMORY_WRITE
BarrierMasks bad = ComputeBarrierMasks(VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_UNDEFINED);
    // not valid, and all four masks NONE
```

**The contract.** Each half is looked up alone in Step 3's table, the source from the old layout, the destination from
the new, with `valid` true. A new layout of `UNDEFINED` or `PREINITIALIZED` gives `valid` false, every mask NONE.

Further cases: every row of Step 3's table, both columns. The tests compare each mask with `==`, so a bit too many
fails as a bit too few does. They check the source half of twelve old layouts, each [[moved]] into
`TRANSFER_DST_OPTIMAL`, and the destination half of ten new ones, each [[moved]] out of it.

@byhand
Q: `PRESENT_SRC_KHR` to `COLOR_ATTACHMENT_OPTIMAL`: what is the source half?
A: COLOR_ATTACHMENT_OUTPUT, NONE: the stage where a frame waits for its swapchain image, and no write to make available.
Q: `UNDEFINED` to `TRANSFER_DST_OPTIMAL`: what is the source half?
A: NONE, NONE: a new image has nothing to wait for (Step 4 says when that is true).
Q: A version fills both halves first and sets `valid` from the new layout at the end. What does `bad` hold?
A: `valid` false, but masks all the same: COLOR_ATTACHMENT_OUTPUT with COLOR_ATTACHMENT_WRITE, and ALL_COMMANDS as the destination stage. A careless caller who records it records a barrier, and the test that expects every mask NONE fails.
Q: A version gives `TRANSFER_DST_OPTIMAL` as the source the TRANSFER stage but access NONE. Which of Step 2's three barriers does every upload now record?
A: The third, the stage without the write: synchronization validation reports `SYNC-HAZARD-WRITE-AFTER-WRITE` at it (Step 14's GPU trace, run with that version). In the tests that barrier is then skipped, so the copy's layout is reported too (`VUID-vkCmdCopyImageToBuffer-srcImageLayout-00189`).

**Also required.** `GENERAL` to `GENERAL` goes through the same two lookups: still a memory dependency between passes.

**Write** `ComputeBarrierMasks`, in `Image.cpp`.

@details Need a reminder? A constant named once
`constexpr uint32_t kReadOrWrite = 0x1u | 0x2u;` is a constant the compiler knows: written once, it reads as one word
everywhere it is used.
@end

@nudge
A refused answer must carry no masks. What does a `BarrierMasks` made with no arguments already hold?

@nudge
How many lookups does the table need: one per pair of layouts, or one per layout on each side?

@nudge
Which rows of the source half have no write to make available, and why does each still name a stage?

@mine

@seen Seven: the four barrier-table tests.

## Step 14 · The barrier, recorded {quick sim=14} `VkImageMemoryBarrier2 MakeImageBarrier(VkImage image, const VkImageSubresourceRange& range, VkImageLayout oldLayout, VkImageLayout newLayout) noexcept;   VkImageMemoryBarrier2 MakeImageBarrier(VkImage image, VkImageAspectFlags aspect, VkImageLayout oldLayout, VkImageLayout newLayout) noexcept;   void TransitionImage(VkCommandBuffer commandBuffer, VkImage image, const VkImageSubresourceRange& range, VkImageLayout oldLayout, VkImageLayout newLayout);   void TransitionImage(VkCommandBuffer commandBuffer, VkImage image, VkImageAspectFlags aspect, VkImageLayout oldLayout, VkImageLayout newLayout);`

`MakeImageBarrier` builds the barrier that [[moves]] part of an image, as a value a test can read without a GPU;
`TransitionImage` records it. Each comes in two forms: one takes a `VkImageSubresourceRange` (an aspect, a first mip
level and a count, a first [[layer]] and a count), the other only an aspect, and [[moves]] every level and [[layer]].

```
VkImage image = reinterpret_cast<VkImage>(uintptr_t{0x42});   // a made-up handle: nothing reaches the GPU
VkImageMemoryBarrier2 whole = MakeImageBarrier(image, VK_IMAGE_ASPECT_DEPTH_BIT,
                                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    // the four masks ComputeBarrierMasks gives for these two layouts, the two layouts, image 0x42,
    // both queue families VK_QUEUE_FAMILY_IGNORED,
    // subresourceRange {DEPTH, 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS}: all of it
VkImageSubresourceRange two{VK_IMAGE_ASPECT_COLOR_BIT, 2u, 1u, 3u, 2u};   // level 2 alone, layers 3 and 4
VkImageMemoryBarrier2 part = MakeImageBarrier(image, two,
                                              VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    // subresourceRange {COLOR, 2, 1, 3, 2}, as given
VkImageMemoryBarrier2 refused = MakeImageBarrier(image, VK_IMAGE_ASPECT_COLOR_BIT,
                                                 VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_UNDEFINED);
    // every mask NONE: ComputeBarrierMasks calls this move not valid
```

Recorded, with synchronization validation on:

- `image.image` is an 8 x 8 `R8G8B8A8_UNORM` image made by hand, with copy usage, just made
- `down` is a 256-byte buffer, `MakeBuffer(256u, VK_BUFFER_USAGE_TRANSFER_DST_BIT)`
- `blue`, `level0` and `region` are the clear colour, level 0 as a range, and level 0 as a copy region
- `HostReadBarrierByHand(cb)` records Step 6's barrier, which `RecordHostReadBarrier` (Step 15) will record

```
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {   // recorded here; runs at the submit
    TransitionImage(cb, image.image, VK_IMAGE_ASPECT_COLOR_BIT,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    vkCmdClearColorImage(cb, image.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &blue, 1u, &level0);
    TransitionImage(cb, image.image, VK_IMAGE_ASPECT_COLOR_BIT,
                    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    vkCmdCopyImageToBuffer(cb, image.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, down.Handle(), 1u, &region);
    HostReadBarrierByHand(cb);
});
// ran: success. down: 64 words, each 0xFFFF0000 (bytes 0, 0, 255, 255). Synchronization validation: no report
```

**The contract.** The barrier holds Step 13's masks, both layouts, the image and the range given (or all of it,
through the aspect given), both families ignored. `TransitionImage` records it, or for a refused move asserts and
records nothing.

`AssertionFailed` ([Lesson 05, Step 18](lesson:5#step-18)) reports a bug. It logs it at Critical and calls the assert
handler, which stops the program by default. The tests install one that counts and returns, so the function returns
after it. `vkCmdPipelineBarrier2` takes a `VkDependencyInfo`, which holds arrays of memory, buffer and image barriers:
here an array of one image barrier.

The tests also move a depth image through the depth aspect, clear it and load it as an attachment. They clear every
level of a five-level chain under one whole-image barrier (Step 5's chain, with nothing left behind). Both run with no
report. And they move one level of a chain alone, with level 0 cleared after it, still in `TRANSFER_DST_OPTIMAL`.

@byhand
Q: A range form that [[moves]] the whole image whatever range it is given. What does `part.subresourceRange` hold?
A: `{COLOR, 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS}`. Its first check to fail is `baseMipLevel`: 0, where it expects 2 (`renders/mutations.out`, "14 range form").
Q: `TransitionImage` from `TRANSFER_DST_OPTIMAL` to `UNDEFINED`, with an assert handler that counts. What is counted, and what is recorded?
A: One assertion, nothing recorded, and no report from the layer.
Q: The same with a version that records the barrier after the assertion anyway. What does the layer say?
A: `VUID-VkImageMemoryBarrier2-newLayout-01198`: a new layout must not be `UNDEFINED`. The bug becomes a validation error too.
Q: Why does the whole-image form use `VK_REMAINING_MIP_LEVELS` rather than the image's level count?
A: The function is given only a handle, not the image's description; "all the rest" covers every level whatever the image has.

**Also required.**

- `sType` `VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2`, `pNext` null.
- The assertion: `"a layout an image can move into"`, `"a transition to UNDEFINED or PREINITIALIZED"` (read by no test).

**Write** both forms of `MakeImageBarrier` and of `TransitionImage`, in `Image.cpp`. The whole-image forms call the range
forms.

@details Need a reminder? A lambda that captures by reference
`[&](VkCommandBuffer cb) { ... }` is a function written in place that can use the variables around it by reference.
`ImmediateSubmit` calls it before it returns, so those variables still exist when it runs.
@end

@details Need a reminder? reinterpret_cast
`reinterpret_cast<VkImage>(uintptr_t{0x42})` reads the number 0x42 as a handle: on a 64-bit system a `VkImage` is a
pointer, and `static_cast` will not turn a number into a pointer.
@end

@details Deeper: why the barrier can be a local variable
The specification (1.4.357): "Application-owned memory and Vulkan objects may be accessed at any time during the
execution of a command they are passed to". A recording command keeps objects for longer, not memory: once
`vkCmdPipelineBarrier2` returns, the barrier and the `VkDependencyInfo` may go.
@end

@mine

@seen Ten: the barrier's fields; the GPU test with synchronization validation on (an upload's path twice, a depth
image cleared and loaded, every level of a mip chain, the refused [[move]]), with no hazard and the texels back; and the
range form, its fields and one level of a chain [[moved]] alone.

## Step 15 · The read-back barrier {quick sim=15} `VkMemoryBarrier2 MakeHostReadBarrier(VkPipelineStageFlags2 writeStage, VkAccessFlags2 writeAccess) noexcept;   void RecordHostReadBarrier(VkCommandBuffer commandBuffer, VkPipelineStageFlags2 writeStage, VkAccessFlags2 writeAccess);`

Step 6's barrier: the first link of Lesson 16's chain for every read-back. Only the caller knows what wrote, so the
caller names it. It is a `VkMemoryBarrier2`, a *memory barrier*: no image, no buffer, no range, so it covers every
write its source half names, wherever it went.

```
VkMemoryBarrier2 copy = MakeHostReadBarrier(VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    // source: COPY, TRANSFER_WRITE, the writes to wait for. destination: HOST, HOST_READ: the CPU reads
VkMemoryBarrier2 compute = MakeHostReadBarrier(VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    // source: COMPUTE_SHADER, SHADER_STORAGE_WRITE. destination: HOST, HOST_READ again
```

```
Buffer b = MakeBuffer(64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);   // 64 bytes the CPU can read
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    vkCmdFillBuffer(cb, b.Handle(), 0u, 64u, 0x12345678u);                   // a transfer write
    RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
});
std::vector<uint32_t> words = Words(b, 16u);   // 16 words, each 0x12345678; no report
```

**The contract.** `MakeHostReadBarrier` returns a memory barrier from the stage and access given to HOST, HOST_READ.
`RecordHostReadBarrier` records that barrier, made by calling `MakeHostReadBarrier`.

@byhand
Q: A `RecordHostReadBarrier` that records nothing. What does the GPU trace give on the course's GPU?
A: The same 16 words, and no report: Step 6's measurement again.

**Also required.** `sType` `VK_STRUCTURE_TYPE_MEMORY_BARRIER_2`, `pNext` null, recorded as Step 14 records.

**Write** `MakeHostReadBarrier` and `RecordHostReadBarrier`, in `Image.cpp`.

@mine

@seen Twelve: the barrier's fields, and a fill read back after it. A good place to stop.

## Step 16 · The image described {quick sim=16} `VkImageCreateInfo MakeImageCreateInfo(const ImageDesc& desc) noexcept;   ImageBuilder& SetExtent(uint32_t width, uint32_t height, uint32_t depth = 1u);   ImageBuilder& SetFormat(VkFormat format);`

An `ImageDesc` describes an image; `ImageBuilder` fills one setter by setter, as Lesson 15's `BufferBuilder` did
([Lesson 15, Step 10](lesson:15#step-10)), and `MakeImageCreateInfo` turns it into the `VkImageCreateInfo` that
`vkCreateImage` takes. The extent is a `VkExtent2D`, width and height; a 3D image's depth is a field of its own,
`depth`. `SetAssertHandler` installs a handler that counts each assertion and carries on:

```
int assertions = 0;
SetAssertHandler([&assertions](const AssertionInfo&) { ++assertions; });   // count each one, and carry on
ImageBuilder builder;                           // 2D, R8G8B8A8_UNORM, aspect COLOR, 1 level, 1 layer
builder.SetExtent(64u, 32u);                    // extent 64 x 32, depth 1
builder.SetFormat(VK_FORMAT_D32_SFLOAT);        // format D32_SFLOAT, aspect DEPTH
builder.AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT);   // usage SAMPLED
builder.AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);   // usage SAMPLED | DEPTH_STENCIL_ATTACHMENT
builder.SetFullMipChain();                      // mipLevels 7: 64, 32, 16, 8, 4, 2, 1
builder.SetExtent(0u, 32u);                     // assertions 1. still 64 x 32
builder.SetMipLevels(0u);                       // assertions 2. still 7 levels
SetAssertHandler(nullptr);                      // the default handler again
VkImageCreateInfo info = MakeImageCreateInfo(builder.Desc());
    // imageType 2D, format D32_SFLOAT, extent {64, 32, 1}, mipLevels 7, arrayLayers 1, usage SAMPLED |
    // DEPTH_STENCIL_ATTACHMENT, samples 1, OPTIMAL, initialLayout UNDEFINED, EXCLUSIVE, no queue families
```

**The contract.** Each setter stores its field and returns the builder; usage and flags are ORed in, and `SetFormat` sets
the aspect too. A 0 or a repeated family is one assertion, nothing stored. The create info is the description.

Further cases:

| Calls | The description, or the create info |
|---|---|
| `SetType(VK_IMAGE_TYPE_3D).SetExtent(64u, 32u, 16u)` | `extent` `{64, 32, 16}`: the depth reaches the create info |
| `SetFormat(VK_FORMAT_D32_SFLOAT).SetAspect(VK_IMAGE_ASPECT_COLOR_BIT)` | aspect COLOR: set after, it wins |
| `SetExtent(1024u, 256u).SetFullMipChain()` | `mipLevels` 11 |
| `AddFlags(CUBE_COMPATIBLE)`, then `AddFlags(MUTABLE_FORMAT)` | both bits |
| `AddQueueFamily(0u).AddQueueFamily(1u)` | `CONCURRENT`, count 2, `pQueueFamilyIndices` pointing into the description's list |
| `AddQueueFamily(1u)` alone | `EXCLUSIVE`, count 0 |
| `SetExtent(8u, 8u)`, then `SetExtent(8u, 8u, 0u)` | one assertion; the depth stays 1 |
| `SetArrayLayers(0u)`; `AddQueueFamily(2u)` twice | one assertion each; [[layers]] stay 1, one family listed |
| `AddExtensionStruct(&formats)` (a `VkImageFormatListCreateInfo`) | `pNext` is `&formats` |

The chaining is Lesson 06's ([Step 14](lesson:6#step-14)): `AppendExtensionStruct(list, s)` adds a structure to a
list, and `LinkExtensionStructs(list)` links it in order and returns the first, or null.

@byhand
Q: A version stores the usage with `=` instead of ORing it in. What is the usage after the trace's second `AddUsage`?
A: `DEPTH_STENCIL_ATTACHMENT` alone: the image could no longer be sampled.
Q: `ImageBuilder().SetFullMipChain()` with no extent set. What is `mipLevels`?
A: 1: the extent is still 0 x 0, and a 0 never halves. `SetFullMipChain` reads the extent set so far, so it comes after `SetExtent`.
Q: A create info that takes the extent's width and height and a depth of 1. What does the 64 x 32 x 16 description give?
A: A depth of 1: the 3D image becomes one slice deep (the test that reads the create info back fails, renders/mutations.out).
Q: The create info points into the description's list of families. What must be true of the description while the create info is used?
A: It must still exist: the header says "Points into @p desc: keep it alive".

**Also required.**

- The assertions: `"extent > 0"`, `"levels > 0"`, `"layers > 0"`, `"unique queue family"` (counted, not read).
- Their messages name the numbers: `"an image extent of W x H x D"`, `"queue family N named twice"`.
- The other fourteen setters, `SetType` to `AddExtensionStruct`, store their field as `Image.hpp` lists them.

**Write** `MakeImageCreateInfo` and the eighteen setters of `ImageBuilder`, in `Image.cpp`.

@details Need a reminder? A default argument is written once
A default argument such as `SetExtent`'s `uint32_t depth = 1u` stays in the header (Lesson 01, Step 4 has the rule).
Written again on the definition it is a compile error. MSVC 19.51 says `error C2572:
'FRG::Resources::ImageBuilder::SetExtent': redefinition of default argument: parameter 1`; its `parameter 1` is
`depth`, the one default argument written again.
@end

@mine

@seen Fourteen: the setter tests and the sharing and zero-size tests.

## Step 17 · The view described {think sim=17} `VkImageViewType ViewTypeFor(const ImageDesc& desc) noexcept;   VkImageViewCreateInfo MakeImageViewCreateInfo(const ImageDesc& desc, VkImage image) noexcept;`

A view (Step 7) is how a shader or an attachment sees an image: its type, format, levels, [[layers]], aspect and swizzle.
`ViewTypeFor` says which type of view a description implies; `MakeImageViewCreateInfo` builds the
`VkImageViewCreateInfo` for the view `Image::Create` makes. A description's `viewType` is `VK_IMAGE_VIEW_TYPE_MAX_ENUM`
by default, meaning "none asked for". A cube view needs exactly 6 [[layers]] and a cube array a multiple of 6, and either
needs the image made with `VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT`.

```
ImageDesc d;                                    // 2D, 1 layer, no flags, no view type asked for
VkImageViewType t = ViewTypeFor(d);             // 2D
d.arrayLayers = 6u;
t = ViewTypeFor(d);                             // 2D_ARRAY: six layers, but not cube-compatible
d.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
t = ViewTypeFor(d);                             // CUBE
d.arrayLayers = 12u;
t = ViewTypeFor(d);                             // CUBE_ARRAY: two cubes
d.arrayLayers = 7u;
t = ViewTypeFor(d);                             // 2D_ARRAY: not a whole number of cubes
d.arrayLayers = 6u;
d.viewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY;
t = ViewTypeFor(d);                             // 2D_ARRAY: asked for, it wins
```

```
VkImage image = reinterpret_cast<VkImage>(uintptr_t{0x42});   // a made-up handle
ImageBuilder builder;
builder.SetExtent(512u, 512u).SetFullMipChain().SetArrayLayers(3u);   // 10 levels, 3 layers
VkImageViewCreateInfo view = MakeImageViewCreateInfo(builder.Desc(), image);
    // image 0x42, viewType 2D_ARRAY, format R8G8B8A8_UNORM, components identity,
    // subresourceRange {COLOR, 0, 10, 0, 3}: every level and every layer, as counts
```

**The contract.** A view type asked for is returned as it is; otherwise the image's type, its [[layers]] and the cube flag
decide, as the tables show. The view sees every level and [[layer]], with the description's aspect, format and swizzle.

Further cases:

| The description | `ViewTypeFor` |
|---|---|
| `type` 3D | 3D |
| `type` 1D | 1D |
| `type` 1D, 3 [[layers]] | 1D_ARRAY |
| 4 [[layers]] | 2D_ARRAY |
| cube-compatible, 18 [[layers]] | CUBE_ARRAY |

And `MakeImageViewCreateInfo` copies a swizzle of B, G, R, ONE as it is, and gives a `D32_SFLOAT` description's view the
depth aspect (from `SetFormat`, Step 16).

@byhand
Q: A version tests the flag and "at least 6" but not "a multiple of 6". What does the trace's line with 7 [[layers]] give?
A: CUBE_ARRAY, where it should be 2D_ARRAY. A cube array of 7 [[layers]] is invalid (VUID-VkImageViewCreateInfo-viewType-02961: a multiple of 6).
Q: A version never looks at the view type asked for. What does the trace's last line give?
A: CUBE: the caller asked for six faces seen side by side, as a 2D array, and got a cube.
Q: Why "at least 6" as well as "a multiple of 6"?
A: 0 is a multiple of 6 too.
Q: Why must a 2D image with several [[layers]] not get a plain 2D view?
A: A 2D view's [[layer]] count must be 1 (VUID-VkImageViewCreateInfo-imageViewType-04973).

**Write** `ViewTypeFor` and `MakeImageViewCreateInfo`, in `Image.cpp`.

@details Need a reminder? Testing one bit, and a multiple
`(mode & 0x4u) != 0u` is true when bit 0x4 is set, whatever the other bits hold. `n % 4u == 0u` is true when `n` is a
multiple of 4.
@end

@nudge
Which question must come first, so that nothing the image implies can override the caller?

@nudge
The cube flag is one bit of the description's flags. How do you ask whether it is set?

@nudge
A `VkImageSubresourceRange` is five numbers. Which are counts, and where do the counts come from here?

@mine

@seen Sixteen: the view-type and view tests.

## Step 18 · An image's memory {quick sim=18} `MemoryShape ImageMemoryShape(const VkMemoryRequirements& requirements, VkDeviceSize bufferImageGranularity, VkImageTiling tiling) noexcept;`

Step 9's rule, as arithmetic: a buffer or a LINEAR image and an OPTIMAL image in one memory block must not share a
page of `bufferImageGranularity` bytes. A `VkMemoryRequirements` is what the driver says an image needs: a size, an
alignment and the memory types it may use. A `MemoryShape` is a size and an alignment, what to ask the allocator for.

```
VkMemoryRequirements small{256u, 64u, 0x1u};    // 256 bytes at a multiple of 64: Step 1's 1 x 1 image
MemoryShape a = ImageMemoryShape(small, 1024u, VK_IMAGE_TILING_OPTIMAL);   // size 1024, alignment 1024: one page
MemoryShape b = ImageMemoryShape(small, 64u, VK_IMAGE_TILING_OPTIMAL);     // 256, 64: already four whole pages
MemoryShape c = ImageMemoryShape(small, 1024u, VK_IMAGE_TILING_LINEAR);    // 256, 64: linear, as asked
```

**The contract.** OPTIMAL with a page above 1 byte: the size rounded up to whole pages, the alignment the larger of the
image's and the page. LINEAR, or a page of 1 byte or less: the requirements as they are.

Further cases:

| Requirements (size, alignment) | Page | Tiling | Shape (size, alignment) |
|---|---|---|---|
| 2304, 64 | 1024 | OPTIMAL | 3072, 1024 |
| 2304, 64 | 64 | OPTIMAL | 2304, 64: already whole pages |
| 4096, 4096 | 1024 | OPTIMAL | 4096, 4096: the image's own larger alignment kept |
| 1000, 16 | 1 | OPTIMAL | 1000, 16: a page of 1 keeps nothing apart |

@byhand
Q: A version aligns to the page alone. What does it give for 4096, 4096 at a page of 1024?
A: An alignment of 1024: the image's own requirement of 4096 is broken. Both are powers of two (the specification makes them so), so the larger is a multiple of the smaller and obeys both.
Q: 2304 bytes at pages of 1024, rounded up in whole numbers: what is the arithmetic?
A: (2304 + 1023) / 1024 is 3, times 1024 is 3072.
Q: A version returns the requirements unchanged only for a page of exactly 1. What happens at a page of 0?
A: The rounding divides by 0, which C++ leaves undefined. No test gives 0, so that check is checked only by reading it (renders/mutations.out).

**Write** `ImageMemoryShape`, in `Image.cpp`.

@mine

@seen Seventeen: the shape test.

## Step 19 · An image, for real {think sim=19} `static Core::Result<Image> Create(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator, const ImageDesc& desc);   ~Image();   Image(Image&& other) noexcept;   Image& operator=(Image&& other) noexcept;   VkImage Handle() const noexcept;   VkImageView View() const noexcept;   VkFormat Format() const noexcept;   VkExtent2D Extent() const noexcept;   VkImageUsageFlags Usage() const noexcept;   VkSampleCountFlagBits Samples() const noexcept;   bool IsBorrowed() const noexcept;   Core::Result<Image> Build(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator) const;`

`Image::Create` is Lesson 15's `Buffer::Create` ([Step 14](lesson:15#step-14)) for an image, with a view. It makes the
image, gives it memory from Lesson 11's allocator in Step 18's shape, binds it, then makes a view of all of it when
the usage allows one. `Image` owns all three. `ImageBuilder::Build` is `Create` with the builder's description, after
one check of its own. `allocator.Stats()` ([Lesson 11, Step 13](lesson:11#step-13)) counts the live allocations.

```
Image texture = ImageBuilder().SetExtent(8u, 8u).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                    .SetDebugName("texture").Build(device, allocator).Value();
    // Handle() and View() not null; Format() R8G8B8A8_UNORM; Extent() 8 x 8      live allocations 1
    // with the log at Debug: Image 'texture': 8 x 8, VK_FORMAT_R8G8B8A8_UNORM, 1 mip level
Image copies = ImageBuilder().SetExtent(8u, 8u).AddUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                   .Build(device, allocator).Value();
    // View() null: an image made only for copies can have no view              live allocations 2
{
    Image moved = std::move(texture);   // moved owns the image, its view and its memory; texture owns nothing
}                                       // moved's memory goes back                  live allocations 1
```

Assignment, and the accessors that a capture (Lesson 37) needs, the usage and the sample count:

```
Image target = ImageBuilder().SetExtent(4u, 4u).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT).Build(device, allocator).Value();
Image source = ImageBuilder().SetExtent(8u, 8u).SetSamples(VK_SAMPLE_COUNT_4_BIT)
                   .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT).Build(device, allocator).Value();
    // live allocations 2
target = std::move(source);         // the 4 x 4 image is given back now            live allocations 1
    // target: Extent() 8 x 8, Samples() 4, Usage() COLOR_ATTACHMENT. source: nothing
```

**The contract.** `Create` makes the image, binds memory in `ImageMemoryShape`'s shape and, if the usage allows, a view:
`Image` owns all three and gives all three back. A move empties the source; assignment first gives back the target's.

Six core usages allow a view: sampled, storage, colour attachment, depth-stencil attachment, transient attachment and
input attachment (`VUID-VkImageViewCreateInfo-image-04441`). Further cases:

| Built | Result |
|---|---|
| 8 x 8 with `STORAGE` usage alone; `INPUT_ATTACHMENT` alone; `COLOR_ATTACHMENT` alone | a view each |
| 8 x 8 of the device's depth format, `DEPTH_STENCIL_ATTACHMENT` alone | a view; `IsBorrowed()` false |
| 12 cube-compatible [[layers]], `SAMPLED`, on a device without `imageCubeArray` | `FeatureUnsupported` naming `SetImageCubeArray`, logged once; nothing made (its test passes at Step 21) |
| the same with copy usage only | made, with no view: nothing to refuse |
| two images in a `std::vector`, the vector gone | both given back |

@byhand
Q: A move constructor that takes everything but leaves the source its allocator. An image moved into an inner scope, which ends, then the outer one ends. What does `allocator.Stats()` say?
A: 0 live allocations while another image is still alive, and a count of bytes in use that has gone below 0 and wrapped round to a number near 2^64: the range was given back twice.
Q: A move assignment that does not give back what the target held. After `target = std::move(source)`, how many live allocations?
A: 2: the 4 x 4 image's memory leaks.
Q: An image with `TRANSIENT_ATTACHMENT` usage left out of the six. Which test notices?
A: None: Vulkan asks for a colour, depth or input attachment beside it (VUID-VkImageCreateInfo-usage-00966), and those already allow a view. Checked only by reading it.
Q: Allocating the requirements as they are instead of the shape. Which test notices on the course's GPU?
A: None: every image there already asks for whole pages of 64 (Step 9). Checked only by reading it, as is binding at the allocation's offset rather than at 0.

**Also required.**

- `FRG_LOG_CATEGORY_FILE(Image)` (Lesson 05, Step 5), and two deleters, the image's skipping a borrowed image.
- A failed `vkCreateImage`, `vkBindImageMemory` or `vkCreateImageView`: logged once, returned as `VulkanCallFailed`.
- A failed `Allocate` has logged itself: add a frame with `Context` ([Lesson 10, Step 15](lesson:10#step-15)), log nothing.
- `renders/logonce.out` makes the allocation and the bind fail on purpose: one Error record each.
- The page is `Properties().limits.bufferImageGranularity` (Lesson 10, Step 28); bind at the allocation's offset.
- Names (`SetObjectName`, Lesson 15, Step 11), the Debug line and the destructor's order: seen by no test.

**Write** the deleters, `Image::Create`, the destructor, the two moves, the seven accessors and `ImageBuilder::Build`,
in `Image.cpp`.

@details Need a reminder? A Result, and Value()
`Result<T>` ([Lesson 10](lesson:10)) holds a value or an error: `if (!r)` asks whether it failed, `r.GetError()` is the
error, `r->` reaches the value, and `std::move(r).Value()` moves the value out. A function returning `Result<T>` may
`return` an `Error` or a `T`.
@end



@nudge
After `vkCreateImage`, what should own the handle, so that no `return` below needs cleanup of its own?

@nudge
When should the allocator and the allocation be stored in the `Image`: before the bind, or after it succeeds?

@nudge
A move takes nine members. Which two of the source's must be cleared so that its destructor gives nothing back?

@mine

One more test starts passing here, with nothing of yours to write: `MakeDepthTarget`, given in
`Resources/DepthTarget.hpp`, makes the depth image every app that tests depth needs, with your `ImageBuilder`,
`AspectFromFormat` and `TransitionImage`. It calls `SetAspect(VK_IMAGE_ASPECT_DEPTH_BIT)` after `SetFormat`, so that a
format with depth and stencil gets a view of depth alone. A view a shader samples must have one aspect
(`VUID-VkDescriptorImageInfo-imageView-01976`). With that call taken out, its test fails
(`renders/mutations.out`, "19 given: DepthTarget without SetAspect(DEPTH)").

@seen Twenty-two: images with their views written and read back, a copy-only one with none, a storage image and a
depth [[buffer]] with theirs, a full mip chain, two [[layers]] drawn into with `gl_Layer`, moves that return the memory once,
and the given depth target.

## Step 20 · A borrowed image {quick sim=20} `static Core::Result<Image> Wrap(const Devices::Device& device, VkImage existing, const ImageDesc& desc);`

Someone else may own a `VkImage`: the swapchain owns the images a window shows (Lesson 36), and hands the same ones out
again and again. `Image::Wrap` lets the framework use such an image as its own, and never destroys it. `owner` stands
for the other owner. `ClearToBlue(image, layout)` clears level 0 of an image to blue and leaves it in `layout`, with
one `ImmediateSubmit`.

```
Image owner = ImageBuilder().SetExtent(8u, 8u).AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                  .Build(device, allocator).Value();                          // live allocations 1
ImageDesc desc;
desc.extent = {8u, 8u};
desc.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;   // as a swapchain image's
{
    Image wrapped = Image::Wrap(device, owner.Handle(), desc).Value();
        // IsBorrowed() true; Handle() is owner's image; a view of its own       live allocations still 1
}                                    // the wrapper goes; owner's image is not destroyed
Result<void> cleared = ClearToBlue(owner.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);   // success, no report
```

**The contract.** `Wrap` holds the image with a borrowed deleter, sets `IsBorrowed()`, takes format, extent, usage and
samples from `desc`, allocates nothing, and makes a view as `Create` does. It never destroys the image.

@byhand
Q: A version whose deleter is marked borrowed but whose `borrowed_` member is left false. What does `wrapped.IsBorrowed()` give?
A: `false`, though the image is not destroyed (the trace's clear after it runs with no report): `IsBorrowed` cannot ask the deleter (its copy is private to `UniqueHandle`), so the `Image` keeps the flag too.
Q: Why must the image never be destroyed here?
A: A swapchain's images belong to it: destroying one is invalid (VUID-vkDestroyImage-image-04882), and the swapchain then hands out a dead image.

**Also required.**

- A failed `vkCreateImageView`: logged once, returned as `VulkanCallFailed`.
- `Extent()`: read by no test.

**Write** `Image::Wrap`, in `Image.cpp`.

@mine

@seen Twenty-three: the wrapped image.

## Step 21 · Two more rows, and two setters {quick sim=21} `DeviceBuilder& SetSamplerAnisotropy(bool enabled);   DeviceBuilder& SetImageCubeArray(bool enabled);`

Two Vulkan 1.0 features: `samplerAnisotropy` (Step 10) and `imageCubeArray` (Step 7). As for Lesson 25's
`SetDepthBiasClamp` (Lesson 25, Step 11), the setter records the request in the builder's description. A row in
Lesson 23's table of Vulkan 1.0 features (Lesson 23, Step 10) makes it real. Each row says where the feature lives in
`DeviceFeatures` and in `VkPhysicalDeviceFeatures`, and its name. The table's functions check it against the GPU,
enable it and report it in `EnabledFeatures()`.

```
DeviceBuilder builder;                     // samplerAnisotropy false, imageCubeArray false
builder.SetPresentRequired(false);         // no window here: no queue family needs to present (Lesson 10, Step 28)
builder.SetSamplerAnisotropy(true);        // samplerAnisotropy true
builder.SetImageCubeArray(true);           // imageCubeArray true
Device cubes = builder.Build(instance).Value();
    // EnabledFeatures(): samplerAnisotropy true, imageCubeArray true
```

**The contract.** Each setter stores its flag in the description's features and returns the builder; both are off by
default. Each feature has a row after `depthBiasClamp`'s: the two members of the same name, and the name as text.

@byhand
Q: A version with the setter but without the `imageCubeArray` row. The cube image of 12 [[layers]] of Step 19 built on a device made with `SetImageCubeArray(true)`: what happens?
A: The setter's flag never reaches Vulkan: the device is made without the feature, `EnabledFeatures().imageCubeArray` is false, and Step 19's check refuses the image with `FeatureUnsupported`, naming `SetImageCubeArray`, though the program asked for it.
Q: Why are both off unless asked for?
A: Asking for a feature the GPU lacks fails device creation, and the specification warns that "some features ... may incur a runtime performance cost".

**Write** the two setters and the two rows, in your `Device.cpp`.

@mine

@seen Twenty-five: the setter test, and the cube-array test, which needed Step 19's check and this step's row.

## Step 22 · The sampler described {quick sim=22} `VkSamplerCreateInfo MakeSamplerCreateInfo(const SamplerDesc& desc) noexcept;   std::vector<std::string> ValidateSampler(const SamplerDesc& desc);`

The new file `Sampler.cpp`. A `SamplerDesc` describes a sampler in the framework's own enums (`Filter`, `MipmapMode`,
`AddressMode`); `SamplerBuilder` fills it; `MakeSamplerCreateInfo` turns it into Vulkan's `VkSamplerCreateInfo`.
`ValidateSampler` checks Step 10's six rules for texel coordinates.

```
SamplerBuilder builder;                         // Linear filters and mipmapping, Repeat, anisotropy 1,
                                                // LODs 0 to VK_LOD_CLAMP_NONE
builder.SetFilter(Filter::Nearest);             // magFilter and minFilter Nearest
builder.SetAnisotropy(8.0f);                    // maxAnisotropy 8
VkSamplerCreateInfo info = MakeSamplerCreateInfo(builder.Desc());
    // magFilter, minFilter VK_FILTER_NEAREST; mipmapMode LINEAR; REPEAT three times;
    // anisotropyEnable VK_TRUE, maxAnisotropy 8
builder.SetAnisotropy(1.0f);
info = MakeSamplerCreateInfo(builder.Desc());   // anisotropyEnable VK_FALSE: 1 is off
builder.SetUnnormalizedCoordinates(true);
std::vector<std::string> problems = ValidateSampler(builder.Desc());
    // 3 messages: 01073 (mipmapping is Linear), 01074 (maxLod is not 0), 01075 (U and V repeat)
```

**The contract.** The create info is the description in Vulkan's enums, with `anisotropyEnable` true exactly when
`maxAnisotropy` is above 1. `ValidateSampler` gives nothing for normalised coordinates, else one message per rule broken.

A description that breaks none of the six rules has Nearest filters and mipmapping, LODs 0 to 0, U clamped to the
edge, V to the border and W left at Repeat. Each rule broken alone gives exactly one message:

| Broken | Message's VUID |
|---|---|
| the two filters differ | 01072 |
| mipmapping is not Nearest | 01073 |
| `minLod` or `maxLod` is not 0 | 01074 |
| U or V neither ClampToEdge nor ClampToBorder | 01075 |
| `maxAnisotropy` above 1 | 01076 |
| comparison on | 01077 |

All six at once give six. The first reads `unnormalised coordinates need the same min and mag filter
(VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01072)`. Two setters refuse a bug with an assertion, keeping what
was there: `SetAnisotropy(0.5f)` (below 1 is no anisotropy) and `SetLodRange(3.0f, 1.0f)` (VUID-VkSamplerCreateInfo-maxLod-01973).

@byhand
Q: A version that reports only the first rule broken. What does the trace's last line give?
A: 1 message, 01073: the caller fixes it, builds again, and meets the next.
Q: A version that asks W to clamp too. What does the description that breaks none give?
A: One message, 01075. The rule names `addressModeU` and `addressModeV` only.
Q: After `SetAnisotropy(0.5f)` and `SetLodRange(3.0f, 1.0f)` on a new builder, what is in the description?
A: The defaults: anisotropy 1, LODs 0 and `VK_LOD_CLAMP_NONE`. Two assertions.
Q: `SetLodRange(0.0f, 0.0f)`: allowed?
A: Yes: equal ends are allowed, and the six rules need exactly that.

**Also required.**

- `SetFilter` sets both filters; `SetAddressMode` all three modes (the only one a test reads is Repeat, the default).
- The flags reach the create info: read by no test.

**Write** `MakeSamplerCreateInfo`, `ValidateSampler` and the fifteen setters of `SamplerBuilder`, in the new
`Sampler.cpp`.

@details Need a reminder? push_back
`names.push_back(text)` adds `text` at the end of the vector `names`.
@end

@mine

@seen Twenty-nine: the setter and create-info test, the rules, the impossible settings, and the remaining setters.

## Step 23 · What a sampler needs of the device {quick sim=23} `std::vector<std::string> MissingSamplerSupport(const SamplerDesc& desc, const Devices::DeviceFeatures& enabled, const VkPhysicalDeviceLimits& limits);`

As `MissingDeviceFeatures` did for pipelines (Lesson 23, Step 11): a function over plain values, so a test can give it
any features and limits, and `Build` (Step 24) is one call to it. Only anisotropy asks anything of the device: the
feature, and a value no greater than the limit.

```
VkPhysicalDeviceLimits limits{};
limits.maxSamplerAnisotropy = 16.0f;            // the course's GPU's limit (Step 10)
DeviceFeatures none;                            // samplerAnisotropy false
DeviceFeatures with;
with.samplerAnisotropy = true;
SamplerDesc eight = SamplerBuilder().SetAnisotropy(8.0f).Desc();
std::vector<std::string> a = MissingSamplerSupport(eight, none, limits);
    // 1: "an anisotropy of 8 needs the samplerAnisotropy feature: DeviceBuilder::SetSamplerAnisotropy(true)
    //     (VUID-VkSamplerCreateInfo-anisotropyEnable-01070)"
std::vector<std::string> b = MissingSamplerSupport(eight, with, limits);   // none
```

**The contract.** Nothing for an anisotropy of 1 or less. Otherwise one message without the feature and one above
`maxSamplerAnisotropy`, each with its VUID; both when both apply.

Further cases:

| Anisotropy | Feature | Messages |
|---|---|---|
| 1 (the default) | no | none |
| 16 | yes | none: "between 1.0 and maxSamplerAnisotropy, inclusive" |
| 17 | yes | 1: `an anisotropy of 17 is above the device's maxSamplerAnisotropy, 16 (VUID-VkSamplerCreateInfo-anisotropyEnable-01071)` |
| 17 | no | 2 |

@byhand
Q: A version compares the value with the limit using `>=`. What does 16 with the feature give?
A: One message, 01071: the limit itself refused.
Q: An anisotropy of 2.5 without the feature. How does the message write the number?
A: "an anisotropy of 2.5 needs ...": printed with `"%g"`, which drops trailing zeros, as Step 10's measured messages read "16", not "16.000000".

**Write** `MissingSamplerSupport`, in `Sampler.cpp`.

@details Need a reminder? A number as text, without trailing zeros
`char text[32]; std::snprintf(text, sizeof text, "%g", 2.50);` writes "2.5" into `text`. `"%g"` takes a `double`,
and drops the trailing zeros that `"%f"` would print ("2.500000").
@end

@mine

@seen Thirty: the support test.

## Step 24 · A sampler, for real {quick sim=24} `static Core::Result<Sampler> Create(const Devices::Device& device, const SamplerDesc& desc);   VkSampler Handle() const noexcept;   Core::Result<Sampler> Build(const Devices::Device& device) const;`

`Sampler::Create` makes the sampler. `SamplerBuilder::Build` first asks Steps 22 and 23, with what the device was
made with (`EnabledFeatures()` and `Properties().limits`). Here the device was made without `SetSamplerAnisotropy(true)`:

```
Sampler plain = SamplerBuilder().SetDebugName("plain").Build(device).Value();
    // Handle() not null. The log, at Debug: Sampler 'plain': linear, anisotropy 1
Result<Sampler> sharp = SamplerBuilder().SetAnisotropy(8.0f).Build(device);
    // FeatureUnsupported: this device was made without SetSamplerAnisotropy(true)
Result<Sampler> texel = SamplerBuilder().SetUnnormalizedCoordinates(true).Build(device);
    // InvalidArgument: "the sampler is not valid:", then 01073, 01074 and 01075, each on a line of its own
```

**The contract.** `Create` makes the sampler from Step 22's create info, owns it, names it and logs one Debug line.
`Build` refuses a broken rule (`InvalidArgument`), then a missing need (`FeatureUnsupported`), one error listing all.

On a device made with `SetSamplerAnisotropy(true)`, the limit of the course's GPU is 16, and an anisotropy of 8 is
built with no report.

@byhand
Q: A version that asks the device first. What does a sampler with unnormalised coordinates and an anisotropy of 8 give on this device?
A: `FeatureUnsupported`, where it should be `InvalidArgument`. No test builds such a sampler, so the order is checked only by reading it (renders/mutations.out).

**Also required.**

- `FRG_LOG_CATEGORY_FILE(Sampler)` and the sampler's deleter; destructor and moves are the header's defaults.
- A failed `vkCreateSampler`: logged once, returned as `VulkanCallFailed`.
- The Debug line says "nearest" for a Nearest minification filter.
- The headings `"the sampler is not valid:"` and `"the device cannot make the sampler:"`, each reason after `"\n  "`.

**Write** the deleter, `Sampler::Create`, `Handle` and `SamplerBuilder::Build`, in `Sampler.cpp`.

@mine

@seen Thirty-one of the 34: samplers made, the anisotropic one on a device with the feature, and both refusals on a
device without it.

## Step 25 · One memory barrier, and one on a buffer's bytes {quick sim=25} `void RecordMemoryBarrier(VkCommandBuffer commandBuffer, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess);   VkBufferMemoryBarrier2 MakeBufferBarrier(VkBuffer buffer, VkDeviceSize offset, VkDeviceSize size, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess) noexcept;   void RecordBufferBarrier(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize size, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess);`

Not every barrier [[moves]] an image. Work that writes a buffer and work that reads it need only the order between them:
Step 15's memory barrier. All four masks are the caller's: there is no layout to work them out from.

@figure membarrier

`vkCmdFillBuffer` is one of the specification's clear commands, so it writes at the CLEAR stage, with TRANSFER_WRITE;
a buffer copy reads at the COPY stage, with TRANSFER_READ. (Synchronization2 splits TRANSFER into COPY, BLIT, RESOLVE,
CLEAR and the acceleration-structure copy, so a barrier can name the one it means.) `a` and `b` are 64-byte buffers;
`all` copies all 64 bytes:

```
Buffer a = MakeBuffer(64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
Buffer b = MakeBuffer(64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    vkCmdFillBuffer(cb, a.Handle(), 0u, 64u, 0xCAFEF00Du);                   // a write, at the CLEAR stage
    RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);   // the copy waits for the fill
    vkCmdCopyBuffer(cb, a.Handle(), b.Handle(), 1u, &all);                   // a read of a, at the COPY stage
    RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
});
// ran: success. b: 16 words, each 0xCAFEF00D. Synchronization validation: no report
```

Often the order is needed on some bytes of one buffer only: a compute pass writes an indirect-draw buffer, and the draw
reads it. A `VkBufferMemoryBarrier2` names the buffer, an offset and a size (`VK_WHOLE_SIZE` means to its end), with
the same four masks:

```
VkBuffer fake = reinterpret_cast<VkBuffer>(uintptr_t{0x42});   // a made-up handle
VkBufferMemoryBarrier2 f = MakeBufferBarrier(fake, 16u, 32u,
                                             VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                             VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT, VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT);
    // buffer 0x42, bytes 16 to 48 (offset 16, size 32), the four masks as given,
    // both queue families VK_QUEUE_FAMILY_IGNORED
```

**The contract.** `RecordMemoryBarrier` records one `VkMemoryBarrier2` with the four masks given. `MakeBufferBarrier`
fills a `VkBufferMemoryBarrier2` with the buffer, range and masks given; `RecordBufferBarrier` records that one.

@byhand
Q: A `RecordMemoryBarrier` that records nothing. What does synchronization validation say in the first trace?
A: `SYNC-HAZARD-READ-AFTER-WRITE`: the copy reads what nothing ordered after the fill.
Q: A version that leaves the source access out (NONE). What then?
A: The same hazard: the stage is waited for, but the fill's write is never made available to the copy.
Q: The fill writes bytes 16 to 48; `RecordBufferBarrier` on bytes 48 to 64, then a copy of bytes 16 to 48. What does synchronization validation say?
A: `SYNC-HAZARD-READ-AFTER-WRITE`: the barrier misses the bytes the copy reads. On bytes 16 to 48 it says nothing, and the 8 words arrive.

**Also required.** No dependency flags: one set by mistake passes every test (renders/mutations.out).

**Write** the three functions, in your `Sync.cpp`, inside `namespace FRG::Sync`, after Lesson 15's fences.

@details Deeper: why not "MemoryBarrier"
{os||This is about Windows, and why the engine's name is the same on Linux.} Windows' `<windows.h>` defines a macro named `MemoryBarrier`. Built with MSVC 19.51 at `/W4`, a function declared as
`FRG::Sync::MemoryBarrier` in a file that includes `<windows.h>` compiles without a word and comes out named
`FRG::Sync::__faststorefence`. A file that does not include it names `FRG::Sync::MemoryBarrier`, and linking the two
fails with `error LNK2019: unresolved external symbol "void __cdecl FRG::Sync::MemoryBarrier(int)"`
(`renders/memorybarrier.out`).
@end

@mine

@seen Thirty-three: the fill and the copy, ordered, every word back as the fill wrote it; and the same on 32 bytes of one
buffer.

## Step 26 · Reading an image back {think sim=26} `Core::Result<std::vector<std::byte>> ReadBack(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator, Commands::CommandPool& pool, VkImage image, VkImageLayout layout, VkExtent2D extent, uint32_t bytesPerTexel = 4u);`

Lesson 16, Step 4's whole chain, for an image, in one call. The image is [[moved]] to where a copy can read it, copied
into a buffer the CPU can see, and [[moved]] back. Then the host-read barrier, the wait, the invalidate, the bytes.
It reads level 0, [[layer]] 0, through the colour aspect, rows of `extent.width` texels of `bytesPerTexel`
bytes, tightly packed, top row first. The image is in `layout` when `ReadBack` is called, and in `layout` again when
it returns.

```
Image image = ImageBuilder().SetExtent(4u, 4u)
                  .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                  .Build(device, allocator).Value();
Result<void> blue = ClearToBlue(image.Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);   // blue, ready to sample
Result<std::vector<std::byte>> first = ReadBack(device, allocator, pool, image.Handle(),
                                                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, {4u, 4u});
    // 64 bytes: each texel 0, 0, 255, 255. The image is in SHADER_READ_ONLY_OPTIMAL again
Result<std::vector<std::byte>> second = ReadBack(device, allocator, pool, image.Handle(),
                                                 VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, {4u, 4u});
    // the same 64 bytes, and no report: the first read left the image where it found it
```

**The contract.** The bytes are level 0, layer 0, colour, rows packed, copied through a `HostCached` buffer; the image
ends in the layout it began in. A failure of the buffer, the submit or the invalidate comes back as it was.

The pieces, each from an earlier step:

- `BufferBuilder` (Lesson 15, Step 10) makes the buffer.
- `vkCmdCopyImageToBuffer` reads an image in `TRANSFER_SRC_OPTIMAL` or `GENERAL`
  (VUID-vkCmdCopyImageToBuffer-srcImageLayout-01397) into a buffer made with `TRANSFER_DST` usage (dstBuffer-00191).
- A `VkBufferImageCopy` with a row length and image height of 0 means rows packed.
- `ImmediateSubmit` ([Lesson 15, Step 16](lesson:15#step-16)) records through the function you give it, submits and
  waits.
- The buffer's `Invalidate()` ([Lesson 16, Step 13](lesson:16#step-13)) makes the GPU's writes visible in memory that
  is not coherent, and `MappedData()` is where its bytes are.

@byhand
Q: A version that never [[moves]] the image back. What does the second read in the trace give?
A: Its first barrier names `SHADER_READ_ONLY_OPTIMAL`, but the image is in `TRANSFER_SRC_OPTIMAL`: the layer reports the layout at the submit ({os|layer 1.4.357 files it under `VUID-vkCmdDraw-None-09600`, as in Step 5|layer 1.4.370 files it under the copy's own rule, `VUID-vkCmdCopyImageToBuffer-srcImageLayout-00189`, as it does the clear in Step 5}), and `ReadBack` returns `ValidationFailed`.
Q: Why is the size worked out as a `VkDeviceSize` before the first multiplication?
A: A 65536 x 65536 image of 4-byte texels is 2^34 bytes, which does not fit in 32 bits: multiplied as `uint32_t`, it wraps round to 0.
Q: A version that [[moves]] the image even when it is in `TRANSFER_SRC_OPTIMAL` already. What goes wrong?
A: Nothing a test sees: a [[move]] from a layout to itself is valid (Step 13). That no [[move]] is recorded is checked only by reading it, as are the host-read barrier and the invalidate (Step 6; this machine's memory is coherent).

**Also required.** `Image.cpp` now includes `Resources/Buffer.hpp` and `Commands/Command.hpp`, with `using namespace FRG::Commands;`.

**Write** `ReadBack`, at the end of `Image.cpp`.



@nudge
When must no move be recorded at all?

@nudge
From which stage, and with which access, does the host-read barrier wait for the copy?

@nudge
Which call must come after the wait and before the bytes are copied out?

@mine

@seen All 34 pass.

# Run the tests

## Step 27 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 26
TestEngine.bat 26 upto
```

@tests
A mip chain covers the larger dimension | the longer side
Non-power-of-two sizes round down | integer halving
The aspect mask follows from the format | the `switch`
The source half of a barrier is what the old layout was last used for | the table, row by row
The destination half of a barrier is what the new layout is used for next | the table, row by row
A new layout of UNDEFINED or PREINITIALIZED is refused | valid false
A transition to the same layout is still valid | no special case
MakeImageBarrier covers the whole image, with the table's masks | the fields
TransitionImage changes an image's layout as the GPU sees it, with no hazard under synchronization validation | the barriers on the GPU
A barrier on part of an image [[moves]] only the levels and [[layers]] it names | the range, as given
MakeHostReadBarrier makes the GPU's writes available to the CPU | HOST, HOST_READ
A copy read back after RecordHostReadBarrier holds what the GPU wrote | the barrier, recorded
Every image setter lands in the create-info; the format chooses the aspect | the setters
Images share across queue families as buffers do; zero sizes are bugs | sharing, assertions
The view's type follows from the image unless you name one | `ViewTypeFor`
The view covers every mip level and array layer, with the aspect and components | the view's range
An optimal image gets whole bufferImageGranularity pages; a linear one its own requirements | whole pages
An image is made with its memory and its view, and the GPU writes it | `Create`, a view where allowed
A full mip chain is made, and every level can be written | every level
An image with two array layers is drawn into layer by layer: gl_Layer picks the layer | [[layers]] and the 2D array view
A wrapped image is used, and never destroyed | borrowed
A moved image keeps its memory, and returns it exactly once | the moves
The device builder records samplerAnisotropy and imageCubeArray | the setters
A cube-array view is refused without imageCubeArray, and made with it | `Build`'s check and the row
Every sampler setter lands in the create-info; anisotropy follows its value | the setters, `anisotropyEnable`
Unnormalised coordinates are checked against each of Vulkan's rules | one message per rule
A sampler's impossible settings are bugs | assertions
MissingSamplerSupport names what anisotropy needs of the device | the feature and the limit
Samplers are made as described; Build refuses what the device cannot do | `Build`
The remaining image and sampler setters land in the description | the rest
RecordMemoryBarrier orders a copy after the fill it reads | the four masks, on the GPU
RecordBufferBarrier orders a copy after the fill of the bytes it names | the buffer barrier's fields, then on the GPU
ReadBack returns an image's texels, and leaves the image in its layout | read twice
MakeDepthTarget makes a depth image with a depth-only view, already in its depth layout | nothing of yours to write: it runs on your `ImageBuilder`, `AspectFromFormat` and `TransitionImage`

**Done when** all 34 pass, and `TestEngine.bat 26 upto` passes too. Fourteen need a GPU; on a machine without one they
are skipped, and say so. Where the validation layer is not installed, two GPU tests of barriers skip, with their
reason; the others still run, but without synchronization validation they cannot see a barrier that is missing.

@details Deeper: how the tests themselves were tested
Of 94 small changes, 93 to the reference framework's code for this lesson and one to the given `DepthTarget.hpp`
(`renders/mutations.py`), these 34 tests catch 81 (`renders/mutations.out`). Among the caught: a range form that
[[moves]] the whole image, the two depth read-only rows left out, and a buffer barrier on the wrong bytes. Twelve of the
13 that pass are the twelve things the steps say no test sees. The thirteenth deletes a line only the reference has,
so it says nothing about your code.
@end

@box At work
"It works on my machine" is the sound of a missing barrier. When correctness depends on ordering the hardware may or
may not keep, run with the tool that checks the ordering itself (synchronization validation), not only the one that
checks the result. And keep the rules in one table that every barrier goes through: a mistake in it is then fixed
once, and tested once.
@end

# Going deeper

@details An ownership transfer between queue families
An image used by two queue families (a transfer queue that uploads, a graphics queue that samples) with EXCLUSIVE
sharing must be handed over. It takes a release barrier on the first queue and an acquire barrier on the second, with
the same two family indices and the same layouts. A semaphore between the two submissions orders them. The release
half has no destination masks and the acquire half no source masks. `BuildOwnershipTransfer` in `Image.hpp` builds
both halves from the barrier table. It is optional, tested by `TestEngine.bat bonus`. Lesson 59 is the lesson about
several queues.
@end

@details Why the framework does not remember an image's layout
It could: callers would then never name the old layout. But a layout belongs to a point in a command stream, not to an
image. Two command buffers recorded at the same time, both using one image, would each read the remembered layout when
recorded, and whichever runs second would name a layout the image is no longer in. Only something that knows the order
of execution can track layouts: a render graph, which sees every pass in submission order (Lessons 65 and 66).
@end

# Where this shows up next

- Lesson 27 is texture coordinates, and what each address mode does past the edge.
- Lesson 28 is what a sampler's filters, mip levels and anisotropy do to a picture.
- Lesson 29 is mip levels: how a shader's derivatives pick one, and why the chain exists.
- Lessons 30 and 31 are descriptors: a sampler and an image's view handed to a shader, and sampled.
- Lesson 36 is the swapchain, its borrowed images, and the barrier after acquiring one.
- Lesson 45 is images with several samples a pixel, and resolving them.
- Lesson 56's two apps order one command's writes before the next one's reads with `RecordMemoryBarrier`, and the
  second checks its result with `ReadBack`.
- Lesson 68 is barriers in full: every stage, every access.
- Lesson 118 builds acceleration structures between two `RecordMemoryBarrier` calls.
