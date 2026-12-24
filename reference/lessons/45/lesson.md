lesson: 45
title: Multisampling and resolve
emoji: 🔬
kind: Engine
time: about two and a half hours, in two sittings: the warm-up and Steps 1 to 8 (multisampling measured on a GPU), then Steps 9 to 16 (the code). Step 8 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 44, about ten minutes. A colleague's menu comes out a dull grey-blue over the sky: before you
open a hint, say whether what is in the menu's [[layer]] is straight colour or premultiplied.

@fixit 44a

# Before you start

@outcome
Drawing with several samples a pixel and averaging them into one: soft edges in place of staircases. Each part is
measured on the course's GPU first: an edge at one sample and at four, which run of the fragment shader writes which
sample, and what the device can draw with. The resolve and its rules, and alpha to coverage, are measured too. Your
FRG gains two device features, two rules in `MissingDeviceFeatures`, and the nine functions of `Multisample.hpp`.
Eleven of the 19 tests need a GPU.

**Time:** about two and a half hours, in two sittings: the warm-up and Steps 1 to 8 (multisampling measured on a GPU),
then Steps 9 to 16 (the code). Step 8 is a good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · An edge at one sample and at four {background}

**What it is for.** A slanting edge drawn with one test a pixel is a staircase: each pixel on the edge is all the
triangle's colour or none of it.

**Where it sits.** Lesson 25, Step 5 put 4 *samples* in a pixel, at fixed places from the specification's table. Its
tests drew into such an image and then *resolved* it: averaged each pixel's samples into one value of an ordinary
image. That is
{{multisampling|multisampling|multisampled,MSAA|Testing coverage at several samples in each pixel and keeping a colour for each, then resolving them into one pixel: edges get the shades in between, at the cost of memory for every sample.}}.
This lesson builds it into FRG.

