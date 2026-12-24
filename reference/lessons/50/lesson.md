lesson: 50
title: Format support: ask before you use
emoji: 🧾
kind: Engine
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps, each checked.
shape: 4

# Warm-up

One fixit from Lesson 49, about ten minutes. A colleague's readback turns a red warning light blue: before you open a
hint, say which component is in the first byte of a `B8G8R8A8_UNORM` texel.

@fixit 49a

# Before you start

@outcome
What a device can do with a format, asked before an image is made of it: the format's features, what each usage needs
of them, and the limits of one kind of image. The framework gains `FormatSupport.hpp`'s eight functions, ending in one
call that says whether an image can be made, and if not, every reason. 9 tests, 5 of which need a GPU.

**Time:** about two hours. Ten minutes of warm-up, thirty of reading with measurements, then four steps, each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Three answers for one format {background}

Lesson 49 read a format's bytes as if every device could hold them. Whether a device can make an image of a format,
sample it, draw into it or put it in a buffer is the device's to say, format by format.

It answers in three places, because an image's memory comes in two arrangements, and a buffer is the third. The buffer
is a vertex buffer, which a draw reads its vertices from ([Lesson 21](lesson:21), Step 26), or a texel buffer, which a
shader reads as texels ([Lesson 31](lesson:31), Step 1). An image's *tiling* is how its texels lie in memory.
`VK_IMAGE_TILING_LINEAR` is rows one after another, which the CPU can address: texel (x, y) of a 4-byte format sits at
y times the row's bytes, plus 4x. `VK_IMAGE_TILING_OPTIMAL` is the driver's own arrangement, which only the GPU reads,
and it is `ImageDesc`'s default ([Lesson 26](lesson:26), Step 16).

@figure three_sets

A {{format feature|format-feature|format feature,format features|One thing a device can do with a format in one place it is used: SAMPLED_IMAGE, COLOR_ATTACHMENT, TRANSFER_DST and so on, one bit each of VkFormatFeatureFlags2, given separately for images of optimal tiling, images of linear tiling and buffers.}}
is one bit of those sets: `SAMPLED_IMAGE` (a shader may sample it), `COLOR_ATTACHMENT` (a draw may write colours into
it), `TRANSFER_DST` (a copy may write into it), and so on.

This machine's GPU is lavapipe: Mesa 25.2.8's software GPU, `llvmpipe (LLVM 21.1.7, 256 bits)`, which runs on the CPU.
No hardware GPU was measured for this lesson's figures. Asked about five formats, it says:

@terminal renders/make.out 2-31

`R8G8B8A8_UNORM` can do nearly everything. Its sRGB twin cannot be a storage image (`STORAGE_IMAGE` is missing).
`R8G8B8_UNORM`, three bytes a texel, cannot be an image at all, but can be a vertex buffer. `D32_SFLOAT`, a depth
format, has features with optimal tiling only. `ETC2_R8G8B8_UNORM_BLOCK`, a compressed format (Lesson 51), has none.
Each name is one feature bit; a bit with no Vulkan 1.3 name is shown as a number, and Step 3 says what {os|those two are|those three are}.

## Step 2 · What a usage needs {background}

An image is made with a *usage*: the ways it will be used, one bit each of `VkImageUsageFlags`, which `ImageDesc` keeps
in `usage` (Lesson 26). Most usages need one feature of the image's format, with the image's tiling. The
specification's "Format Feature Dependent Usage Flags" table says which, and the copy commands add the transfer bits:

@figure usage_table

Two of these usages are taught later, so here is the minimum. A *storage* image is read and written by a shader at
whole-texel coordinates, with no sampler ([Lesson 56](lesson:56)). An *input attachment* is read by a fragment shader
at its own pixel, from an attachment drawn earlier in the same render pass ([Lesson 67](lesson:67)); it is the one
usage with a choice of features. A third is in [Lesson 45](lesson:45), Step 6's Deeper box. A *transient*
attachment is meant for contents that last only while it is drawn, so a GPU that draws in tiles may never give it
memory of its own. It needs no feature of its own.

Vulkan states each rule where the image is used: at a copy, or when a view of the image is made (the figure's last
column).

@details Deeper: the rules' own words, and two more numbers
For `SAMPLED`: "If usage contains VK_IMAGE_USAGE_SAMPLED_BIT, then the format features of the resultant image view must
contain VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT" (VUID-VkImageViewCreateInfo-usage-02274). The colour rule is 08931,
the number SDK 1.4.357's registry and validation layer give it; its text also accepts an NVIDIA extension's feature,
`VK_FORMAT_FEATURE_2_LINEAR_COLOR_ATTACHMENT_BIT_NV`, which the figure leaves out. `vkCmdCopyImage` states the
transfer rules too, as VUID-vkCmdCopyImage-srcImage-01995 and VUID-vkCmdCopyImage-dstImage-01996. The figure names the
copies to and from a buffer, because those are the ones the framework records (Lessons 26 and 48).
@end

