lesson: 50
title: Format support: ask before you use
emoji: 🧾
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each checked.

# Warm-up

One fixit from Lesson 49, about ten minutes. A colleague's readback turns a red warning light blue: before you open a
hint, say which component is in the first byte of a `B8G8R8A8_UNORM` texel.

@fixit 49a

# Before you start

@outcome
What a device can do with a format, and how to ask before an image is made: a format's features with each tiling and in
buffers, what each usage of an image needs of them, the formats and features every device must have, and the limits of
one kind of image. Measured on the course's GPU: five formats' features, how many of the table's 215 formats it can
make images of, what Vulkan 1.0's 32-bit answer leaves out, the limits of six kinds of image, and four images it cannot
make, asked for anyway through plain `vkCreateImage`, with what the validation layer says of each and does with it.
The framework gains `FormatSupport.hpp`'s eight functions: the features read and named, what a usage needs and what a format lacks, the
limits read and checked, and one call that says whether an image can be made, and if not, every reason. 9 tests, 5 of
which need a GPU.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each
checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Three answers for one format {background}

Lesson 49 read a format's bytes as if every device could hold them. It cannot: whether a device can make an image of a
format, sample it, draw into it or put it in a buffer is the device's to say, and it says so for each format with
three sets of features, one for each place a format is used:

@figure three_sets

A {{format feature|format-feature|format feature,format features|One thing a device can do with a format in one place it is used: SAMPLED_IMAGE, COLOR_ATTACHMENT, TRANSFER_DST and so on, one bit each of VkFormatFeatureFlags2, given separately for images of optimal tiling, images of linear tiling and buffers.}}
is one bit of those sets. An image's tiling says how its texels are laid out in memory: `VK_IMAGE_TILING_OPTIMAL` is
the driver's own arrangement, and `ImageDesc`'s default (Lesson 26); `VK_IMAGE_TILING_LINEAR` is rows one after
another, which the CPU can address. Asked, the course's GPU (lavapipe, Mesa's software GPU, which runs on the CPU; no hardware
GPU was measured for this lesson's figures) says this of five formats:

@terminal renders/make.out 2-31

Here, `R8G8B8A8_UNORM` can do nearly everything; its sRGB twin cannot be a storage image; `R8G8B8_UNORM`, three bytes
a texel, cannot be an image at all, but can be a vertex buffer; `D32_SFLOAT` is a depth format with optimal tiling
only; and `ETC2_R8G8B8_UNORM_BLOCK`, a compressed format (Lesson 51), has nothing. These five give linear tiling the
same features as optimal, but for the depth format; Step 4 counts the whole table. The specification requires nothing
of linear tiling, and a device may give it far fewer. 

## Step 2 · What a usage needs {background}

An image is made with a usage, the ways it will be used, and most of them need a feature of its format with the
image's tiling. The specification's "[[Format Feature]] Dependent Usage Flags" table says which: "Certain resource usage flags
depend on support for the corresponding format feature flag for the format in question". The copy commands add the
transfer bits:

@figure usage_table

The table's rules come back at a view of the image: "If usage contains VK_IMAGE_USAGE_SAMPLED_BIT, then the format
features of the resultant image view must contain VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT"
(VUID-VkImageViewCreateInfo-usage-02274), and the same for storage, colour and depth attachments. (The colour rule is
08931 in a specification built with all extensions, as the validation layer's is; one built for the core alone calls it
02276.) An input attachment is the one with a choice: colour or depth-stencil, either. `vkCmdCopyImage` states the
transfer rules too (01995, 01996); the figure names the buffer copies because those are the ones the framework uses
(Lessons 26 and 48). Lesson 10's `FindSupportedFormat` already asked one such
question, for a list of candidate formats; this lesson asks it of every usage of an image at once.

## Step 3 · 32 bits, and 64 {background}

`vkGetPhysicalDeviceFormatProperties`, Vulkan 1.0's question, which Lesson 10's `FindSupportedFormat` asks, answers in
`VkFormatFeatureFlags`: a 32-bit word, but only 31 flags, bits 0 to 30. The specification's rule for every flag type:
"Only the low-order 31 bits (bit positions zero through 30) are available for use as flag bits", and its note gives the
reason: "This restriction is due to poorly defined behavior by C compilers given a C enumerant value of `0x80000000`. In
some cases adding this enumerant value may increase the size of the underlying Vk*FlagBits type, breaking the ABI."
The appendix of the extension that brought the 64-bit flags, `VK_KHR_format_feature_flags2`, calls
`VkFormatFeatureFlagBits` "limited to 31 flags". Vulkan 1.3
added features at bit 31 and above, and answers in `VkFormatFeatureFlags2`, 64 bits, through
`vkGetPhysicalDeviceFormatProperties2` with a `VkFormatProperties3` in its chain:

@figure bits

@terminal renders/make.out 39-44

The two answers agree on every bit 1.0 has ("must include the bits reported in the corresponding fields of
VkFormatProperties2::formatProperties", says the specification of `VkFormatProperties3`); the rest only 1.3 gives.
`STORAGE_READ_WITHOUT_FORMAT` is bit 31. `D16_UNORM`'s `SAMPLED_IMAGE_DEPTH_COMPARISON`,
which "specifies that image views created with this format can be used for depth comparison performed by
`OpImage*Dref*` instructions", as a shadow map's reads are, is bit 33, so the 1.0 answer cannot hold it. Bit 46, shown as
`0x400000000000`, is `VK_FORMAT_FEATURE_2_HOST_IMAGE_TRANSFER_BIT`: an extension's (`VK_EXT_host_image_copy`, which
names it `VK_FORMAT_FEATURE_2_HOST_IMAGE_TRANSFER_BIT_EXT`) that Vulkan 1.4 took in, and the course's GPU is a
1.4 device. The buffer's `0x20000000` in Step 1 is `VK_FORMAT_FEATURE_2_ACCELERATION_STRUCTURE_VERTEX_BUFFER_BIT_KHR`,
ray tracing's. `FormatFeatureNames` names only Vulkan 1.3's own bits, and shows the others, an extension's or a later
version's, as a number. The framework accepts no instance below Vulkan 1.3
(Lessons 05 and 10) and no GPU below it (Lesson 06), so it can always ask the 64-bit question.

## Step 4 · What every device must have {background}

