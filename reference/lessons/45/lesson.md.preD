lesson: 45
title: Multisampling and resolve
emoji: 🔬
kind: Engine
time: about two and a half hours: ten minutes of warm-up, an hour of reading with measurements, then seven steps, each checked.

# Warm-up

One fixit from Lesson 44, about ten minutes. A colleague's menu comes out a dull grey-blue over the sky: before you
open a hint, say whether what is in the menu's [[layer]] is straight colour or premultiplied.

@fixit 44a

# Before you start

@outcome
Drawing with several samples a pixel and resolving them into one. Measured on the course's GPU: an edge at one sample
and at four; which run of the fragment shader writes which sample, and when it runs once a sample; what the device can
draw with, from its limits and from each format's own counts; the resolve, for colour, integer colour and depth, and
what the validation layer says when its rules are broken; the memory the samples take; alpha to coverage. Your FRG
gains two Vulkan 1.0 features, two more rules in `MissingDeviceFeatures`, and the nine functions of `Multisample.hpp`.
Eleven of the 19 tests need a GPU, and six of those draw.

**Time:** about two and a half hours: ten minutes of warm-up, an hour of reading with measurements, then seven steps,
each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · An edge at one sample and at four {background}

With one sample a pixel, the sample is at the pixel's centre, and a triangle either covers it or not: a pixel on an edge
is all the triangle's colour or none of it, and a slanting edge becomes a staircase. Lesson 25, Step 5 put several
samples in a pixel, at the places in the specification's table, and drew into such an image by hand in its tests:
{{multisampling|multisampling|multisampled,MSAA|Testing coverage at several samples in each pixel and keeping a colour for each, then resolving them into one pixel: edges get the shades in between, at the cost of memory for every sample.}}.
This lesson builds that into FRG.

A white triangle on black, corners (1, 1), (15, 5) and (5, 15) in pixels, drawn into the 16 by 16 canvas of the tests,
first with one sample a pixel:

@terminal renders/make.out 17-34

and then into an image of 4 samples a pixel, resolved into the canvas by averaging: each pixel shown as how many of its
4 samples are white.

@terminal renders/make.out 35-52

At one sample, 85 pixels are white and the rest black. At four, 75 are white, and 30 along the edges are a quarter, a
half or three quarters white (6, 18 and 6 of them): the staircase has steps in between.

@figure pixel

## Step 2 · One run, several samples {background}

Multisampling tests coverage at every sample, but runs the fragment shader once a pixel: the run's colour is written
to the samples the triangle covers, and the others keep what they had. The run can see which samples those are, in
`gl_SampleMaskIn`, one bit a sample. Along the same edge, the number of bits in it, without sample shading:

@terminal renders/make.out 67-84

At all 30 pixels the edge crosses, the bits in `gl_SampleMaskIn` are exactly the samples covered. Over the whole
canvas, every pixel covered, the run sees 4 bits of 4 and writes 1.0, 255:

@terminal renders/make.out 53-54

A shader can also write fewer samples than are covered: `gl_SampleMask` is ANDed with the coverage. White written with
`gl_SampleMask[0] = 1`, sample 0 only, resolves to a quarter:

@terminal renders/make.out 59-59

## Step 3 · Running once a sample {background}

One run a pixel is what makes multisampling cheap, and what leaves the inside of a triangle as it was: a colour that
changes inside a pixel, a fine stripe, is worked out at one place. The other way is
{{sample shading|sample-shading|sample-rate shading|Running the fragment shader for the samples of a pixel rather than once a pixel; with minSampleShading 1.0, once for each covered sample, each run at its own sample's place, so colour inside a triangle is worked out at every sample.}}:
the shader runs once a sample instead, `GraphicsPipelineBuilder::SetSampleShading(true, 1.0f)` (Lesson 21 wrote the
setter). Its second argument, `minSampleShading`, is the smallest share of the samples that get runs of their own: 1.0
is one run a sample, and 0.5 at 4 samples is at least 2. Only 1.0 was measured here. Four more lines of the measurement
over the whole canvas:

@terminal renders/make.out 55-58

@figure shading

The first line: `gl_SampleMaskIn` with sample shading holds one bit in each run, and the pixel becomes a quarter.

The second line is Lesson 08's warning, measured: a shader that reads `gl_SampleID` runs once a sample even though the
pipeline did not ask for sample shading. Each run writes its sample's number over 3, and the four average to a half,
127.5, stored as 128.

The last two lines: white where `fract(gl_FragCoord.x) > 0.5`. Run once at the pixel's centre, where the fraction is
exactly 0.5, it is black. Run once a sample, `gl_FragCoord` is at each sample's place here, and the two samples right
of the middle, at x 0.875 and 0.625, make the pixel half white.

`gl_SamplePosition` is like `gl_SampleID`: a shader that reads it runs once a sample too, and it gives the sample's
place in the pixel. Sample k's position, written to sample k alone through `gl_SampleMask`:

@terminal renders/make.out 60-66

They are Lesson 25's table: the differences, at most 0.003, are rounding, since a quarter of each position is stored
in 8 bits and multiplied by 4 again. Both built-ins, and `SetSampleShading`, need the device feature
`sampleRateShading` (an input declared with the `sample` qualifier does too, by the SPIR-V rules; not measured).
Without it, the validation layer (1.4.357) reports the shader that reads `gl_SampleID` when it is made
(`VUID-VkShaderModuleCreateInfo-pCode-08740`). The measurement draws with the tests' canvas, whose messenger stops, in
the layer, every call the layer reports as an error: so the shader module is not made, and `Build` fails at
`vkCreateShaderModule`. `SetSampleShading` on the same device is refused by `Build` itself, before any Vulkan call,
through this lesson's rule in `MissingDeviceFeatures`:

@terminal renders/make.out 85-88

The cost of running four times, in time, was not measured here: on the course's GPU, a CPU, it says nothing about a
GPU's.

## Step 4 · What the device can draw with {background}

Two sources say how many samples a device can draw with. Its limits, `framebufferColorSampleCounts` and the rest, and
Vulkan 1.2's integer and resolve properties, on the course's GPU:

@terminal renders/make.out 1-5

Each limit holds for every format of a kind: every float or normalized colour format, every integer colour format,
every format with depth, every format with stencil, among the formats that can be such an attachment at all. One
format's own counts come from `vkGetPhysicalDeviceImageFormatProperties`, for one usage:

@terminal renders/make.out 6-16

`R32_UINT` can have 4 samples here, though the integer limit is 1. The specification's chapter on additional
capabilities says it (checked in the 1.4.357 specification): for a format that can be such an
attachment at all, the counts for a colour attachment are "a superset of" `framebufferColorSampleCounts` (of
`framebufferIntegerColorSampleCounts` for an integer format), those for a depth attachment a superset of
`framebufferDepthSampleCounts`, and of `framebufferStencilSampleCounts` for a format with stencil; with several usage
bits, "the intersection of the per-usage values". So the limit is what every format of the kind can have, and the
query is the truth for one. Lesson 10, Step 33's `MaxUsableSampleCount` takes the colour and depth limits only: right
for a float or normalized colour format with a depth format, which is what those limits promise; it says nothing for an
integer colour format, whose limit is `framebufferIntegerColorSampleCounts` (1 here, where it gives 4), or for stencil.
`ChooseSampleCount` asks each attachment's format instead: the last line, 4 for colour and depth and 4 for `R32_UINT`.

@figure support

A colour format asked for as a depth attachment is no image at all: the query fails with `VK_ERROR_FORMAT_NOT_SUPPORTED`,
which `ImageSampleCounts` turns into `NotSupported` (the two lines before the last).

## Step 5 · The resolve {background}

The samples become one pixel when the rendering ends: each attachment of several samples names an image of one sample
to resolve into, and a mode.

@figure resolve

An integer image holds [[ids]] or counts, whose average means nothing: it is resolved with `SAMPLE_ZERO`, sample 0's value.
`R32_UINT` at 4 samples, sample s writing 10 (s + 1):

@terminal renders/make.out 89-95

The layer (1.4.357) names the rule broken, 06130. The two lines after it come from the tests' canvas, which this
measurement draws with: its messenger stops, in the layer, every call the layer reports as an error. So
`vkCmdBeginRendering` never ran, and the draw and the end of the rendering after it were outside any rendering, and
were reported for that.

Depth is resolved with one of the device's `supportedDepthResolveModes`, and every device has `SAMPLE_ZERO`; the course's
GPU has nothing else (Step 4, line 3). The triangle at depth 0.25 over a depth cleared to 1, white written to sample 0
only in the same draw:

@terminal renders/make.out 135-154

Depth 0.25 is at 91 pixels, exactly those where white reached sample 0: all 256 pixels agree. Each rule broken,
recorded and not submitted; first what this lesson's `ResolveProblems` says, then the validation layer:

@terminal renders/make.out 96-134

The layer (1.4.357) reports each, all seven rules, with the same VUIDs. The `VUID-vkCmdEndRendering-renderpass` under
each is the canvas's messenger again: the stopped `vkCmdBeginRendering` left the end with no rendering to end (these
record no draw). These rules are `VkRenderingAttachmentInfo`'s and
`VkRenderingInfo`'s in the specification, and `ResolveProblems` writes them out so a renderer can check before it
records, on a machine without the layer too. One more rule involves two attachments at once: a depth attachment and a
stencil attachment may be resolved with different modes only where `independentResolveNone` or `independentResolve`
says so (VUID-VkRenderingInfo-pDepthAttachment-06104 and -06105). `ResolveProblems` looks at one attachment, so it does
not check that rule; `ReadMultisampleLimits` reads the two bools for a renderer that does.

## Step 6 · The samples need not be stored {background}

A multisampled image takes as many times the memory as it has samples, here exactly 4 times (a GPU that compresses its
samples may report other sizes; not measured):

@terminal renders/make.out 155-158

Once resolved, the samples are not read again, so the attachment's `storeOp` is `DONT_CARE`: the GPU need not write them
out at all, and after the rendering their contents are undefined. A target that a later rendering draws over again
keeps its samples with `STORE`, and that rendering starts from them with `LOAD` (Lesson 26), resolving only at the end. A GPU that draws in tiles in its own small memory can then keep the samples there, resolve them there, and
write only the resolved pixels; an image made with `VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT`, in memory that is
`VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT`, may then never get memory of its own. A transient image has the same sample
counts as any other here (Step 4, the line `colour attachment, transient`: 1 4). The course's GPU has one memory type and none of it lazily allocated (the
last line above), so none of this can be seen here, and it was not measured.