## Step 3 · 32 bits, and 64 {background}

`vkGetPhysicalDeviceFormatProperties`, Vulkan 1.0's question, which Lesson 10's `FindSupportedFormat` asks, answers in
`VkFormatFeatureFlags`: a 32-bit word with room for only 31 flags, bits 0 to 30. Vulkan 1.3 added features at bit 31
and above, so it answers in `VkFormatFeatureFlags2`, 64 bits:

@figure bits

The 64-bit answer comes back through a chain. Every Vulkan structure of this kind begins with `sType`, a number saying
which structure it is, and `pNext`, a pointer to one more structure, or null ([Lesson 06](lesson:6), Step 5). The
newer call, `vkGetPhysicalDeviceFormatProperties2`, fills a `VkFormatProperties2`, whose own sets are still the 32-bit
ones. A `VkFormatProperties3` chained behind it gets the 64-bit sets:

| The driver reads | its `sType` | its `pNext` | what it fills in |
|---|---|---|---|
| the `VkFormatProperties2` | `VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2` | the `VkFormatProperties3` | `formatProperties`: the three sets, 32 bits each |
| the `VkFormatProperties3` | `VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3` | null: the end | the three sets, 64 bits each |

The two answers side by side, for optimal tiling:

@terminal renders/make.out 39-44

They agree on every bit 1.0 has. The rest only the 64-bit answer holds. `STORAGE_READ_WITHOUT_FORMAT` is bit 31.
`D16_UNORM`'s `SAMPLED_IMAGE_DEPTH_COMPARISON` is bit 33: it says a shader may compare against the texels' depths, as a
shadow map's reads do (the comparison sampler of Lesson 26, Step 10). So the 1.0 answer cannot say a depth format can
be a shadow map.