A few formats are promised everywhere. The specification's "Required Format Support": "Implementations must support
at least the following set of features on the listed formats". Its tables list features of optimal tiling and of
buffers only, so nothing is required of linear tiling. Among them: `R8G8B8A8_UNORM` can be sampled with linear
filtering, stored to, drawn into with blending, blitted and copied, and be a vertex buffer and a texel buffer;
`D16_UNORM` can be sampled and be a depth attachment; and for 24 or 32 bits of depth, "must be supported for at least
one of VK_FORMAT_X8_D24_UNORM_PACK32 and VK_FORMAT_D32_SFLOAT", so a renderer that wants more depth than D16 must ask
which. Of the depth formats' buffers: "bufferFeatures must not support any features for these formats". (On the learner's AMD Radeon
RX 9070 XT, under Windows, on 9 November, the depth formats' buffers reported two there, `STORAGE_READ_WITHOUT_FORMAT`
and `STORAGE_WRITE_WITHOUT_FORMAT`, bits that only qualify a storage texel buffer, which these formats cannot be; that
run cannot be repeated here. So the test checks only the bits a buffer can use.)
For the
compressed ones, a device must give `SAMPLED_IMAGE`, `BLIT_SRC` and `SAMPLED_IMAGE_FILTER_LINEAR`, with optimal tiling,
to every format of at least one [[family]]: BC, ETC2 and EAC, or ASTC's LDR formats (its 28 UNORM and SRGB ones; the 14
SFLOAT ones, ASTC HDR, are not required). Across the whole table, the course's GPU:

@terminal renders/make.out 32-38

So 95 of the 215 formats have no image features here, with either tiling; linear tiling has the same features as
optimal for 209, and none for any of the 7 depth and stencil formats. Among the compressed, this GPU has the BC [[family]]
and no other, which the rule allows; the PVRTC formats are an extension's (`VK_IMG_format_pvrtc`), and none of them is
here. Lesson 51 is the compressed formats.

## Step 5 · The limits of one kind of image {background}

A format's features say whether a usage is possible; they do not say how large an image may be.
`vkGetPhysicalDeviceImageFormatProperties2` answers that for one kind of image, a format, type, tiling, usage and set
of flags, with a `VkImageFormatProperties`: the largest extent, how many mip levels and [[layers]], which sample counts,
and a limit on the bytes. Lesson 45's `ImageSampleCounts` asked its 1.0 form,
`vkGetPhysicalDeviceImageFormatProperties`, for the sample counts alone. Six kinds of image,
beside the device's own limits:

@terminal renders/make.out 45-58

The limits differ by kind: a 2D image of `R8G8B8A8_UNORM` may have 4 samples, sampled or drawn into (0x5 is 1 and 4);
a cube-compatible, a linear or a 3D one only one, as the specification says: "sampleCounts will be
VK_SAMPLE_COUNT_1_BIT if at least one of the following conditions is true", and among its conditions are linear
tiling, a type other than 2D, and the cube-compatible flag. A 3D image has one layer, which the specification allows: "maxArrayLayers must be no less
than VkPhysicalDeviceLimits::maxImageArrayLayers, except when ... tiling is VK_IMAGE_TILING_OPTIMAL and type is
VK_IMAGE_TYPE_3D". The device's limits are a floor: "maxExtent.width ≥ VkPhysicalDeviceLimits::maxImageDimension2D",
and so on for each type. The cube line shows a disagreement on this driver: a cube-compatible image's maxExtent is
16384, below `maxImageDimensionCube`, 32768, though the specification asks it to be at least that. The framework goes by
the query, which is what Vulkan's rule for `vkCreateImage` names: "extent.width must be less than or equal to
imageCreateMaxExtent.width (as defined in Image Creation Limits)" (VUID-VkImageCreateInfo-extent-02252), the query's
answer. `maxResourceSize` is no rule
to check before: "If the size of the resultant image would exceed maxResourceSize, then vkCreateImage must fail and
return VK_ERROR_OUT_OF_DEVICE_MEMORY", so the call itself says so. A kind the device cannot make at all is
`VK_ERROR_FORMAT_NOT_SUPPORTED`, the last lines, and then "all members of imageFormatProperties will be filled with
zero".

A format's features do not promise every kind of image either. `BC1_RGB_UNORM_BLOCK` has `SAMPLED_IMAGE` with optimal
tiling here, and the query gives limits for a sampled 2D or 3D image of it, but refuses a 1D one:

@terminal renders/make.out 59-59

Step 11's `CheckImageSupport` has to catch that case too, where the features say yes and the limits say no.

## Step 6 · What happens if you do not ask {background}

Four images the course's GPU cannot make, each asked for anyway through plain `vkCreateImage` with the validation
layer on (version 1.4.357, the first line of the run, set up as the tests set it up: their messenger answers `VK_TRUE`,
which tells the layer to skip a call it reports), with what the layer said, what the call returned, and what
this lesson's `CheckImageSupport` says of the same description. Then the storage rule at a view:

@terminal renders/make.out 1-1

@terminal renders/make.out 60-82

`vkCreateImage` returned `VK_ERROR_VALIDATION_FAILED` every time here. That code is the validation layer's own: it
found the call invalid, said why, and, because the tests' messenger answered `VK_TRUE`, stopped it. For a usage the format cannot serve, it reported
VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251, "Each of the following values (as described in Image Creation
Limits) must not be undefined": the limits of that kind of image are undefined, because the device has no such kind.
With the layer on, the SRGB storage image is never made (the layer stops it), so the last two lines ask the other way
round: an `R8G8B8A8_UNORM`
storage image, which this device can make, with `VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT`, which lets a view of it use
another format of the same size. The layer says nothing of the image. Its view in `R8G8B8A8_SRGB` keeps the image's
storage usage, and there the layer reported the table's own rule, 02275, and stopped that call too.

Without the layer, or with FRG's own messenger, which answers `VK_FALSE` ([Lesson 48](lesson:48), Step 12), nothing
stops such a call: it reaches the driver. It is invalid, and Vulkan does not say what it
does; what this driver or another does with it was not measured. So the framework asks first, on every machine, with
or without the validation layer, and gives the reason in words: `CheckImageSupport` names the rule at the image's own
usage (02275), where the validation layer, at the image, can only say the limits are undefined (02251).

# Part 2 · Where the code goes

## Step 7 · One new file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Formats/FormatSupport.cpp` (new) | the eight functions of `FormatSupport.hpp` | 8 to 11 |