## Step 7 · Alpha to coverage {background}

Lesson 44, Step 6's cut-outs are in or out a pixel, so their edges are hard. With multisampling, alpha can choose how
many samples are covered instead:
{{alpha to coverage|alpha-to-coverage|alpha-to-coverage|With multisampling, the fragment's alpha decides how many of the pixel's samples it covers, so a cut-out's edge gets shades in between without sorting.}},
`SetAlphaToCoverage(true)` (Lesson 21). White of alpha a over
black, at 4 samples:

@terminal renders/make.out 159-170

Alpha 0.25 covers one sample of four, 0.5 two, 0.75 three. Between them, the course's GPU covers one count in half the
pixels and the next in the other half, so that the picture averages out. The specification (1.4.357) says "No specific
algorithm is specified for converting the alpha value to a temporary coverage mask", so another GPU's pattern will
differ. With alpha to one
as well, `SetAlphaToOne(true)`, the alpha written is replaced by 1 once it has chosen the samples; it needs the device
feature `alphaToOne`. Alpha to one was not measured beyond the feature being offered (Step 4, line 5).

# Part 2 · Where the code goes

## Step 8 · Two features, and three files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Devices/Device.cpp` (yours, from Lesson 42) | two setters, and two rows in Lesson 23's table | 9 |
| `frg/src/Pipelines/GraphicsPipelineBuilder.cpp` (yours, from Lesson 30) | two more rules in `MissingDeviceFeatures` | 10 |
| `frg/src/Rasterizer/Multisample.cpp` (new) | the nine functions of `Multisample.hpp` | 11 to 15 |

`Multisample.hpp` is new and given, with `MultisampleLimits` and `ResolveDesc`. `Multisample.cpp`'s functions go inside
`namespace FRG::Rasterizer`, with a `using namespace` line above it for each other module the file names: `FRG::Core`
(`Result`, `Error`, `NameOf`) and `FRG::Resources` (`AspectFromFormat`). Run `TestEngine.bat 45` (Linux:
`./TestEngine.sh 45`) before writing anything. Sixteen tests wait for the eleven new functions:

@terminal sim/step-0.txt 83-101

Two fail rather than wait: `MissingDeviceFeatures` (Lesson 23's, as Lesson 25 left it) is yours already and knows
neither rule, and Lesson 23's `Build` asks it:

@terminal sim/step-0.txt 11-21

@terminal sim/step-0.txt 32-35

Why `VulkanCallFailed` and not `FeatureUnsupported`: without the rule, `Build` sees nothing missing and reaches
`vkCreateGraphicsPipelines`. The layer (1.4.357) reports
`VUID-VkPipelineMultisampleStateCreateInfo-sampleShadingEnable-00784` there, the tests' messenger stops the call, and
the call's failure is what `Build` returns. Step 10's rule refuses the pipeline before that call.

One passes before you write anything. It tests two functions given whole in `Commands/Recording.hpp`:
`RecordClearColorImage` records `vkCmdClearColorImage`, and `RecordResolve` records `vkCmdResolveImage`, the resolve as a
command of its own, outside a rendering. Each asserts the layouts its command needs, and records nothing when one is
wrong. The test needs nothing from this lesson: a pipeline from Lesson 21 draws into a 4-sample image that the clear
filled first, and the resolve combines each pixel's samples into one, as Step 15's attachments do inside a rendering.
How it combines them Vulkan leaves to the GPU for a format like this one (most average); for an integer format it takes
one sample's value.

Eight of the tests need no GPU; eleven need one, and six of those draw.

# Part 3 · Build it

## Step 9 · Two rows and two setters {quick} `DeviceBuilder& SetSampleRateShading(bool enabled);   DeviceBuilder& SetAlphaToOne(bool enabled);`

@job
Let a program ask its device for two more Vulkan 1.0 features: `sampleRateShading`, which sample shading and a shader
that reads `gl_SampleID` need (Step 3), and `alphaToOne` (Step 7). Each setter records the wish and returns the
builder. Then the device must really get them: checked against the GPU, turned on, and reported back through
`EnabledFeatures`. Both go in your `Device.cpp`, inside `namespace FRG::Devices`. Neither can fail.

@idea
1. **The setters only record.** The builder keeps a description of the device it will make. Its features, a
   `DeviceFeatures`, have a `sampleRateShading` and an `alphaToOne` flag that start off, as every Vulkan 1.0 feature does: a device
   asks only for what it uses. Each setter writes the caller's flag there and gives back the builder itself, so that
   calls chain, exactly as the setters of Lessons 23 to 26 do ([Lesson 25, Step 11](lesson:25#step-11) is one).
2. **A row each is what reaches the device.** [Lesson 23, Step 10](lesson:23#step-10) made `kFeatures10`, one row a
   Vulkan 1.0 feature: where it lives in `DeviceFeatures`, where in Vulkan's `VkPhysicalDeviceFeatures`, and its name.
   Four [[helpers]] there walk the rows: `Lacking10` gives the names of what was asked for and the GPU lacks,
   `Wanted10` gives Vulkan's structure with exactly what was asked for switched on, `AnyWanted10` says whether anything
   was asked for, and `Report10` fills what `EnabledFeatures` gives back. So a new feature is one row, and not a line
   more in `Create`.
3. **Without its row, a flag goes nowhere.** Nothing would read what the setter recorded: the device would be made
   without the feature, `EnabledFeatures` would say it is off, and the shader that reads `gl_SampleID` would be
   reported by the validation layer when it is made (Step 3).
4. **The name is for the refusal.** A GPU that lacks a feature asked for is refused by `Device::Create`, and the
   refusal names the feature by its row's name, so that the reader knows which.

@plan
1. In `Device.cpp`, `DeviceBuilder::SetSampleRateShading`: copy the flag it is given into the `sampleRateShading` field
   of the description's features; return the builder.
2. `DeviceBuilder::SetAlphaToOne`: the same, into the `alphaToOne` field.
3. In the same file, at the end of `kFeatures10`, add two rows, written as the rows already there are: the
   `sampleRateShading` member of `DeviceFeatures`, the `sampleRateShading` member of `VkPhysicalDeviceFeatures`, and the
   name `"sampleRateShading"`; then the same three for `alphaToOne`.
4. Nothing else changes: `Lacking10`, `Wanted10`, `AnyWanted10` and `Report10` pick the new rows up as they are.

@rules
each setter stores the flag it is given in its own field of the description's features, and returns the builder | the header: each is "off by default", on when asked. The builder test checks that a new builder has both off, and both on after calling both; a setter that stores nothing fails it.
one row each in `kFeatures10`, pairing the `DeviceFeatures` member with the `VkPhysicalDeviceFeatures` member of the same name | the header of `Device::Create`: Vulkan 1.0's features "are checked against what the device reports and enabled through a VkPhysicalDeviceFeatures2 in the chain". The `sampleRateShading` test reads `EnabledFeatures().sampleRateShading` after `SetSampleRateShading(true)` alone, then makes and draws with the shader that reads `gl_SampleID`, and fails on any validation error; the `alphaToOne` test reads `alphaToOne` on and `sampleRateShading` off after `SetAlphaToOne(true)` alone.
each row's name is the feature's own: "sampleRateShading", "alphaToOne" | the header of `Device::Create`: a feature the device lacks is `FeatureUnsupported`, and the refusal names it by this name. The course's GPU offers both (Step 4's measurement, line 5), so no test sees the name: checked only by reading it.

@checks The two device tests skip, saying why, on a GPU that does not offer the feature; the course's GPU offers both.

@hint
The builder's other setters, Lessons 23 to 26's, are the pattern. A row is three things: a pointer to the member of
`DeviceFeatures`, a pointer to the member of `VkPhysicalDeviceFeatures` (both written `&Struct::field`), and the name as
text.

@pseudo
SetSampleRateShading(enabled):
    desc_.features.sampleRateShading = enabled;  return *this
SetAlphaToOne(enabled):
    desc_.features.alphaToOne = enabled;  return *this

kFeatures10, two more rows:
    sampleRateShading: DeviceFeatures's, VkPhysicalDeviceFeatures's,
                       "sampleRateShading"
    alphaToOne:        the same three, "alphaToOne"

@mine

@seen Four: the test of the given `Recording.hpp`, passing from the start; the setters' test; and the two that make a device with the features; `gl_SampleID` now runs once a sample
with no validation error. The two that failed before still fail: they are Step 10's.

## Step 10 · Sample shading and alpha to one in MissingDeviceFeatures {quick} `std::vector<std::string> MissingDeviceFeatures(const GraphicsPipelineDesc& desc, const Devices::DeviceFeatures& enabled);`

@job
Your `MissingDeviceFeatures` (Lesson 23, in `GraphicsPipelineBuilder.cpp`) lists what a pipeline needs that the device
was not made with. Teach it two more needs: a pipeline with sample shading needs `sampleRateShading`, and one with
alpha to one needs `alphaToOne`. Each missing feature is one message that names the feature and the setter that turns
it on. It cannot fail.

@idea
1. **The specification's two rules.** `VUID-VkPipelineMultisampleStateCreateInfo-sampleShadingEnable-00784`: "If the
   sampleRateShading feature is not enabled, sampleShadingEnable must be VK_FALSE"; and
   `VUID-VkPipelineMultisampleStateCreateInfo-alphaToOneEnable-00785`, the same for alpha to one and `alphaToOne`. Each
   is one field of the description's multisample state and one feature of the device: one question each.
2. **Each on its own, so both are heard.** Two more `if`s go after the rules of Lessons 23 to 25, each independent of
   the other: a pipeline that breaks both gets both messages, and fixing one does not hide the other.
3. **Say which feature, and which setter.** Each message names the feature and the setter that turns it on,
   `DeviceBuilder::SetSampleRateShading(true)` or `DeviceBuilder::SetAlphaToOne(true)`: the reader sees what asked for
   the feature and how to get it.
4. **`Build` needs nothing new.** Since [Lesson 23, Step 11](lesson:23#step-11), `Build` turns a list from this function
   that is not empty into one `FeatureUnsupported` error with every message in it, before any Vulkan call: the same
   refusal on every GPU, with the setter named, where the validation layer would only say so on a machine that has it.

@plan
1. In `GraphicsPipelineBuilder.cpp`, in `MissingDeviceFeatures`, after the rules already there and before the
   `return`: if the description's multisample state has sample shading on and the enabled features lack
   `sampleRateShading`, add the message
   `"sample shading needs the sampleRateShading feature: DeviceBuilder::SetSampleRateShading(true)"`.
2. Then, as a rule of its own: if the multisample state has alpha to one on and the enabled features lack
   `alphaToOne`, add `"alpha to one needs the alphaToOne feature: DeviceBuilder::SetAlphaToOne(true)"`.
3. Leave `Build` as it is.

@rules
sample shading on without `sampleRateShading`: one message, naming `sampleRateShading` and `DeviceBuilder::SetSampleRateShading(true)` | `VUID-VkPipelineMultisampleStateCreateInfo-sampleShadingEnable-00784`, and the header of `MissingDeviceFeatures`: one message each, naming the setting and the setter. The test looks for both names in the messages.
alpha to one on without `alphaToOne`: one message, naming `alphaToOne` and `DeviceBuilder::SetAlphaToOne(true)` | `VUID-VkPipelineMultisampleStateCreateInfo-alphaToOneEnable-00785`. The test looks for both names.
the two rules, each checked on its own | each is its own VUID, and a pipeline can break both: the test asks for two messages then. With both features on, or with neither use, it expects none.
`Build`, on a device without the feature, refuses the pipeline as `FeatureUnsupported`, with `SetSampleRateShading` in its text, and creates nothing | the header of `Build`: "a pipeline that needs what the device's enabled features lack (MissingDeviceFeatures, Lesson 23) is FeatureUnsupported, every message in one error". Your `Build` calls the function already, so it needs no change. The test builds a sample-shading pipeline on a device without the feature, expects that refusal, and fails on any validation error.

@checks

@hint
Lesson 24's and 25's rules in the same function are the pattern: an `if` on the description's field and the enabled
feature, then `push_back` of the message, before the function's `return`.

@pseudo
before MissingDeviceFeatures' return:
    if desc.multisample.sampleShadingEnable
       and not enabled.sampleRateShading:
        add "sample shading needs the sampleRateShading feature:
             DeviceBuilder::SetSampleRateShading(true)"
    if desc.multisample.alphaToOneEnable and not enabled.alphaToOne:
        add "alpha to one needs the alphaToOne feature:
             DeviceBuilder::SetAlphaToOne(true)"

@mine

@seen Six: the two rules, and `Build` refusing sample shading, without `Build` being touched.

## Step 11 · The limits {quick} `MultisampleLimits ReadMultisampleLimits(VkPhysicalDevice physical) noexcept;`

@job
Read, once, what a device can do with several samples a pixel (Step 4), into a `MultisampleLimits`: the sample counts
for colour, integer colour, depth and stencil attachments, the depth and stencil resolve modes, and the two bools that
say whether depth and stencil may be resolved differently. It cannot fail. It goes in `Multisample.cpp`, a new file;
the rest of this lesson's functions follow it there.

@idea
1. **Two places, one query.** Vulkan 1.0's `VkPhysicalDeviceLimits` has the colour, depth and stencil counts. The
   integer count, the two resolve modes and the two bools are Vulkan 1.2's, in `VkPhysicalDeviceVulkan12Properties`,
   and arrive only when that structure is chained onto a `VkPhysicalDeviceProperties2` given to
   `vkGetPhysicalDeviceProperties2`. One call fills both: the 1.0 limits inside the second, the rest in the first.
2. **Each field from its own property.** Each field of `MultisampleLimits` is copied from the property its comment in
   the header names. On the course's GPU several of them hold the same value (colour, depth and stencil all 1 and 4;
   both resolve modes `SAMPLE_ZERO`; both bools false), so a field read from the wrong one of those passes the test
   here: read each against the header.
3. **A `bool` from a `VkBool32`.** A `VkBool32` is a 32-bit number; comparing it with `VK_TRUE` makes the `bool`, on
   purpose.
4. **Read once, into a struct.** `ResolveProblems` (Step 14) takes the limits as an argument rather than asking the
   device, so its rules can be tested with limits the test makes up, as other devices have them.

@plan
1. In the new `Multisample.cpp`, in the module's namespace (Step 8), `ReadMultisampleLimits`: make a zeroed
   `VkPhysicalDeviceVulkan12Properties` and a zeroed `VkPhysicalDeviceProperties2`, each with its `sType`, and chain the
   first to the second's `pNext`.
2. Call `vkGetPhysicalDeviceProperties2` with the device and the second.
3. Fill a `MultisampleLimits`: colour, depth and stencil from the 1.0 limits inside the result,
   `framebufferColorSampleCounts`, `framebufferDepthSampleCounts` and `framebufferStencilSampleCounts`; the integer count
   and the two resolve modes from the 1.2 structure, `framebufferIntegerColorSampleCounts`,
   `supportedDepthResolveModes` and `supportedStencilResolveModes`; each of the two bools from the 1.2 field of its own
   name, compared with `VK_TRUE`.
4. Return it.

@rules
the 1.2 structure is chained onto the `VkPhysicalDeviceProperties2`, and both have their `sType` | the header: "vkGetPhysicalDeviceProperties2 with VkPhysicalDeviceVulkan12Properties chained": the integer counts and the resolve modes are not in 1.0's limits. The test expects at least 1 sample for integer colour and `SAMPLE_ZERO` in both resolve modes, as every device has; unchained, they stay 0.
`color`, `depth`, `stencil` are `framebufferColorSampleCounts`, `framebufferDepthSampleCounts`, `framebufferStencilSampleCounts` | the header's comments. The test compares each with the device's own property. On the course's GPU the three are equal (1 and 4), so a field read from another of the three passes here, and only another GPU would show it: checked only by reading it.
`integerColor`, `depthResolveModes`, `stencilResolveModes` are the 1.2 structure's `framebufferIntegerColorSampleCounts`, `supportedDepthResolveModes`, `supportedStencilResolveModes` | compared the same way; the integer count read from the colour count (1 and 4 here, where the integer count is 1) fails it. On the course's GPU both resolve modes are `SAMPLE_ZERO`, so the two swapped pass here: checked only by reading it.
`independentResolveNone` and `independentResolve` are the 1.2 fields of those names | compared the same way. Both are false on the course's GPU, so the two swapped pass here as well: checked only by reading it.

@checks

@hint
`VkPhysicalDeviceVulkan12Properties` and `VkPhysicalDeviceProperties2`, value-initialised, with the first as the
second's `pNext`; then `vkGetPhysicalDeviceProperties2`. The 1.0 limits are inside the result, at
`properties.properties.limits`.

@pseudo
v12 = zeroed VkPhysicalDeviceVulkan12Properties, sType set
properties = zeroed VkPhysicalDeviceProperties2, sType set,
             pNext = &v12
vkGetPhysicalDeviceProperties2(physical, &properties)
limits = properties.properties.limits
out.color        = limits.framebufferColorSampleCounts
out.integerColor = v12.framebufferIntegerColorSampleCounts
out.depth        = limits.framebufferDepthSampleCounts
out.stencil      = limits.framebufferStencilSampleCounts
out.depthResolveModes   = v12.supportedDepthResolveModes
out.stencilResolveModes = v12.supportedStencilResolveModes
out.independentResolveNone = v12.independentResolveNone == VK_TRUE
out.independentResolve     = v12.independentResolve == VK_TRUE
return out

@mine

@seen Seven: the limits match the device's properties and hold the counts every device must offer. On the course's GPU
colour, depth and stencil all allow 1 and 4, both resolve modes are `SAMPLE_ZERO` and both bools are false, so a field
read from the wrong property passes here, and only another GPU would show it: compare each with the rules above.

## Step 12 · The highest count, the common counts, integer formats {quick} `VkSampleCountFlagBits HighestSampleCount(VkSampleCountFlags allowed, VkSampleCountFlagBits atMost) noexcept;   VkSampleCountFlags CommonSampleCounts(std::span<const VkSampleCountFlags> counts) noexcept;   bool IsIntegerColorFormat(VkFormat format) noexcept;`

@job
Three small answers that Steps 13 and 14 build on. `HighestSampleCount`: the largest sample count in `allowed` that is
not above `atMost`, or 1 when there is none. `CommonSampleCounts`: the counts that every one of a list of attachments
allows, and every count for an empty list. `IsIntegerColorFormat`: whether a format is an integer colour format, the
kind that is resolved with `SAMPLE_ZERO` (Step 5). None can fail.

@idea
1. **A count is a bit.** Each sample count is one bit of a `VkSampleCountFlags`, and a larger count a higher bit: 1 is
   the lowest bit, 4 the third, 64 the seventh. So the largest allowed count not above `atMost` is the first allowed
   bit met going down from 64, passing over those above `atMost`.
2. **1 when nothing else fits.** One sample is drawing without multisampling, which always works: it is the answer when
   no higher bit fits, even when `allowed` holds nothing at all.
3. **What every attachment allows is an AND.** Attachments drawn together share one sample count, so a count is usable
   only if every one of them allows it: the AND of their counts. Start from every bit set: then an empty list allows
   everything, and the first AND keeps exactly what the first attachment has.
4. **The integer question, by name.** `NameOf` (Core's `VkNames.hpp`, given) gives every
   format's name, and its numeric type is the name's last word, or the word before `_PACKnn`: `R32_UINT`,
   `A2B10G10R10_UINT_PACK32`. Integer means `_UINT` or `_SINT`. A compressed `_BLOCK` format ends in neither.
5. **The trap: stencil.** `S8_UINT` and `D24_UNORM_S8_UINT` end in `_UINT` too, and they are not colour formats. So a
   format with depth or stencil is answered first, with false. `AspectFromFormat`
   ([Lesson 26, Step 12](lesson:26#step-12)) gives a format's aspects.

@plan
1. In `Multisample.cpp`, `HighestSampleCount`: go through the bits from `VK_SAMPLE_COUNT_64_BIT` down to the 2-sample
   bit, halving each time, and return the first that is not above the most wanted and is among the allowed counts.
   After the loop, return `VK_SAMPLE_COUNT_1_BIT`.
2. `CommonSampleCounts`: start with every bit set; AND each of the counts into it; return it.
3. `IsIntegerColorFormat`: if the format's aspects include depth or stencil, return false.
4. Take the format's name with `NameOf`; if it holds `"_PACK"`, cut it at the last one.
5. Return whether what is left ends in `"_UINT"` or `"_SINT"`.

@rules
`HighestSampleCount` looks from 64 down, and takes the first bit that is allowed and not above `atMost` | the header: "The highest sample count in allowed that is not above atMost". The test asks with 1 and 4 allowed for at most 64, 8, 4, 2 and 1 (4, 4, 4, 1, 1), with every count allowed for at most 8 and 64 (8 and 64), and with 1 and 16 for at most 8 (1).
1 when nothing else fits | the header: "VK_SAMPLE_COUNT_1_BIT when there is none, since one sample is drawing without multisampling". The test asks with 0 allowed and expects 1.
`CommonSampleCounts` is the AND of all the counts, starting from every bit | the header: "their AND; every count when counts is empty"; attachments drawn together share one sample count (`VUID-VkRenderingInfo-multisampledRenderToSingleSampled-06857`). The test gives made-up counts, as other GPUs have them (on the course's GPU every attachment format measured in Step 4 allows 1 and 4, so those formats could not tell a union or the last attachment alone from the AND), and expects every bit, `~VkSampleCountFlags{0u}`, for an empty list, and 0 for 2 and 4 alone.
a format with depth or stencil is not an integer colour format, whatever its name | the header: "it has no depth or stencil (S8_UINT and D24_UNORM_S8_UINT end in _UINT too)". The test checks every Vulkan 1.0 format.
otherwise integer when the name, cut before `_PACK` if it has one, ends in `_UINT` or `_SINT` | the header: its name "ends in _UINT or _SINT, or in _UINT_PACKnn or _SINT_PACKnn". The test checks every Vulkan 1.0 format, 1 to 184, against a list taken from the registry, and `VK_FORMAT_UNDEFINED` (false).

@checks

@hint
Count in a `uint32_t` from `VK_SAMPLE_COUNT_64_BIT` down, halving with `>>= 1`, and turn the answer back with
`static_cast<VkSampleCountFlagBits>`: a `VkSampleCountFlagBits` is an enum, and `bit >>= 1` on an enum does not
compile.
`AspectFromFormat` (Lesson 26) gives a format's aspects. `std::string_view` has `rfind`, `substr` and `ends_with` (C++20).

@pseudo
HighestSampleCount(allowed, atMost):
    for bit = 64, 32, ... down to 2 (halving each time):
        if bit <= atMost and bit is in allowed: return bit
    return 1

CommonSampleCounts(counts):
    common = every bit set
    for each c in counts: common = common AND c
    return common

IsIntegerColorFormat(format):
    if AspectFromFormat(format) has DEPTH or STENCIL: return false
    name = NameOf(format)
    if name contains "_PACK": cut name at its last "_PACK"
    return name ends with "_UINT" or with "_SINT"

@mine

@seen Ten: `HighestSampleCount`, `CommonSampleCounts`, and `IsIntegerColorFormat` for every one of the 184 formats.

## Step 13 · One format's counts, and the choice {think} `Core::Result<VkSampleCountFlags> ImageSampleCounts(VkPhysicalDevice physical, VkFormat format, VkImageUsageFlags usage);   Core::Result<VkSampleCountFlagBits> ChooseSampleCount(VkPhysicalDevice physical, std::span<const VkFormat> attachments, VkSampleCountFlagBits wanted);`

@job
`ImageSampleCounts` asks the device what sample counts one format can have, as an optimal 2D image with the given
usage (Step 4); a device that cannot make such an image at all is `NotSupported`, naming the format.
`ChooseSampleCount` takes the formats of attachments drawn together and returns the highest count, at most `wanted`,
that all of them can have. No attachments is `InvalidArgument`; an attachment the device refuses passes its error on.

@idea
1. **The query is the truth for one format.** `vkGetPhysicalDeviceImageFormatProperties` says what an image of one
   format, type, tiling and usage can be on this device, its sample counts among the rest; Step 4 showed they are a
   superset of the limit for the format's kind, never less. A multisampled image is a render target, which Vulkan
   allows only as a 2D image with optimal tiling, one mip level and not cube-compatible
   (`VUID-VkImageCreateInfo-samples-02257`): so that is what is asked, with no flags.
2. **"No such image" is an answer.** The query returns `VK_ERROR_FORMAT_NOT_SUPPORTED` when the device cannot make
   such an image at all: a fact about this device, not a failed call. It becomes `NotSupported`, naming the format by
   `NameOf` (Lesson 05's `VkNames.hpp`, given: a format's name as text, such as `"VK_FORMAT_R8G8B8A8_UNORM"`). Any other negative result is a call that failed, `VulkanCallFailed`, naming the call: the house rule. No test can
   make the query fail that way, so that case is checked only by reading it.
3. **Returned, not logged.** `NotSupported` is an ordinary answer about this device, which a caller may handle by
   choosing another format; so, unlike most of FRG's functions, both functions here return their errors without
   logging them. No test reads the log.
4. **Each attachment asked as what it will be.** A format with depth or stencil will be a depth-stencil attachment,
   any other a colour attachment, and the usage given to the query says so: `S8_UINT`, with stencil and no depth,
   asked as a colour attachment would be refused. `AspectFromFormat` ([Lesson 26, Step 12](lesson:26#step-12)) gives
   a format's aspects, colour, depth or stencil, and so says whether it has depth or stencil.
5. **Then Step 12's two.** The first refused attachment ends the choice with its error, as it is: no count serves a set
   the device cannot draw. Otherwise `CommonSampleCounts` of all the counts, then `HighestSampleCount` of that, at most
   the count wanted. No attachments at all is refused first: a rendering with none uses
   `framebufferNoAttachmentsSampleCounts`, which this function does not read, so an error says so rather than an
   answer for a case it does not handle. The figure is the order.

@figure choose_flow

@plan
1. In `Multisample.cpp`, `ImageSampleCounts`: call `vkGetPhysicalDeviceImageFormatProperties` with the device, the
   format, `VK_IMAGE_TYPE_2D`, `VK_IMAGE_TILING_OPTIMAL`, the usage, no flags, and a zeroed `VkImageFormatProperties`
   to fill.
2. If it returned `VK_ERROR_FORMAT_NOT_SUPPORTED`, return a `NotSupported` error whose message names the format, by
   `NameOf`. If it returned anything else below zero, return a `VulkanCallFailed` error naming the call, with the
   result. Otherwise return the properties' sample counts. Log nothing.
3. `ChooseSampleCount`: if there are no attachments, return an `InvalidArgument` error.
4. For each attachment's format, ask `ImageSampleCounts`, with depth-stencil attachment usage if the format's aspects
   include depth or stencil, and colour attachment usage otherwise. If that fails, return its error as it is;
   otherwise keep the counts in a list.
5. Return `HighestSampleCount` of `CommonSampleCounts` of the list, at most the count wanted.

@rules
the query is for a 2D image, optimal tiling, no flags, and the answer is its `sampleCounts` | the header: an optimal 2D image's counts, "as vkGetPhysicalDeviceImageFormatProperties reports them (no flags)"; Vulkan allows several samples only on such an image (`VUID-VkImageCreateInfo-samples-02257`). The test checks that `R8G8B8A8_UNORM`, `R32_UINT` and the depth format `FindSupportedDepthFormat` gives ([Lesson 10, Step 33](lesson:10#step-33); `D32_SFLOAT` on the course's GPU) each hold at least their kind's limit (Step 4). It does not ask for `D32_SFLOAT` by name: the specification (1.4.357, its formats chapter) requires only that at least one of `X8_D24_UNORM_PACK32` and `D32_SFLOAT` can be a depth attachment, and at least one of `D24_UNORM_S8_UINT` and `D32_SFLOAT_S8_UINT`. Those last two are both among `FindSupportedDepthFormat`'s three candidates, so it finds a format on every GPU.
`VK_ERROR_FORMAT_NOT_SUPPORTED` is `NotSupported`, naming the format | the header: "NotSupported when the device cannot make such an image at all (VK_ERROR_FORMAT_NOT_SUPPORTED), naming the format". The test asks for `R8G8B8A8_UNORM` as a depth attachment and expects `NotSupported` with `VK_FORMAT_R8G8B8A8_UNORM` in the text.
no attachments is `InvalidArgument` | the header: "InvalidArgument with no attachments". The test expects that code.
a format with depth or stencil is asked with depth-stencil attachment usage, any other with colour attachment usage | the header names the two usages. The test asks for `S8_UINT` where the GPU has it, and compares the choice for `R8G8B8A8_UNORM` with the depth format `FindSupportedDepthFormat` gives against those two formats' counts asked with these usages.
the first attachment refused ends it, with its error as it is | the header: "or the error of the first attachment that ImageSampleCounts refuses". The test pairs `R8G8B8A8_UNORM` with the compressed `BC1_RGB_UNORM_BLOCK` and expects `NotSupported`. It has one refused format, so "the first" is checked only by reading it.
the answer is the highest of the common counts not above `wanted` | the header: CommonSampleCounts of them all, then HighestSampleCount. The test compares, for wanted 1, 2, 4, 8 and 64, with `HighestSampleCount` of the AND of the two formats' counts, and expects 4 for wanted 4.

@checks

@hint
`vkGetPhysicalDeviceImageFormatProperties` takes the device, the format, `VK_IMAGE_TYPE_2D`, `VK_IMAGE_TILING_OPTIMAL`,
the usage, the flags and a `VkImageFormatProperties` to fill. `NameOf` (Lesson 05) gives the format's name for the
message, and `AspectFromFormat` (Lesson 26) its aspects. Collect the counts in a `std::vector<VkSampleCountFlags>`; a
`std::span` is made from it without a copy.

@pseudo
ImageSampleCounts(physical, format, usage):
    result = vkGetPhysicalDeviceImageFormatProperties(physical, format,
                 2D, OPTIMAL, usage, no flags, &properties)
    if result is VK_ERROR_FORMAT_NOT_SUPPORTED:
        return Error(NotSupported, "the device cannot make an optimal
               2D image of " + NameOf(format) + " with that usage")
    if result < 0:
        return Error(VulkanCallFailed,
                     "vkGetPhysicalDeviceImageFormatProperties", result)
    return properties.sampleCounts

ChooseSampleCount(physical, attachments, wanted):
    if attachments is empty:
        return Error(InvalidArgument,
                     "no attachments to choose a sample count for")
    each = empty list of counts
    for each format in attachments:
        usage = DEPTH_STENCIL_ATTACHMENT if the format has depth or
                stencil, else COLOR_ATTACHMENT
        counts = ImageSampleCounts(physical, format, usage)
        on failure: return its error
        add counts to each
    return HighestSampleCount(CommonSampleCounts(each), wanted)

@mine

@seen Twelve: `ImageSampleCounts`, the superset of Step 4, and `ChooseSampleCount`.

## Step 14 · The resolve rules {think} `std::vector<std::string> ResolveProblems(const ResolveDesc& desc, const MultisampleLimits& limits);`

@job
Say what is wrong with resolving one attachment as `desc` describes (its format and samples, the image resolved into,
and the mode), on a device with `limits`: one message for each rule of Step 5 broken, each ending with its VUID. A
valid resolve has no messages, and so does any resolve with mode `NONE`. It reports; it never refuses.

@idea
1. **NONE: nothing to check.** With mode `NONE` nothing is resolved, so no rule applies and the list is empty. The
   colour rules name it among the modes allowed ("resolveMode must be VK_RESOLVE_MODE_NONE or ..."), and 06861, 06864
   and 06865 apply only when the mode is not `NONE`. (In 1.4.357 the extension `VK_EXT_custom_resolve` adds a mode of
   its own, which the colour rules allow and 06865 exempts too; this course does not use it, and `ResolveProblems`
   would report it.)
2. **NONE passes the depth rule too.** The depth rule's text, the same in the 1.3.275 and the 1.4.357 registries,
   "must be one of the bits set in [...] supportedDepthResolveModes" (the bracket stands for the structure's name),
   reads as if `NONE`, which is no bit, were not allowed. But every other FRG test that draws with a depth image (in
   `frg/tests`: Lessons 21, 26, 36, 81 and 100, and the tests' canvas; checked by reading them) leaves its
   `resolveMode` at `NONE`, by value-initialisation, and fails on any validation error, and they all pass under the
   layer (1.4.357). So the layer accepts `NONE` for a depth attachment, and `ResolveProblems` returns nothing for it.
3. **Seven rules, each on its own.** Every broken rule is heard, not only the first. Three are about the two images
   (the samples on each side, the formats); one is for colour and depends on whether the format is integer (Step 12);
   depth and stencil are each checked against the device's own modes, which `limits` holds. Which rules apply comes
   from the format's aspects: `AspectFromFormat` ([Lesson 26, Step 12](lesson:26#step-12)) says which of colour,
   depth and stencil it has.
4. **Depth and stencil apart.** A depth-stencil format, whose aspects are both, is checked against both:
   `D24_UNORM_S8_UINT` resolved with `MIN`, on a device whose depth has `MIN` and whose stencil has only `SAMPLE_ZERO`,
   breaks the stencil rule only.
5. **Messages a person reads, and looks up.** Each says what is wrong in words, naming the mode, and the formats by
   `NameOf` (Lesson 05's `VkNames.hpp`, given: a format's name as text), and ends with its full VUID in brackets: the VUID the validation layer reports for the same mistake (Step 5), to look
   up in the specification. The mode's name (`NONE`, `SAMPLE_ZERO`, `AVERAGE`, `MIN`, `MAX`, or "an unknown mode")
   comes from a small function of your own; no test reads it, so it is checked only by reading it. The figure is the
   order the test expects.

@figure problems_flow

@plan
1. In `Multisample.cpp`, in an unnamed namespace, a small function that names a resolve mode: `"NONE"`,
   `"SAMPLE_ZERO"`, `"AVERAGE"`, `"MIN"`, `"MAX"`, or `"an unknown mode"` for any other.
2. `ResolveProblems`: start an empty list. If the mode is `VK_RESOLVE_MODE_NONE`, return it.
3. If the attachment has 1 sample, add the 06861 message.
4. If the image resolved into has more than 1, add the 06864 message, with its sample count as a number.
5. If the two formats differ, add the 06865 message, naming both by `NameOf`.
6. If the format has a colour aspect: an integer format whose mode is not `VK_RESOLVE_MODE_SAMPLE_ZERO_BIT` gets the
   06130 message; any other whose mode is not `VK_RESOLVE_MODE_AVERAGE_BIT` gets the 06129 message; each naming the
   mode.
7. If the format has depth and the mode is not among the limits' depth resolve modes, add the 06102 message; if it has
   stencil and the mode is not among the stencil resolve modes, the 06103 message; each naming the mode.
8. Each message ends with its full VUID in brackets, as the header writes them. Return the list.

@rules
mode `NONE`: no messages at all | the header: "always empty for mode NONE". The test gives `NONE` with three other rules broken, and expects no messages.
1 sample: "the attachment has 1 sample, so there is nothing to resolve", 06861 | `VUID-VkRenderingAttachmentInfo-imageView-06861`. The test expects it for an attachment of 1 sample.
a resolve target of more than 1 sample: "the image resolved into has N samples; it must have 1", 06864 | `VUID-VkRenderingAttachmentInfo-imageView-06864`; the test looks for "has 4 samples", so N is the count as a number.
different formats: both named, "the attachment is X and the image resolved into is Y; they must be the same", 06865 | `VUID-VkRenderingAttachmentInfo-imageView-06865`; the test looks for `VK_FORMAT_R8G8B8A8_SRGB` among the messages, so the names are `NameOf`'s.
a colour format: if integer and the mode is not `SAMPLE_ZERO`, 06130; if not integer and the mode is not `AVERAGE`, 06129; each naming the mode used | `VUID-VkRenderingAttachmentInfo-imageView-06130` and `-06129`: an integer is never averaged (Going deeper). The test expects `R32_UINT` with `SAMPLE_ZERO` to have no problems and with `AVERAGE` 06130, and `R8G8B8A8_UNORM` with `SAMPLE_ZERO` 06129.
a format with depth whose mode is not in `limits.depthResolveModes`: 06102; one with stencil whose mode is not in `limits.stencilResolveModes`: 06103; each naming the mode | `VUID-VkRenderingInfo-pDepthAttachment-06102` and `VUID-VkRenderingInfo-pStencilAttachment-06103`; a depth-stencil format is checked against both. The test resolves `D24_UNORM_S8_UINT` with `MIN` on a device whose depth has `MIN` and whose stencil has only `SAMPLE_ZERO` (the stencil rule only), and with `MAX`, which neither has (both, depth's first).
every rule broken, in this order: 06861, 06864, 06865, the colour rule, depth, stencil | the header: "The rules, in this order". A resolve can break several at once: the test breaks four together and expects four messages, in this order.
each message ends with its full VUID in brackets | the header: "each ending with its VUID". Step 5: the layer reports the same VUID for each of the seven, so a message can be matched to the layer's and looked up. The test finds each rule by the end of its VUID ("imageView-06861"); the brackets and the full name are checked only by reading them.

@checks

@hint
`AspectFromFormat` (Lesson 26) says which of colour, depth and stencil a format has; `IsIntegerColorFormat` is Step 12's.
A small function in an unnamed namespace, a `switch` on the mode, gives its name. `std::to_string` turns the sample
count into text; `NameOf` (Lesson 05) gives a format's.

@pseudo
ModeName(mode):  (unnamed namespace)
    NONE, SAMPLE_ZERO, AVERAGE, MIN, MAX by name;
    anything else "an unknown mode"

ResolveProblems(desc, limits):
    if desc.mode is NONE: return no problems
    m = ModeName(desc.mode)
    if desc.samples is 1: add "the attachment has 1 sample, so there
        is nothing to resolve (VUID-...-06861)"
    if desc.resolveSamples is not 1: add "the image resolved into has "
        + its count + " samples; it must have 1 (VUID-...-06864)"
    if desc.format != desc.resolveFormat: add "the attachment is "
        + NameOf(format) + " and the image resolved into is "
        + NameOf(resolveFormat) + "; they must be the same
        (VUID-...-06865)"
    aspect = AspectFromFormat(desc.format)
    if aspect has COLOR:
        if integer, and the mode is not SAMPLE_ZERO: add "an integer
            colour format is resolved with SAMPLE_ZERO, not " + m
            + " (VUID-...-06130)"
        if not integer, and the mode is not AVERAGE: add "a colour
            format that is not integer is resolved with AVERAGE, not "
            + m + " (VUID-...-06129)"
    if aspect has DEPTH and the mode is not in depthResolveModes:
        add "the device cannot resolve depth with " + m + ": it is
            not in supportedDepthResolveModes
            (VUID-VkRenderingInfo-pDepthAttachment-06102)"
    if aspect has STENCIL and not in stencilResolveModes: the same
        for stencil (VUID-VkRenderingInfo-pStencilAttachment-06103)
    return the problems

(VUID-... is VUID-VkRenderingAttachmentInfo-imageView-, written out
in full in each message.)

@mine

@seen Thirteen: `ResolveProblems`, with four rules broken at once among its cases.

## Step 15 · The attachments {quick} `VkRenderingAttachmentInfo MakeResolvingColorAttachment(VkImageView multisampled, VkImageView resolved, VkClearColorValue clear, VkResolveModeFlagBits mode = VK_RESOLVE_MODE_AVERAGE_BIT) noexcept;   VkRenderingAttachmentInfo MakeResolvingDepthAttachment(VkImageView multisampled, VkImageView resolved, float clearDepth, VkResolveModeFlagBits mode = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT) noexcept;`

@job
Two attachments for `vkCmdBeginRendering` that do the whole of Step 5: draw into the multisampled view, cleared first,
and resolve it into the single-sampled view with the mode given when the rendering ends, without storing the samples.
One for colour, one for depth. Neither can fail.

@idea
1. **One structure holds the whole resolve.** A `VkRenderingAttachmentInfo` has a place for everything Step 5 needs:
   the view drawn into, the view resolved into, the mode, their layouts, and what happens to the samples at the start
   and at the end of the rendering.
2. **Drawn into, then resolved into.** The draws write every sample of the multisampled view, the attachment's
   `imageView`; the single-sampled view, its `resolveImageView`, is written once, when the rendering ends, with the mode
   given. Both are in the attachment layout of their kind while that happens.
3. **Cleared at the start, not stored at the end.** The samples start from the clear value, as in Step 1's pictures,
   where the samples the triangle missed stay black. After the resolve nothing reads them, so they are not stored
   (Step 6): a GPU that draws in tiles need not write them out, and their contents are then undefined. A target that a
   later rendering draws over again needs `STORE` here and `LOAD` there, which is not what these two are for.
4. **Colour and depth differ in two places.** The layouts (colour attachment, or depth attachment), and which half of
   the clear value's union is filled (`color`, or `depthStencil` with a stencil of 0). The modes' defaults are the
   header's: `AVERAGE` for colour, the mode of every float or normalized format, and `SAMPLE_ZERO` for depth, the mode
   every device has (Step 5).

@plan
1. In `Multisample.cpp`, `MakeResolvingColorAttachment`: a zeroed `VkRenderingAttachmentInfo` with its `sType`.
2. Set the multisampled view as its view and the resolved view as its resolve view, both layouts
   `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`, and the mode given as its resolve mode.
3. Set its load op to `VK_ATTACHMENT_LOAD_OP_CLEAR`, its store op to `VK_ATTACHMENT_STORE_OP_DONT_CARE`, and the clear
   colour in the colour half of its clear value. Return it.
4. `MakeResolvingDepthAttachment`: the same, with both layouts `VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL`, and the
   clear depth, with a stencil of `0u`, in the depth-stencil half of the clear value.

@rules
`imageView` is the multisampled view, `resolveImageView` the resolved one | the header: draws "into multisampled" and resolves "into resolved". The test passes two made-up handles and checks each lands in its field; the drawing tests then draw through both.
both layouts `COLOR_ATTACHMENT_OPTIMAL` for colour, `DEPTH_ATTACHMENT_OPTIMAL` for depth | the header: "Both views in COLOR_ATTACHMENT_OPTIMAL", and for depth "both views in DEPTH_ATTACHMENT_OPTIMAL": the layout each image is in while it is drawn and resolved. The tests move their images there before the rendering, and check both fields.
`resolveMode` is the mode given | the header's defaults are `AVERAGE` for colour and `SAMPLE_ZERO` for depth. The test checks each default and one mode given (`SAMPLE_ZERO` for colour, `MIN` for depth).
`loadOp` `CLEAR`, with the clear given: the colour in `clearValue.color`, the depth in `clearValue.depthStencil`, stencil 0 | the header: "cleared to clear first", "cleared to clearDepth". The test checks the load op, the colour's red and alpha, and the depth; the stencil of 0 is checked only by reading it.
`storeOp` `DONT_CARE` | the header: "Its samples are not stored (storeOp DONT_CARE): after the resolve nothing reads them". The test checks it for both.
`sType` set, `pNext` null, every other field zero | the structure's `sType` must be `VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO` (`VUID-VkRenderingAttachmentInfo-sType-sType`). The test checks `sType` for both and, for colour, that `pNext` is null; the other fields being zero is checked only by reading it.

@checks One more test starts passing here, and you write nothing for it: `MakeMultisampledAttachment`, given in `Rasterizer/Multisample.hpp`, makes the multisampled image itself. It is an `ImageBuilder` call: the format, the size, the sample count, and the usage, colour or depth attachment by the format's aspect, plus `TRANSIENT_ATTACHMENT`, since the samples live only inside the rendering. It records nothing. The test first reads that usage from `MultisampledAttachmentBuilder`, the builder it builds. Then it draws the depth test's triangle into its images through your two attachments, and expects the same colour and depth as with ordinary images. You still choose the count (`ChooseSampleCount`) and keep the resolve rules (`ResolveProblems`).

@hint
Value-initialise the `VkRenderingAttachmentInfo` (`{}`) so that every field you do not set is zero, then set its
`sType` to `VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO`. `clearValue` is a union: write `.color` for colour and
`.depthStencil` for depth.

@pseudo
MakeResolvingColorAttachment(multisampled, resolved, clear, mode):
    a = zeroed VkRenderingAttachmentInfo, sType set
    a.imageView = multisampled; a.imageLayout = COLOR_ATTACHMENT_OPTIMAL
    a.resolveMode = mode
    a.resolveImageView = resolved
    a.resolveImageLayout = COLOR_ATTACHMENT_OPTIMAL
    a.loadOp = CLEAR;  a.storeOp = DONT_CARE
    a.clearValue.color = clear
    return a

MakeResolvingDepthAttachment(multisampled, resolved, clearDepth, mode):
    the same, with both layouts DEPTH_ATTACHMENT_OPTIMAL
    and a.clearValue.depthStencil = { clearDepth, 0 }

@mine

@seen All nineteen: the two attachments' fields, the three tests that draw through them, and the test of `MakeMultisampledAttachment`.

# Run the tests

## Step 16 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 45)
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
are skipped, and say so. Two skip on a GPU without `sampleRateShading` or `alphaToOne`, and three on a GPU that cannot
make an `R32_UINT` or a `D32_SFLOAT` attachment of 4 samples, each with its reason. The tests of
`ImageSampleCounts` and `ChooseSampleCount` do not skip on any GPU: the depth format they ask about is the one
`FindSupportedDepthFormat` gives (Step 13's rules), and every GPU has one.

@box At work
A multisampling test is two questions kept apart: what the specification requires of every GPU (4 samples for colour
and depth, `SAMPLE_ZERO` for depth, the resolve rules), which a test can demand, and what this GPU chose (its sample
places when `standardSampleLocations` is false, how alpha becomes coverage, whether an integer format has 4 samples),
which a test must ask the device about first and skip, saying why, when it is not there. The four GPU tests here draw
with only what every GPU must have, or ask first. And a resolve is where a renderer's frame stops being several samples:
a test that reads a multisampled image directly reads samples, not pixels.
@end

# Going deeper

@details Why an integer image is not averaged
An integer colour attachment holds things like object [[ids]], for picking what is under the mouse, or counts. Two samples
of a pixel on an edge between object 3 and object 7 average to 5, an object that is not there at all. `SAMPLE_ZERO`
keeps one real id, sample 0's, and the specification allows nothing else for an integer format (VUID 06130). `MIN` and
`MAX` exist for depth and stencil, where the nearest or the farthest sample is a real value too.
@end

# Where this shows up next

- [Lesson 46](lesson:46) is about gamma and colour spaces.