{os|Two bits here have no 1.3 name:|Three bits here have no 1.3 name:} bit 46, `0x400000000000`, which Vulkan 1.4 added (this GPU is a 1.4 device), and the
buffer's bit 29, `0x20000000` in Step 1, an extension's{os||, and bit 59, `0x800000000000000`, another extension's. `0x800400000000000` is bits 59 and 46 together}. The framework accepts no GPU below Vulkan 1.3 (Lesson 06), so
it can always ask the 64-bit question.

@details Deeper: why bit 31 was never a flag
The specification's rule for every flag type: "Only the low-order 31 bits (bit positions zero through 30) are
available for use as flag bits". Its note gives the reason: "This restriction is due to poorly defined behavior by C
compilers given a C enumerant value of `0x80000000`. In some cases adding this enumerant value may increase the size of
the underlying Vk*FlagBits type, breaking the ABI." The extension that brought the 64-bit flags,
`VK_KHR_format_feature_flags2`, calls `VkFormatFeatureFlagBits` "limited to 31 flags". Bit 46 is
`VK_FORMAT_FEATURE_2_HOST_IMAGE_TRANSFER_BIT`, from the extension `VK_EXT_host_image_copy`, which Vulkan 1.4 took in.
Bit 29 is ray tracing's `VK_FORMAT_FEATURE_2_ACCELERATION_STRUCTURE_VERTEX_BUFFER_BIT_KHR`.{os|| Bit 59 is `VK_FORMAT_FEATURE_2_COPY_IMAGE_INDIRECT_DST_BIT_KHR`, from `VK_KHR_copy_memory_indirect`.}
@end

## Step 4 · What every device must have {background}

A few formats are promised everywhere. The specification's "Required Format Support": "Implementations must support
at least the following set of features on the listed formats". Its tables give features of optimal tiling and of
buffers only, so nothing is required of linear tiling. Among them:

- `R8G8B8A8_UNORM` can be sampled with linear filtering, stored to, drawn into with blending, blitted and copied, and
  be a vertex buffer and a texel buffer (Step 1).
- `D16_UNORM` can be sampled and be a depth attachment.
- For 24 or 32 bits of depth: "must be supported for at least one of VK_FORMAT_X8_D24_UNORM_PACK32 and
  VK_FORMAT_D32_SFLOAT". A renderer that wants more depth than `D16` must ask which.
- Of the depth formats' buffers: "bufferFeatures must not support any features for these formats".
- Of the compressed formats, every format of at least one [[family]]: BC, ETC2 and EAC, or ASTC's LDR formats.

Across the whole table of Lesson 49, this machine's GPU:

@terminal renders/make.out 32-38

{os|So 95 of the 215|So 94 of the 215} formats have no image features here, with either tiling. Linear tiling has the same features as
optimal for 209 (two empty sets count as the same), and none for any of the 7 depth and stencil formats. Among the
compressed, this GPU has the BC [[family]] and no other, which the rule allows.

@details Deeper: the compressed formats' rule in full
A device gives `SAMPLED_IMAGE`, `BLIT_SRC` and `SAMPLED_IMAGE_FILTER_LINEAR`, with optimal tiling, to every format of
at least one [[family]]: BC, ETC2 and EAC, or ASTC's LDR formats, its 28 UNORM and SRGB ones. The 14 SFLOAT ones, ASTC
HDR, are not required. The PVRTC formats are an extension's (`VK_IMG_format_pvrtc`), and none of them is here.
@end

@details Deeper: the depth formats' buffers on another GPU
On an AMD Radeon RX 9070 XT (a run of yours on 9 November, not kept), the depth formats' buffers reported two features,
`STORAGE_READ_WITHOUT_FORMAT` and `STORAGE_WRITE_WITHOUT_FORMAT`. Those bits only qualify a storage texel buffer, which
these formats cannot be, so they give a buffer nothing. That run cannot be repeated here (lavapipe reports none). So the
test of the required formats checks only the buffer bits a buffer can use.
@end

## Step 5 · The limits of one kind of image {background}

A format's features say whether a usage is possible. They do not say how large an image may be.
`vkGetPhysicalDeviceImageFormatProperties2` answers that for one kind of image: a format, type, tiling, usage and set of
flags. Its answer, a `VkImageFormatProperties`, holds the largest extent, the most mip levels and [[layers]], the
sample counts allowed (one bit each: [Lesson 45](lesson:45), Step 13's `ImageSampleCounts` read them), and a limit on
the bytes. Seven kinds of image, six the device can make and one it cannot, beside the device's own limits:

@terminal renders/make.out 45-58

The limits differ by kind. A 2D image of `R8G8B8A8_UNORM` may have 4 samples (`0x5` is the bits for 1 and 4). A
cube-compatible, a linear or a 3D one may have only one. A 3D image has one layer. A kind the device cannot make is
`VK_ERROR_FORMAT_NOT_SUPPORTED`, the last lines. The byte limit, `maxResourceSize`, is not checked before
`vkCreateImage`: no query gives an image's size in bytes to compare with it, and past it "vkCreateImage must fail and
return VK_ERROR_OUT_OF_DEVICE_MEMORY", says the specification.

A format's features do not promise every kind of image either. `BC1_RGB_UNORM_BLOCK` has `SAMPLED_IMAGE` with optimal
tiling here, and the query gives limits for a sampled 2D or 3D image of it, but refuses a 1D one:

@terminal renders/make.out 59-59

So Step 11's check has to catch that case too, where the features say yes and the limits say no.

@details Deeper: what the specification promises of these limits
"sampleCounts will be VK_SAMPLE_COUNT_1_BIT if at least one of the following conditions is true", and among its
conditions are linear tiling, a type other than 2D, and the cube-compatible flag. "maxArrayLayers must be no less than
VkPhysicalDeviceLimits::maxImageArrayLayers, except when ... tiling is VK_IMAGE_TILING_OPTIMAL and type is
VK_IMAGE_TYPE_3D". The device's limits are a floor: "maxExtent.width ≥ VkPhysicalDeviceLimits::maxImageDimension2D",
and so on for each type. The cube line above breaks that: a cube-compatible image's `maxExtent` is 16384, below
`maxImageDimensionCube`, 32768. The framework goes by the query, which is what Vulkan's rule for `vkCreateImage` names:
"extent.width must be less than or equal to imageCreateMaxExtent.width (as defined in Image Creation Limits)"
(VUID-VkImageCreateInfo-extent-02252). For a kind the device cannot make, "all members of imageFormatProperties will be
filled with zero".
@end

## Step 6 · What happens if you do not ask {background}

Four images this machine's GPU cannot make, each asked for anyway through plain `vkCreateImage`, with the validation
layer on. The layer's version is the run's first line:

@terminal renders/make.out 1-1

The run is set up as the tests are. Their messenger has a callback, the function the layer calls with each message
(Lesson 10, Step 9). It answers `VK_TRUE`, which tells the layer to stop a call it reports. Beside each image, what
this lesson's `CheckImageSupport` (Step 11) says of the same description. Then the storage rule at a view:

@terminal renders/make.out 60-82

For each of the four images, `vkCreateImage` returned `VK_ERROR_VALIDATION_FAILED`: the layer reported the call and,
because the callback answered `VK_TRUE`, stopped it. For a usage the format cannot serve, layer 1.4.357 reported
02251, "Each of the following values (as described in Image Creation Limits) must not be undefined". The device has
no such kind of image, so its limits are undefined. The last two entries are a storage image the device can make, with
`VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT` (a view may use another format of the same size). Its view in `R8G8B8A8_SRGB`
broke the table's own rule, 02275. The first entry's two answers differ on purpose. The layer reports that the device
has no such kind of image (02251). `CheckImageSupport` asks the features first (Step 11) and names the usage the
format lacks (02275).

Without the layer, or with FRG's own messenger, whose callback answers `VK_FALSE` ([Lesson 10](lesson:10#step-24),
Step 24), nothing stops such a call: it reaches the driver. It is invalid, and Vulkan does not say what it does;
what a driver does with it was not measured. So the framework asks first, and gives the reason in words.

# Part 2 · Where the code goes

## Step 7 · One new file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Formats/FormatSupport.cpp` (new) | the eight functions of `FormatSupport.hpp` | 8 to 11 |

`FormatSupport.hpp` is given, with its two structures, `FormatFeatures` and `ImageLimits`, in `namespace FRG::Formats`.
The new file starts as `frg/src/README.md` shows:

- the module's `Pch.hpp`, the file's own header and the headers it uses;
- a `using namespace` line for `FRG::Core` (for `Result`, `Error` and `NameOf`) and one for `FRG::Resources` (for
  `ImageDesc`);
- then its definitions inside `namespace FRG::Formats`.

Run `TestEngine.bat 50` from the `frg` folder before writing anything. All 9 tests wait, for eight functions:

@terminal sim/step-0.txt 25-40

# Part 3 · Build it

## Step 8 · A format's features {quick sim=8} `FormatFeatures QueryFormatFeatures(VkPhysicalDevice physical, VkFormat format) noexcept;   VkFormatFeatureFlags2 TilingFeatures(const FormatFeatures& features, VkImageTiling tiling) noexcept;   std::string FormatFeatureNames(VkFormatFeatureFlags2 features);`

`QueryFormatFeatures` asks the device for one format's three sets (Step 1), in 64 bits (Step 3), and keeps them in a
`FormatFeatures`: `format`, then `linear`, `optimal` and `buffer`. `TilingFeatures` picks the set an image of a given
tiling uses. `FormatFeatureNames` turns bits into words, for the messages of Steps 9 and 11. `physical` is the GPU,
which a `Device` gives with `PhysicalHandle()` (Lesson 10, Step 28):

```
FormatFeatures d16 = QueryFormatFeatures(physical, VK_FORMAT_D16_UNORM);
    // d16.format VK_FORMAT_D16_UNORM; d16.optimal 0x20001de01, bit 33 among them; d16.linear 0; d16.buffer 0
VkFormatFeatureFlags2 optimal = TilingFeatures(d16, VK_IMAGE_TILING_OPTIMAL);   // 0x20001de01: d16.optimal
VkFormatFeatureFlags2 linear = TilingFeatures(d16, VK_IMAGE_TILING_LINEAR);     // 0: d16.linear
std::string names = FormatFeatureNames(optimal);
    // "SAMPLED_IMAGE | DEPTH_STENCIL_ATTACHMENT | BLIT_SRC | BLIT_DST | SAMPLED_IMAGE_FILTER_LINEAR |
    //  TRANSFER_SRC | TRANSFER_DST | SAMPLED_IMAGE_FILTER_MINMAX | SAMPLED_IMAGE_DEPTH_COMPARISON"
```

@linux
With the Linux recording's lavapipe, `d16.optimal` has bit 59 too (Step 3): it is `0x80000020001de01`, and `names` ends
with one name more, the number `0x800000000000000`.
@end

**The contract.** `QueryFormatFeatures` returns the format asked about and the three 64-bit sets; `TilingFeatures` the
set of that tiling, and 0 for any other tiling. `FormatFeatureNames` names Vulkan 1.3's 27 bits, lowest first, joined by
`" | "`, then any other bits as one hexadecimal number, last; no bits at all is `none`.

The 27 are bits 0 to 23 and 31 to 33, each named as the header spells it without `VK_FORMAT_FEATURE_2_` and `_BIT`:
`VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT` is `SAMPLED_IMAGE`. The header lists them out of the order of their values
(bit 13, `SAMPLED_IMAGE_FILTER_CUBIC`, comes after bit 33), and lists bit 46 beside them.
Further cases:

| Call | Result |
|---|---|
| `FormatFeatureNames(0u)` | `none`: an empty string in a message reads as a mistake |
| `FormatFeatureNames(VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT)` | `SAMPLED_IMAGE | TRANSFER_DST`: the order of the bits, not of the code |
| `FormatFeatureNames(VK_FORMAT_FEATURE_2_STORAGE_WRITE_WITHOUT_FORMAT_BIT)` | `STORAGE_WRITE_WITHOUT_FORMAT`, bit 32 |
| `FormatFeatureNames(0x400000000000)`, bit 46 | `0x400000000000`: not one of the 27 |
| `FormatFeatureNames(VK_FORMAT_FEATURE_2_VERTEX_BUFFER_BIT | 0x400020000000)` | `VERTEX_BUFFER | 0x400020000000`: bits 29 and 46 together, as one number, lowercase, no padding |
| `TilingFeatures(d16, VK_IMAGE_TILING_DRM_FORMAT_MODIFIER_EXT)` | 0: that tiling, an extension's, has features of its own, which these sets do not describe |

@byhand
Q: A `QueryFormatFeatures` that reads the three sets of the `VkFormatProperties2` itself. What is `d16.optimal`, and which name leaves `names`?
A: `0x1de01`, Step 3's 1.0 answer: `SAMPLED_IMAGE_DEPTH_COMPARISON`, bit 33, is gone{os||, and so is bit 59, the number at the end}. The test of the 64-bit features fails on `D16_UNORM`.
Q: A `QueryFormatFeatures` that never sets the outer structure's `pNext`. What is `d16.optimal`?
A: 0. Nothing was chained, so nothing fills the `VkFormatProperties3`, and it keeps the zeros it was made with.
Q: A `FormatFeatureNames` that adds each name but never clears its bit from the copy. `FormatFeatureNames(VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT)`?
A: `SAMPLED_IMAGE | 0x1`: the bit is still in the copy at the end, so it is shown a second time, as a number.
Q: A table that also names bit 46, `HOST_IMAGE_TRANSFER`. What does `FormatFeatureNames(0x400000000000)` give?
A: `HOST_IMAGE_TRANSFER`. The test expects `0x400000000000`: the names are Vulkan 1.3's, and anything newer is a number.

**Write** the three functions, in the new file.

@details Need a reminder? An array of pairs, and std::snprintf
`const std::pair<VkFormatFeatureFlags2, const char*> table[] = {{bit, "NAME"}, ...};` is a fixed array of pairs, and
`for (const auto& [bit, name] : table)` walks it, naming each pair's two halves. `std::snprintf(text, sizeof text,
"0x%llx", static_cast<unsigned long long>(value))` writes a 64-bit value in lowercase hexadecimal: `%llx` reads an
`unsigned long long`, and the cast gives it one.
@end

@nudge
Two structures, one chained to the other. Which one does the call take, and which one holds the answer you keep?

@nudge
`FormatFeatureNames` walks a table in the order of the bits. What must happen to a bit once it is named, so that only
the unnamed ones are left at the end?

@mine

@seen Three: `FormatFeatureNames`, and the two GPU tests of the features: the 64-bit one, and the formats every device
must have. `TilingFeatures` shares its test with Step 9's `FeaturesForImageUsage`, and waits for it.

## Step 9 · What a usage needs, and what a format lacks {think sim=9} `VkFormatFeatureFlags2 FeaturesForImageUsage(VkImageUsageFlags usage) noexcept;   std::vector<std::string> ImageFormatProblems(const Resources::ImageDesc& desc, const FormatFeatures& features);`

`FeaturesForImageUsage` gives the features a usage needs. `ImageFormatProblems` checks an image against its format's
features, and lists every usage they cannot serve with the image's tiling, one sentence each. Neither calls Vulkan:
the features come in as a parameter, so the trace makes them by hand. An `ImageDesc` (Lesson 26, Step 16) describes an
image; a new one is 2D, `R8G8B8A8_UNORM`, optimal tiling, one mip level, one layer, one sample, and no usage.

```
VkFormatFeatureFlags2 need = FeaturesForImageUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
    // need: SAMPLED_IMAGE | TRANSFER_DST