`FormatSupport.hpp` is new and given, with `FormatFeatures` and `ImageLimits`, in `namespace FRG::Formats`.

The new file starts as `frg/src/README.md` shows: the module's `Pch.hpp`, the file's own header and the headers it uses,
a `using namespace` line for `FRG::Core` (for `Result`, `Error` and `NameOf`) and one for `FRG::Resources` (for
`ImageDesc`, Lesson 26), then its definitions inside `namespace FRG::Formats`.

Run `TestEngine.bat 50` (Linux: `./TestEngine.sh 50`) before writing anything. All 9 tests wait, for eight functions:

@terminal sim/step-0.txt 24-39

Four of the tests need no GPU; five need one.

# Part 3 · Build it

## Step 8 · A format's features {quick} `FormatFeatures QueryFormatFeatures(VkPhysicalDevice physical, VkFormat format) noexcept;   VkFormatFeatureFlags2 TilingFeatures(const FormatFeatures& features, VkImageTiling tiling) noexcept;   std::string FormatFeatureNames(VkFormatFeatureFlags2 features);`

@job
The new file `frg/src/Formats/FormatSupport.cpp` starts here, inside `namespace FRG::Formats`, with three functions about a
format's features (Step 1). `QueryFormatFeatures` asks the device for a format's three sets, in Vulkan 1.3's 64 bits.
`TilingFeatures` picks the set that applies to an image of a given tiling. `FormatFeatureNames` turns a set of feature
bits into words, for the messages of Steps 9 and 11. None of them can fail.

@idea
1. **The 64-bit answer is in a chained structure.** `vkGetPhysicalDeviceFormatProperties2` fills a
   `VkFormatProperties2`, but the sets inside it are Vulkan 1.0's 32-bit ones, which cannot hold bit 31 or any above
   it (Step 3). The 64-bit sets come back only in a `VkFormatProperties3` chained behind it through its `pNext`, the
   same kind of chain as the feature structures of [Lesson 06](lesson:6). So: chain one, ask, and read the chained one.
2. **Three sets, kept apart.** The format asked about and its three sets go into a `FormatFeatures` (given, in the
   header): images of linear tiling, images of optimal tiling, and buffers.