**One edge, by numbers.** Every run on this page uses the course's GPU: lavapipe, Mesa's Vulkan 1.4.318 driver,
`llvmpipe (LLVM 21.1.7, 256 bits)`, which runs on the CPU, on Windows 11 with the validation layer of the Vulkan SDK
1.4.357. Each block of Part 1 is a part of `renders/make.out`, the output of one measuring program built against the
reference engine (the program is not in your copy). A white triangle on black, corners (1, 1), (15, 5) and (5, 15) in
pixels, is drawn into a 16 by 16 image (the tests' canvas, Step 5). First at one sample a pixel, each covered pixel
printed as `4` to match the grid after it:

@terminal renders/make.out 17-34

Then into an image of 4 samples a pixel, resolved; each pixel shown as how many of its 4 samples are white:

@terminal renders/make.out 35-52

At one sample, 85 pixels are white and 171 black. At four, 75 are white, and 30 on the edges are a quarter, a half or
three quarters white (6, 18 and 6 of them): the staircase has steps in between.

@figure pixel

## Step 2 · One run, several samples {background}

**What it is for.** Four samples could mean four runs of the fragment shader, four times the work. Multisampling does
not do that.

**Where it sits.** A *fragment* is Lesson 23's word: one pixel a primitive covers, with the values the fragment shader
runs for there. With several samples it also carries one bit for each sample covered (Lesson 25, Step 6). Multisampling
tests at every sample whether the primitive covers it, but runs the fragment shader once a fragment. The run's colour is
written to the samples covered; the others keep what they had. The run can read which samples those are in the built-in
`gl_SampleMaskIn`, one bit a sample (Lesson 08's table of built-ins).

**One edge, by numbers.** Along Step 1's edge, the number of bits in `gl_SampleMaskIn`:

@terminal renders/make.out 67-84

At all 30 pixels the edge crosses, the bits are exactly the samples covered.

@details Deeper: writing fewer samples than are covered
A shader may write fewer samples than are covered: what it writes to `gl_SampleMask` is ANDed with the samples covered.
White written with `gl_SampleMask[0] = 1`, sample 0 only, over the whole canvas: after the resolve, pixel (8, 8) is 64
of 255, a quarter.
@terminal renders/make.out 59-59
Steps 3 and 5 use it to write one sample alone.
@end

## Step 3 · Running once a sample {background}

**What it is for.** One run a pixel makes multisampling cheap, and leaves the inside of a triangle as it was. A colour
that changes inside a pixel, a fine stripe, is worked out at one place only.

**Where it sits.** The other way is
{{sample shading|sample-shading|sample-rate shading|Running the fragment shader for the samples of a pixel rather than once a pixel; with minSampleShading 1.0, once for each covered sample, each run at its own sample's place, so colour inside a triangle is worked out at every sample.}}:
`GraphicsPipelineBuilder::SetSampleShading(true, 1.0f)`, Lesson 21, Step 18's setter. Its second number,
`minSampleShading`, is the smallest share of the samples that get runs of their own: 1.0 is one run a sample. Only 1.0
is measured here.

**One pixel, by numbers.** Pixel (8, 8), inside the triangle, all 4 samples covered:

@terminal renders/make.out 53-58

@figure shading

- `bitCount(gl_SampleMaskIn[0]) / 4` (GLSL's `bitCount` counts the bits set): 4 bits in the one run, so white (255).
  With sample shading, one bit in each of four runs: a quarter (64).
- `gl_SampleID`, the number of the sample a run is for, divided by 3: a shader that reads it runs once a sample even
  without `SetSampleShading` (Lesson 08's warning). The four runs write 0, 1/3, 2/3 and 1, which average to 127.5,
  stored as 128.
- White where `fract(gl_FragCoord.x) > 0.5` (`gl_FragCoord` is the place the run is for, in pixels; `fract` keeps the
  part after the point): once a pixel, `gl_FragCoord` is the pixel's centre, where the fraction is exactly 0.5: black. Once a sample, it is each sample's place, and the two samples right of the middle make the pixel
  half white.

**What it needs of the device.** A shader that reads `gl_SampleID` or `gl_SamplePosition`, a shader input declared with
the `sample` qualifier, and `SetSampleShading` all need the device feature `sampleRateShading`. Compiled by the
SDK's `glslangValidator`, each of those three shaders declares the SPIR-V capability `OpCapability SampleRateShading`,
and a plain one does not (`renders/caps.out`). Below, a device made without the feature, under *the tests' messenger*
(Lesson 10, Step 9's messenger, as the tests make it). Its callback returns `VK_TRUE`, so the layer stops every call
it reports as an error:

@terminal renders/make.out 85-92

The two shaders are reported by the layer (1.4.357) when their module is made,
`VUID-VkShaderModuleCreateInfo-pCode-08740` ("one of the corresponding requirements must be satisfied" for a
capability the code declares). The call is stopped, so `Build` fails at `vkCreateShaderModule`. The
`gl_SamplePosition` shader was not built there; it declares the same capability. `SetSampleShading` is refused by
`Build` itself, before any Vulkan call: that is Step 10's rule. On a device made with the feature, the same `sample`
input builds, and the layer says nothing.

@details Deeper: where each sample runs, and what was not measured
`gl_SamplePosition` gives a run's place inside the pixel, (0, 0) its top-left corner; reading it also makes the shader
run once a sample. Sample k's position, written to sample k alone through `gl_SampleMask`:
@terminal renders/make.out 60-66
They are Lesson 25's table: the differences, at most 0.003, are rounding, since a quarter of each position is stored in
8 bits and multiplied by 4 again. How long four runs take against one was not measured: the course's GPU is a CPU, and
its times say nothing about a GPU's.
@end

## Step 4 · What the device can draw with {background}

**What it is for.** A program must ask before it makes a 4-sample image: not every device and format allows every
count.

**Where it sits.** A count is one bit of a `VkSampleCountFlags`: `VK_SAMPLE_COUNT_1_BIT` is 0x1, `_4_BIT` 0x4, so
"1 and 4" is 0x5. Two sources give such a set. The device's limits: Vulkan 1.0's `framebufferColorSampleCounts`,
`framebufferDepthSampleCounts` and `framebufferStencilSampleCounts`. Vulkan 1.2 adds the counts for integer colour
formats, and the *resolve modes*, the ways depth and stencil may be resolved (Step 5). On the course's GPU:

@terminal renders/make.out 1-5

And one format's own counts, from `vkGetPhysicalDeviceImageFormatProperties` with one usage:

@terminal renders/make.out 6-16

`R32_UINT` can have 4 samples here, though the integer limit is 1. A limit holds for every format of its kind; the
query gives the counts for that one format. The specification (1.4.357) makes a format's counts "a superset of" its
kind's limit, never less. So Lesson 10, Step 33's `MaxUsableSampleCount`, which reads only the colour and depth
limits, says nothing for an integer format or for stencil. This lesson's `ChooseSampleCount` asks each attachment's format instead:
the last line.

@figure support

@linux
The figure has the counts of the Windows run: where it says "1 4", the course's GPU allows 1, 4 and 8 here.
@end

A colour format asked as a depth attachment is no image: the query returns `VK_ERROR_FORMAT_NOT_SUPPORTED`,
which FRG turns into `NotSupported` (the last `R8G8B8A8_UNORM` line, and the line under it).

@details Deeper: the specification's words
The chapter on additional capabilities covers a format that can be such an attachment at all. Its counts for a colour
attachment are "a superset of" `framebufferColorSampleCounts` (of `framebufferIntegerColorSampleCounts` for an integer
format). For a depth attachment they are a superset of `framebufferDepthSampleCounts`, and of
`framebufferStencilSampleCounts` for a format with stencil. With several usage bits, they are "the intersection of the
per-usage values". Checked in the 1.4.357 specification.
@end

## Step 5 · The resolve {background}

**What it is for.** The samples become one pixel when the rendering ends, so the picture can be shown or read.

**Where it sits.** A *rendering* is what `vkCmdBeginRendering` starts and `vkCmdEndRendering` ends (Vulkan 1.3): draws
into the images it names, its *attachments*. The tests' canvas (`frg/tests/GpuCanvas.hpp`) records one around its
draws. Each attachment is one `VkRenderingAttachmentInfo`:

- the view drawn into
- its layout
- a `loadOp` (what happens to it first: `CLEAR` to a value, or `LOAD` what is there)
- a `storeOp` (what happens at the end: `STORE`, or `DONT_CARE`, leave it undefined)

To resolve, the same structure names a second view, of one sample, and a *resolve mode*:

@figure resolve

**One rule, by numbers.** An integer image holds [[ids]] or counts, whose average means nothing, so it is resolved
with `SAMPLE_ZERO`, sample 0's value. `R32_UINT` at 4 samples, sample s writing 10 (s + 1):

@terminal renders/make.out 93-99

With `AVERAGE`, recorded only, the layer (1.4.357) names the rule broken, 06130. The two lines after it come from the
tests' messenger: it stopped `vkCmdBeginRendering`, so the draw and the end of the rendering were outside any
rendering, and were reported for that.

Depth is resolved with one of the device's `supportedDepthResolveModes`, and every device has `SAMPLE_ZERO`; the
course's GPU has nothing else (Step 4, line 3). The triangle at depth 0.25 over a depth cleared to 1, white written to
sample 0 only in the same draw:

@terminal renders/make.out 139-158

Depth 0.25 is at 91 pixels, exactly those where white reached sample 0.

Step 14 lists every rule a resolve must keep.

@details Deeper: every rule broken, measured
Six resolves, each breaking a rule; first what this lesson's `ResolveProblems` (Step 14) says, then the layer:
@terminal renders/make.out 100-138
The layer (1.4.357) reports each with the same VUIDs; with 06130 above, that is all seven of Step 14's rules. Each
`VUID-vkCmdEndRendering-renderpass` is the tests' messenger again: the stopped `vkCmdBeginRendering` left the end with
no rendering to end.
@end

@details Deeper: one rule ResolveProblems leaves out
A depth attachment and a stencil attachment may be resolved with different modes only where the device's
`independentResolveNone` or `independentResolve` says so (`VUID-VkRenderingInfo-pDepthAttachment-06104` and
`VUID-VkRenderingInfo-pDepthAttachment-06105`). `ResolveProblems` looks at one attachment, so it does not check that
rule; `ReadMultisampleLimits` (Step 11) reads the two bools for a renderer that does.
@end

## Step 6 · The samples need not be stored {background}

**What it is for.** A multisampled image takes as many times the memory as it has samples. Once resolved, the samples
are not read again.

**By numbers.** A 1920 by 1080 image, as `vkGetImageMemoryRequirements` sizes it:

@terminal renders/make.out 159-162

Exactly 4 times at 4 samples. So the attachment's `storeOp` is `DONT_CARE`: the GPU need not write the samples out,
and after the rendering their contents are undefined. A target that a later rendering draws over again keeps its
samples with `STORE`. That rendering starts from them with `LOAD`, and resolves only at the end (the warm-up of
[Lesson 46](lesson:46) is such a frame).

@details Deeper: GPUs that draw in tiles
A GPU that draws in tiles in its own small memory can keep the samples there, resolve them there, and write only the
resolved pixels. An image made with `VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT`, in memory that is
`VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT`, may then never get memory of its own. A transient image has the same sample
counts as any other here (Step 4, the line `colour attachment, transient`). The course's GPU has one memory type and
none of it lazily allocated (the last line above), so none of this can be seen here. A GPU that compresses its samples
may also report other sizes: not measured.
@end

## Step 7 · Alpha to coverage {background}

**What it is for.** Lesson 44, Step 6's cut-outs are in or out a pixel, so their edges are hard.

**Where it sits.** With multisampling, alpha can choose how many samples are covered instead:
{{alpha to coverage|alpha-to-coverage|alpha-to-coverage|With multisampling, the fragment's alpha decides how many of the pixel's samples it covers, so a cut-out's edge gets shades in between without sorting.}},
`SetAlphaToCoverage(true)` (Lesson 21, Step 18).

**By numbers.** White of alpha a over black, at 4 samples:

@terminal renders/make.out 163-174

Alpha 0.25 covers one sample of four, 0.5 two, 0.75 three. Between them, the course's GPU covers one count in half the
pixels and the next in the other half. The specification (1.4.357): "No specific algorithm is specified for converting
the alpha value to a temporary coverage mask", so another GPU's pattern will differ.

*Alpha to one*, `SetAlphaToOne(true)`, then replaces the alpha written with 1; it needs the device feature
`alphaToOne`. The course's GPU offers it (Step 4, line 5); nothing more of it was measured.

# Part 2 · Where the code goes

## Step 8 · Two features, and three files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Devices/Device.cpp` (yours, from Lesson 42) | two setters, and two rows in Lesson 23's table of features | 9 |
| `frg/src/Pipelines/GraphicsPipelineBuilder.cpp` (yours, from Lesson 30) | two more rules in `MissingDeviceFeatures` | 10 |
| `frg/src/Rasterizer/Multisample.cpp` (new) | the nine functions of `Multisample.hpp` | 11 to 15 |

`Multisample.hpp` is new and given, with `MultisampleLimits` and `ResolveDesc`. `Multisample.cpp`'s functions go inside
`namespace FRG::Rasterizer`, with a `using namespace` line above it for each other module the file names: `FRG::Core`
(`Result`, `Error`, `NameOf`) and `FRG::Resources` (`AspectFromFormat`). Run `TestEngine.bat 45` before writing
anything. Sixteen tests wait for the eleven new functions:

@terminal sim/step-0.txt 84-102

Two fail rather than wait, because your `MissingDeviceFeatures` and `Build` exist already and know neither rule
(Step 10). One passes from the start: it tests `RecordClearColorImage` and `RecordResolve`, given whole in
`Commands/Recording.hpp`. `RecordResolve` records `vkCmdResolveImage`, a resolve as a command of its own, outside a
rendering.

@details Deeper: how the two fail
The `MissingDeviceFeatures` test gets no message. The `Build` test's pipeline reaches `vkCreateGraphicsPipelines`, the
layer (1.4.357) reports `VUID-VkPipelineMultisampleStateCreateInfo-sampleShadingEnable-00784`, the tests' messenger
stops the call, and `Build` returns the call's failure, `VulkanCallFailed`:
@terminal sim/step-0.txt 33-47
@end

# Part 3 · Build it

## Step 9 · Two setters and two rows {quick sim=9} `DeviceBuilder& SetSampleRateShading(bool enabled);   DeviceBuilder& SetAlphaToOne(bool enabled);`

Two Vulkan 1.0 features: `sampleRateShading` (Step 3) and `alphaToOne` (Step 7). As for Lesson 26's two (Lesson 26,
Step 21), the setter records the request in the builder's description. A row in `kFeatures10`, Lesson 23's table of
Vulkan 1.0 features (Lesson 23, Step 10), makes it real. Each row pairs the feature's member in `DeviceFeatures` with
its member in Vulkan's `VkPhysicalDeviceFeatures`, and gives its name. Lesson 23's code checks each row against
the GPU, switches it on, and reports it in `EnabledFeatures()`. `instance` is Lesson 10's `Instance`:

```
DeviceBuilder builder;                   // sampleRateShading false, alphaToOne false
builder.SetPresentRequired(false);       // no window here: no queue family needs to present (Lesson 10, Step 28)
builder.SetSampleRateShading(true);      // sampleRateShading true
builder.SetAlphaToOne(true);             // alphaToOne true
Device device = builder.Build(instance).Value();
                                         // EnabledFeatures(): sampleRateShading true, alphaToOne true
```

**The contract.** Each setter stores its flag in the description's features and returns the builder; both are off by
default. Each feature has a row at the end of `kFeatures10`: the two members of its name, and the name as text.

@byhand
Q: A version with the setter but without the `sampleRateShading` row. What does `device.EnabledFeatures().sampleRateShading` say? And Step 3's `gl_SampleID` shader, built into a pipeline on that device?
A: False: the flag never reaches Vulkan, so the device is made without the feature, as Step 3's was. As in Step 3's run, the layer reports `VUID-VkShaderModuleCreateInfo-pCode-08740` when the shader module is made, and the tests' messenger stops that call. The test "sampleRateShading reaches the device, and gl_SampleID runs the shader once a sample" fails (`renders/mutations.out`, "9 row: sampleRateShading never enabled").
Q: A `SetAlphaToOne` that stores nothing. What do the builder and the device say?
A: `alphaToOne` stays false in both. The builder test and the `alphaToOne` test fail ("9 setter: SetAlphaToOne stores nothing").
Q: A `SetAlphaToOne` that turns `sampleRateShading` on too. What does a device made with `SetAlphaToOne(true)` alone say?
A: `alphaToOne` true, and `sampleRateShading` true where false is right. The `alphaToOne` test makes exactly that device and checks that `sampleRateShading` stays off ("9 setter: SetAlphaToOne turns on sampleRateShading too").
Q: The row's name misspelt, `"sampleRateShadin"`. Which test fails?
A: None. The name is printed only in the refusal for a GPU that lacks the feature, and the course's GPU offers both (Step 4's measurement, line 5). It is checked only by reading it ("9 row: the name misspelt (passes)").

**Write** the two setters and the two rows, in your `Device.cpp`.

@mine

@seen The setters' test, and the two devices made with the features: `gl_SampleID` runs once a sample with no
validation error. The two that failed before still fail: they are Step 10's.

## Step 10 · The two rules in MissingDeviceFeatures {quick sim=10} `std::vector<std::string> MissingDeviceFeatures(const GraphicsPipelineDesc& desc, const Devices::DeviceFeatures& enabled);`

`MissingDeviceFeatures` (Lesson 23, Step 11) returns one message for each thing a pipeline description needs that the
device has not enabled. `Build` calls it, and turns a list that is not empty into a `FeatureUnsupported` error, every
message in its detail, before any Vulkan call. Two more rules, the specification's
`VUID-VkPipelineMultisampleStateCreateInfo-sampleShadingEnable-00784`, "If the sampleRateShading feature is not
enabled, sampleShadingEnable must be VK_FALSE", and `-alphaToOneEnable-00785`, the same for alpha to one:

```
DeviceFeatures none;                                // a device with no feature enabled
GraphicsPipelineBuilder b;
b.SetSampleShading(true, 1.0f);                     // sample shading on: one run a sample
std::vector<std::string> missing = MissingDeviceFeatures(b.Desc(), none);
                                                    // missing: one message, "sample shading needs the
                                                    // sampleRateShading feature: DeviceBuilder::SetSampleRateShading(true)"
b.SetAlphaToOne(true);                              // alpha to one on as well
std::vector<std::string> both = MissingDeviceFeatures(b.Desc(), none);
                                                    // both: two messages, that one, then "alpha to one needs the
                                                    // alphaToOne feature: DeviceBuilder::SetAlphaToOne(true)"
```

**The contract.** One message more for each rule broken, exactly those texts, sample shading's first; each rule asked
on its own. Otherwise the list is what it was.

Further cases:

| The change | Gives |
|---|---|
| a `DeviceFeatures` with `sampleRateShading` and `alphaToOne` true in place of `none` | `both` empty |
| `SetSampleShading(false)` and `SetAlphaToOne(false)` | empty |
| `SetSampleCount(VK_SAMPLE_COUNT_4_BIT)` alone | empty: multisampling itself needs no feature |
| `Build` of a sample-shading pipeline on a device made without the feature | `FeatureUnsupported`, with `SetSampleRateShading` in its detail; no Vulkan call is made, so the layer reports nothing |

@byhand
Q: A version that asks about alpha to one only when sample shading had no message (`else if`). What is `both`?
A: One message, sample shading's, where two are right. The test asks for two and fails ("10 rules: alpha to one checked only when sample shading is fine").
Q: The sample shading rule left out. `Build` of the last further case, in the tests?
A: `Build` hands the pipeline to `vkCreateGraphicsPipelines`, the layer reports 00784 there, the tests' messenger stops the call, and `Build` returns `VulkanCallFailed`: Step 8's run, before this step.

**Write** the two rules, at the end of `MissingDeviceFeatures` in your `GraphicsPipelineBuilder.cpp`. Leave `Build` as
it is.

@mine

@seen The two rules, and `Build` refusing sample shading, with `Build` untouched.

## Step 11 · The limits {quick sim=11} `MultisampleLimits ReadMultisampleLimits(VkPhysicalDevice physical) noexcept;`

`ReadMultisampleLimits` reads, once, Step 4's limits into a `MultisampleLimits`, the header's struct: `color`,
`integerColor`, `depth`, `stencil`, `depthResolveModes`, `stencilResolveModes`, `independentResolveNone` and
`independentResolve`, each with a comment naming the property it comes from. The 1.0 counts are in
`VkPhysicalDeviceLimits`. The integer count, the two resolve modes and the two bools are Vulkan 1.2's, in
`VkPhysicalDeviceVulkan12Properties`. `device` is a device made on the course's GPU:

```
MultisampleLimits limits = ReadMultisampleLimits(device.PhysicalHandle());
    // limits: color, depth and stencil 0x5 (1 and 4); integerColor 0x1 (1);
    //   depthResolveModes and stencilResolveModes SAMPLE_ZERO; independentResolveNone and independentResolve false
```

@linux
The comments are the Windows run's. Here colour, depth and stencil are 0xD (1, 4 and 8), and `independentResolveNone` and
`independentResolve` are true (Step 4, lines 2 and 4).
@end

**The contract.** One `vkGetPhysicalDeviceProperties2`, with the 1.2 structure chained to it. Each field comes from
the property its header comment names; each bool is true exactly when its `VkBool32` is `VK_TRUE`.

@byhand
Q: A version that never chains the 1.2 structure. What are `limits.integerColor` and the two resolve modes?
A: 0, all three: the structure was never filled. The test expects at least 1 sample for integer colour and `SAMPLE_ZERO` in both modes, as every device has, and fails ("11 limits: the 1.2 structure not chained").
Q: `integerColor` read from `framebufferColorSampleCounts`. What is it?
A: {os|0x5|0xD} where 0x1 is right. The test compares each field with the device's own property, and fails ("11 limits: integer read from the colour count").
Q: `depth` read from the colour count. What is it, and which test fails?
A: {os|0x5|0xD}, the right value here: on the course's GPU colour, depth and stencil are all {os|0x5|0xD}. No test fails ("11 limits: depth read from the colour count (passes)"). Only another GPU would show it: checked only by reading it.

**Also required.**

- `independentResolveNone` and `independentResolve` each from its own field. Both are {os|false|true} here, so the two swapped
  pass every test ("11 limits: independentResolveNone read from independentResolve (passes)"): checked only by
  reading it.

**Write** `ReadMultisampleLimits`, at the top of the new `Multisample.cpp`.

@details Need a reminder? A structure chained to pNext
Many Vulkan structures start with `sType`, which says what the structure is, and `pNext`, a pointer to one more
structure. `vkGetPhysicalDeviceProperties2` fills a `VkPhysicalDeviceProperties2` and every structure chained after it,
so a structure whose address is in its `pNext` comes back filled. Each structure needs its own `sType`. The 1.0 limits
are inside: `properties.properties.limits`.
@end

@mine

@seen The limits match the device's properties and hold the counts every device must offer.

## Step 12 · The highest count, the common counts, integer formats {quick sim=12} `VkSampleCountFlagBits HighestSampleCount(VkSampleCountFlags allowed, VkSampleCountFlagBits atMost) noexcept;   VkSampleCountFlags CommonSampleCounts(std::span<const VkSampleCountFlags> counts) noexcept;   bool IsIntegerColorFormat(VkFormat format) noexcept;`

Three small answers that Steps 13 and 14 build on. `HighestSampleCount` picks a count a renderer can use.
`CommonSampleCounts` keeps the counts every one of several attachments allows, since attachments drawn together share
one count. `IsIntegerColorFormat` says whether a format is resolved with `SAMPLE_ZERO` (Step 5). `NameOf`
(Lesson 05's `VkNames.hpp`, given) gives a format's name, such as `"VK_FORMAT_R32_UINT"`, and `AspectFromFormat`
(Lesson 26, Step 12) its aspects, colour, depth or stencil:

```
const VkSampleCountFlags oneFour = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;   // 0x5: 1 and 4 allowed
VkSampleCountFlagBits most = HighestSampleCount(oneFour, VK_SAMPLE_COUNT_8_BIT);     // most: 4, the highest not above 8
const VkSampleCountFlags upToEight = 0xFu;                                           // 1, 2, 4 and 8 allowed
const VkSampleCountFlags each[] = {upToEight, oneFour, upToEight};
VkSampleCountFlags common = CommonSampleCounts(each);                                // common: 0x5, what all three allow
bool integer = IsIntegerColorFormat(VK_FORMAT_A2B10G10R10_UINT_PACK32);              // integer: true, _UINT before _PACK32
bool stencil = IsIntegerColorFormat(VK_FORMAT_S8_UINT);                              // stencil: false, a stencil format
```

**The contract.** `HighestSampleCount`: the highest count in `allowed` not above `atMost`; `VK_SAMPLE_COUNT_1_BIT` when
there is none, since one sample is drawing without multisampling. `CommonSampleCounts`: the AND of all the counts;
every bit set for an empty list. `IsIntegerColorFormat`: false for a format with depth or stencil; otherwise true when
its name, cut before its last `_PACK`, ends in `_UINT` or `_SINT`.

Further cases:

| The call | Gives |
|---|---|
| `HighestSampleCount(oneFour, VK_SAMPLE_COUNT_4_BIT)` | 4: "not above" lets the count itself in |
| `HighestSampleCount(oneFour, VK_SAMPLE_COUNT_2_BIT)` | 1 |
| `HighestSampleCount(oneFour, VK_SAMPLE_COUNT_1_BIT)` | 1 |
| `HighestSampleCount(0x7Fu, VK_SAMPLE_COUNT_64_BIT)` | 64: the top bit is a count too |
| `HighestSampleCount(0u, VK_SAMPLE_COUNT_4_BIT)`: nothing allowed | 1 |
| `HighestSampleCount(0x7Fu, VK_SAMPLE_COUNT_8_BIT)`: every count allowed | 8 |
| `HighestSampleCount` of 1 and 16, at most 8 | 1 |
| `CommonSampleCounts` of an empty list | `~VkSampleCountFlags{0u}`, every bit |
| `CommonSampleCounts` of 2 and 4 | 0: nothing in common |
| `IsIntegerColorFormat` of `R32_UINT`, `R64_SINT` | true |
| `IsIntegerColorFormat` of `R8G8B8A8_UNORM`, `D24_UNORM_S8_UINT`, `BC1_RGB_UNORM_BLOCK`, `UNDEFINED` | false |

@byhand
Q: A `HighestSampleCount` that ignores `atMost`. What is `HighestSampleCount(0x7Fu, VK_SAMPLE_COUNT_8_BIT)`?
A: 64, more than asked for. The test fails ("12 highest: atMost ignored").
Q: A version that returns 0 when nothing fits. What is the first further case?
A: 0, which is no sample count at all; the test expects 1 ("12 highest: 0 when nothing fits").
Q: A version that asks `bit < atMost` in place of `bit <= atMost`. What is `HighestSampleCount(oneFour, VK_SAMPLE_COUNT_4_BIT)`?
A: 1, where 4 is right: 4 is allowed and not above 4. The `HighestSampleCount` test asks exactly that and fails, and so does the `ChooseSampleCount` test, which builds on it ("12 highest: atMost itself not allowed").
Q: A walk that starts at 32. What is `HighestSampleCount(0x7Fu, VK_SAMPLE_COUNT_64_BIT)`?
A: 32, where 64 is right: 64 is never looked at ("12 highest: the walk starts at 32").
Q: A `CommonSampleCounts` that keeps only the last list entry. What is `common`? And one that starts at 0 and ORs?
A: 0xF both times, where 0x5 is right: the middle attachment allows no 2 or 8. Both are caught ("12 common: the last only", "12 common: a union from 0").
Q: One that starts at every bit, as it should, but ORs. What is `common`?
A: Every bit, `~VkSampleCountFlags{0u}`: an OR never clears the bits it starts with. Caught ("12 common: OR, not AND").
Q: An `IsIntegerColorFormat` that never asks about the aspects. What are `stencil` and `IsIntegerColorFormat(VK_FORMAT_D24_UNORM_S8_UINT)`?
A: True, both: their names end in `_UINT`. The test checks every Vulkan 1.0 format and fails ("12 integer: depth and stencil formats not excluded").
Q: One that does not cut at `_PACK`. What is `integer`?
A: False: the name ends in `_PACK32`. Caught by the same test ("12 integer: _PACK not cut").

**Write** the three.

@details Need a reminder? std::string_view's search and cut
`std::string_view` refers to characters held elsewhere: it copies none. `name.rfind("_PACK")` gives the position of
the last `"_PACK"`, or `std::string_view::npos` when there is none. `name.substr(0, p)` is the first `p` characters,
and `name.ends_with("_UINT")` (C++20) says whether the name ends so.
@end

@nudge
Each count is one bit, and a larger count a higher bit. Where do you start looking, and how do you step to the next
lower count? `VkSampleCountFlagBits` is an enum: in which type can you count?

@nudge
An AND keeps what both sides have. What must `common` start as, so that the first AND keeps exactly the first entry?

@nudge
`S8_UINT` ends in `_UINT`. Which question must come before the name is read?

@mine

@seen `HighestSampleCount`, `CommonSampleCounts`, and `IsIntegerColorFormat` for each of Vulkan 1.0's 184 formats.

## Step 13 · One format's counts, and the choice {think sim=13} `Core::Result<VkSampleCountFlags> ImageSampleCounts(VkPhysicalDevice physical, VkFormat format, VkImageUsageFlags usage);   Core::Result<VkSampleCountFlagBits> ChooseSampleCount(VkPhysicalDevice physical, std::span<const VkFormat> attachments, VkSampleCountFlagBits wanted);`

`ImageSampleCounts` asks the device what sample counts one format can have with one usage: Step 4's query.
`ChooseSampleCount` takes the formats of the attachments drawn together and returns the highest count, at most
`wanted`, that all of them can have. A multisampled image is a render target, and Vulkan allows several samples only
on a 2D image with optimal tiling, among other things (`VUID-VkImageCreateInfo-samples-02257`), so that is what is
asked. `device` is a
device made on the course's GPU:

```
VkPhysicalDevice gpu = device.PhysicalHandle();
Result<VkSampleCountFlags> rgba = ImageSampleCounts(gpu, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
                               // rgba: 0x5, 1 and 4
Result<VkSampleCountFlags> asDepth = ImageSampleCounts(gpu, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
                               // asDepth: NotSupported, "the device cannot make an optimal 2D image
                               // of VK_FORMAT_R8G8B8A8_UNORM with that usage"
const VkFormat both[] = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_D32_SFLOAT};
Result<VkSampleCountFlagBits> chosen = ChooseSampleCount(gpu, both, VK_SAMPLE_COUNT_8_BIT);
                               // chosen: 4, the highest both allow that is not above 8
```

@linux
The comments are the Windows run's. Here `rgba` is 0xD, 1, 4 and 8, and `chosen` is 8, which both formats allow (Step 4).
@end

**The contract.** `ImageSampleCounts` gives the `sampleCounts` of `vkGetPhysicalDeviceImageFormatProperties` for a 2D
image, optimal tiling, the usage, no flags; `VK_ERROR_FORMAT_NOT_SUPPORTED` is an answer, not a failed call:
`NotSupported`, with the trace's text and the format's `NameOf`. `ChooseSampleCount` asks each format with
`VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT` if it has depth or stencil, `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT`
otherwise, and gives `HighestSampleCount` of `CommonSampleCounts` of all the counts, at most `wanted`.

Further cases, on the course's GPU:

| The call | Gives |
|---|---|
| `ChooseSampleCount(gpu, both, VK_SAMPLE_COUNT_2_BIT)` | 1: the two allow {os|1 and 4|1, 4 and 8} only |
| `ChooseSampleCount` of no formats | `InvalidArgument` |
| `ChooseSampleCount` of `S8_UINT` alone, wanting 4 | 4: a stencil format is asked as a depth-stencil attachment |
| `ChooseSampleCount` of `R8G8B8A8_UNORM` and `BC1_RGB_UNORM_BLOCK`, wanting 4 | `NotSupported`, naming `VK_FORMAT_BC1_RGB_UNORM_BLOCK`: a compressed format is no attachment |
| `ImageSampleCounts` of `R32_UINT`, colour attachment | {os|0x5|0xD} |

@byhand
Q: A version that treats `VK_ERROR_FORMAT_NOT_SUPPORTED` like any other failure. What is `asDepth`?
A: `VulkanCallFailed`, where `NotSupported` is right: the device answered, nothing failed. The test fails ("13 counts: FORMAT_NOT_SUPPORTED not told apart").
Q: A `ChooseSampleCount` that asks every format as a colour attachment. What is `chosen`?
A: `NotSupported`, naming `VK_FORMAT_D32_SFLOAT`: a depth format is no colour attachment. Caught ("13 choose: colour usage for a depth format").
Q: One that uses depth-stencil usage only for a format with depth. What does the `S8_UINT` further case give?
A: `NotSupported`: `S8_UINT` has stencil and no depth, and asked as a colour attachment it is refused ("13 choose: depth-stencil usage only for a format with depth").
Q: One that skips a refused attachment and goes on. What does the `BC1_RGB_UNORM_BLOCK` row give?
A: 4, from `R8G8B8A8_UNORM` alone, for a set the device cannot draw. Caught ("13 choose: a refused attachment skipped").
Q: One that passes `VK_SAMPLE_COUNT_64_BIT` in place of `wanted`. What is the first further case?
A: {os|4|8}, more than the 2 wanted ("13 choose: wanted ignored").

**Also required.**

- No attachments is `InvalidArgument`, "no attachments to choose a sample count for".
- Any other negative result of the query is `VulkanCallFailed`, naming the call. No test can make the query fail that
  way ("13 counts: any other failure given as no counts (passes)"): checked only by reading it.
- The first refused attachment ends the choice with its error, as it is. The test has one refused format, so "the
  first" is checked only by reading it.
- Neither function logs anything: a caller may handle `NotSupported` by choosing another format. No test of this
  lesson reads the log: checked only by reading it.

**Write** the two.

@details Need a reminder? std::span from a vector
A `std::span<const T>` is a pointer and a count. A `std::vector<T>` turns into one where a function takes a span,
with no copy; so does a plain array, as `both` above. `span.empty()` says whether the count is 0.
@end

@nudge
Which result of the query is an answer, and which a failure? What does each become?

@nudge
How do you tell, from a format alone, whether it will be a depth-stencil attachment or a colour one?

@nudge
Once every count is in a list, which two functions of Step 12 finish the job, and in which order?

@mine

@seen `ImageSampleCounts`, at least each kind's limit, and `ChooseSampleCount`.

## Step 14 · The resolve rules {think sim=14} `std::vector<std::string> ResolveProblems(const ResolveDesc& desc, const MultisampleLimits& limits);`

`ResolveProblems` says what is wrong with resolving one attachment, before Vulkan sees it, on a device whose
`MultisampleLimits` it is given. It gives one message for each rule of Step 5 broken, each ending with the VUID the
layer reports for the same mistake. A `ResolveDesc` holds five fields, in this order: `format` and `samples` of the
attachment, `resolveFormat` and `resolveSamples` of the image resolved into, and the `mode`. Taking the limits as an
argument lets a test make up those of other devices:

```
MultisampleLimits limits;                                                // every count and mode 0
limits.depthResolveModes = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT | VK_RESOLVE_MODE_MIN_BIT;   // depth: SAMPLE_ZERO or MIN
limits.stencilResolveModes = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;            // stencil: SAMPLE_ZERO only
ResolveDesc good{VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_4_BIT, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_1_BIT,
                 VK_RESOLVE_MODE_AVERAGE_BIT};
std::vector<std::string> fine = ResolveProblems(good, limits);           // fine: empty
ResolveDesc ids{VK_FORMAT_R32_UINT, VK_SAMPLE_COUNT_4_BIT, VK_FORMAT_R32_UINT, VK_SAMPLE_COUNT_1_BIT,
                VK_RESOLVE_MODE_AVERAGE_BIT};
std::vector<std::string> averaged = ResolveProblems(ids, limits);
    // averaged: one message, "an integer colour format is resolved with SAMPLE_ZERO, not AVERAGE
    // (VUID-VkRenderingAttachmentInfo-imageView-06130)"
```

**The contract.** Mode `VK_RESOLVE_MODE_NONE` resolves nothing: no messages. Otherwise every rule broken, in this
order, with `M` the mode's name (`NONE`, `SAMPLE_ZERO`, `AVERAGE`, `MIN`, `MAX`, or `an unknown mode`), `N` the
sample count of the image resolved into, `F` and `G` the two formats' `NameOf`:

- 1 sample:
  `the attachment has 1 sample, so there is nothing to resolve (VUID-VkRenderingAttachmentInfo-imageView-06861)`
- a target of more:
  `the image resolved into has N samples; it must have 1 (VUID-VkRenderingAttachmentInfo-imageView-06864)`
- formats differ:
  `the attachment is F and the image resolved into is G; they must be the same (VUID-VkRenderingAttachmentInfo-imageView-06865)`
- a colour format (by its aspects), integer and not `SAMPLE_ZERO`:
  `an integer colour format is resolved with SAMPLE_ZERO, not M (VUID-VkRenderingAttachmentInfo-imageView-06130)`;
  not integer and not `AVERAGE`:
  `a colour format that is not integer is resolved with AVERAGE, not M (VUID-VkRenderingAttachmentInfo-imageView-06129)`
- a format with depth, `M` not in `limits.depthResolveModes`:
  `the device cannot resolve depth with M: it is not in supportedDepthResolveModes (VUID-VkRenderingInfo-pDepthAttachment-06102)`
- a format with stencil, the same with `stencil`, `supportedStencilResolveModes` and
  `VUID-VkRenderingInfo-pStencilAttachment-06103`

Further cases, with the trace's `limits`; the attachment of 4 samples and the target of 1 unless the row says otherwise:

| The resolve | Gives |
|---|---|
| `R8G8B8A8_UNORM` of 1 sample into `R8G8B8A8_SRGB` of 4, `NONE` | empty |
| the same with `SAMPLE_ZERO` | four messages: 06861, 06864 (`has 4 samples`), 06865 (naming `VK_FORMAT_R8G8B8A8_SRGB`), 06129 |
| `R32_UINT`, `SAMPLE_ZERO` | empty |
| `D32_SFLOAT`, `AVERAGE` / `MIN` | 06102 / empty |
| `D24_UNORM_S8_UINT`, `MIN` | one message, 06103: depth allows `MIN`, stencil does not |
| `D24_UNORM_S8_UINT`, `MAX` | two, 06102 then 06103 |
| `R8G8B8A8_UNORM`, a mode with no name (0x40) | 06129, `not an unknown mode` |

@byhand
Q: A version that checks the rules for `NONE` too. What does the first further case give?
A: Four messages, the second row's with `not NONE` in the last. The test expects none ("14 resolve: NONE not exempt").
Q: A version that checks stencil against `depthResolveModes`. What does `D24_UNORM_S8_UINT` with `MIN` give?
A: Nothing, where 06103 is right: depth allows `MIN`. Caught ("14 resolve: stencil checked against the depth modes").
Q: A version that asks for the depth rule only when the aspects are exactly depth. What does `MAX` on `D24_UNORM_S8_UINT` give?
A: 06103 alone, where 06102 comes first: that format's aspects are depth and stencil. Caught ("14 resolve: the depth rule only for a depth-only format").
Q: `MIN` named `"MAX"` by mistake. What does `D24_UNORM_S8_UINT` with `MIN` give, and which test notices?
A: `the device cannot resolve stencil with MAX: it is not in supportedStencilResolveModes (VUID-VkRenderingInfo-pStencilAttachment-06103)`. No test reads the mode's name ("14 resolve: MIN named MAX (passes)"): checked only by reading it.

**Write** `ResolveProblems`, with a small function of your own that names a mode.

@details Need a reminder? An unnamed namespace
A function inside `namespace { ... }` is seen only in its own .cpp file: a helper no header declares, which cannot
clash with one of the same name elsewhere. A `switch` on the mode, with a `default:` for the rest, names it.
`std::to_string` turns a number into text.
@end

@nudge
Which mode ends the work before any rule is asked?

@nudge
Which rules are about the two images, whatever the format? Which depend on the format's aspects, and can a format have
two of them?

@nudge
A depth mode is allowed when its bit is among `limits.depthResolveModes`. How do you ask that with `&`?

@details Deeper: NONE and the depth rule
The depth rule's text in the 1.4.357 registry says the depth attachment's `resolveMode` "must be one of the bits set
in" `supportedDepthResolveModes`, which reads as if `NONE`, no bit at all, were not allowed. But the tests' canvas
(`frg/tests/GpuCanvas.hpp`) draws with a depth attachment whose `resolveMode` is `NONE`, by value-initialisation, and
its tests fail on any validation error; they pass under layer 1.4.357 (`TestEngine.bat 45 upto`). So the layer accepts
`NONE` for depth, and `ResolveProblems` returns nothing for it. The 1.4.357 registry also has the extension
`VK_EXT_custom_resolve`, whose mode the colour rules allow; this course does not use it, and `ResolveProblems` would
report it.
@end

@mine

@seen `ResolveProblems`, with four rules broken at once among its cases.

## Step 15 · The attachments {quick sim=15} `VkRenderingAttachmentInfo MakeResolvingColorAttachment(VkImageView multisampled, VkImageView resolved, VkClearColorValue clear, VkResolveModeFlagBits mode = VK_RESOLVE_MODE_AVERAGE_BIT) noexcept;   VkRenderingAttachmentInfo MakeResolvingDepthAttachment(VkImageView multisampled, VkImageView resolved, float clearDepth, VkResolveModeFlagBits mode = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT) noexcept;`

Two attachments for `vkCmdBeginRendering` that do the whole of Step 5: clear the multisampled view, draw into it, and
when the rendering ends resolve it into the single-sampled view, without storing the samples (Step 6). One for colour,
one for depth. `clearValue` is a union: `.color` for colour, `.depthStencil` for depth and stencil.

```
VkImageView multisampled = reinterpret_cast<VkImageView>(uintptr_t(0x10));   // a made-up handle: only copied here
VkImageView resolved = reinterpret_cast<VkImageView>(uintptr_t(0x20));       // another
VkClearColorValue black{};                                                    // 0, 0, 0, 0
VkRenderingAttachmentInfo colour = MakeResolvingColorAttachment(multisampled, resolved, black);
    // colour: imageView 0x10, resolveImageView 0x20, both layouts COLOR_ATTACHMENT_OPTIMAL,
    //   resolveMode AVERAGE, loadOp CLEAR to black, storeOp DONT_CARE
VkRenderingAttachmentInfo depth = MakeResolvingDepthAttachment(multisampled, resolved, 1.0f);
    // depth: the same two views, both layouts DEPTH_ATTACHMENT_OPTIMAL, resolveMode SAMPLE_ZERO,
    //   loadOp CLEAR to depth 1 and stencil 0, storeOp DONT_CARE
```

**The contract.** `imageView` is the multisampled view, `resolveImageView` the resolved one, both in the attachment
layout of their kind. `resolveMode` is the mode given, `AVERAGE` for colour and `SAMPLE_ZERO` for depth by default.
`loadOp` is `CLEAR` with the clear given; `storeOp` `DONT_CARE`, so the samples' contents are undefined after the
rendering. `sType` `VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO`, and every other field zero.

@byhand
Q: A version with the two views swapped. What are `colour.imageView` and `colour.resolveImageView`?
A: 0x20 and 0x10. The field test fails, and so do the tests that draw through it: the rendering draws into the one-sample image and resolves into the 4-sample one ("15 colour: the views swapped").
Q: A version with `storeOp` `STORE`. Which tests fail?
A: Only the field test: the pictures are the same, since nothing reads the samples after the resolve either way ("15 colour: STORE").
Q: A version that ignores `mode` and always resolves colour with `AVERAGE`. What does `MakeResolvingColorAttachment(multisampled, resolved, black, VK_RESOLVE_MODE_SAMPLE_ZERO_BIT).resolveMode` say?
A: `AVERAGE`. The field test asks with `SAMPLE_ZERO` and fails ("15 colour: the mode given ignored").

**Write** the two.

@details Need a reminder? A handle made from a number
In a 64-bit build a non-dispatchable handle such as `VkImageView` is a pointer type (`vulkan_core.h`'s
`VK_DEFINE_NON_DISPATCHABLE_HANDLE`). `reinterpret_cast<VkImageView>(uintptr_t(0x10))` turns the number 0x10 into one:
a handle nothing made, fit only for copying and comparing, never for a Vulkan call.
@end

@mine

@seen The two attachments' fields, the three tests that draw through them, and the test of the given
`MakeMultisampledAttachment`, which makes the multisampled image itself (a transient attachment of the format's kind)
and draws through your two attachments.

# Run the tests

## Step 16 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 45
REM this lesson and every one before it
TestEngine.bat 45 upto
```

@tests
The device builder records sampleRateShading and alphaToOne | the two setters
sampleRateShading reaches the device, and gl_SampleID runs the shader once a sample | the row in the table
alphaToOne reaches the device when it is offered | the other row
MissingDeviceFeatures names sampleRateShading for sample shading and alphaToOne for alpha to one | the two rules
Build refuses sample shading on a device without sampleRateShading | the rule, through Lesson 23's `Build`
ReadMultisampleLimits reads the counts every device must offer | the 1.2 structure chained
HighestSampleCount takes the largest allowed count not above the most wanted | from the top bit down, 1 last
CommonSampleCounts keeps the counts every attachment allows | the AND, from every bit
IsIntegerColorFormat is true for exactly the integer colour formats | the name's last word, depth and stencil first
ImageSampleCounts reports a format's counts, at least its kind's limit | the query, and `NotSupported`
ChooseSampleCount takes the highest count every attachment can have, at most the one wanted | the usage, and the parts put together
ResolveProblems finds each broken resolve rule, with its VUID | every rule, in order
MakeResolvingColorAttachment draws into the multisampled view and resolves into the other | the fields
MakeResolvingDepthAttachment does the same for depth | the fields
A triangle drawn at 4 samples and resolved has edges of a quarter, a half and three quarters | `AVERAGE`, drawn
An integer image is resolved with SAMPLE_ZERO: sample 0's value, not an average | `SAMPLE_ZERO`, drawn
Depth resolved with SAMPLE_ZERO holds sample 0's depth | the depth attachment, drawn
MakeMultisampledAttachment makes colour and depth images a rendering draws into and resolves | given: your two attachments draw through its images
RecordClearColorImage and RecordResolve: a cleared 4-sample image, drawn on, resolves outside a rendering | given: passes from the start

**Done when** all 19 pass, and `TestEngine.bat 45 upto` passes too. Eleven need a GPU; on a machine without one they
are skipped, and say so.

@details Deeper: which tests skip on another GPU
Two skip on a GPU without `sampleRateShading` or `alphaToOne`, and three on a GPU that cannot make an `R32_UINT` or a
`D32_SFLOAT` attachment of 4 samples, each with its reason. The tests of `ImageSampleCounts` and `ChooseSampleCount`
skip on none: the depth format they ask about is the one `FindSupportedDepthFormat` gives (Lesson 10, Step 33), and
every GPU has one. Checked only by reading the tests: the course's GPU has all of these.
@end

@box At work
A multisampling test keeps two questions apart. What the specification requires of every GPU (4 samples for colour
and depth, `SAMPLE_ZERO` for depth, the resolve rules), a test can demand. What this GPU chose (how alpha becomes
coverage, whether an integer format has 4 samples), a test asks the device about first, and skips, saying why, when it
is not there. And a test that reads a multisampled image directly reads samples, not pixels.
@end

# Going deeper

@details Why an integer image is not averaged
An integer colour attachment holds things like object [[ids]], for picking what is under the mouse, or counts. Two
samples of a pixel on an edge between object 3 and object 7 average to 5, an object that is not there at all.
`SAMPLE_ZERO` keeps one real id, sample 0's. Of the modes that combine samples, it is the only one the specification
(1.4.357) allows for an integer format. VUID 06130 allows `NONE`, which resolves nothing, `SAMPLE_ZERO`, and the mode
of the extension `VK_EXT_custom_resolve`, which this course does not use. `MIN` and `MAX` exist for depth and stencil,
where the nearest or the farthest sample is a real value too.
@end

@details Deeper: what the tests catch
`renders/mutations.py` breaks the reference engine's Lesson 45 code one way at a time, 45 ways, and runs
`TestEngine.bat 45` against each (its output is `renders/mutations.out`). The ones that pass all 19 tests are the ones
this page calls "checked only by reading it".
@end

# Where this shows up next

- [Lesson 46](lesson:46) is about gamma and colour spaces; its warm-up is a frame drawn in two renderings into one
  multisampled target.