ImageDesc desc;                         // 2D, R8G8B8A8_UNORM, OPTIMAL tiling, no usage yet
desc.format = VK_FORMAT_R8G8B8A8_SRGB;
desc.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT;
FormatFeatures srgb;                    // linear, optimal and buffer: no features
srgb.format = VK_FORMAT_R8G8B8A8_SRGB;
srgb.optimal = VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT;   // optimal: SAMPLED_IMAGE only
std::vector<std::string> problems = ImageFormatProblems(desc, srgb);
    // problems[0]: "TRANSFER_SRC usage needs the format feature TRANSFER_SRC, which VK_FORMAT_R8G8B8A8_SRGB
    //               with OPTIMAL tiling does not have (VUID-vkCmdCopyImageToBuffer-srcImage-01998)"
    // problems[1]: "STORAGE usage needs the format feature STORAGE_IMAGE, which VK_FORMAT_R8G8B8A8_SRGB
    //               with OPTIMAL tiling does not have (VUID-VkImageViewCreateInfo-usage-02275)"
    // SAMPLED: nothing, the format has SAMPLED_IMAGE
```

**The contract.** `FeaturesForImageUsage` adds, for each of the six usages of Step 2's figure that `usage` holds, its
feature; `INPUT_ATTACHMENT` and `TRANSIENT_ATTACHMENT` add nothing. `ImageFormatProblems` checks the features of
`desc.tiling` and returns one sentence per usage they cannot serve, in the order of the usage bits; empty is none.

Each sentence is the usage without `VK_IMAGE_USAGE_` and `_BIT`, ` usage needs the format feature `, the feature by
`FormatFeatureNames`, `, which `, and the format by `NameOf` (`Core/VkNames.hpp`, given: it names any `VkFormat`).
Then come ` with `, the tiling (`OPTIMAL`, `LINEAR` or `another`), ` tiling does not have (`, the VUID of Step 2's
figure, and `)`. Further cases:

| The image, and the format's features | `problems` |
|---|---|
| `R8G8B8_UNORM`, sampled; features with linear tiling only | one sentence: `VK_FORMAT_R8G8B8_UNORM with OPTIMAL tiling has no features on this device: no image of it can be made (VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251)`, Step 6's rule, and nothing per usage |
| the same, with `LINEAR` tiling | empty: those features are its own |
| `D32_SFLOAT`, an input attachment; only `DEPTH_STENCIL_ATTACHMENT` | empty |
| `R8G8B8A8_UNORM`, an input attachment; only `COLOR_ATTACHMENT` | empty |
| `R8G8B8A8_UNORM`, an input attachment; only `SAMPLED_IMAGE` | `INPUT_ATTACHMENT usage needs the format feature COLOR_ATTACHMENT or DEPTH_STENCIL_ATTACHMENT, which VK_FORMAT_R8G8B8A8_UNORM with OPTIMAL tiling does not have (the specification's Format Feature Dependent Usage Flags table)`, last |
| each of the six usages alone, its feature missing | one sentence, ending in that usage's VUID and `)` |

@byhand
Q: A version that, finding a usage the format cannot serve, stops there. In the trace, what is `problems`?
A: Only the `TRANSFER_SRC` sentence. The test asks for both, `TRANSFER_SRC`'s first, so that one run shows every fault, as Lesson 48's `ImageViewProblems` reports every rule a view breaks.
Q: A version that checks `features.optimal` whatever the tiling. The `R8G8B8_UNORM` rows: what does the `LINEAR` image get?
A: The "has no features" sentence, for a format that has the feature with the image's own tiling.
Q: A `FeaturesForImageUsage` that adds `COLOR_ATTACHMENT` for an input attachment. What does `FeaturesForImageUsage(VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT)` give, and why is that wrong?
A: `COLOR_ATTACHMENT`. A depth input attachment needs only the depth feature: one set of bits that must all be there cannot say "either", which is why `ImageFormatProblems` checks it on its own.
Q: A version without the "no features" sentence. The first further case?
A: `SAMPLED usage needs the format feature SAMPLED_IMAGE, which VK_FORMAT_R8G8B8_UNORM with OPTIMAL tiling does not have (VUID-VkImageViewCreateInfo-usage-02274)`: one sentence per usage, when the real trouble is that no image of it can be made at all.

**Write** `FeaturesForImageUsage` and `ImageFormatProblems`.

@details Need a reminder? A struct inside a function, and std::string from a string_view
A function may declare a small struct for its own use, `struct Need { VkImageUsageFlagBits usage; const char* name;
... };`, then an array of them, and walk it in one loop. `NameOf(format)` gives a `std::string_view`: `+` does not join
two of those, so make the first piece a `std::string` (`std::string(NameOf(format))`), and add the rest to it.
@end

@nudge
Six usages, each with a name, a feature and a VUID, in the order of their bits. What shape of data lets one loop check
all six?

@nudge
The input attachment needs one of two features. Where in the function does that check go, so that its sentence comes
last?

@mine

@seen Five: what each usage needs, with `TilingFeatures`, and every usage a format cannot serve.

## Step 10 · The limits of a kind of image {quick sim=10} `Core::Result<ImageLimits> QueryImageLimits(VkPhysicalDevice physical, const Resources::ImageDesc& desc);   std::vector<std::string> ImageLimitProblems(const Resources::ImageDesc& desc, const ImageLimits& limits);`

`QueryImageLimits` asks the device for the limits of the kind of image a description makes (Step 5), and keeps them in
an `ImageLimits`: `maxExtent`, `maxMipLevels`, `maxArrayLayers`, `sampleCounts`, `maxResourceSize`. `ImageLimitProblems`
compares the image with them. `Result<T>` is [Lesson 10](lesson:10)'s: a value, or an `Error` with a code and a
detail; `*answer` is the value.

```
ImageDesc desc;                                     // 2D, R8G8B8A8_UNORM, OPTIMAL tiling, 1 level, 1 layer, 1 sample
desc.extent = {16u, 16u};
desc.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
Result<ImageLimits> answer = QueryImageLimits(physical, desc);
    // answer: maxExtent 16384 x 16384 x 1, maxMipLevels 15, maxArrayLayers 2048,
    //         sampleCounts 0x5 (1 and 4), maxResourceSize 4294967295
desc.extent.width = 16385u;                         // one texel wider than maxExtent allows
std::vector<std::string> past = ImageLimitProblems(desc, *answer);
    // past: "the width 16385 is more than this kind of image can have, 16384 (VUID-VkImageCreateInfo-extent-02252)"
desc.format = VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK;     // no features at all here (Step 1)
Result<ImageLimits> none = QueryImageLimits(physical, desc);
    // NotSupported: "the device makes no 2D image of VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK with OPTIMAL tiling,
    //   usage SAMPLED and flags 0x0 (vkGetPhysicalDeviceImageFormatProperties2: VK_ERROR_FORMAT_NOT_SUPPORTED)"
```

**The contract.** `QueryImageLimits` asks with the description's format, type, tiling, usage and flags; no such kind of
image is `NotSupported`, with the sentence above. `ImageLimitProblems` returns one sentence per value past its limit,
in the order below, then the samples; equal to a limit is allowed.

The refusal names:

- the type (`1D`, `2D`, `3D`, or `unknown`);
- the tiling as in Step 9;
- the usage as Vulkan 1.0's eight usage bits by name, lowest first, joined by `" | "` (as Step 8 names features,
  `none` for none);