3. **The tiling picks the set.** An image is checked against the features of its own tiling: the same format can have
   features with optimal tiling and none with linear, as `D32_SFLOAT` has here (Step 1). Any other tiling (an
   extension's DRM format modifier) has features of its own that these sets do not describe, so its honest answer is
   none.
4. **Names, from a table in bit order.** A table of Vulkan 1.3's 27 feature bits, each with its name, lowest bit first:
   walking it in order gives the names in the order of the bits, joined by a space, a bar and a space.
5. **Clear each bit as it is named; what is left is a number.** Each bit found is named and then cleared from a copy of
   the set, so what is left at the end is exactly the bits without a name, an extension's or a later version's, shown
   as one hexadecimal number, last. No bits at all is the word `none`: an empty string in a message reads as a mistake.

@plan
1. `QueryFormatFeatures`: make a `VkFormatProperties3` with its `sType` set and everything else zero, and a
   `VkFormatProperties2` the same way, whose `pNext` points at the first.
2. Call `vkGetPhysicalDeviceFormatProperties2` with the physical device, the format and the `VkFormatProperties2`.
3. Return a `FormatFeatures` holding the format asked about, and the `VkFormatProperties3`'s `linearTilingFeatures`,
   `optimalTilingFeatures` and `bufferFeatures` as its `linear`, `optimal` and `buffer`.
4. `TilingFeatures`: for `VK_IMAGE_TILING_OPTIMAL` return the optimal set, for `VK_IMAGE_TILING_LINEAR` the linear set,
   and for any other tiling `0u`.
5. `FormatFeatureNames`: in an unnamed namespace, a table of Vulkan 1.3's 27 feature bits in the order of their values,
   each with its name as the header spells it without the prefix and the ending: `VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT`
   is `"SAMPLED_IMAGE"`. The 27 are bits 0 to 23 (`SAMPLED_IMAGE` to `COSITED_CHROMA_SAMPLES`, with
   `SAMPLED_IMAGE_FILTER_CUBIC`, bit 13, among them) and bits 31, 32 and 33 (Step 3's figure). The header lists
   `VK_FORMAT_FEATURE_2_HOST_IMAGE_TRANSFER_BIT`, bit 46, beside them without a suffix, but Vulkan 1.4 added it: leave
   it out. The header's order is not the order of the bits either: it lists `SAMPLED_IMAGE_FILTER_CUBIC` after bit 33.
6. Walk the table with a copy of the bits. For each bit that is set, add its name to the text, with `" | "` before it
   unless the text is still empty, and clear that bit from the copy.
7. If any bits are left, add them the same way, as one number: `"0x"` and the bits in lowercase hexadecimal, with no
   padding (`std::snprintf` with `"0x%llx"`, the value cast to unsigned long long, which is what that format reads).
8. Return the text, or `"none"` when it is empty.

@rules
the features come from `vkGetPhysicalDeviceFormatProperties2` with a `VkFormatProperties3` in its chain, and the three sets are read from the `VkFormatProperties3` | the header; Step 3: only it holds bit 31 and the bits above; the call fills both, and the 1.0 structure inside `VkFormatProperties2` is not read. The test checks every bit of the 1.0 call is in each set, and that `D16_UNORM`'s optimal set has `SAMPLED_IMAGE_DEPTH_COMPARISON`, bit 33. Reading the 1.0 structure, or leaving out the chain, fails it (renders/mutations.out).
`format` is the format asked about; `linear`, `optimal` and `buffer` are `linearTilingFeatures`, `optimalTilingFeatures` and `bufferFeatures` | the header's fields. The test checks the format, and each set against the 1.0 call's own; swapping linear and optimal, or losing the buffer set, fails it, and the formats test, which checks the features Vulkan requires of every device (Step 4), fails too (renders/mutations.out).
`TilingFeatures`: `OPTIMAL` gives `optimal`, `LINEAR` gives `linear`, any other tiling 0 | the header: "none for any other tiling (the DRM format modifier tiling of VK_EXT_image_drm_format_modifier has features of its own)". The test asks for all three; the linear set for optimal tiling fails three tests, and the optimal set for any other tiling fails one (renders/mutations.out).
`FormatFeatureNames`: each of Vulkan 1.3's 27 bits by its name, the header's `VK_FORMAT_FEATURE_2_..._BIT` without the prefix and `_BIT`, from the lowest bit up, joined by a space, a bar and a space; the 27 are bits 0 to 23 and 31 to 33, and not `HOST_IMAGE_TRANSFER`, bit 46, which Vulkan 1.4 added | the header: "SAMPLED_IMAGE | TRANSFER_SRC", "in the order of the bits". A refusal that says "0x10000" sends the reader to the headers; one that says SAMPLED_IMAGE_FILTER_MINMAX does not. The test checks `TRANSFER_DST | SAMPLED_IMAGE` is `SAMPLED_IMAGE | TRANSFER_DST`, and names bits above 31: `STORAGE_WRITE_WITHOUT_FORMAT`, bit 32, and `SAMPLED_IMAGE_DEPTH_COMPARISON`, bit 33. Names run together without the separator fail it (renders/mutations.out).
each named bit is cleared; the bits left without a name are one hexadecimal number, lowercase, with `0x` and no padding, last | the header: "A bit Vulkan 1.3 does not name (an extension's) is its hexadecimal value, "0x400000000000"". A driver sets extension bits too; a number says something is there without guessing a name. The test expects `0x400000000000` alone (bit 46: a table that names it fails here), and `VERTEX_BUFFER | 0x400020000000`: bit 29, ray tracing's, is not one of 1.3's own 27. A bit not cleared shows twice, as a name and in the number; leaving the number out fails too (renders/mutations.out).
no bits at all is `none` | the header: ""none" for none". The test asks for it; an empty string fails it (renders/mutations.out).

@checks

@hint
Both structures are value-initialised (`{}`) with their `sType`, and the outer one's `pNext` points at the inner.
The table can be an array of `std::pair<VkFormatFeatureFlags2, const char*>` in an unnamed namespace. The held part
"Compare with mine" lists all 27 in order. For the number, `std::snprintf` with `"0x%llx"` and the value cast to
`unsigned long long`, which is what `%llx` reads on every platform (a `uint64_t` is `unsigned long` on Linux).

@pseudo
QueryFormatFeatures(physical, format):
    three = zeroed VkFormatProperties3, sType set
    two   = zeroed VkFormatProperties2, sType set, pNext = &three
    vkGetPhysicalDeviceFormatProperties2(physical, format, &two)
    return { format, linear = three.linearTilingFeatures,
             optimal = three.optimalTilingFeatures,
             buffer = three.bufferFeatures }

TilingFeatures(features, tiling):
    OPTIMAL -> features.optimal;  LINEAR -> features.linear;  else 0

kFeatureNames: the 27 bits of Vulkan 1.3, lowest first, each with its
               name ("SAMPLED_IMAGE" ... "SAMPLED_IMAGE_DEPTH_COMPARISON")
FormatFeatureNames(features):
    out = ""
    for each (bit, name) in kFeatureNames:
        if features has bit: out += " | " (unless out is empty) + name
                             clear bit in features
    if features is not 0: out += " | " (unless empty) + "0x" + its hex
    return "none" if out is empty, else out

@mine

@seen Three: `FormatFeatureNames`, and the two GPU tests of the features: the 64-bit one, and the formats every device
must have. `TilingFeatures` shares its test with Step 9's `FeaturesForImageUsage`, and waits for it.

## Step 9 · What a usage needs, and what a format lacks {think} `VkFormatFeatureFlags2 FeaturesForImageUsage(VkImageUsageFlags usage) noexcept;   std::vector<std::string> ImageFormatProblems(const Resources::ImageDesc& desc, const FormatFeatures& features);`

@job
`FeaturesForImageUsage` says which format features an image's usage needs: the specification's table of Step 2, as
one set of bits. `ImageFormatProblems` checks an image description against a format's features and lists every usage
the format cannot serve with the image's tiling, one sentence each, ending with the rule it breaks. An empty list
means the features allow every usage. Neither calls Vulkan: the features come in as a parameter.

@idea
1. **The table is a lookup.** Step 2's table: six usage bits each need one feature, of the same name or a near one
   (SAMPLED needs SAMPLED_IMAGE, STORAGE needs STORAGE_IMAGE). TRANSIENT_ATTACHMENT needs nothing of its own, and
   INPUT_ATTACHMENT needs either of two features, which one set of bits that must all be there cannot say: so
   `FeaturesForImageUsage` leaves it out, and `ImageFormatProblems` checks it on its own.
2. **The image's own tiling.** The description (`ImageDesc`, [Lesson 26](lesson:26)) carries the format, the usage and
   the tiling. Step 8's `TilingFeatures` gives the features of that tiling, and only those count.
3. **Nothing at all is one sentence.** A format with no features with this tiling can make no image of it. That is one
   sentence, with 02251, the rule the validation layer reported for such an image (Step 6), not one per usage, which
   would hide what is really wrong.
4. **Every usage, one sentence each.** Otherwise each of the six usages the image has whose feature is missing gets a
   sentence: the usage, the feature (named by Step 8's `FormatFeatureNames`), the format (`NameOf`, `Core/VkNames.hpp`,
   given, names any `VkFormat`), the tiling, and the VUID where Vulkan states the need. Every one, in the order of the
   bits, not just the first: an image broken twice is then fixed once, as with [Lesson 45](lesson:45)'s
   `ResolveProblems` and [Lesson 48](lesson:48)'s `ImageViewProblems`.
5. **Then the input attachment.** Last, the either-or check: an input attachment needs the colour or the depth-stencil
   attachment feature, and is a problem only when the format has neither.

@figure problems_flow

@plan
1. `FeaturesForImageUsage`: start with no bits. For each of the six usages the usage flags hold, add its feature:
   `VK_IMAGE_USAGE_TRANSFER_SRC_BIT` adds `VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT`, `VK_IMAGE_USAGE_TRANSFER_DST_BIT` adds
   `VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT`, `VK_IMAGE_USAGE_SAMPLED_BIT` adds `VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT`,
   `VK_IMAGE_USAGE_STORAGE_BIT` adds `VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT`, and the colour and depth-stencil
   attachment usages add the features of the same names. Return the bits.
2. `ImageFormatProblems`: take the features of the description's tiling with `TilingFeatures`. Make the words for
   where: the format's `NameOf`, `" with "`, the tiling's name (`"OPTIMAL"`, `"LINEAR"` or `"another"`, a small helper
   in an unnamed namespace) and `" tiling"`.
3. If those features are none, return a list of the one sentence: where, then `" has no features on this device: no
   image of it can be made (VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251)"`.
4. Otherwise, for each of the six usages in the order of their bits, with its name, its feature and its VUID: if the
   description's usage has it and the features lack its feature, add the sentence: the usage's name, `" usage needs
   the format feature "`, the feature by `FormatFeatureNames`, `", which "`, where, `" does not have ("`, the VUID and
   `")"`.
5. Then, if the usage has `VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT` and the features have neither
   `VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT` nor `VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT`, add the input
   attachment's sentence (the rules give it whole). Return the list.

@rules
`FeaturesForImageUsage`: `TRANSFER_SRC`, `TRANSFER_DST`, `COLOR_ATTACHMENT` and `DEPTH_STENCIL_ATTACHMENT` need the feature of the same name, `SAMPLED` needs `SAMPLED_IMAGE`, `STORAGE` needs `STORAGE_IMAGE`; `INPUT_ATTACHMENT` and `TRANSIENT_ATTACHMENT` add nothing | the header, from the specification's "Format Feature Dependent Usage Flags" table and the copies' transfer rules (Step 2). The test asks each usage alone, two together, and none; a usage left out, one mapped to the wrong feature, or an input attachment that adds the colour feature, fails it (renders/mutations.out).
the features checked are the image's own tiling's: `TilingFeatures(features, desc.tiling)` | the header: "that its format cannot serve with its tiling". The same format can have features with optimal tiling and none with linear, as `D32_SFLOAT` here (Step 1). The test gives a format features with linear tiling only: an optimal image of it has none, and a linear one passes. Checking the optimal set always fails it (renders/mutations.out).
no features with that tiling: the one message `FORMAT with TILING tiling has no features on this device: no image of it can be made (VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251)`, FORMAT by `NameOf` and TILING `OPTIMAL`, `LINEAR` or `another`, and nothing else | the header: "A format with no features at all with that tiling is one message". Step 6: a format with nothing can make no image; a message per usage would hide that, and 02251 is what the validation layer reported for such an image. The test expects exactly one message, with 02251; without the check it fails (renders/mutations.out).
each of the six usages the image has, in the order of the bits, whose feature is missing, every one: `USAGE usage needs the format feature FEATURE, which FORMAT with TILING tiling does not have (VUID)`, USAGE being the usage bit's name without `VK_IMAGE_USAGE_` and `_BIT` (`TRANSFER_SRC`, `TRANSFER_DST`, `SAMPLED`, `STORAGE`, `COLOR_ATTACHMENT`, `DEPTH_STENCIL_ATTACHMENT`), FEATURE by `FormatFeatureNames` | the header. The test reads, for example, "SAMPLED usage needs the format feature SAMPLED_IMAGE" and "VK_FORMAT_R8G8B8A8_SRGB with OPTIMAL tiling" in the same sentence; with two usages missing, both, `TRANSFER_SRC`'s before `STORAGE`'s. Reporting only the first fails it (renders/mutations.out).
the VUIDs are where Vulkan states each need: `TRANSFER_SRC` `VUID-vkCmdCopyImageToBuffer-srcImage-01998`, `TRANSFER_DST` `VUID-vkCmdCopyBufferToImage-dstImage-01997`, `SAMPLED` `VUID-VkImageViewCreateInfo-usage-02274`, `STORAGE` `-usage-02275`, `COLOR_ATTACHMENT` `-usage-08931`, `DEPTH_STENCIL_ATTACHMENT` `-usage-02277` | the header; Step 2: the rule lives at the copy or the view; Step 6 measured that the validation layer names it there (02275), and at the image only 02251. The test finds each by its number followed by `)`; the colour rule is 08931 in the specification the validation layer is built from (Step 2). The storage rule given 02274's number fails two tests (renders/mutations.out).
then an input attachment, when the features have neither `COLOR_ATTACHMENT` nor `DEPTH_STENCIL_ATTACHMENT`: `INPUT_ATTACHMENT usage needs the format feature COLOR_ATTACHMENT or DEPTH_STENCIL_ATTACHMENT, which FORMAT with TILING tiling does not have (the specification's Format Feature Dependent Usage Flags table)` | the header: "INPUT_ATTACHMENT, which needs COLOR_ATTACHMENT or DEPTH_STENCIL_ATTACHMENT (the table; no VUID of its own)". The test passes a depth format with only the depth feature and a colour format with only the colour one, and refuses a format with neither. Asking for the colour feature only, or not checking at all, fails it (renders/mutations.out).

@checks

@hint
A small struct inside the function, `{usage bit, usage name, feature, VUID}`, and an array of the six in order, make
the check one loop. The tiling's name is a helper in an unnamed namespace. `NameOf(format)` gives a `std::string_view`:
make the start of the sentence a `std::string` once, and the rest adds to it.

@pseudo
FeaturesForImageUsage(usage):
    need = 0
    TRANSFER_SRC -> TRANSFER_SRC;  TRANSFER_DST -> TRANSFER_DST
    SAMPLED -> SAMPLED_IMAGE;      STORAGE -> STORAGE_IMAGE
    COLOR_ATTACHMENT, DEPTH_STENCIL_ATTACHMENT -> the same name
    (for each usage bit set, add its feature to need)
    return need

ImageFormatProblems(desc, features):
    have  = TilingFeatures(features, desc.tiling)
    where = NameOf(desc.format) + " with " + TilingName + " tiling"
    if have == 0:
        return [ where + " has no features on this device: no image of
                 it can be made (VUID-...-02251)" ]
    needs = the six { usage, its name, feature, VUID }, in bit order
    for each need whose usage desc.usage has and feature have lacks:
        add name + " usage needs the format feature "
            + FormatFeatureNames(feature) + ", which " + where
            + " does not have (" + VUID + ")"
    if desc.usage has INPUT_ATTACHMENT and have has neither
       COLOR_ATTACHMENT nor DEPTH_STENCIL_ATTACHMENT:
        add the input attachment sentence
    return problems

@mine

@seen Five: what each usage needs, with `TilingFeatures`, and every usage a format cannot serve.

## Step 10 · The limits of a kind of image {quick} `Core::Result<ImageLimits> QueryImageLimits(VkPhysicalDevice physical, const Resources::ImageDesc& desc);   std::vector<std::string> ImageLimitProblems(const Resources::ImageDesc& desc, const ImageLimits& limits);`

@job
`QueryImageLimits` asks the device for the limits of the kind of image a description makes: its format, type, tiling,
usage and flags (Step 5). It gives an `ImageLimits`, or `NotSupported` when the device makes no such kind of image,
saying which kind. `ImageLimitProblems` compares a description with those limits and lists every one it goes past,
one sentence each with its VUID.

@idea
1. **One kind of image, five things.** The limits are not the device's general ones but those of one kind of image,
   made of five things: the format, the type, the tiling, the usage and the flags, all in the `ImageDesc`. Leave one
   out of the question and the answer is for another kind: an attachment may have samples a cube cannot (Step 5).
2. **No such kind is an answer.** `VK_ERROR_FORMAT_NOT_SUPPORTED` means the device makes no image of that kind. That
   is an answer, not a broken call, as [Lesson 45](lesson:45)'s `ImageSampleCounts` treats it: `NotSupported`, with a
   message that names all five things, so the reader knows what to change. Any other failure is a failed call. Asking
   is not failing, so nothing is logged (Step 11 says why).
3. **The answer's five numbers.** An `ImageLimits` (given, in the header) takes the five fields of the
   `VkImageFormatProperties` inside the answer.
4. **Five "at most" checks and one "one of".** The width, height and depth against the largest extent, the mip levels
   and the [[layers]] against theirs: each must be at most its limit, so an image exactly at a limit is valid. The samples
   are one bit, which must be among the allowed counts: not a maximum. One sentence each, with its VUID, in that order,
   every one.
5. **No size check.** `maxResourceSize` is no valid-usage rule: past it, `vkCreateImage` must itself fail, and no
   query gives the size it would be compared with (Step 5).

@plan
1. `QueryImageLimits`: make a `VkPhysicalDeviceImageFormatInfo2` with its `sType`, and the description's format, type,
   tiling, usage and flags; make a `VkImageFormatProperties2` with its `sType`.
2. Call `vkGetPhysicalDeviceImageFormatProperties2` with the physical device and both.
3. If it returns `VK_ERROR_FORMAT_NOT_SUPPORTED`, return `NotSupported` with the message the rules give, naming the
   type, the format, the tiling, the usage (by the names of Vulkan 1.0's eight usage bits, in a helper in an unnamed
   namespace, made as Step 8 names features) and the flags in hexadecimal.
4. If it returns any other negative result, return `VulkanCallFailed` with the call's name and the result.
5. Otherwise return an `ImageLimits` holding the answer's `maxExtent`, `maxMipLevels`, `maxArrayLayers`,
   `sampleCounts` and `maxResourceSize`. Log nothing.
6. `ImageLimitProblems`: compare, in this order, the width and the height of the description's `extent` and its own
   `depth` field (an `ImageDesc` keeps the depth outside its two-dimensional extent) with the largest extent's,
   its `mipLevels` with `maxMipLevels`, and its `arrayLayers` with `maxArrayLayers`. Each that is more than its limit
   adds its sentence (a small lambda keeps each comparison to a line).
7. Last, if the description's sample count is not one of the bits of `sampleCounts`, add the samples' sentence. Return
   the list.

@rules
the query is `vkGetPhysicalDeviceImageFormatProperties2` with the description's `format`, `type`, `tiling`, `usage` and `flags` | the header: "with desc's format, type, tiling, usage and flags". The limits are of that kind of image, and change with each (Step 5). The test asks for a linear image and a cube-compatible one and expects the 1.0 call's answer for the same five; dropping the tiling or the flags fails it (renders/mutations.out).
the `ImageLimits` is the five fields of `properties.imageFormatProperties`: `maxExtent`, `maxMipLevels`, `maxArrayLayers`, `sampleCounts`, `maxResourceSize` | the header's fields. The test checks each against what Vulkan promises: the extent at least `maxImageDimension2D`, the full mip chain, [[layers]] at least `maxImageArrayLayers`, one sample, and a size of at least 2^31. Losing the mip levels, the [[layers]] or the size fails it (renders/mutations.out).
`VK_ERROR_FORMAT_NOT_SUPPORTED` is `Error(ErrorCode::NotSupported, "the device makes no TYPE image of FORMAT with TILING tiling, usage USAGE and flags FLAGS (vkGetPhysicalDeviceImageFormatProperties2: VK_ERROR_FORMAT_NOT_SUPPORTED)")` | the header: "NotSupported when the device cannot make that kind of image at all ... naming the format, type, tiling, usage and flags". A device that has no such kind of image has answered; only another error is a failed call. A refusal that names all five says which of them to change: the test looks for each. Treating the refusal as a failed call fails two tests (renders/mutations.out).
TYPE is `1D`, `2D`, `3D` (`unknown` otherwise); TILING is `OPTIMAL`, `LINEAR` or `another`, as in Step 9; USAGE is Vulkan 1.0's eight usage bits by name, joined as in Step 8 by a space, a bar and a space, any other bits as one hexadecimal number, `none` for none; FLAGS is `0x` and the flags in hexadecimal | as in `TRANSFER_DST | SAMPLED`, in the order of the bits. The eight are `TRANSFER_SRC`, `TRANSFER_DST`, `SAMPLED`, `STORAGE`, `COLOR_ATTACHMENT`, `DEPTH_STENCIL_ATTACHMENT`, `TRANSIENT_ATTACHMENT`, `INPUT_ATTACHMENT`, in the order of their bits. The test looks for `2D`, `OPTIMAL`, `SAMPLED` and `flags 0x10` in a cube-compatible image's refusal; the flags in decimal fail it (renders/mutations.out).
any other negative result is `Error(ErrorCode::VulkanCallFailed, "vkGetPhysicalDeviceImageFormatProperties2", result)` | the header: "VulkanCallFailed for any other failure". No test can make the call fail otherwise: one that calls it `NotSupported` passes every test (renders/mutations.out), so this is checked only by reading it.
nothing is logged | asking is not failing; the header says of `CheckImageSupport`, which calls this, "What to log: Nothing". No test listens to the log while this refuses: a version that logs its refusal passes every test (renders/mutations.out), so this is checked only by reading it.
`ImageLimitProblems`, in this order: the width and height of `desc.extent` and `desc.depth` against `maxExtent` (`VUID-VkImageCreateInfo-extent-02252`, `-02253`, `-02254`), `mipLevels` against `maxMipLevels` (`-mipLevels-02255`), `arrayLayers` against `maxArrayLayers` (`-arrayLayers-02256`), each as `WHAT VALUE is more than this kind of image can have, MOST (VUID)`, WHAT being `the width`, `the height`, `the depth`, `mipLevels` or `arrayLayers` | the header's order and VUIDs. The test breaks each limit alone and expects its VUID, and both the width and the [[layers]] at once, in that order, with the 65 and the 64 in the width's sentence. The height compared with the width's limit, or the depth or the [[layers]] not checked, fails it (renders/mutations.out).
equal is allowed | the rules say "less than or equal to", and an image at exactly the largest size is valid: the test sets every value at its limit and expects nothing. Refusing equal fails three tests (renders/mutations.out).
the samples last: when `desc.samples` is not in `sampleCounts`, `S samples is not one of the counts this kind of image can have, 0xCOUNTS (VUID-VkImageCreateInfo-samples-02258)` | the header: "samples, which must be one of sampleCounts (02258)". The rule asks for one of the counts, not at most; the test asks for 2 where 1 and 4 are allowed. Without the check it fails (renders/mutations.out).
no `maxResourceSize` check | the header: "maxResourceSize is not checked: it is no valid-usage rule, for past it "vkCreateImage must fail and return VK_ERROR_OUT_OF_DEVICE_MEMORY", and no query gives the size it is compared with". The test's limits leave `maxResourceSize` at 0, so a check of an estimated size refuses its images and fails it (renders/mutations.out).

@checks

@hint
`VkPhysicalDeviceImageFormatInfo2` and `VkImageFormatProperties2`, each value-initialised with its `sType`. Step 8's
way of naming bits works for the usage too, with a table of eight, and Step 9's tiling name serves here too. `std::snprintf(buffer, size, "0x%x", value)` writes a
32-bit number in hexadecimal. A lambda taking the name, the value, the limit and the VUID's tail keeps the five
comparisons to a line each.

@pseudo
QueryImageLimits(physical, desc):
    info = zeroed, sType, format/type/tiling/usage/flags from desc
    properties = zeroed VkImageFormatProperties2, sType set
    r = vkGetPhysicalDeviceImageFormatProperties2(physical, &info,
                                                  &properties)
    if r == VK_ERROR_FORMAT_NOT_SUPPORTED:
        return Error(NotSupported, "the device makes no " TYPE
            " image of " FORMAT " with " TILING " tiling, usage " USAGE
            " and flags 0x.. (vkGetPhysicalDeviceImageFormatProperties2:
            VK_ERROR_FORMAT_NOT_SUPPORTED)")
    if r < 0: return Error(VulkanCallFailed,
                           "vkGetPhysicalDeviceImageFormatProperties2", r)
    return the five fields of properties.imageFormatProperties

ImageLimitProblems(desc, limits):
    over(what, value, most, vuid): if value > most, add
        what " " value " is more than this kind of image can have, "
        most " (VUID-VkImageCreateInfo-" vuid ")"
    over("the width",  width,  maxExtent.width,  "extent-02252")
    over("the height", height, maxExtent.height, "extent-02253")
    over("the depth",  depth,  maxExtent.depth,  "extent-02254")
    over("mipLevels",  mipLevels,   maxMipLevels,   "mipLevels-02255")
    over("arrayLayers", arrayLayers, maxArrayLayers, "arrayLayers-02256")
    if sampleCounts does not have desc.samples: add
        S " samples is not one of the counts this kind of image can
        have, 0x" COUNTS " (VUID-VkImageCreateInfo-samples-02258)"
    return problems

@mine

@seen Seven: the limit problems, and `QueryImageLimits` on the GPU, a kind it can make and one it cannot.

## Step 11 · One question: can this image be made? {think} `Core::Result<void> CheckImageSupport(VkPhysicalDevice physical, const Resources::ImageDesc& desc);`

@job
`CheckImageSupport` answers one question before `vkCreateImage` is asked: can this device make this image? Success
means yes. Otherwise it is one `NotSupported` error that lists every reason, from the format's features or from the
limits of that kind of image. It logs nothing: a refusal is an answer. Its answer must be the validation layer's: an
image it passes draws no error, and one it refuses draws one.

@idea
1. **The features first.** Step 8's `QueryFormatFeatures` gives the format's features, and Step 9's
   `ImageFormatProblems` the usages they cannot serve, as sentences. If there are any, they are the answer: a device
   that has no such kind of image has no limits for it either, and the query would only say "not supported".
2. **Then the limits.** Only when the features allow everything, Step 10's `QueryImageLimits` is asked. Its limits go
   to Step 10's `ImageLimitProblems`. Its `NotSupported` is one reason like any other: it is the case where
   `vkCreateImage` would break 02251 (Step 6), so the reason is its message with that VUID. Any other error is a failed
   call, and is returned as it is.
3. **Every reason in one error.** All the reasons found go into one `NotSupported` error, each on a line of its own
   under a first line that names the image and counts them, as [Lesson 48](lesson:48)'s `ImageView::Create` does: the
   reader sees all of it at once. No reasons is success.
4. **Nothing logged.** A refusal is an answer, not a failure: the caller decides to log it, to try another format, or,
   in a test, to skip (the header's "What to log").
5. **The same answer as Vulkan's own checks.** The last test asks for images through plain `vkCreateImage` and counts
   the validation layer's errors: every image this passes must draw none, and every one it refuses at least one.

@figure check_flow

@plan
1. Ask `QueryFormatFeatures` for the description's format, and give its answer with the description to
   `ImageFormatProblems`: these are the reasons so far.
2. Only if there are none, ask `QueryImageLimits` with the description. If it failed with any code but `NotSupported`,
   return its error as it is.
3. If it failed with `NotSupported`, the one reason is its error's `Detail()`, a space, and
   `"(VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251)"`. If it gave limits, the reasons are `ImageLimitProblems`
   of the description and those limits.
4. No reasons: return success.
5. Otherwise build the text: `"the image"`, then, when the description's `debugName` is not empty, a space and the name
   in single quotes; then `" cannot be made on this device: "`, the number of reasons, and `" reason:"` for one or
   `" reasons:"` for more. After that, each reason after a line break and two spaces.
6. Return an `Error` with `NotSupported` and that text. Log nothing.

@rules
the features' problems first: `ImageFormatProblems(desc, QueryFormatFeatures(physical, desc.format))`, and the limits only when there are none | the header: "When the format's features already rule the image out, the limits are not asked for". The test's storage image of a format without `STORAGE_IMAGE` must give exactly one reason, 02275; asking the limits anyway changes that answer, and the test catches it (renders/mutations.out).
a `NotSupported` from `QueryImageLimits` is one reason: its `Detail()` followed by a space and `(VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251)` | the header: "When only QueryImageLimits refuses, its reason is the one given, with VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251, the rule vkCreateImage then breaks" (Step 6). The test's 1D image of BC1 (on the course's GPU, BC1 has `SAMPLED_IMAGE`, and the query gives limits for 2D and 3D images of it but refuses 1D: Step 5) expects the text to begin `the image cannot be made on this device: 1 reason:` then a new line, two spaces and `the device makes no 1D image`, with 02251 in it. Leaving that reason out fails it (renders/mutations.out).
any other error from `QueryImageLimits` is returned as it is | the header: "VulkanCallFailed when a query fails". It is a failed call, not a reason. No test can cause one: a version that makes it a reason passes every test (renders/mutations.out), so this is checked only by reading it.
with the limits, the reasons are `ImageLimitProblems(desc, limits)` | the header. The test's image four times the device's `maxImageDimension2D` wide, when that is past the query's `maxExtent`, is refused with 02252; ignoring the limits' problems fails it and the agreement test (renders/mutations.out).
no reasons is success | the header: "Nothing when it can". The test's sampled, copied-into, drawn-into R8G8B8A8_UNORM image must pass; an error with no reasons fails it (renders/mutations.out).
reasons are one `Error(ErrorCode::NotSupported, TEXT)`, TEXT being `the image 'NAME' cannot be made on this device: N reasons:` (`reason:` for one; no `'NAME'` and its space when `desc.debugName` is empty), then each reason on a line of its own, after a line break and two spaces | the header: ""the image 'name' cannot be made on this device: 2 reasons:" and each reason on a line of its own". The test checks the text begins `the image 'wide' cannot be made on this device: 1 reason:`; leaving out the name or the count fails it (renders/mutations.out).
nothing is logged | the header's "What to log": "Nothing: a refusal is an answer, not a failure". The test listens to the log through a refusal by the features (the storage image) and one by the limits (the wide image again), and expects nothing; logging the refusal fails it (renders/mutations.out).
its answer agrees with the validation layer's | the last test asks for 43 images through plain `vkCreateImage` (its run prints `43 images, 24 refused`, renders/make.out), gives each one made its memory and a view, and counts the layer's errors for each: every image `CheckImageSupport` passes must draw none, and every one it refuses at least one error, or a failed `vkCreateImage`. It is skipped, saying why, without the validation layer.

@checks The agreement test needs the validation layer; without it, it is reported as skipped.

@hint
`Result<ImageLimits>` tells an error from a value with `if (!limits)`, and `limits.GetError().Code()` says which
error. Keep the problems in one `std::vector<std::string>` that either Step 9 or Step 10 fills. `std::to_string`
gives N.

@pseudo
problems = ImageFormatProblems(desc,
                               QueryFormatFeatures(physical, desc.format))
if problems is empty:
    limits = QueryImageLimits(physical, desc)
    if limits failed, not with NotSupported: return its error
    if limits failed with NotSupported:
        problems = [ its Detail() + " (VUID-VkImageCreateInfo-"
                     + "imageCreateMaxMipLevels-02251)" ]
    else:
        problems = ImageLimitProblems(desc, limits)
if problems is empty: return success
text = "the image" + (" 'NAME'" if named) + " cannot be made on this
       device: " + N + (" reason:" if N is 1, else " reasons:")
for each problem: text += "\n  " + problem
return Error(NotSupported, text)          (nothing is logged)

@mine

@seen All nine: an image the device can make passes, one too wide and one of a usage its format lacks are refused with
their reasons, and every one of 43 images gets the same answer from `CheckImageSupport` as from the validation layer.

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 50)
TestEngine.bat 50
REM this lesson and every one before it
TestEngine.bat 50 upto
```

@tests
FormatFeatureNames names each feature, in the order of the bits | the names, and the rest as a number
TilingFeatures picks a tiling's features; FeaturesForImageUsage a usage's | the table
ImageFormatProblems names each usage the format cannot serve | each usage, its VUID
ImageLimitProblems names each limit the image goes past | each limit, equal allowed
QueryFormatFeatures reads Vulkan 1.3's 64-bit features | the bits above 31
The formats Vulkan requires have the features it requires | Required Format Support
QueryImageLimits gives a kind of image's limits, or says there are none | the limits, and the refusal
CheckImageSupport passes what the device can make and names why not | yes, or every reason
CheckImageSupport refuses what the validation layer would object to | the same answer as Vulkan's checks

**Done when** all 9 pass, and `TestEngine.bat 50 upto` passes too. Five need a GPU; on a machine without one they are
skipped, and say so. The last is skipped, saying why, when the validation layer is not installed.

@box At work
Ask before you make: an engine that loads a texture in a format the device may lack, or makes a render target of one,
calls `CheckImageSupport` first and picks another format, from a list in order of preference, when it says no, as
Lesson 10's `FindSupportedFormat` does for depth. A test that needs a format asks the same way, and skips rather than
fails when the device does not have it: the device is not wrong, and the test has nothing to check. Lesson 52 is about
that choice.
@end

# Going deeper

@details Why linear tiling has no promises
Linear tiling lays the texels out row by row so that the CPU can read and write them through a mapping. The
specification promises it nothing (Step 4), so a device may support it for few formats and uses, or none; the course's
GPU, which runs on the CPU, gives it what it gives optimal tiling for colour formats and nothing for depth (Step 4), and
no hardware GPU was measured for this lesson's figures. The framework fills its images by copies from a buffer (Lessons 26 and 48) and keeps
them optimal, so it asks nothing of linear tiling.
@end

# Where this shows up next

- [Lesson 51](lesson:51) is compressed formats: BC, ETC2 and ASTC, a block at a time.
- [Lesson 52](lesson:52) asks before it tests: features, limits and formats, and when to skip.
