lesson: 48
title: Image types in use
emoji: 🧊
kind: Engine
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then six steps, each checked.

# Warm-up

One fixit from Lesson 47, about ten minutes. A colleague's program saves its pipeline cache, and every start is still
a first start: before you open a hint, write down the five fields of a cache's header, in order.

@fixit 47a

# Before you start

@outcome
Images that are not one flat picture: a row (1D), a stack of [[layers]] (2D arrays), a volume (3D), and cubes and cube
arrays; how their mip levels shrink, how they are filled with copies, how each is sampled, and how one image is seen
through several views: one [[layer]], one cube, one slice. Measured on the course's GPU: the limits, the memory of a
volume and of an array, each kind sampled, and twenty-three views that each break a rule about the type, the levels,
the [[layers]], the samples or the format, with what the validation layer says of each. The mip chains beside the memory
are worked out by the specification's rule. Your FRG gains
`ImageView.hpp`'s nine functions: the size of a mip level, the rules a view must keep, the create info and the copy
of a level, a view of your own, and an upload and a mip chain recorded. 19 tests, 9 of which need a GPU.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then six steps, each
checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Five shapes of image {background}

The images of the lessons so far have been 2D, sometimes with [[layers]] (Lesson 26, Step 8) or six of them made into a cube (Lesson
26, Step 7; sampled in Lesson 40). `VkImageCreateInfo::imageType` has two more: `VK_IMAGE_TYPE_1D`, a row of texels with no height, and
`VK_IMAGE_TYPE_3D`, a volume with a depth. With [[layers]] and cubes that makes five shapes:

@figure kinds

A 1D image is a lookup table: a colour ramp, a falloff curve. A 2D array holds pictures of one size that are used
apart: a shadow map for each cascade, a texture for each material. A
{{3D image|image-3d|3D image,3D images,volume texture|An image of type VK_IMAGE_TYPE_3D: width, height and a depth of slices, all one texture, so filtering mixes neighbouring slices and its mip levels halve the depth too. Fog, a colour grading table, a voxel grid.}}
is one volume: fog, a colour grading table, a voxel grid. A cube array is several cubes, an environment map or a shadow
cube for each of several lights. How large each may be is the device's to say:

@terminal renders/make.out 1-2

## Step 2 · Slices are not layers {background}

A 3D image and a 2D array can hold the same texels: 64 by 64, sixteen deep. They differ in what a mip level is. A
level halves every dimension the image has; a 3D image has a depth, and an array's [[layers]] are not a dimension. The
sizes below are the specification's "Image Mip Level Sizing", worked out by the reference `MipExtent` (the function Step 9
writes), and so are the texel counts; the memory is the device's answer, from `vkGetImageMemoryRequirements`:

@terminal renders/make.out 3-15

The volume's levels get thinner as well as smaller, down to one texel; the array keeps its 16 [[layers]] at every level,
each with its own chain. So the volume's whole chain is 1.143 times its first level, and the array's 1.333 times,
as for any 2D chain. The memory the device asks for is a little more than the texels in both: room the driver keeps
for its own arrangement of them (not measured further). On the course's GPU a 3D image may be at most 4096 texels in
each dimension; an array, 2048 [[layers]].

## Step 3 · Sampled: a layer is chosen, slices are blended {background}

