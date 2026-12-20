lesson: 48
title: Image types in use
emoji: 🧊
kind: Engine
time: about two hours: ten minutes of warm-up, thirty for Steps 1 to 8 (five shapes of image and their views, measured on the course's GPU), then six build steps. Step 8 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 47, about ten minutes. A colleague's program saves its pipeline cache, and every start is still
a first start: before you open a hint, write down the five fields of a cache's header, in order.

@fixit 47a

# Before you start

@outcome
An image can be a row (1D), a stack of [[layers]] (a 2D array), a volume (3D), a cube or a cube array. One image can
be seen through several views: one [[layer]], one cube, one slice. This lesson measures each on the course's GPU. Your
FRG gains `ImageView.hpp`'s nine functions and the view's deleter. The functions give the size of a mip level, the
rules a view must keep, the create info and the copy of a level, your own view, and a recorded upload and mip chain. 9
of the 19 tests need a GPU.

**Time:** about two hours. Ten minutes of warm-up, thirty for Steps 1 to 8 (five shapes of image and their views,
measured on the course's GPU), then six build steps. Step 8 is a good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Five shapes of image {background}

**What it is for.** A 1D image is a lookup table: a colour ramp, a falloff curve. A 2D array holds pictures of one size
that are used apart: a shadow map for each cascade, a texture for each material. A
{{3D image|image-3d|3D image,3D images,volume texture|An image of type VK_IMAGE_TYPE_3D: width, height and a depth of slices, all one texture, so filtering mixes neighbouring slices and its mip levels halve the depth too. Fog, a colour grading table, a voxel grid.}}
is one volume: fog, a colour grading table, a voxel grid. A cube array is several cubes: an environment map or a
shadow cube for each of several lights.

**Where it sits.** The images so far were 2D. An array [[layer]] is one of several pictures of one size in one image
(Lesson 18, Step 5). Lesson 26, Step 8 drew into one, and a cube map is six of them, looked up by a direction (Lesson
40). `VkImageCreateInfo::imageType` has two more types: `VK_IMAGE_TYPE_1D`, a row of texels with no height, and
`VK_IMAGE_TYPE_3D`, a volume with a depth. With [[layers]] and cubes, five shapes:

@figure kinds

**One device, by numbers.** Every run on this page is on the course's GPU, lavapipe from Mesa, on Windows 11, with the
Vulkan SDK 1.4.357 and its validation layer. How large each shape may be is the device's to say:

@terminal renders/make.out 1-2

## Step 2 · Slices are not layers {background}

**What it is for.** A 3D image and a 2D array can hold the same texels: 64 by 64, sixteen deep. They differ in what a
mip level is, and so in how much memory the chain takes.

**Where it sits.** A mip level (Lesson 26, Step 1) is the picture halved, rounded down, never below 1. A level halves
every dimension the image has. A 3D image has a depth; an array's [[layers]] are not a dimension.

**One chain, by numbers.** The sizes follow the specification's "Image Mip Level Sizing", worked out by the reference
`MipExtent` (Step 9 writes yours), and so do the texel counts. The memory is the device's answer, from
`vkGetImageMemoryRequirements`:

@terminal renders/make.out 3-15

The volume's levels get thinner as well as smaller; the array keeps its 16 [[layers]] at every level. So the volume's
whole chain is 1.143 times its first level, and the array's 1.333 times, as for any 2D chain. The device asks for a
little more than the texels in both; the reason is the driver's own.

## Step 3 · Sampled: a layer is chosen, slices are blended {background}

**What it is for.** A shader reads an array at a [[layer]] number and a volume at a depth. Between two [[layers]] and
between two slices they do different things.

**Where it sits.** Each image was filled by a copy and read by a small compute shader, with nearest or linear filtering
(Lesson 28, Step 1). Nearest takes the texel the coordinate lies in; linear blends the nearest centres. A compute
shader runs outside any drawing: the program starts it with a *dispatch*, a command that runs it a given number of
times (here once), and it writes what it computes into a buffer. Each one here reads the image at fixed coordinates
and writes every value it gets. Compute shaders and their pipelines are Lesson 55's; the tests' own helper makes them
with plain Vulkan. Each [[layer]] and each slice holds one number:

@terminal renders/make.out 41-50

**One coordinate, by numbers.** The first line is the 1D row, each texel read at its centre. The array gives a
[[layer]], never a mix, even with linear filtering. The specification (version 1.4.357, the SDK's; every quotation on
this page is from it) computes the [[layer]] as "l = clamp(RNE(a), 0, layerCount - 1) + baseArrayLayer", where RNE is
rounding to the nearest. At 1.5 and at 2.5 the course's GPU gave [[layer]] 2 both times: a half goes to the even
[[layer]], as the specification prefers. It also allows rounding a half up, which would give [[layer]] 3 for 2.5. The
volume's four slices have their centres at depths 0.125, 0.375, 0.625 and 0.875, so depth 0.5 is half way from slice
1 to slice 2, and 0.4375 a quarter of the way. A 3D image is filtered in depth as a 2D one is across. None of these
reads broke a rule: the validation layer reported nothing.

@figure between

## Step 4 · Cubes, and cubes in an array {background}

**What it is for.** One environment map is a cube; a scene lit by several probes or lights needs one cube for each.

**Where it sits.** A cube is six [[layers]] of an image made with `VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT`: [[layer]] 0 is
the face +X, then -X, +Y, -Y, +Z, -Z. A cube array is a multiple of six [[layers]], and its shader reads a direction
and a cube number. A cube array view needs the device's `imageCubeArray` feature (Lesson 26, Step 21).

**Twelve [[layers]], by numbers.** [[Layers]] holding 10, 30 and so on to 230, looked at straight on along each axis, in
each cube:

@terminal renders/make.out 56-59

[[Layer]] 6c + f is face f of cube c: face 2 (+Y) of cube 1 is [[layer]] 8, which holds 170.

## Step 5 · One image, several views {background}

**What it is for.** Lesson 26's `Image` makes one view of the whole image. A shader or an attachment uses an image
only through a view (Lesson 26, Step 7: its type, format, levels, [[layers]], aspect and swizzle). A renderer often
needs other views of the same image: one face of a cube map to draw into, one cascade of a shadow map, one slice of a
volume.

**Where it sits.** An
{{image view range|view-range|subresource range,VkImageSubresourceRange|The part of an image a view sees: an aspect, the first mip level and how many, the first layer and how many (for a 2D view of a 3D image, the first slice and how many).}}
is what a view says it sees: the aspect (which part of each texel, colour or depth or stencil), the first level and
how many, the first [[layer]] and how many.

@figure views

A 2D view of one [[layer]] is the attachment that draws into that [[layer]]. A view of a 3D image can be 2D too, one
slice, when the image was made with `VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT`. That flag "specifies that the image
can be used to create a VkImageView of type VK_IMAGE_VIEW_TYPE_2D or VK_IMAGE_VIEW_TYPE_2D_ARRAY". As an attachment
that is allowed. Sampled, it is not, unless the device enabled the `sampler2DViewOf3D` feature of
`VK_EXT_image_2d_view_of_3d`, an extension FRG never asks for, and the image was made with its
`VK_IMAGE_CREATE_2D_VIEW_COMPATIBLE_BIT_EXT`.

**One slice, by numbers.** A 2D view of slice 2 of Step 3's volume, sampled:

@terminal renders/make.out 51-55

The program puts -1 in its output before each read; -1 as a number of 255 is the -255.0 above: no shader wrote it.
The validation layer named three rules (the Deeper box "A slice of a volume, sampled" says which). So a volume is
sampled through its 3D view, and its 2D views are drawn into.

## Step 6 · The rules a view must keep {background}

**What it is for.** A view is checked against how its image was made, and there are many ways to get one wrong. What a
driver does with a broken view, Vulkan does not define.

**Where it sits.** Each view below was made through plain `vkCreateImageView`. The column "ours" is what the
reference engine's `ImageViewProblems` (yours is Step 10's) says of it, and the last column what the validation layer
reported, each VUID by its last number:

@terminal renders/make.out 16-40

**One stopped call, by numbers.** Every run on this page keeps the tests' messenger, the function the layer hands
each report to (Lesson 10, Step 5). It answers `VK_TRUE`, which tells the layer to stop the call it reported; FRG's
own messenger answers `VK_FALSE`, and a reported call goes on to the driver. So each time the layer named a rule,
`vkCreateImageView` returned -1000011001, `VK_ERROR_VALIDATION_FAILED_EXT`, and no view was made. One more, a view of
no mip levels, ran in a process of its own, so that a crash in that call could not stop the rest, and went the same
way:

@terminal renders/make.out 60-64

That needs the layer and the tests' messenger: under FRG's own, Lesson 26, Step 7 measured this driver making a view
the layer had just called invalid. So the framework checks first, as Lesson 45's `ResolveProblems` does for resolves.

The layer agrees with every line but one: a 2D view of a 3D image of one mip level, with a level count of
`VK_REMAINING_MIP_LEVELS`. The layer works "the rest" out to the one level there is, and says nothing.
`ImageViewProblems` reads the rule as written, VUID-VkImageViewCreateInfo-image-04970: "If image was created with
VK_IMAGE_TYPE_3D and viewType is VK_IMAGE_VIEW_TYPE_2D or VK_IMAGE_VIEW_TYPE_2D_ARRAY then subresourceRange.levelCount
must be 1". A count of 1 keeps the rule under either reading, so that is the count to give.

Where one mistake breaks several rules, `ImageViewProblems` reports every one of them: a 2D view of slice 1 with no
flag breaks three (Step 10 says why). The layer did for every row above, in an order of its own, but not for every
view: Step 12 meets one that breaks two rules and gets one report.

## Step 7 · Filling a level, layer by layer {background}

**What it is for.** A texture is filled from a staging buffer by a copy (Lesson 15, Step 1). Each region of a copy
names one mip level of some [[layers]].

**Where it sits.** A region, `VkBufferImageCopy`, holds:

- where in the buffer it starts (`bufferOffset`);
- how the buffer is laid out (`bufferRowLength`, `bufferImageHeight`);
- which aspect, level and [[layers]] (`imageSubresource`);
- where in the level and how much (`imageOffset`, `imageExtent`; `imageOffset.z` is the first slice of a 3D image).

A row length and an image height of 0 mean "packed": "If either of these values is zero, that aspect of the buffer
memory is considered to be tightly packed according to the imageExtent". The usual copy is a whole level:

@figure copy

**One volume, by numbers.** A 3D image has one [[layer]], so its copy of a level is all of its slices at once: the
extent's depth is the level's, 16 for level 0 of Step 2's volume. The tests fill an array a [[layer]] at a time, with
one region a [[layer]], each region's `bufferOffset` just after the one before; and a cube array with one region of
all twelve [[layers]].

# Part 2 · Where the code goes

## Step 8 · One new file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Resources/ImageView.cpp` (new) | what `ImageView.hpp` declares | 9 to 14 |

A new file starts as frg/src/README.md shows every `.cpp`:

- the module's `Pch.hpp`;
- the headers of what it uses;
- `using` lines for the other modules it names (here `FRG::Core` and `FRG::Devices`);
- then its definitions inside the module's namespace, `FRG::Resources`.

`ImageView.hpp` is new and given. Its `ImageViewDesc` describes one view:

- `type` (2D unless set);
- `format` (`VK_FORMAT_UNDEFINED`, the image's own, unless set);
- `range` (Step 5's range: colour, level 0, one level, [[layer]] 0, one [[layer]], unless set);
- `components` (the swizzle; each channel reads itself unless set);
- `debugName`.

Run `TestEngine.bat 48` from the `frg` folder before writing anything. All 19 tests wait (the first two shown):

@terminal sim/step-0.txt 4-9

@terminal sim/step-0.txt 45-62

The `MakeBufferImageCopy` line's last parameter is the `VkDeviceSize`, which MSVC 19.51 names `unsigned long long`.

# Part 3 · Build it

## Step 9 · The size of a level {quick sim=9} `VkExtent3D MipExtent(VkExtent3D extent, uint32_t level) noexcept;   VkExtent3D ExtentOf(const ImageDesc& image) noexcept;`

`MipExtent` gives the size of mip level `level` of an image whose level 0 is `extent`. `ExtentOf` gives an
`ImageDesc`'s size as one `VkExtent3D`: `ImageDesc` keeps the depth apart from its 2D extent (Lesson 26, Step 16),
while copies and `MipExtent` want all three. These two begin the new file (Step 8 says how):

```
VkExtent3D volume{256u, 64u, 16u};                    // a 3D image's level 0: 256 x 64, 16 deep
VkExtent3D one = MipExtent(volume, 1u);               // one: 128 x 32 x 8
VkExtent3D five = MipExtent(volume, 5u);              // five: 8 x 2 x 1: the depth stopped at 1
VkExtent3D far = MipExtent(volume, 40u);              // far: 1 x 1 x 1
ImageDesc desc;                                       // desc: 2D, depth 1 (the defaults)
desc.type = VK_IMAGE_TYPE_3D;
desc.extent = {32u, 16u};
desc.depth = 8u;                                      // desc: a 3D image of 32 x 16, 8 deep
VkExtent3D e = ExtentOf(desc);                        // e: 32 x 16 x 8
```

**The contract.** `MipExtent`: each of the width, the height and the depth halved `level` times, rounded down, and never
below 1; any level of 32 or more is 1 x 1 x 1. `ExtentOf`: the description's width, height and depth.

Further cases: `MipExtent({5u, 3u, 7u}, 1u)` is 2 x 1 x 3; `MipExtent({4096u, 1u, 1u}, 32u)` is 1 x 1 x 1.

**Also required.** The file's log category, `FRG_LOG_CATEGORY_FILE(Image)`, at the top of `namespace FRG::Resources`:
Step 12 logs its refusals under it, the category of Lesson 26's `Image.cpp`, and Step 12's test checks it.

@byhand
Q: A version that leaves out the floor of 1. What is `five` in the trace?
A: 8 x 2 x 0: 16 shifted right five times is 0, a level with no depth at all.
Q: A version that shifts by the level's low five bits, `level & 31u`, in place of answering 1 from level 32 on. `MipExtent({4096u, 4096u, 1u}, 40u)`?
A: 16 x 16 x 1: 40's low five bits are 8, and 4096 shifted right 8 times is 16. The test asks for level 40.

@details Need a reminder? Right shifts, and std::max
`v >> n` [[moves]] the bits of `v` n places to the right; each place halves it, rounding down: `5u >> 1u` is 2,
`16u >> 5u` is 0. For a 32-bit `v`, a shift by 32 or more is undefined behaviour in C++: the program may do anything.
`std::max(a, b)` (`<algorithm>`) gives the larger of two values of one type, as in `std::max(1u, x)` for a `uint32_t`.
@end

@nudge
The same rule applies to each of the three numbers. How can it be written once and used three times?

@mine

@seen Two: the mip sizes, and the extent.

## Step 10 · The rules {think sim=10} `std::vector<std::string> ImageViewProblems(const ImageDesc& image, const ImageViewDesc& view, const Devices::DeviceFeatures& enabled);`

`ImageViewProblems` is Step 6's check. `image` is how the image was made, `view` the view asked for, and `enabled` the
features the device was created with: it calls no Vulkan function, so the tests try every mistake without a GPU.
Step 4's cubes, as code:

```
ImageDesc cubes;                                       // cubes: 2D, 1 level, 1 layer (the defaults)
cubes.extent = {8u, 8u};
cubes.arrayLayers = 12u;
cubes.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;      // cubes: 8 x 8, 12 layers, made to be cubes
DeviceFeatures enabled;                                 // enabled: imageCubeArray off (its default)
ImageViewDesc view;                                     // view: 2D, level 0, layer 0 (the defaults)
view.type = VK_IMAGE_VIEW_TYPE_CUBE;
view.range.baseArrayLayer = 6u;
view.range.layerCount = 6u;                             // view: a cube of layers 6 to 11
std::vector<std::string> problems = ImageViewProblems(cubes, view, enabled);   // problems: empty
view.range.layerCount = 5u;                             // view: layers 6 to 10
problems = ImageViewProblems(cubes, view, enabled);
    // problems: "a CUBE view sees 6 layers, not 5 (VUID-VkImageViewCreateInfo-viewType-02960)"
view.range.layerCount = VK_REMAINING_ARRAY_LAYERS;      // view: layers 6 to the end, 11
problems = ImageViewProblems(cubes, view, enabled);     // problems: empty: the rest is 6
view.type = VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;              // view: a cube array of layers 6 to 11
problems = ImageViewProblems(cubes, view, enabled);
    // problems: "a CUBE_ARRAY view needs the imageCubeArray feature: DeviceBuilder::SetImageCubeArray(true)
    // (VUID-VkImageViewCreateInfo-viewType-01004)"
```

**The contract.** One message for each rule in the tables below that the view breaks, in the tables' order, each
ending with its whole VUID in parentheses; empty when the view keeps them all. Every rule is checked whatever the
others found.

The words before the VUID are yours: the tests find each message by its VUID's number and the `)` after it. Five
messages must also hold a piece of text: four given in the tables below, and 01004's `SetImageCubeArray(true)`, the
call that turns the feature on (the trace's last). The trace's words, the answer's, say what the view asks for and
what the image has.

The list is the type, the cube, the slices, the levels, the [[layers]], the samples and the format. Vulkan has more
rules that it leaves out: the usage an image needs before it can have a view at all (Lesson 26, Step 7), and what the
format supports (Lesson 50). Two meanings first:

- `VK_REMAINING_MIP_LEVELS` and `VK_REMAINING_ARRAY_LAYERS`, as a count, mean "the rest, from the first". Both are
  `~0u`, 4,294,967,295.
- A 2D or 2D_ARRAY view of a 3D image is a *view of slices*. With `VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT` its
  "[[layers]]" are the image's slices at the view's first level, `MipExtent(ExtentOf(image), baseMipLevel).depth`;
  without it, the image's one [[layer]]. Vulkan also accepts Step 5's `VK_IMAGE_CREATE_2D_VIEW_COMPATIBLE_BIT_EXT` for a
  2D view; FRG never enables its extension, so `ImageViewProblems` does not consider it.

Further cases. An image is written as its type, its size, its levels and [[layers]] where they are not 1, and its
flags. A view is written as its type, then its levels and [[layers]] (first, and how many), "the rest" for
`VK_REMAINING_...`. `imageCubeArray` is on unless a row says off. The last column names each message by its VUID's
number, in order. In full, a VUID is `VUID-VkImageViewCreateInfo-` followed by:

- `subResourceRange-01021`;
- `image-` with 01003, 02724, 04970, 04972, 06723, 06724, 06728 or 12397;
- `viewType-` with 01004, 02960, 02961, 02962 or 02963;
- `subresourceRange-` with 01478, 01718, 02725 or 06725;
- `imageViewType-` with 04973 or 04974.

01720's is `VUID-VkImageSubresourceRange-levelCount-01720`, a rule of the range itself.

First the type. The specification's compatibility table says which view types each image type allows:

- 1D and 1D_ARRAY of a 1D image;
- 2D and 2D_ARRAY of a 2D or a 3D image;
- CUBE and CUBE_ARRAY of a 2D image;
- 3D of a 3D image.

| The image | The view | `problems`, by VUID |
|---|---|---|
| 2D, 8 x 8 | 3D | 01021, its words holding `a 3D view cannot be made of a 2D image` |
| 2D, 8 x 8 | 1D | 01021 |
| 1D, 8 wide | 2D | 01021 |
| 3D, 8 x 8 x 6, cube-compatible | CUBE, [[layer]] 0 | 01021, then 02960 |
| 2D, 6 [[layers]] | CUBE of 6 | 01003 |
| 2D, 12 [[layers]] | CUBE_ARRAY of 12, `imageCubeArray` off | 01003, then 01004 |
| 2D, 12 [[layers]], cube-compatible | CUBE of 6, `imageCubeArray` off | nothing: only a CUBE_ARRAY needs the feature |

Views of slices, of a 3D image 8 x 8 x 4:

| The image | The view | `problems`, by VUID |
|---|---|---|
| no flag | 2D, slice 0 | 06728 |
| no flag | 2D, slice 1 | 06728, then 06724 and 06725: the slice is taken as a [[layer]], and there is one |
| no flag | 2D_ARRAY, slice 0 | 06723 |
| 3 levels, the flag | 2D_ARRAY, levels 0 and 1, slices 0 and 1 | 04970 |
| 1 level, the flag | 2D, the rest of the levels, slice 0 | 04970: the rule is about `levelCount` itself (Step 6) |
| 3 levels, the flag | 2D, slice 4 | 02724, then 02725 |
| 3 levels, the flag | 2D_ARRAY at level 1, slices 1 and 2 | 02725, its words holding `2 slices at mip level 1` |
| 3 levels, the flag | 2D_ARRAY at level 2, slice 0 | nothing: level 2 has 1 slice |

Levels and [[layers]], of a 2D image 8 x 8 of 3 levels and 4 [[layers]], seen by a 2D_ARRAY view unless a row says 2D:

| The view | `problems`, by VUID |
|---|---|
| levels from 3, one | 01478, then 01718: each end on its own |
| levels 1 to 3 | 01718 |
| no levels (a count of 0) | 01720 |
| levels from 3, the rest | only 01478: "the rest" never ends past the end |
| [[layers]] from 4, one | 06724, then 06725 |
| [[layers]] 2 to 4 | 06725, its words holding `the view sees layers 2 to 4; the image has 4` |
| [[layers]] from 4, the rest | only 06724 |
| no [[layers]] (a count of 0) | 06725 |
| 2D, [[layers]] 0 and 1 | 04973: 1D, 2D and 3D views see one |
| 2D, [[layers]] from 2, the rest | 04974: "the rest", worked out, is 2 |

How many [[layers]] a cube sees, then samples and formats, of a 2D image 8 x 8 of 12 [[layers]], cube-compatible
unless a row says otherwise:

| The image | The view | `problems`, by VUID |
|---|---|---|
| | CUBE, from [[layer]] 2, the rest | 02962 |
| | CUBE_ARRAY of 9 | 02961 |
| | CUBE_ARRAY, from 3, the rest | 02963 |
| | CUBE_ARRAY, from 12, the rest | only 06724: 0 is a multiple of 6 |
| | CUBE_ARRAY, from 0, the rest | nothing |
| 6 [[layers]], 4 samples, not cube-compatible | CUBE of 6 | 01003, then 04972 |
| 1 [[layer]], `R8G8B8A8_UNORM` | 2D in `R8G8B8A8_SRGB` | 12397, its words holding the view's format, `VK_FORMAT_R8G8B8A8_SRGB` |
| the same, with `MUTABLE_FORMAT` | 2D in `R8G8B8A8_SRGB` | nothing |
| 1 [[layer]], `R8G8B8A8_UNORM` | 2D in `R8G8B8A8_UNORM`, or in `UNDEFINED` | nothing: `UNDEFINED` is the image's own |

A format's name is `NameOf` of it ([Lesson 05](lesson:5#step-16), Step 16: `Core/VkNames.hpp`). Nothing, too, for each
view the tests try as valid:

- a 1D view of a 1D image;
- a 1D_ARRAY of 4 [[layers]];
- a 2D view of [[layer]] 3 of 4;
- a 2D_ARRAY of the rest of 4 levels and 4 [[layers]], from level 1 and [[layer]] 1;
- a CUBE of 6, and a 2D view of one of its faces;
- a 3D view of all 3 levels;
- with the flag, a 2D view of slice 3 and a 2D_ARRAY of slices 0 and 1 at level 1;
- 2D and 2D_ARRAY views of a 4-sample image;
- an SRGB view of a mutable UNORM image.

@byhand
Q: A version that leaves out the `VK_REMAINING_MIP_LEVELS` test before 01718. The 2D view of the rest of the levels, of the 3D image of one level?
A: Two messages: `the view sees mip levels 0 to 4294967294; the image has 1 (VUID-VkImageViewCreateInfo-subresourceRange-01718)`, then 04970's. The count 4,294,967,295 is taken as a number of levels.
Q: A version that works "the rest" out before 04970, as the validation layer does. The same view?
A: Nothing: the rest of one level is 1, and the test expects 04970.
Q: A version that counts a view's slices at level 0, as the image's depth. The 2D_ARRAY at level 1, slices 1 and 2?
A: Nothing: slices 1 and 2 fit in 4, though level 1 has 2.
Q: A version that takes "the rest" of the [[layers]] as 1 for the counting rules. The trace's cube of the rest from [[layer]] 6, and a CUBE_ARRAY of the rest from 0?
A: Two valid views refused: `a CUBE view sees 6 layers, not 1 (VUID-VkImageViewCreateInfo-viewType-02962)` and `a CUBE_ARRAY view sees a multiple of 6 layers, not 1 (VUID-VkImageViewCreateInfo-viewType-02963)`.
Q: A version that writes the feature's check as `else if`, after the flag's. A CUBE_ARRAY of 12 [[layers]], no flag, `imageCubeArray` off?
A: Only 01003's message. The view, fixed, then fails again, with 01004.
Q: A version whose "first to last" writes the last as the first plus the count. [[Layers]] 2 to 4 of 4?
A: `the view sees layers 2 to 5; the image has 4 (VUID-VkImageViewCreateInfo-subresourceRange-06725)`: one past the last.

**Write** `ImageViewProblems` (Step 8 says where).

@details Need a reminder? Building a std::string
`"a " + "b"` does not compile: two `const char*` cannot be added. One `std::string` on either side is enough:
`std::string("a ") + "b" + "c"`. `std::to_string(4u)` is `"4"`. A function inside `namespace { ... }` (an unnamed
namespace) is seen only in its own file.
@end

@nudge
Which number are a view's [[layers]] compared with, and when is it not `image.arrayLayers`?

@nudge
`VK_REMAINING_ARRAY_LAYERS` is a number too. For which rules is it worked out into a count, and for which is it a case
with a VUID of its own?

@nudge
Every rule is checked whatever the ones before it found. What does that rule out in how the checks are written?

@mine

@seen Eight: a valid view of every type passes, and each kind of broken rule is found with its VUID.

## Step 11 · The create info, and the copy of a level {quick sim=11} `VkImageViewCreateInfo MakeViewCreateInfo(VkImage image, const ImageDesc& imageDesc, const ImageViewDesc& view) noexcept;   VkBufferImageCopy MakeBufferImageCopy(const ImageDesc& image, uint32_t mipLevel, uint32_t baseLayer, uint32_t layerCount, VkDeviceSize bufferOffset = 0u) noexcept;`

`MakeViewCreateInfo` turns an `ImageViewDesc`, for a given image, into the `VkImageViewCreateInfo` that
`vkCreateImageView` reads. `MakeBufferImageCopy` makes Step 7's usual region: a whole mip level of some [[layers]], from
a buffer packed tight. Neither checks anything: Step 10 does. Nothing here calls Vulkan, so the trace uses a made-up
handle:

```
ImageDesc array;                                       // array: 2D, R8G8B8A8_UNORM, colour aspect (the defaults)
array.extent = {16u, 8u};
array.mipLevels = 3u;
array.arrayLayers = 6u;                                // array: 16 x 8, 3 levels, 6 layers
ImageViewDesc layer2;                                  // layer2: 2D, format UNDEFINED, level 0, layer 0
layer2.range.baseArrayLayer = 2u;                      // layer2: layer 2
layer2.components = {VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_ONE};
                                                       // layer2: grey from red, opaque
VkImage image = reinterpret_cast<VkImage>(uintptr_t{0x48});      // a made-up handle: nothing here calls Vulkan
VkImageViewCreateInfo info = MakeViewCreateInfo(image, array, layer2);
    // info: sType IMAGE_VIEW_CREATE_INFO, pNext null, image 0x48, viewType 2D, format R8G8B8A8_UNORM,
    // components and subresourceRange layer2's
VkBufferImageCopy copy = MakeBufferImageCopy(array, 1u, 2u, 3u, 256u);
    // copy: from byte 256, packed (row length 0, image height 0); colour, level 1, layers 2 to 4;
    // image offset 0, 0, 0; extent 8 x 4 x 1, all of level 1
```

**The contract.** `MakeViewCreateInfo`: a value-initialised create info for `image`, with the view's type, components
and range, and its format, or the image description's for `VK_FORMAT_UNDEFINED`. `MakeBufferImageCopy`: the whole of
level `mipLevel` of the [[layers]] given, through the description's aspect, from `bufferOffset` in a packed buffer.

Further cases. `layer2.format = VK_FORMAT_R8G8B8A8_SRGB` gives a create info in that format. Level 1 of a 3D image of
16 x 16 x 8 and 2 levels, `MakeBufferImageCopy(volume, 1u, 0u, 1u)`: extent 8 x 8 x 4, every slice of the level, and
`bufferOffset` 0, the default. An image whose description's aspect is `VK_IMAGE_ASPECT_DEPTH_BIT` gives a region of
that aspect. A depth-stencil format's aspect is both, and a region names one (VUID-VkBufferImageCopy-aspectMask-09103):
such an image is copied one aspect at a time, with regions whose `imageSubresource.aspectMask` the caller sets.

@byhand
Q: A version that copies the format straight from the view. What is `info.format` in the trace?
A: `VK_FORMAT_UNDEFINED`: the image's own format is lost, and `vkCreateImageView` would get no format at all.
Q: A version whose extent is level 0's, `ExtentOf(image)`. What is `copy.imageExtent`?
A: 16 x 8 x 1: twice level 1's width and height.
Q: A version that makes the extent with a depth of 1. Level 1 of the 16 x 16 x 8 volume?
A: 8 x 8 x 1: one slice of the level's 4.

**Write** `MakeViewCreateInfo` and `MakeBufferImageCopy`.

@nudge
`VkImageSubresourceLayers` and `VkOffset3D` are plain structures. In what order do braces fill their members?

@mine

@seen Thirteen: the create info, the copy, and the GPU tests that need no view of their own: a 1D image, a volume
filled whole and blended, and a cube array filled with one copy of its twelve [[layers]]. The array waits for Step 12:
it samples a view of one [[layer]] too.

## Step 12 · A view of your own {quick sim=12} `static Core::Result<ImageView> Create(const Devices::Device& device, VkImage image, const ImageDesc& imageDesc, const ImageViewDesc& view);   VkImageView Handle() const noexcept;`

`ImageView::Create` makes a view of an image someone else owns, from its `VkImage` and the `ImageDesc` it was made
from: the rules are about how the image was made, which a handle does not say. The image must outlive the view. In the
trace, `device` and `allocator` are made as the tests make them:

```
ImageDesc shape;                                        // shape: 2D, R8G8B8A8_UNORM, 1 level, 1 layer (the defaults)
shape.extent = {8u, 8u};
shape.arrayLayers = 4u;
shape.usage = VK_IMAGE_USAGE_SAMPLED_BIT;               // shape: 8 x 8, 4 layers, to be sampled
Image image = Image::Create(device, allocator, shape).Value();   // image: made (Lesson 26), with its own view
ImageViewDesc faces;                                    // faces: 2D, level 0, layer 0 (the defaults)
faces.type = VK_IMAGE_VIEW_TYPE_CUBE;
faces.range.layerCount = 4u;
faces.debugName = "faces";                              // faces: a cube of layers 0 to 3, named
Result<ImageView> broken = ImageView::Create(device, image.Handle(), shape, faces);
    // broken: an InvalidArgument error, "the image view 'faces' breaks 2 rules:" and two lines, 01003's and 02960's;
    // one Error record, category Image; no vkCreateImageView, so the validation layer reports nothing
ImageViewDesc layer2;                                   // layer2: 2D, level 0, layer 0
layer2.range.baseArrayLayer = 2u;                       // layer2: a 2D view of layer 2
Result<ImageView> view = ImageView::Create(device, image.Handle(), shape, layer2);   // view: made, Handle() not null
ImageView kept = std::move(view).Value();               // kept: holds the handle now
```

**The contract.** Step 10's rules come first, with the device's `EnabledFeatures()` ([Lesson 10](lesson:10#step-28),
Step 28): any problem is one `InvalidArgument` error listing them all, logged once under `Image`, with no Vulkan call.
Otherwise the view is made from Step 11's create info, and owned: `Handle()` gives it, and its deleter destroys it.

The error's text is `the image view 'NAME' breaks N rules:` (`rule:` for one; without a debug name, no `'NAME'` and
no space before it), then each problem on a line of its own, after a line break and two spaces. So `broken`'s is:

```
the image view 'faces' breaks 2 rules:
  a CUBE view needs an image made with VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT (VUID-VkImageViewCreateInfo-image-01003)
  a CUBE view sees 6 layers, not 4 (VUID-VkImageViewCreateInfo-viewType-02960)
```

Further case: a 2D view of [[layers]] 0 and 1, with no name, is `the image view breaks 1 rule:` and, on the next line,
04973's message.

**Also required**, each checked only by reading, since no test of this lesson can see it:

- a negative result of `vkCreateImageView` is `Error(ErrorCode::VulkanCallFailed, "vkCreateImageView", result)`,
  the error `FRG_CHECK` makes ([Lesson 10](lesson:10#step-6), Step 6), logged once and returned: no test makes a
  valid view fail;
- a view with a `debugName` is named with the device's `SetObjectName` and `VK_OBJECT_TYPE_IMAGE_VIEW`
  ([Lesson 15](lesson:15#step-11), Step 11), so that the name shows in the layer's messages and in RenderDoc;
- the deleter, `ViewDeleter`, calls `vkDestroyImageView` only when it holds both a device and a handle: `UniqueHandle`
  ([Lesson 01](lesson:1)) calls it only with a handle, and a default-made deleter has no device.

@byhand
Q: A `Create` that never asks the rules. What is `broken` for `faces`?
A: Vulkan is asked. Validation layer 1.4.357 reports VUID-VkImageViewCreateInfo-viewType-02960 only, not 01003, and under the tests' messenger it stops the call: `broken` is a `VulkanCallFailed` error, detail `vkCreateImageView`, result `VK_ERROR_VALIDATION_FAILED_EXT`.
Q: A `Create` that asks the rules with every feature off, `DeviceFeatures{}`. A CUBE_ARRAY view of 12 cube-compatible [[layers]], on a device made with `SetImageCubeArray(true)`?
A: Refused, `the image view breaks 1 rule:` and 01004's message, on a device that has the feature.
Q: A deleter that destroys nothing. What happens when the device is destroyed?
A: The view is still alive: the validation layer reports VUID-vkDestroyDevice-device-05137 for the `VkImageView`, and the test fails on that validation error.

**Write** `ImageView::Create`, `Handle` and `ViewDeleter::operator()`.

@nudge
`ImageView`'s constructor is private. Where can an `ImageView` be made, and how does the handle get into its
`UniqueHandle` with a deleter that knows the device?

@nudge
`SetObjectName` takes the handle as a `uint64_t`, and a `VkImageView` is a pointer in a 64-bit build. Which cast turns
a pointer into a number (Lesson 15, Step 11)?

@mine

@seen Sixteen: a broken view refused with its rules and a valid one made, a [[layer]] of an array sampled alone, and a
slice of a volume drawn into.

## Step 13 · An upload, recorded {quick sim=13} `void RecordBufferToImage(VkCommandBuffer commandBuffer, VkBuffer buffer, VkImage image, const ImageDesc& desc, VkImageLayout finalLayout);`

`RecordBufferToImage` records the three commands every texture upload makes: the image into `TRANSFER_DST_OPTIMAL`,
the copy of a buffer into level 0 of every [[layer]], then the image into the layout it is used in next. It only
records: the caller submits (here with `ImmediateSubmit`, [Lesson 15](lesson:15#step-16), Step 16, which returns once
the GPU is done) and keeps the buffer alive until then. In the trace, `up` is a host-visible buffer of 128 bytes, the
64 for [[layer]] 0 then the 64 for [[layer]] 1, and `pool` a command pool:

```
ImageDesc desc;                                         // desc: 2D, R8G8B8A8_UNORM, 1 level, 1 layer (the defaults)
desc.extent = {4u, 4u};
desc.arrayLayers = 2u;
desc.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
Image image = Image::Create(device, allocator, desc).Value();   // image: 4 x 4, 2 layers of 64 bytes, nothing in them
VkImageLayout next = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;      // next: the image's next use is a copy out of it
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    RecordBufferToImage(cb, up.Handle(), image.Handle(), desc, next);
});   // ran: success; layer 0 holds up's first 64 bytes, layer 1 the next 64; the image in TRANSFER_SRC_OPTIMAL
```

Lesson 26's `TransitionImage` records a barrier that [[moves]] an image, or one range of it, from one layout to
another. `ComputeBarrierMasks` (Lesson 26, Step 13) says whether such a move is valid: a move to `UNDEFINED` or
`PREINITIALIZED` is not.

**The contract.** The whole image from `UNDEFINED` (what it held is thrown away) to `TRANSFER_DST_OPTIMAL`, through
`desc.aspect`; one copy of level 0 of every [[layer]]; the whole image to `finalLayout`, left out when that is
`TRANSFER_DST_OPTIMAL`. An invalid move to `finalLayout`: `AssertionFailed`, and nothing recorded.

Further cases. A `finalLayout` of `UNDEFINED`: one assertion, a submission with nothing in it, and no report from the
layer. A `finalLayout` of `TRANSFER_DST_OPTIMAL`: every level stays there, ready for Step 14. The test records with
synchronization validation on (Lesson 26, Step 2), so a barrier left out is an error, not luck.

@byhand
Q: A version that copies one [[layer]], `MakeBufferImageCopy(desc, 0u, 0u, 1u)`. What do the two [[layers]] hold?
A: [[Layer]] 0 the first 64 bytes; [[layer]] 1 not the next 64 (here every byte 0, whatever its memory held). The layer reports nothing: the copy is valid, only short. The test reads both [[layers]] back.

**Write** `RecordBufferToImage`.

@nudge
`ComputeBarrierMasks` can be asked before the first barrier or before the last. Which leaves nothing recorded for a
caller's bug?

@mine

One more test starts passing here, for three functions you do not write: `Commands/Recording.hpp` gives them whole.
`RecordClearColorImage` records `vkCmdClearColorImage`, `RecordClearDepthStencilImage` records
`vkCmdClearDepthStencilImage`, and `RecordBlit` records `vkCmdBlitImage`, one region. Each asserts the layouts its
command needs, and records nothing when one is wrong; the depth clear also asserts that its aspect is depth, stencil or
both. Whether a format can be blitted, or filtered linearly, stays yours to ask (Lesson 50). The test needs your views
and your upload: it blits from an image filled by `RecordBufferToImage`, and reads every level back with
`MakeBufferImageCopy`.

@seen Eighteen: the upload, both [[layers]] read back as they were written, and the test of `Recording.hpp`.

## Step 14 · A mip chain, recorded {think sim=14} `void RecordMipChain(VkCommandBuffer commandBuffer, VkImage image, const ImageDesc& desc, VkImageLayout finalLayout);`

`RecordMipChain` records the rest of a 2D image's mip chain, from level 0. Each level is the one above halved (never
below 1), its texels averaged by a blit with a linear filter, every [[layer]] at once. A blit (Lesson 29, Step 1) is
`vkCmdBlitImage`: a copy from a region of one image into a region of another, which may change the size and filters as
it goes. It starts where Step 13 leaves an image asked for `TRANSFER_DST_OPTIMAL`. In the trace, `checker` holds an 8
by 8 checkerboard of black and white texels, every byte 0 or 255:

```
ImageDesc desc;                                         // desc: 2D, R8G8B8A8_UNORM, 1 level, 1 layer (the defaults)
desc.extent = {8u, 8u};
desc.mipLevels = 4u;
desc.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
Image image = Image::Create(device, allocator, desc).Value();   // image: 4 levels, 8, 4, 2 and 1 texels wide
VkImageLayout next = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;      // next: the image's next use is a copy out of it
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    RecordBufferToImage(cb, checker.Handle(), image.Handle(), desc, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    RecordMipChain(cb, image.Handle(), desc, next);
});   // ran: success; level 0 the checkerboard; every level in TRANSFER_SRC
      // levels 1 to 3: every byte 128 on the course's GPU (the test accepts 126 to 129)
```

**The contract.** Every level from 1 on becomes the level above, halved by a linear blit, every [[layer]] at once, and
every level ends in `finalLayout`. An invalid move to `finalLayout`: `AssertionFailed`, and nothing recorded.

**Each level from the one above.** Level 1 is made from level 0, level 2 from level 1: each blit reads a picture already
averaged, and each halving averages four texels. `VK_FILTER_LINEAR` is what averages. Vulkan allows it in a blit only
for a format with `BLIT_SRC`, `BLIT_DST` and `SAMPLED_IMAGE_FILTER_LINEAR` in optimal tiling, and this function cannot
ask the device: the caller checks first. [Lesson 50](lesson:50#step-8), Step 8, makes `QueryFormatFeatures`; until
then, the test asks `vkGetPhysicalDeviceFormatProperties`, and is skipped, saying why, on a GPU that cannot.

**Two layouts at once.** A blit reads level i-1 and writes level i of the same image, so level i-1 must be in
`TRANSFER_SRC_OPTIMAL` while level i is in `TRANSFER_DST_OPTIMAL`. Each barrier covers one level, every [[layer]]:
Lesson 26's range form of `TransitionImage`.

Further cases. An image of one level and 2 [[layers]]: only the move to `finalLayout`, both [[layers]] as uploaded. A
`finalLayout` of `PREINITIALIZED`: one assertion, nothing recorded, and no report from the layer. No test of this
lesson asks for that one: checked only by reading.

@byhand
Q: A version that blits with `VK_FILTER_NEAREST`. Level 1's bytes?
A: Every byte 0, and levels 2 and 3 too: a nearest blit copies one texel of each 2 x 2 block, here a black one, and averages nothing. The layer reports nothing: the blit is valid, only wrong.
Q: A version whose barrier before each blit [[moves]] the whole image, not level i-1. What does the layer say?
A: Validation layer 1.4.357 reports six errors. At each of the three blits, VUID-vkCmdBlitImage-dstImageLayout-00226: the level it writes was moved to `TRANSFER_SRC_OPTIMAL` with the rest. Three times, VUID-VkImageMemoryBarrier2-oldLayout-01197: a later barrier says `TRANSFER_DST_OPTIMAL` of levels the first one had already moved to `TRANSFER_SRC_OPTIMAL`. Each reported call is stopped (Step 6): no blit runs, and levels 1 to 3 read back as 0.
Q: A version that leaves out the move after the loop. The trace's last level, copied out as if in `TRANSFER_SRC_OPTIMAL`?
A: Validation layer 1.4.357 reports VUID-vkCmdDraw-None-09600 at the copy's submission, `vkQueueSubmit2`: the command buffer expects level 3 in `TRANSFER_SRC_OPTIMAL`, and it is in `TRANSFER_DST_OPTIMAL`. Unlike the reported view of Step 6 and the reported blits above, this reported call was not stopped. Under the tests' messenger the submission still went to the GPU, and `ImmediateSubmit` returned a `ValidationFailed` error. The bytes read back right, every byte of levels 1 to 3 at 128. The test fails on the validation error.

**Write** `RecordMipChain`.

@nudge
Once level i is written, which layout does the next blit need it in? And when the loop ends, which level has not
moved on to `finalLayout`?

@nudge
`MipExtent` gives `uint32_t`s, and a blit's two corners are `VkOffset3D`s of `int32_t`. What are a level's two corners?

@nudge
A small function that makes the range of one level, every [[layer]], keeps the loop short. What are its five members?

@mine

@seen All nineteen: every level of the chain mid-grey, from a checkerboard of black and white.

# Run the tests

## Step 15 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 48
TestEngine.bat 48 upto
```

@tests
MipExtent halves every dimension, a 3D image's depth too, and stops at 1 | each dimension, never below 1
ExtentOf gives the image's width, height and depth | the three together
A valid view of each image type breaks no rule | no rule where it does not belong
ImageViewProblems finds a view type the image type cannot have | the compatibility table
ImageViewProblems keeps the cube rules: the flag, six [[layers]], the feature | 01003, 01004, 02960 to 02963
ImageViewProblems keeps the rules for 2D views of a 3D image's slices | the flag, one level, slices at the level
ImageViewProblems keeps the levels and [[layers]] inside the image | each end on its own, and one [[layer]] for 1D, 2D, 3D
ImageViewProblems keeps the rules for samples and formats | 04972, 12397
MakeViewCreateInfo copies the view, with the image's format for UNDEFINED | the create info
MakeBufferImageCopy covers one level of the [[layers]] asked for, packed | the copy of a level
RecordBufferToImage fills level 0 of every [[layer]], and leaves the image in the layout asked for | the upload
RecordMipChain fills every level from level 0, with a linear filter | the chain, level by level
RecordClearColorImage, RecordClearDepthStencilImage and RecordBlit record one command each | given: your upload and views carry them
ImageView::Create refuses a broken view before Vulkan, and makes a valid one | the rules first, one error
A 1D image is a row of texels, sampled across | a 1D image filled and sampled
A 2D array is filled a [[layer]] at a time; a [[layer]] is chosen, never blended | [[layers]], and a view of one
A 3D image is filled whole, and its slices are blended in depth | the volume, filtered in depth
One slice of a 3D image is drawn into through a 2D view | a slice as an attachment
A cube array is cubes of six faces, sampled by direction and cube | faces and cubes in order

**Done when** all 19 pass, and `TestEngine.bat 48 upto` passes too. Nine need a GPU; on a machine without one they
are skipped, and say so. The cube array's is skipped, saying why, on a GPU without `imageCubeArray`. The upload's, the
mip chain's and `Recording.hpp`'s are skipped, saying why, where the validation layer is not installed (synchronization
validation is part of it); the last two also where the GPU cannot blit `R8G8B8A8_UNORM`.

@box At work
Keep the few views an image needs (the whole of it for sampling, one per [[layer]] or face for drawing into) beside
the image, made where the image is made. Have the framework check each: the validation layer let one broken view of
Step 6 through, and without the layer nothing checks. And mind Step 3's rounding when a shader computes a [[layer]]
number: write the [[layer]] as a whole number, `float(i)`, not a sum that may land on a half.
@end

# Going deeper

@details A slice of a volume, sampled
Each VUID names the structure or the command its rule belongs to. Step 5's run listed three, in the order they were
reported. Two are rules of `VkDescriptorImageInfo`, the structure a descriptor write reads:

- VUID-VkDescriptorImageInfo-imageView-07796 ("If imageView is a 2D view created from a 3D image, then the image must
  have been created with VK_IMAGE_CREATE_2D_VIEW_COMPATIBLE_BIT_EXT set");
- VUID-VkDescriptorImageInfo-descriptorType-06714 (the `sampler2DViewOf3D` feature).

The third is a rule of
`vkCmdDispatch`, VUID-vkCmdDispatch-None-08114: a descriptor the shader uses must be valid. Under the tests' messenger
(Step 6) a reported call stops in the layer, and the output kept its -1.
@end

@details Why rule 04972 is never broken alone
A multisampled image is read sample by sample, by a shader that names the sample, and never filtered. Vulkan allows it
only for 2D images with one mip level, and not for cubes (VUID-VkImageCreateInfo-samples-02257, at image creation). So
of a 4-sample image only 2D and 2D_ARRAY views can be made: rule 04972 can only be broken together with another one,
01003 for a cube view, as Step 6 measured.
@end

# Where this shows up next

- [Lesson 49](lesson:49) is formats and their rules: what the bytes of a texel mean.
- [Lesson 50](lesson:50) asks the device what a format supports, the blit and the linear filter of Step 14 among it.
- [Lesson 51](lesson:51) copies compressed images, whose regions are counted in blocks.