- the flags as `0x` and hexadecimal.

Further cases, with the test's limits: `maxExtent` 64 x 32 x 1, 7 levels, 4 [[layers]], samples 1 or 4:

| The image | `problems` |
|---|---|
| 64 x 32, depth 1, 7 levels, 4 [[layers]], 4 samples: every value at its limit | empty |
| 65 wide | `the width 65 is more than this kind of image can have, 64 (VUID-VkImageCreateInfo-extent-02252)` |
| 33 high | `the height 33 ...`, 32, `extent-02253` |
| depth 2 | `the depth 2 ...`, 1, `extent-02254` |
| 8 levels | `mipLevels 8 ...`, 7, `mipLevels-02255` |
| 5 layers | `arrayLayers 5 ...`, 4, `arrayLayers-02256` |
| 2 samples | `2 samples is not one of the counts this kind of image can have, 0x5 (VUID-VkImageCreateInfo-samples-02258)`: one of, not at most |
| 65 wide and 5 layers | both, the width's first, holding 65 and 64 |

And on the GPU: a linear sampled image of `R8G8B8A8_UNORM` gets `sampleCounts` `0x1` (Step 5's table). A
cube-compatible one of `ETC2_R8G8B8_UNORM_BLOCK`, a transfer destination and sampled, is refused with `the device makes
no 2D image of VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK with OPTIMAL tiling, usage TRANSFER_DST | SAMPLED and flags 0x10
(vkGetPhysicalDeviceImageFormatProperties2: VK_ERROR_FORMAT_NOT_SUPPORTED)` (`0x10` is
`VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT`).

@byhand
Q: An `ImageLimitProblems` that refuses a value equal to its limit. The first row of the table?
A: Five sentences: the width 64, the height 32, the depth 1, mipLevels 7 and arrayLayers 4. The samples are not compared by size, so 4 still passes. Three tests fail.
Q: A `QueryImageLimits` that always asks with optimal tiling. The linear image's `sampleCounts`?
A: `0x5`, the optimal image's answer: the limits of another kind of image.
Q: A `QueryImageLimits` that writes the flags with `%u`. The cube-compatible refusal?
A: It ends `and flags 16 (...)`. The test looks for `flags 0x10`.
Q: A `QueryImageLimits` that turns every negative result into `VulkanCallFailed`. What is `none`?
A: `VulkanCallFailed`: a device that has answered "no such kind" is reported as a broken call.

**Also required.** Any other negative result is `Error(ErrorCode::VulkanCallFailed,
"vkGetPhysicalDeviceImageFormatProperties2", result)`. Nothing is logged: asking is not failing. No `maxResourceSize`
check (Step 5). No test causes that error, watches the log, or reaches `unknown`, `none` or a usage bit past the
eight: these are checked only by reading.

**Write** `QueryImageLimits` and `ImageLimitProblems`.

@details Need a reminder? A lambda that captures
`auto over = [&](const char* what, uint32_t value, uint32_t most) { ... };` is a small function written inside
another. `[&]` lets its body use the outer function's variables, by reference: it can add to a list declared before
it. Each call is then one line.
@end

@nudge
Five fields of the description go into the question. Which of them would change the answer for the same format?

@nudge
Which result of the call is an answer, not a failure, and what must the refusal name so its reader knows what to
change?

@mine

@seen Seven: the limit problems, and `QueryImageLimits` on the GPU, a kind it can make and one it cannot.

## Step 11 · One question: can this image be made? {think sim=11} `Core::Result<void> CheckImageSupport(VkPhysicalDevice physical, const Resources::ImageDesc& desc);`

`CheckImageSupport` answers one question before `vkCreateImage` is asked: can this device make this image? It puts
Steps 8 to 10 together, and gives every reason at once. [Lesson 48](lesson:48), Step 12's `ImageView::Create` does so
with its rules: `the image view 'name' breaks 2 rules:`, then each rule on a line of its own, after two spaces.

```
ImageDesc desc;
desc.extent = {16u, 16u};
desc.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
Result<void> yes = CheckImageSupport(physical, desc);   // success: the device can make it
desc.debugName = "wide";
desc.extent.width = 65536u;                             // four times maxImageDimension2D, 16384
Result<void> no = CheckImageSupport(physical, desc);
    // NotSupported: "the image 'wide' cannot be made on this device: 1 reason:\n  the width 65536 is more than
    //   this kind of image can have, 16384 (VUID-VkImageCreateInfo-extent-02252)"
    // nothing is logged
```

**The contract.** The features' problems (Step 9) first; only when there are none, the limits (Step 10), a
`NotSupported` from the query being one reason. No reasons is success; otherwise one `NotSupported` error listing them.

The error's text is `the image`, then ` 'NAME'` when `desc.debugName` is not empty, then ` cannot be made on this
device: `, the count, and ` reason:` for one or ` reasons:` for more; then each reason after a line break and two
spaces. A refusal by the query becomes the reason: its detail, a space, and
`(VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251)`, the rule `vkCreateImage` would break (Step 6). Further cases:

| The image | `CheckImageSupport` |
|---|---|
| 16 x 16 `R8G8B8A8_SRGB`, storage | `the image cannot be made on this device: 1 reason:`, then `STORAGE usage needs the format feature STORAGE_IMAGE, which VK_FORMAT_R8G8B8A8_SRGB with OPTIMAL tiling does not have (VUID-VkImageViewCreateInfo-usage-02275)` |
| a 16-texel 1D image of `BC1_RGB_UNORM_BLOCK`, sampled (Step 5) | `... 1 reason:`, then the refusal of Step 10 for a 1D image of `VK_FORMAT_BC1_RGB_UNORM_BLOCK`, a space, and the VUID above |
| 65536 x 16, 4096 [[layers]], sampled, named `wide` | `the image 'wide' cannot be made on this device: 2 reasons:`, then the width's sentence, then `arrayLayers 4096 is more than this kind of image can have, 2048 (VUID-VkImageCreateInfo-arrayLayers-02256)` |

@byhand
Q: A version with no "no reasons is success" check: it always builds the text. What is `yes`?
A: `NotSupported`, with `the image cannot be made on this device: 0 reasons:`: an image the device can make, refused.
Q: A version that asks the limits even when the features have already given reasons, and keeps the limits' answer. The storage image of `R8G8B8A8_SRGB`?
A: `2 reasons:`: the STORAGE one, then the query's refusal, `the device makes no 2D image of VK_FORMAT_R8G8B8A8_SRGB with OPTIMAL tiling, usage STORAGE ...`, with 02251: the same fault twice.
Q: A version that leaves out the query's refusal. The 1D image of BC1?
A: Success: the features allow a sampled image of BC1, and the one thing that says "no 1D image" was dropped. The test of that refusal fails.
Q: A version that ignores `ImageLimitProblems`. What are `yes` and `no`?
A: Both success. The image four times too wide passes, and so would the agreement test's image one texel too wide.

**Also required.** Nothing is logged: a refusal is an answer, and the caller decides to log it, try another format, or
skip a test (the header's "What to log"). Any error from the query but `NotSupported` is returned as it is; no test can
cause one, so that part is checked only by reading it.

**Write** `CheckImageSupport`.

@nudge
`Result<ImageLimits>` tells an error from a value with `if (!limits)`, and `limits.GetError().Code()` says which
error. Which codes are a reason, and which are returned as they are?

@nudge
One list of reasons, filled by Step 9 or by Step 10. What decides which one fills it?

@mine

@seen All nine: an image the device can make passes, and one too wide and one of a usage its format lacks are refused
with their reasons.

# Run the tests

## Step 12 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 50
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

**Done when** all 9 pass, and `TestEngine.bat 50 upto` passes too. Five need a GPU, and say they are skipped on a
machine without one. The last makes each of its 43 images with plain `vkCreateImage`: an image `CheckImageSupport`
passes must draw no error from the validation layer, and one it refuses at least one, or fail. It is skipped, saying
why, when the validation layer is not installed.

@details Deeper: how the tests themselves were tested
43 wrong versions of the reference engine's code for this lesson were run, each with one mistake against a rule of
Steps 8 to 11, through `TestEngine.bat 50` (`renders/mutations.py`, `renders/mutations.out`). 40 of them fail at least
one of the 9 tests. 3 pass all 9, and the steps say so where they belong:

- a `QueryImageLimits` that reports another failed call as `NotSupported`, and one that logs its refusal (Step 10);
- a `CheckImageSupport` that takes a failed query as a reason (Step 11).
@end

@box At work
Ask before you make. An engine that loads a texture in a format the device may lack, or makes a render target of one,
calls `CheckImageSupport` first. When it says no, the engine picks another format from a list in order of preference,
as Lesson 10's `FindSupportedFormat` does for depth. A test that needs a format asks the same way. When the device
does not have it, the test skips rather than fails, since a missing format is no fault and the test has nothing to
check.
Lesson 52 is about that choice.
@end

# Going deeper

@details Why linear tiling has no promises
Linear tiling lays the texels out row by row so that the CPU can read and write them through a mapping. The
specification promises it nothing (Step 4), so a device may support it for few formats and uses, or none. This
machine's GPU, which runs on the CPU, gives it what it gives optimal tiling for colour formats and nothing for depth
(Step 4). The framework fills its images by copies from a buffer (Lessons 26 and 48), so its own images are optimal,
and it never needs linear features.
@end

# Where this shows up next

- [Lesson 51](lesson:51) is compressed formats: BC, ETC2 and ASTC, a block at a time.
- [Lesson 52](lesson:52) asks before it tests: features, limits and formats, and when to skip.