The images were filled with copies, then read by small compute shaders with nearest or linear filtering (the tests'
own helper makes them with plain Vulkan; compute pipelines are Lesson 55's). Each [[layer]] and each slice holds one
number:

@terminal renders/make.out 41-50

The 1D image gives back its four texels. The array gives its [[layers]], and between two [[layers]] it gives one of them,
never a mix, even with linear filtering: the specification computes the [[layer]] as "l = clamp(RNE(a), 0, layerCount - 1)
+ baseArrayLayer", where RNE is rounding to the nearest. At 1.5 and at 2.5 the course's GPU gave [[layer]] 2 both times,
rounding a half to the even [[layer]], as the specification prefers; it also allows rounding a half up, which would give
[[layer]] 3 for 2.5. The volume, at depth 0.5, gives 110, half of slice 1 and half of slice 2, and at 0.4375, 95: a
quarter of the way from slice 1 to slice 2. A 3D image is filtered in depth as a 2D one is across.

@figure between

## Step 4 · Cubes, and cubes in an array {background}

A cube is six [[layers]] of an image made with `VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT`, read by a direction: [[layer]] 0 is the
face +X, then -X, +Y, -Y, +Z, -Z. A cube array is a multiple of six, and its shader reads a direction and a cube
number. Twelve [[layers]] holding 10, 30, and so on to 230, looked at straight on along each axis, in each cube:

@terminal renders/make.out 56-59

[[Layer]] 6c + f is face f of cube c. A cube array view needs the device's `imageCubeArray` feature (Lesson 26, Step 21).

## Step 5 · One image, several views {background}

Lesson 26's `Image` makes one view of the whole image, and a shader or an attachment uses the image through a view
(Lesson 26, Step 7). A renderer often needs others of the same image:

@figure views

A 2D view of one [[layer]] is the attachment that draws into that [[layer]]: a cube map's face, one cascade of a shadow map.
A view of a 3D image can be 2D too, one slice, when the image was made with `VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT`,
which "specifies that the image can be used to create a VkImageView of type VK_IMAGE_VIEW_TYPE_2D or
VK_IMAGE_VIEW_TYPE_2D_ARRAY". As an attachment that is allowed. Sampled, it is not, unless the device enabled the
`sampler2DViewOf3D` feature of `VK_EXT_image_2d_view_of_3d`, an extension FRG never asks for, and the image
was made with that extension's `VK_IMAGE_CREATE_2D_VIEW_COMPATIBLE_BIT_EXT`:

@terminal renders/make.out 51-55

The validation layer (1.4.357, the course's) named both rules when the view was written into the descriptor set:
VUID-VkDescriptorImageInfo-imageView-07796 ("If imageView is a 2D view created from a 3D image, then the image must
have been created with VK_IMAGE_CREATE_2D_VIEW_COMPATIBLE_BIT_EXT set") and -descriptorType-06714 (the feature).
What happened to the call next depends on the messenger, the function the layer hands each report to. This program
makes its device with the tests' kit, whose messenger answers every error the layer reports with `VK_TRUE`
(`frg/tests/GpuDevice.hpp`), and that answer tells the layer to stop the call it reported: the write never reached the
driver. FRG's own messenger ([Lesson 10](lesson:10#step-24), Step 24) answers `VK_FALSE`, as the specification asks,
and with it a reported call goes on to the driver. So here, at the dispatch, the descriptor had never been written; the
layer named a third rule, VUID-vkCmdDispatch-None-08114 (a descriptor the shader uses must be valid), and stopped that
call too. The program puts -1 in its output before every read, and -1 as a number of 255 is -255: the -255.0 above is
that -1, untouched, so no shader wrote it. So a volume is sampled through its 3D view, and its 2D views are drawn
into.

An {{image view range|view-range|subresource range,VkImageSubresourceRange|The part of an image a view sees: an aspect, the first mip level and how many, the first [[layer]] and how many (for a 2D view of a 3D image, the first slice and how many).}}
is what a view says it sees: the aspect, the first level and how many, the first [[layer]] and how many.

## Step 6 · The rules a view must keep {background}

A view is checked against how its image was made, and there are many ways to get one wrong. Each, made through plain
`vkCreateImageView`, beside what this lesson's `ImageViewProblems` says (each VUID's last number):

@terminal renders/make.out 16-40

The validation layer here is 1.4.357, with the tests' messenger of Step 5, which answers `VK_TRUE`. Each time the
layer named a rule, it stopped the call: `vkCreateImageView` returned -1000011001, `VK_ERROR_VALIDATION_FAILED`, and no
view was made; the driver never saw it. One more, a view of no mip levels, was measured in a run of its own, and went
the same way:

@terminal renders/make.out 60-63

That protection needs two things: the validation layer, and a messenger that answers `VK_TRUE`. FRG's own messenger
answers `VK_FALSE`, so with it the broken view goes on to the driver even with the layer on: [Lesson 26](lesson:26#step-7),
Step 7, measured a driver making a view the layer had just called invalid. Without the layer nothing checks at all.
What a driver does with a view that breaks a rule Vulkan does not define, and this lesson did not measure what this
machine's driver does with these views. So the framework checks first, on every machine, with or without the validation
layer, as Lesson 45's `ResolveProblems` did for resolves.

The validation layer agrees with every line but one: a 2D view of a 3D image of one mip level, with a level count of
`VK_REMAINING_MIP_LEVELS`. The layer works "the rest" out to the one level there is, says nothing, and the view is
made. `ImageViewProblems` reads the rule as written (VUID-VkImageViewCreateInfo-image-04970: "If image was created with
VK_IMAGE_TYPE_3D and viewType is VK_IMAGE_VIEW_TYPE_2D or VK_IMAGE_VIEW_TYPE_2D_ARRAY then subresourceRange.levelCount
must be 1"): the count given is `VK_REMAINING_MIP_LEVELS`, which is not 1. A count of 1 keeps the rule under either
reading, so that is the count to give. And the SRGB line's rule is 12397 in the 1.4.357 registry; Vulkan 1.3's registry (1.3.275) has
the same case under an older number, VUID-VkImageViewCreateInfo-image-01762, which 1.4.357's no longer has.

Without the flag a slice is not a [[layer]], and a 3D image has one [[layer]]: so a 2D view of slice 1 also starts past the
last [[layer]] (06724) and ends past it (06725). When one mistake breaks two rules like that, `ImageViewProblems` and the
validation layer both report both. A count of `VK_REMAINING_MIP_LEVELS` or `VK_REMAINING_ARRAY_LAYERS` means "the
rest, from the first", so only the first is checked against the end ("all the rest"); and `levelCount` must be 1 for a
2D view of a 3D image, which the count meaning "the rest" is not, even of an image of one level (the one line above
where the layer reads it otherwise).

## Step 7 · Filling a level, layer by layer {background}

A copy between a buffer and an image names one mip level of some [[layers]], an offset and an extent in that level, and
how the buffer is laid out. To copy part of a level, `imageOffset` says where it starts: `imageOffset.z` is the first
slice of a 3D image. The usual copy is the whole level of some [[layers]], from a buffer packed tight:

@figure copy

A 3D image has one [[layer]], so its copy of a level is all of its slices at once: the extent's depth is the level's. The
tests fill an array a [[layer]] at a time, with one region a [[layer]], each region's `bufferOffset` just after the one
before, and a cube array with one region of all twelve [[layers]].

# Part 2 · Where the code goes

## Step 8 · One new file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Resources/ImageView.cpp` (new) | the nine functions of `ImageView.hpp`, and the view's deleter | 9 to 14 |

A new file, so it starts as frg/src/README.md shows every `.cpp`: the module's `Pch.hpp`, the headers of what it
uses, `using` lines for the other modules it names (here `FRG::Core` and `FRG::Devices`), and its definitions inside
the module's namespace, `FRG::Resources`. Step 9 begins it.

`ImageView.hpp` is new and given, with `ImageViewDesc`. Run `TestEngine.bat 48` (Linux: `./TestEngine.sh 48`) before
writing anything. All 19 tests wait, for ten functions:

@terminal sim/step-0.txt 44-61

(The `MakeBufferImageCopy` line runs on to the right: its last parameter is the `VkDeviceSize`, "unsigned long" on
Linux.) Ten of the tests need no GPU; nine need one.

# Part 3 · Build it

## Step 9 · The size of a level {quick} `VkExtent3D MipExtent(VkExtent3D extent, uint32_t level) noexcept;   VkExtent3D ExtentOf(const ImageDesc& image) noexcept;`

@job
The new file `frg/src/Resources/ImageView.cpp` starts here, with two small functions that Steps 10 and 11 use.
`MipExtent` gives the size of one mip level of an image: its width, height and depth at `level`. `ExtentOf` gives an
`ImageDesc`'s size as one `VkExtent3D`, width, height and depth together. Neither can fail.

@idea
1. **A new file, in its module.** `ImageView.cpp` goes in `frg/src/Resources`, so it starts as every `.cpp` of FRG
   does (frg/src/README.md): the module's `Pch.hpp` first, then the headers of what it uses, then `using` lines for the
   other modules it names (`FRG::Core` for `Result` and the log, `FRG::Devices` for the device and its features), and
   its definitions inside the module's namespace, `FRG::Resources`. Its log category is `Image`, the category of Lesson
   26's `Image.cpp`: Step 12's refusals are logged under it, so one [[filter]] shows both.
2. **A level halves every dimension the image has.** The specification's "Image Mip Level Sizing" halves each
   dimension on its own, rounded down, and never below 1. So a 3D image's levels get thinner as well as smaller (Step
   2's table), and a 2D image's depth of 1 stays 1. One small rule, applied to the width, the height and the depth, is
   the whole of `MipExtent`.
3. **Shifting is halving, up to a point.** Shifting a number right by `level` halves it `level` times, rounding down.
   But shifting a 32-bit number by 32 or more is undefined in C++; every such level is 1 in every dimension anyway, so
   it is answered without a shift.
4. **Three numbers together.** `ImageDesc` keeps the depth apart from its 2D extent (Lesson 26), while copies and
   `MipExtent` want all three: `ExtentOf` puts them in one `VkExtent3D`, which Steps 10 and 11 hand to `MipExtent`.

@plan
1. Start `frg/src/Resources/ImageView.cpp` as frg/src/README.md shows: the module's `Pch.hpp`, then
   `Resources/ImageView.hpp` and the headers of what the file uses; `using` lines for `FRG::Core` and `FRG::Devices`;
   and everything this lesson writes inside the namespace `FRG::Resources`.
2. At the top of the namespace, give the file its log category with `FRG_LOG_CATEGORY_FILE`, named `Image`.
3. `MipExtent`: for each of the width, the height and the depth, the value is `1u` when the level is `32u` or more;
   otherwise the number shifted right by the level, or `1u` if that is smaller. Return the three as a `VkExtent3D`.
4. `ExtentOf`: return a `VkExtent3D` of the description's extent width, its extent height, and its depth.

@rules
each of width, height and depth is halved once per level, rounded down, and never below 1 | "Image Mip Level Sizing" in the specification. The test walks a 256 by 64 by 16 image through ten levels, down to 1 by 1 by 1 and past it, and halves 5 by 3 by 7 once to 2 by 1 by 3. Leaving the depth alone, or letting a dimension reach 0, fails it (renders/mutations.out).
a level of 32 or more is 1 in every dimension | shifting a 32-bit number by 32 or more is undefined in C++, and every such level is 1 in every dimension anyway. The test asks for levels 32 and 40; shifting by the level's low five bits instead is caught (renders/mutations.out).
`ExtentOf` is `image.extent.width`, `image.extent.height` and `image.depth` | `ImageDesc` keeps the depth apart from the 2D extent (Lesson 26); the test reads all three back. The depth lost is caught (renders/mutations.out).
the file has its log category, `FRG_LOG_CATEGORY_FILE(Image)`, inside `namespace FRG::Resources` at the top | a refusal (Step 12) is logged under Image, the category of Lesson 26's `Image.cpp`, so one [[filter]] shows both. Step 12's test checks the category; the refusal logged without it is caught (renders/mutations.out).

@checks

@hint
`v >> level` halves `v` `level` times, rounding down; `std::max(1u, ...)` keeps it at 1 or more. A small lambda that
does this for one number, called three times, keeps the three dimensions the same. Both functions are `noexcept`, as
the header says.

@pseudo
MipExtent(extent, level):
    half(v) = 1 if level >= 32, else the larger of 1 and v >> level
    return { half(width), half(height), half(depth) }

ExtentOf(image):
    return { image.extent.width, image.extent.height, image.depth }

@mine

@seen Two: the mip sizes, and the extent.

## Step 10 · The rules {think} `std::vector<std::string> ImageViewProblems(const ImageDesc& image, const ImageViewDesc& view, const Devices::DeviceFeatures& enabled);`

@job
`ImageViewProblems` lists every rule of this lesson's list that a view would break: the type, the cube, the slices,
the levels, the [[layers]], the samples and the format. It is given how its image was made (the `ImageDesc`), the view
asked for (the `ImageViewDesc`), and the features the device enabled. Each broken rule is one sentence that ends with
its VUID; an empty list means the view keeps every rule on the list. Vulkan has more that it does not check: the usage
an image needs before it can have a view at all ([Lesson 26](lesson:26#step-7), Step 7), the format's features, the
aspect. It calls no Vulkan function and needs no GPU, so the tests can try every mistake of Step 6 without one.

@idea
1. **A list, not a verdict.** Every rule is checked on its own, never with `else`: a view broken twice gets both
   sentences, as the validation layer gives both (Step 6), so it is fixed once. Each sentence ends with its VUID, so the
   reader can look the rule up. There is no Vulkan call and no GPU, so the tests can try every mistake of Step 6
   without one; the device's features come in as a plain `DeviceFeatures` for the same reason.
2. **The type first.** The view type against the image type, by the specification's compatibility table (1D and
   1D_ARRAY of 1D; 2D and 2D_ARRAY of 2D or 3D; CUBE and CUBE_ARRAY of 2D; 3D of 3D). Then what a cube needs: the
   image's `VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT`, and for a CUBE_ARRAY also the device's `imageCubeArray` feature
   (Step 4). Then what a 2D or 2D_ARRAY view of a 3D image needs: `VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT` (Step 5).
   Two small [[helpers]] turn the two types into their names for the sentences.
3. **The levels, each end on its own.** The first level must be inside the image; a count of 0 is a rule of its own;
   and the last level, the first plus the count less one, must be inside too. `VK_REMAINING_MIP_LEVELS` means "the
   rest, from the first", which can never end past the end, so the last level is checked only for a count given. A 2D
   view of a 3D image sees exactly one level, and that rule is about `levelCount` itself: "the rest" is not 1, even of
   an image of one level.
4. **[[Layers]] of what?** For a 2D or 2D_ARRAY view of a 3D image made with the flag, the "[[layers]]" are the image's slices
   at the view's first level: the depth `MipExtent` gives there (Step 9), from `ExtentOf` the image. Otherwise they are
   the image's array [[layers]]. Then the same two ends as for the levels, with the slice rules or the [[layer]] rules.
5. **How many each type sees.** 1D, 2D and 3D views see one [[layer]], CUBE six, CUBE_ARRAY a multiple of six. These rules
   are about the number a count stands for, so `VK_REMAINING_ARRAY_LAYERS` is worked out: the [[layers]] from the first to
   the end, or 0 when the first is already past it. Each rule has two VUIDs, one for a count given and one for "the
   rest".
6. **Samples, then format.** A multisampled image has only 2D and 2D_ARRAY views (Going deeper). A view in a format
   other than its image's needs `VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT`; the sentence names both formats with `NameOf`
   ([Lesson 05](lesson:5#step-16), Step 16: `Core/VkNames.hpp`'s name of a format, as text), because a name tells the
   reader which format and a number does not.

@figure problems_flow

@plan
1. Make an empty list of sentences, and the view type's name as a string (a helper with a `switch`: `"1D"`, `"2D"`,
   `"3D"`, `"CUBE"`, `"1D_ARRAY"`, `"2D_ARRAY"`, `"CUBE_ARRAY"`), so that it can be joined to other text. Each check
   below that finds a rule broken adds that rule's sentence, from the rules, in this order.
2. The type. If the view type is not one the image type allows (a helper holding the table), add 01021's sentence,
   with the image type's name from a second helper. If the view is CUBE or CUBE_ARRAY and the image's flags lack
   `VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT`, add 01003's. If it is CUBE_ARRAY and the features' `imageCubeArray` is false,
   add 01004's. If the image is 3D and the view 2D or 2D_ARRAY (a view of slices) and the image's flags lack
   `VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT`, add 06728's for 2D or 06723's for 2D_ARRAY.
3. The levels. A first level at or past the image's level count: 01478's. A level count of `0u`: 01720's. A count
   that is neither `VK_REMAINING_MIP_LEVELS` nor `0u` and whose last level is past the end: 01718's (a third helper
   writes "first to last"). A view of slices whose level count is not `1u`: 04970's.
4. What the [[layers]] are counted against: for a view of slices of an image made with the flag, the depth `MipExtent`
   gives at the view's first level; otherwise the image's array [[layers]]. Then the number of [[layers]] the view sees: its
   count, or for `VK_REMAINING_ARRAY_LAYERS` the number from the first [[layer]] to the end, `0u` if the first is past it.
5. The [[layers]]' ends. A first [[layer]] at or past that number: 02724's (slices) or 06724's ([[layers]]). A count that is not
   `VK_REMAINING_ARRAY_LAYERS`, and is `0u` or ends past that number: 02725's or 06725's.
6. How many each type sees, from the worked-out number: a 1D, 2D or 3D view of not `1u`, 04973's (04974's when the
   count was `VK_REMAINING_ARRAY_LAYERS`); a CUBE of not `6u`, 02960's (02962's); a CUBE_ARRAY of not a multiple of
   `6u`, 02961's (02963's).
7. Samples and format. An image of more than one sample and a view that is not 2D or 2D_ARRAY: 04972's. A view format
   that is not `VK_FORMAT_UNDEFINED` and not the image's, on an image without `VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT`:
   12397's, both formats named with `NameOf`. Return the list.

@rules
== the sentences
every message ends with its whole VUID in brackets, as `(VUID-VkImageViewCreateInfo-image-01003)`; the full names are in the rules below | the tests find a rule by its number followed by `)`, and the reader can look the whole name up. Several tests also check the order of the messages, so they are pushed in the order of these rules. A VUID written without its brackets, and 01004's sentence pushed before 01003's, are each caught (renders/mutations.out).
== the type
not compatible: `a TYPE view cannot be made of a IMAGETYPE image (VUID-VkImageViewCreateInfo-subResourceRange-01021)`, TYPE being `1D`, `2D`, `3D`, `CUBE`, `1D_ARRAY`, `2D_ARRAY` or `CUBE_ARRAY` and IMAGETYPE `1D`, `2D` or `3D` | the view type compatibility table, Step 6's first line: 1D and 1D_ARRAY of 1D; 2D and 2D_ARRAY of 2D or 3D; CUBE and CUBE_ARRAY of 2D; 3D of 3D. The test reads "a 3D view cannot be made of a 2D image", and checks the type rule comes first for a CUBE view of a 3D image. Note the capital R in `subResourceRange`: that is the VUID's own spelling.
a CUBE or CUBE_ARRAY view of an image without `VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT`: `a TYPE view needs an image made with VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT (VUID-VkImageViewCreateInfo-image-01003)` | a cube is six [[layers]] of an image made to be one (Step 4).
a CUBE_ARRAY view when `enabled.imageCubeArray` is false: `a CUBE_ARRAY view needs the imageCubeArray feature: DeviceBuilder::SetImageCubeArray(true) (VUID-VkImageViewCreateInfo-viewType-01004)` | only a CUBE_ARRAY needs the feature (Lesson 26, Step 21); a CUBE view with the feature off breaks nothing, and the test checks both. The message names the setter, which the test looks for, so the reader knows the fix. With neither the flag nor the feature, 01003 comes before 01004.
a 2D or 2D_ARRAY view of a 3D image without `VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT`: `a TYPE view of a 3D image needs an image made with VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT`, then `(VUID-VkImageViewCreateInfo-image-06728)` for 2D and `(VUID-VkImageViewCreateInfo-image-06723)` for 2D_ARRAY | two rules, one for each view type; swapping their numbers fails the slices test (renders/mutations.out). The validation layer 1.4.357 reports both too (Step 6), but only while it is on.
== the levels
the levels, each on its own: the first at or past `mipLevels` is `the view starts at mip level B; the image has N (VUID-VkImageViewCreateInfo-subresourceRange-01478)`; a count of 0 is `the view sees no mip levels (VUID-VkImageSubresourceRange-levelCount-01720)` | 01720 is a rule of `VkImageSubresourceRange`, so its VUID names that structure.
a count that is neither `VK_REMAINING_MIP_LEVELS` nor 0, and whose last level is past the end: `the view sees mip levels F to L; the image has N (VUID-VkImageViewCreateInfo-subresourceRange-01718)`, F to L being the first and the last level the view sees | "the rest" never ends past the end, and Step 6 measured that the validation layer reports the first alone; the test asks for the rest from level 3 of 3 and expects only 01478. A count of 0 is 01720's, not this rule's. The first and the last are checked each on its own, so a first level of 3 (count 1) in an image of 3 breaks both 01478 and this rule, and the test expects both, 01478 first.
a 2D or 2D_ARRAY view of a 3D image whose `levelCount` is not 1: `a TYPE view of a 3D image sees one mip level, not C (VUID-VkImageViewCreateInfo-image-04970)`, C the count or `VK_REMAINING_MIP_LEVELS` | 04970's rule is about `levelCount` itself, so `VK_REMAINING_MIP_LEVELS` is not worked out: it is not 1, even of an image of one level, and the test checks exactly that. The validation layer 1.4.357 works it out there and says nothing (Step 6); a count of 1 keeps the rule either way. This rule holds with or without the flag.
== the [[layers]]
what the view's [[layers]] are counted against: the slices at `baseMipLevel` (`MipExtent(ExtentOf(image), baseMipLevel).depth`) for a 2D or 2D_ARRAY view of a 3D image made with `2D_ARRAY_COMPATIBLE`; `arrayLayers` otherwise | a 2D view of a 3D image sees slices of one level: 4 slices at level 0 are 2 at level 1, and the test checks slices 1 and 2 at level 1 break the rule, and slice 0 at level 2 does not. Without the flag a slice is not a [[layer]], and a 3D image has one [[layer]]: so a 2D view of slice 1 breaks 06728, 06724 and 06725, in that order (Step 6).
a first [[layer]] at or past that number: `the view starts at WHAT B; HAS`, then `(VUID-VkImageViewCreateInfo-image-02724)` for slices and `(VUID-VkImageViewCreateInfo-image-06724)` for [[layers]] | WHAT is `slice` or `layer`; HAS is `the 3D image has N slices at mip level L` for slices, and `the image has N` for [[layers]]. The tests read "2 slices at mip level 1" and "the view sees [[layers]] 2 to 4; the image has 4". The first [[layer]] not checked is caught (renders/mutations.out).
a [[layer]] count that is not `VK_REMAINING_ARRAY_LAYERS`, and is 0 or ends past that number: `the view sees WHATs F to L; HAS` (or `WHATs none` for 0), then `(VUID-VkImageViewCreateInfo-subresourceRange-02725)` for slices and `(VUID-VkImageViewCreateInfo-subresourceRange-06725)` for [[layers]] | 06725's own text says a count must be non-zero, so a count of 0 is one of its breaks; and the first and the last are checked apart, so a view that starts past the end breaks both, as the validation layer reports both (Step 6). For "the rest" only the first is checked.
== how many [[layers]] each type sees
for the counting rules below, `VK_REMAINING_ARRAY_LAYERS` is worked out: the number from the first [[layer]] to the end, or 0 when the first is already past it | the rules about how many [[layers]] a type sees are about the number it stands for. Taking "the rest" as 1 refuses valid views of the rest, and fails three tests (renders/mutations.out).
1D, 2D and 3D views see one [[layer]]: `a TYPE view sees one layer, not N`, with `(VUID-VkImageViewCreateInfo-imageViewType-04973)`, or `-04974)` when the count was `VK_REMAINING_ARRAY_LAYERS` | each rule has one VUID for a count given and one for "the rest", and the tests tell them apart: a 2D view of 2 [[layers]] is 04973, of the remaining 2 is 04974. 04974 never given is caught (renders/mutations.out).
CUBE sees 6: `a CUBE view sees 6 layers, not N (VUID-VkImageViewCreateInfo-viewType-02960)`, `-02962)` for "the rest"; CUBE_ARRAY a multiple of 6: `a CUBE_ARRAY view sees a multiple of 6 layers, not N (VUID-VkImageViewCreateInfo-viewType-02961)`, `-02963)` for "the rest" | 0 is a multiple of 6: a CUBE_ARRAY of the rest from [[layer]] 12 of 12 breaks only 06724, as the test expects.
== samples and format
an image of more than 1 sample, and a view that is not 2D or 2D_ARRAY: `an image of S samples has only 2D and 2D_ARRAY views, not TYPE (VUID-VkImageViewCreateInfo-image-04972)`, S the count | a multisampled image is read sample by sample and never filtered (Going deeper). The test's CUBE view of a 4-sample image breaks 01003 and 04972, in that order.
a view format that is not `VK_FORMAT_UNDEFINED` and not the image's, on an image without `VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT`: `the view's format VIEW is not the image's IMAGE, and the image was not made with VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT (VUID-VkImageViewCreateInfo-image-12397)`, the formats by `NameOf` | `VkNames.hpp`'s names (Lesson 05): "VK_FORMAT_R8G8B8A8_SRGB" tells the reader which format; a number does not. The test looks for that name; UNDEFINED means the image's own format, and an SRGB view of a mutable UNORM image is valid.

@checks

@hint
Four [[helpers]] in an unnamed namespace keep the function readable: the two type names (each returning a `const char*`, by a
`switch` or a chain of `?:`), `Compatible(viewType, imageType)` for the table, and `Range(first, count)` giving "first to last",
the last being `first + count - 1`. `"a " + type` compiles only when `type` is a `std::string`: two `const char*`
cannot be added, so make the view's name a `std::string` once at the top. `std::to_string` turns the numbers into text,
and `static_cast<uint32_t>(image.samples)` is the sample count, `VK_SAMPLE_COUNT_4_BIT` being 4. `std::string(NameOf(f))`
makes a format's name addable too.

@pseudo
problems = empty;  T = the view type's name;  r = view.range
-- the type
if not Compatible(view.type, image.type):          ...01021
cube = view is CUBE or CUBE_ARRAY
if cube and image lacks CUBE_COMPATIBLE:           ...01003
if CUBE_ARRAY and not enabled.imageCubeArray:      ...01004
ofSlices  = image is 3D and view is 2D or 2D_ARRAY
sliceable = image has 2D_ARRAY_COMPATIBLE
if ofSlices and not sliceable:     2D: ...06728, 2D_ARRAY: ...06723
-- the levels
if r.baseMipLevel >= image.mipLevels:              ...01478
if r.levelCount == 0:                              ...01720
if levelCount is not REMAINING and not 0
   and baseMipLevel + levelCount > mipLevels:      ...01718
if ofSlices and levelCount != 1:                   ...04970
-- the layers
slices = ofSlices and sliceable
have = MipExtent(ExtentOf(image), r.baseMipLevel).depth if slices,
       else image.arrayLayers
remaining = (r.layerCount == REMAINING_ARRAY_LAYERS)
layers = r.layerCount if not remaining,
         else have - baseArrayLayer if baseArrayLayer < have, else 0
if baseArrayLayer >= have:          slices: ...02724, layers: ...06724
if not remaining and (layerCount == 0
   or baseArrayLayer + layerCount > have):
                                    slices: ...02725, layers: ...06725
-- how many each type sees
if view is 1D, 2D or 3D and layers != 1:   remaining ? 04974 : 04973
if CUBE and layers != 6:                   remaining ? 02962 : 02960
if CUBE_ARRAY and layers % 6 != 0:         remaining ? 02963 : 02961
-- samples and format
if image.samples != 1 and view not 2D or 2D_ARRAY: ...04972
if view.format not UNDEFINED, not image.format,
   and image lacks MUTABLE_FORMAT:                 ...12397
return problems
(each "...NNNNN" line pushes that rule's sentence, from the rules)

@mine

@seen Eight: a valid view of every type passes, and each kind of broken rule is found with its VUID.

## Step 11 · The create info, and the copy of a level {quick} `VkImageViewCreateInfo MakeViewCreateInfo(VkImage image, const ImageDesc& imageDesc, const ImageViewDesc& view) noexcept;   VkBufferImageCopy MakeBufferImageCopy(const ImageDesc& image, uint32_t mipLevel, uint32_t baseLayer, uint32_t layerCount, VkDeviceSize bufferOffset = 0u) noexcept;`

@job
Two translations into Vulkan's structures. `MakeViewCreateInfo` turns an `ImageViewDesc`, for a given image, into the
`VkImageViewCreateInfo` that `vkCreateImageView` reads. `MakeBufferImageCopy` makes the one region that copies a whole
mip level of some [[layers]] from a buffer packed tight (Step 7). Neither checks anything: `ImageViewProblems` does that.

@idea
1. **A copy of the description.** A view's description already says almost everything `vkCreateImageView` needs, the
   type, the swizzle and the range, so the create info is a value-initialised structure filled field by field from it.
2. **The one choice: the format.** `VK_FORMAT_UNDEFINED` in an `ImageViewDesc` means "the image's own" (the header's
   comment on the field), so then the create info takes the image description's format. Another format needs
   `MUTABLE_FORMAT`, which Step 10 checks: this function checks nothing.
3. **The usual copy.** The whole of one level, from the image's corner, for the [[layers]] asked: the copy most code makes
   (Step 7's figure). The buffer is packed tight, rows of the level's width with no gap, then the next slice or [[layer]]:
   a row length and an image height of 0 say exactly that.
4. **The level's size.** `MipExtent` of `ExtentOf` the image (Step 9), at that level. For a 3D image the depth is the
   level's, so one region copies every slice of the level at once.
5. **The image's aspect.** The `ImageDesc`'s aspect, which `SetFormat` set from the format (Lesson 26): colour, or depth
   for a depth format. A depth-stencil format's aspect is both, and a copy region may name only one, so such an image is
   copied one aspect at a time, with regions set by hand (the header says so).

@plan
1. `MakeViewCreateInfo`: a value-initialised `VkImageViewCreateInfo` with the sType
   `VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO`, the image given, and the view's type, components and range.
2. Its format: the image description's when the view's is `VK_FORMAT_UNDEFINED`, the view's otherwise. Return it.
3. `MakeBufferImageCopy`: a value-initialised `VkBufferImageCopy` with the buffer offset given, and a buffer row length
   and a buffer image height of `0u`.
4. Its image subresource: the image description's aspect, the level, the first [[layer]] and the [[layer]] count given.
5. Its image offset all `0`, and its image extent `MipExtent` of `ExtentOf` the image, at the level. Return it.

@rules
the create info is value-initialised, with its `sType`, `image`, `viewType = view.type`, `components = view.components` and `subresourceRange = view.range` | the test checks each, and that `pNext` is null, which a value-initialised structure gives. Dropping the components was tried: the test catches it (renders/mutations.out).
the format is the view's, or `imageDesc.format` when the view's is `VK_FORMAT_UNDEFINED` | a view almost always has its image's format; another needs `MUTABLE_FORMAT` (Step 10's rule 12397). The test checks both: UNDEFINED gives the image's `R8_UNORM`, `R8_UINT` stays `R8_UINT`. Passing UNDEFINED on to Vulkan fails it and, from Step 12, three GPU tests as well (renders/mutations.out).
the copy's `bufferOffset` is as given; `bufferRowLength` and `bufferImageHeight` are 0 | "If either of these values is zero, that aspect of the buffer memory is considered to be tightly packed according to the imageExtent": each row as wide as the level, then the next, then the next slice or [[layer]]. The test checks an offset of 256; the array test (Step 12) fills a [[layer]] at a time, each region's offset just after the one before; a dropped offset fails both (renders/mutations.out).
`imageSubresource` is `{image.aspect, mipLevel, baseLayer, layerCount}` | the aspect `SetFormat` set from the format (Lesson 26): colour, or depth for a depth format, which the test checks. A depth-stencil format's is both, and a copy names one (VUID-VkBufferImageCopy-aspectMask-09103): copy each aspect with a region of its own, setting `imageSubresource.aspectMask` yourself.
`imageOffset` is 0 and `imageExtent` is `MipExtent(ExtentOf(image), mipLevel)` | the whole level, the copy most code makes; a part of a level is a region of its own, by hand. For a 3D image the extent's depth is the level's, every slice at once: the test copies level 1 of a 16 by 16 by 8 volume and expects 8 by 8 by 4.

@checks

@hint
Both functions fill a structure made with `{}` and return it. `VkImageSubresourceLayers` takes its four members in the
order aspect, mip level, base [[layer]], [[layer]] count, so a braced list fills it. `imageOffset` is a `VkOffset3D` of three
`int32_t`.

@pseudo
MakeViewCreateInfo(image, imageDesc, view):
    info = zeroed, sType = IMAGE_VIEW_CREATE_INFO, image
    viewType = view.type
    format = imageDesc.format if view.format is UNDEFINED,
             else view.format
    components = view.components;  subresourceRange = view.range
    return info

MakeBufferImageCopy(image, mipLevel, baseLayer, layerCount, offset):
    copy = zeroed;  bufferOffset = offset
    bufferRowLength = 0, bufferImageHeight = 0      (packed)
    imageSubresource = { image.aspect, mipLevel, baseLayer, layerCount }
    imageOffset = { 0, 0, 0 }
    imageExtent = MipExtent(ExtentOf(image), mipLevel)
    return copy

@mine

@seen Thirteen: the create info, the copy, and the GPU tests that need no view of their own: a 1D image, a volume
filled whole and blended, and a cube array filled with one copy of its twelve [[layers]]. The array waits for Step 12: it
samples a view of one [[layer]] too.

## Step 12 · A view of your own {quick} `static Core::Result<ImageView> Create(const Devices::Device& device, VkImage image, const ImageDesc& imageDesc, const ImageViewDesc& view);   VkImageView Handle() const noexcept;`

@job
`ImageView::Create` makes a view of an image someone else owns: the `VkImage`, the `ImageDesc` it was made from, and
the view wanted. A view that breaks a rule of Step 10's list is refused before Vulkan sees it, with one `InvalidArgument`
that lists each of those it breaks. A valid view is made, named if it has a name, and owned: `ViewDeleter`, the function `UniqueHandle`
calls, destroys it. `Handle` gives the `VkImageView`.

@idea
1. **The rules come first.** Step 6 measured it: the validation layer stopped every broken view it saw but one, and
   only because it was on and the tests' messenger answered `VK_TRUE`. FRG's own messenger answers `VK_FALSE`, and then a
   reported view goes on to the driver; without the layer nothing checks at all, and Vulkan does not ask a driver to
   check. So `Create` asks Step 10's `ImageViewProblems` first,
   with the features the device really enabled: `EnabledFeatures()` ([Lesson 10](lesson:10#step-28), Step 28) gives
   the features it was created with. The same refusal then happens on every machine, with or without the layer.
2. **One refusal for every problem.** All the problems go into one `InvalidArgument` error, a line each, so a view
   broken twice is fixed once. The text names the view when it has a debug name, and says how many rules it breaks.
   It is logged once, under the file's category, `Image` (Step 9), and returned: Vulkan is not called.
3. **Then Vulkan.** Only a view with no problems reaches `vkCreateImageView`, through Step 11's create info. A failure
   there is Vulkan's: logged once where it is found and returned, FRG's rule since [Lesson 10](lesson:10#step-6).
4. **Owned like every object FRG makes.** The handle goes into the view's `UniqueHandle` ([Lesson 01](lesson:1)) with a
   `ViewDeleter` that knows the device; `UniqueHandle` moves the handle, so the moves are the header's `= default`. The
   deleter destroys the view only when it has both a device and a handle.
5. **Named, if it has a name.** The device's `SetObjectName` ([Lesson 15](lesson:15#step-11), Step 11) gives the view
   its debug name, which then shows in the layer's messages and in RenderDoc.
6. **Not the image's owner.** An `ImageView` holds only its view: the image is an `Image`'s, or a swapchain's, and must
   outlive the view (the header). And the image's description comes in as a parameter because the rules are about how
   the image was made, which a `VkImage` handle does not say.

@plan
1. `ViewDeleter::operator()`: if both the handle and the deleter's device (its `owner`) are set, destroy the view
   with `vkDestroyImageView`. `Handle()`: the handle the view's `UniqueHandle` holds.
2. `Create`: ask `ImageViewProblems` with the image's description, the view, and the device's `EnabledFeatures()`.
3. If there are problems, write the text: `"the image view"`, then, when the view has a debug name, a space and the
   name in single quotes; then `" breaks "`, the number of problems, and `" rule:"` for one or `" rules:"` for more;
   then each problem, after a line break and two spaces. Make an `Error` with `ErrorCode::InvalidArgument` and that
   text, log it once with `LogError()` in the file's category, and return it.
4. Otherwise make the create info with `MakeViewCreateInfo`, and call `vkCreateImageView` with the device's handle. If
   the result is negative, make an `Error` with `ErrorCode::VulkanCallFailed`, the name `"vkCreateImageView"` and the
   result, log it the same way, and return it.
5. Make an `ImageView`, and put the handle into its `UniqueHandle` with a `ViewDeleter` holding the device's handle.
6. If the view has a debug name, name the handle with the device's `SetObjectName` and `VK_OBJECT_TYPE_IMAGE_VIEW`.
   Return the view.

@rules
the rules are asked with `device.EnabledFeatures()` before any Vulkan call, and any problem is a refusal | the same refusal happens everywhere, with or without the validation layer, naming every rule of Step 10's list it breaks. A `Create` that skips them fails the test, which hands it a broken CUBE view (renders/mutations.out).
a refusal is one `Error(ErrorCode::InvalidArgument, TEXT)`, TEXT being `the image view 'NAME' breaks N rules:` (`rule:` for one; no `'NAME'` and its space when `view.debugName` is empty), then each problem on a line of its own, after a line break and two spaces | the test refuses a view named `faces` that breaks two rules, and checks the text starts with `the image view 'faces' breaks 2 rules:` and holds 01003 and 02960.
the refusal is logged once, with `LogError() << LogCategory()`, and returned | the test counts one Error record, and checks its category is `Image` (Step 9's `FRG_LOG_CATEGORY_FILE(Image)`).
a failed `vkCreateImageView` (a negative result) is `Error(ErrorCode::VulkanCallFailed, "vkCreateImageView", result)`, logged and returned | the house rule since Lesson 10: which call failed, and with what result. No test can make a valid view fail: without the log line every test passes (renders/mutations.out), so this is checked only by reading it.
the handle goes into the view's `UniqueHandle` with `ViewDeleter{device.Handle()}`, and `Handle()` returns it | the test needs a handle that is not null, before and after a move (the moves are the header's `= default`). A `Handle()` that returns null is caught (renders/mutations.out).
the deleter calls `vkDestroyImageView` only when it has both a device and a handle | a deleter with no device (a default-made one) must not call Vulkan: `vkDestroyImageView` needs a valid device (`VUID-vkDestroyImageView-device-parameter`); a null handle would be allowed (`VUID-vkDestroyImageView-imageView-parameter`), but there is nothing to destroy. A deleter that destroys nothing fails three tests (renders/mutations.out). `UniqueHandle` calls its deleter only when it holds a handle, so no test reaches the guard: without it every test passes (renders/mutations.out), and it is checked only by reading it.
a view with a `debugName` is named with `device.SetObjectName(VK_OBJECT_TYPE_IMAGE_VIEW, ...)` | the name shows in the layer's messages and RenderDoc (Lesson 15, Step 11). Whether it reaches Vulkan no test can see: without the call every test passes (renders/mutations.out), so it is checked only by reading it.

@checks

@hint
`ImageView`'s constructor is private, but `Create` is a member, so `ImageView out;` and `out.view_` work there.
`std::to_string(problems.size())` gives N. `SetObjectName` takes the handle as `reinterpret_cast<uint64_t>(handle)`: on
a 64-bit system a `VkImageView` is a pointer, and `static_cast` will not turn a pointer into a number (Lesson 15).

@pseudo
ViewDeleter(handle): if handle and owner: vkDestroyImageView(owner,
                     handle)
Handle: the UniqueHandle's handle

Create(device, image, imageDesc, view):
    problems = ImageViewProblems(imageDesc, view,
                                 device.EnabledFeatures())
    if problems is not empty:
        text = "the image view" + (" 'NAME'" if named) + " breaks "
               + N + (" rule:" if N is 1, else " rules:")
        for each problem: text += "\n  " + problem
        error = Error(InvalidArgument, text)
        log it with LogError() << LogCategory(); return it
    info = MakeViewCreateInfo(image, imageDesc, view)
    result = vkCreateImageView(device, info) into handle
    if result < 0:
        error = Error(VulkanCallFailed, "vkCreateImageView", result)
        log it; return it
    out = an ImageView: view_ = handle with ViewDeleter{device}
    if view.debugName is not empty:
        device.SetObjectName(IMAGE_VIEW, handle as uint64_t, the name)
    return out

@mine

@seen Sixteen: a broken view refused with its rules and a valid one made, a [[layer]] of an array sampled alone, and a
slice of a volume drawn into.

## Step 13 · An upload, recorded {quick} `void RecordBufferToImage(VkCommandBuffer commandBuffer, VkBuffer buffer, VkImage image, const ImageDesc& desc, VkImageLayout finalLayout);`

@job
Records the three commands every texture upload makes. The image goes into `TRANSFER_DST_OPTIMAL`; a buffer is copied
into level 0 of every [[layer]]; the image goes into the layout it is used in next, `finalLayout`. It only records: the
caller submits, and keeps the buffer alive until the GPU is done. A `finalLayout` of `UNDEFINED` or `PREINITIALIZED` is
the caller's bug: reported, and nothing recorded.

@idea
1. **Three commands, every time.** Every textured app records them. A helper says them once, and is tested once. Apps
   still record everything else themselves.
2. **From UNDEFINED.** The old contents are about to be overwritten. So the first barrier starts at `UNDEFINED`, and the
   GPU may throw them away. It [[moves]] the whole image: every level waits in `TRANSFER_DST_OPTIMAL`, ready for a mip
   chain (Step 14).
3. **The copy is Step 11's.** `MakeBufferImageCopy(desc, 0, 0, desc.arrayLayers)`: level 0, every [[layer]], the buffer
   packed tight from offset 0.
4. **Ask before recording.** Lesson 26's `ComputeBarrierMasks` says whether the [[move]] from `TRANSFER_DST_OPTIMAL` to
   `finalLayout` is valid. Asked first, a bug records nothing at all, not half an upload.
5. **No barrier to where it already is.** With `finalLayout` `TRANSFER_DST_OPTIMAL`, the start of a mip chain, the image
   is already there: no second barrier.

@plan
1. Ask `ComputeBarrierMasks` whether the [[move]] from `TRANSFER_DST_OPTIMAL` to `finalLayout` is valid. If not:
   `AssertionFailed` with Lesson 26's condition and message, then return.
2. `TransitionImage` through `desc.aspect`, from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`.
3. The region: `MakeBufferImageCopy` of `desc`, at level `0u`, from [[layer]] `0u`, for `desc.arrayLayers` [[layers]].
   Record `vkCmdCopyBufferToImage` with it, the image in `TRANSFER_DST_OPTIMAL`.
4. Unless `finalLayout` is `TRANSFER_DST_OPTIMAL`: `TransitionImage` from `TRANSFER_DST_OPTIMAL` to `finalLayout`.

@rules
the first barrier is the whole image, from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, through `desc.aspect` | the header: the copy needs level 0 in `TRANSFER_DST_OPTIMAL`, and Step 14 needs every level there. The test runs with synchronization validation on, so a barrier left out is an error, not luck.
the copy is `MakeBufferImageCopy(desc, 0u, 0u, desc.arrayLayers)` | level 0 of every [[layer]]. The test uploads two [[layers]] and reads both back. A [[layer]] count of 1 left the second [[layer]] empty and failed it (`renders/p8-mutations.out`).
the last barrier goes to `finalLayout`, and is left out when `finalLayout` is `TRANSFER_DST_OPTIMAL` | the header. The test asks for `TRANSFER_SRC_OPTIMAL` and copies out of it; Step 14's test asks for `TRANSFER_DST_OPTIMAL`.
an invalid `finalLayout`: an assertion, and nothing recorded | the header. The test asks for `UNDEFINED` under `ExpectAssertions`. It expects one assertion, and no validation error.

@checks The upload's test and the next step's run with synchronization validation, which is part of the validation layer:
where the layer is not installed, they are skipped, and say why. One more test starts passing here, for three functions
you do not write: `Commands/Recording.hpp` gives them whole. `RecordClearColorImage` records `vkCmdClearColorImage`,
`RecordClearDepthStencilImage` records `vkCmdClearDepthStencilImage`, and `RecordBlit` records `vkCmdBlitImage`, one
region. Each asserts the layouts its command needs, and records nothing when one is wrong. The depth clear also
asserts that its aspect is depth, stencil or both. Whether a format can be blitted, or filtered linearly, stays yours to ask (Lesson 50). The
test needs your views and your upload: it blits from an image filled by `RecordBufferToImage`, and reads every level
back with `MakeBufferImageCopy`. It runs with synchronization validation too.

@hint
Lesson 26's `TransitionImage` takes an aspect for the whole image. `vkCmdCopyBufferToImage` takes the buffer, the image,
the image's layout, a count of regions and a pointer to them.

@pseudo
RecordBufferToImage(commandBuffer, buffer, image, desc, finalLayout):
    if not ComputeBarrierMasks(TRANSFER_DST_OPTIMAL, finalLayout).valid:
        AssertionFailed("a layout an image can move into",
                        "a transition to UNDEFINED or PREINITIALIZED")
        return                               (nothing recorded)
    TransitionImage(commandBuffer, image, desc.aspect,
                    UNDEFINED, TRANSFER_DST_OPTIMAL)
    region = MakeBufferImageCopy(desc, 0, 0, desc.arrayLayers)
    vkCmdCopyBufferToImage(commandBuffer, buffer, image,
                           TRANSFER_DST_OPTIMAL, 1, &region)
    if finalLayout is not TRANSFER_DST_OPTIMAL:
        TransitionImage(commandBuffer, image, desc.aspect,
                        TRANSFER_DST_OPTIMAL, finalLayout)

@mine

@seen Eighteen: the upload, both [[layers]] read back as they were written, and the test of `Recording.hpp`.

## Step 14 · A mip chain, recorded {think} `void RecordMipChain(VkCommandBuffer commandBuffer, VkImage image, const ImageDesc& desc, VkImageLayout finalLayout);`

@job
Records the rest of a 2D image's mip chain, from level 0. Each level is the one above, halved (never below 1), its
texels averaged by a blit with a linear filter, every [[layer]] at once. It starts where Step 13 leaves an image asked
for `TRANSFER_DST_OPTIMAL`: every level there, level 0 holding the picture. Every level ends in `finalLayout`. An invalid
`finalLayout` is the caller's bug: reported, and nothing recorded.

@idea
1. **Each level from the one above.** Level 1 from level 0, level 2 from level 1, and so on. Each blit reads a picture
   already averaged, so each halving averages four texels. Step 9's `MipExtent` gives each level's size.
2. **Two layouts at once.** The blit reads level i-1 and writes level i. One image, two layouts: level i-1 in
   `TRANSFER_SRC_OPTIMAL`, level i in `TRANSFER_DST_OPTIMAL`. So each barrier covers one level: Lesson 26's range form of
   `TransitionImage`.
3. **A level that is done moves on.** Once read, level i-1 is finished, so it [[moves]] straight to `finalLayout`. The
   last level is only ever written: it [[moves]] from `TRANSFER_DST_OPTIMAL` after the loop.
4. **A linear filter.** `VK_FILTER_LINEAR` averages. `NEAREST` takes one texel of four, and the small levels shimmer.
   Vulkan allows the linear blit only for a format with `BLIT_SRC`, `BLIT_DST` and `SAMPLED_IMAGE_FILTER_LINEAR` in
   optimal tiling. This function cannot ask the device, so the caller checks first. [Lesson 50](lesson:50#step-8), Step 8, makes
   `QueryFormatFeatures`; until then, `vkGetPhysicalDeviceFormatProperties`, as the test does.
5. **Asked first.** As in Step 13, an invalid `finalLayout` records nothing.

@figure mipchain

@plan
1. Ask `ComputeBarrierMasks` whether the [[move]] from `TRANSFER_SRC_OPTIMAL` to `finalLayout` is valid. If not:
   `AssertionFailed` as in Step 13, then return.
2. A range for one level `i`: `desc.aspect`, from level `i` for one level, from [[layer]] `0u` for `desc.arrayLayers`.
3. For each level `i` from 1 to the last of `desc.mipLevels`: the level above, `i` minus one, from
   `TRANSFER_DST_OPTIMAL` to `TRANSFER_SRC_OPTIMAL`.
4. A `VkImageBlit`: source the level above, destination level `i`, every [[layer]] in both. Each pair of offsets runs
   from the corner, 0, 0, 0, to that level's `MipExtent` width and height, and depth 1. Record `vkCmdBlitImage` from the image in
   `TRANSFER_SRC_OPTIMAL` to the image in `TRANSFER_DST_OPTIMAL`: one region, `VK_FILTER_LINEAR`.
5. The level above from `TRANSFER_SRC_OPTIMAL` to `finalLayout`.
6. After the loop, unless `finalLayout` is `TRANSFER_DST_OPTIMAL`: the last level from `TRANSFER_DST_OPTIMAL` to
   `finalLayout`.

@rules
each level is blitted from the level above: `MipExtent` of each, every [[layer]] | the header. The test uploads an 8 by 8 checkerboard of black and white, then reads back levels 1 to 3. Each byte must be 126 to 129, the average of two blacks and two whites. A level never blitted holds whatever its memory held, not mid-grey, and fails it.
the filter is `VK_FILTER_LINEAR` | averaging is what a mip chain is for. With `NEAREST`, every byte of level 1 was 0, and the test failed (`renders/p8-mutations.out`).
every barrier covers one level, every [[layer]] | level i-1 and level i are in two layouts at once. The validation layer checks each level's layout at each command, and the test expects no validation error.
level i-1 [[moves]] to `finalLayout` right after its blit; the last level after the loop, unless `finalLayout` is `TRANSFER_DST_OPTIMAL` | the header ("every level ends in @p finalLayout"). The test asks for `TRANSFER_SRC_OPTIMAL` and copies every level out of it.
the caller checks the format's blit and linear-filter features | the header: this function only records, and cannot ask the device. The test asks Vulkan first. It is skipped, saying why, where `R8G8B8A8_UNORM` cannot be blitted with a linear filter.
an invalid `finalLayout`: an assertion, and nothing recorded | the header, as in Step 13. Checked only by reading it: no test asks for it here.

@checks The test is skipped, saying why, where the validation layer is not installed, or where the GPU cannot blit
`R8G8B8A8_UNORM` with a linear filter.

@hint
`VkImageBlit` holds two `VkImageSubresourceLayers` and two pairs of `VkOffset3D`: the corner `{0, 0, 0}` and the far
corner `{width, height, 1}`. The offsets are `int32_t` and the extents `uint32_t`, so cast. A small lambda that makes the
one-level range keeps the loop short.

@pseudo
RecordMipChain(commandBuffer, image, desc, finalLayout):
    if not ComputeBarrierMasks(TRANSFER_SRC_OPTIMAL, finalLayout).valid:
        AssertionFailed(...);  return
    level(i) = { desc.aspect, i, 1, 0, desc.arrayLayers }
    for i = 1 to desc.mipLevels - 1:
        TransitionImage(commandBuffer, image, level(i-1),
                        TRANSFER_DST_OPTIMAL, TRANSFER_SRC_OPTIMAL)
        from = MipExtent(ExtentOf(desc), i-1)
        to   = MipExtent(ExtentOf(desc), i)
        blit = source: level i-1, every layer,
                       {0,0,0} to {from.width, from.height, 1}
               dest:   level i, every layer,
                       {0,0,0} to {to.width, to.height, 1}
        vkCmdBlitImage(commandBuffer, image, TRANSFER_SRC_OPTIMAL,
                       image, TRANSFER_DST_OPTIMAL, 1, &blit, LINEAR)
        TransitionImage(commandBuffer, image, level(i-1),
                        TRANSFER_SRC_OPTIMAL, finalLayout)
    if finalLayout is not TRANSFER_DST_OPTIMAL:
        TransitionImage(commandBuffer, image, level(desc.mipLevels - 1),
                        TRANSFER_DST_OPTIMAL, finalLayout)

@mine

@seen All nineteen: every level of the chain mid-grey, from a checkerboard of black and white.

# Run the tests

## Step 15 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 48)
TestEngine.bat 48
REM this lesson and every one before it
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
are skipped, and say so. The cube array's is skipped, saying why, on a GPU without `imageCubeArray`. The test of
`Recording.hpp` is skipped, saying why, where the validation layer is not installed or the GPU cannot blit
`R8G8B8A8_UNORM`.

@box At work
A view is easy to get subtly wrong: the validation layer stopped the broken views of Step 6, but only because it was
on and the tests' messenger answered `VK_TRUE` (FRG's own lets a reported call go on), and it let one through; without the layer, what a broken view does Vulkan does not define. Keep the few views an image needs (the whole of it for sampling, one per [[layer]] or face for
drawing into, one per mip level for building the chain) beside the image, made where the image is made, each checked. And the rounding of Step 3 is worth knowing when a shader computes a [[layer]] number: write the [[layer]] as a whole
number, `float(i)`, not a sum that may land on a half.
@end

# Going deeper

@details Why a 3D image cannot be multisampled, or a cube
A multisampled image is read sample by sample, by a shader that names the sample, and never filtered; Vulkan allows it
only for 2D images with one mip level, and not for cubes (VUID-VkImageCreateInfo-samples-02257, at image creation). So
of a 4-sample image only 2D and 2D_ARRAY views can be made: rule 04972 can only be broken together with another one,
01003 for a cube view, as Step 6 measured.
@end

# Where this shows up next

- [Lesson 49](lesson:49) is formats and their rules: what the bytes of a texel mean.
