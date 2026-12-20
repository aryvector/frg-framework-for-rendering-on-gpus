lesson: 23
title: Lines, points and polygon mode
emoji: ✏️
kind: Engine
time: about two and a half hours, in two sittings: fifteen minutes of warm-up, fifty of reading and pictures, then seven steps, each checked. Step 12 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 22, about fifteen minutes. A colleague joins the rows of a terrain into one indexed draw with
primitive restart, and one long strip comes out. Before you change anything, find the number the GPU is told ends a
strip, and the index type it reads.

@fixit 22a

# Before you start

@outcome
How a point and a line become pixels, how far a GPU may stray from the specification's rule for lines, and what
polygon mode does to a triangle. Your FRG gains Vulkan 1.0's three features for these and a check in `Build` that the
device has them. It also gains six small functions that write the specification's rules out, so a test can hold a GPU
to them.

**Time:** about two and a half hours, in two sittings: fifteen minutes of warm-up, fifty of reading and pictures, then
seven steps, each checked. Step 12 is a good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A point is a square {background}

**What it is for.** Stars, sparks and particles, one vertex each: Lesson 64's sparks are points.

**Where it sits.** A draw's vertices are cut into *primitives* (Lesson 22, Step 1: points, lines or triangles) by the
pipeline's topology; with the point list topology every vertex is a primitive of its own. The *rasteriser* (Lesson 03,
Step 4) then finds the pixels each primitive covers. This lesson is what it does for points and lines:

| A primitive | is drawn as | Steps |
|---|---|---|
| a point | a square | 1 and 2 |
| a line | a rectangle, or by Bresenham's rule | 3 to 5 |
| a triangle | filled, or its edges or corners only | 6 |

A position here is in pixels, from the picture's top-left corner. Pixel (x, y) covers x to x + 1 across and y to y + 1
down. Its centre is (x + 0.5, y + 0.5). (How `gl_Position` becomes pixels is Lesson 24.)

**One point, by numbers.** The vertex shader (Lesson 03, Step 1) writes the point's
{{point size|point-size|point size|The side, in pixels, of the square a point is drawn as: what the shader writes to gl_PointSize, clamped to the device's pointSizeRange.}}
to `gl_PointSize`, and the point is a square of that side, centred on the vertex. A pixel is covered when its centre lies
inside the square. A size-4 point at (4, 10) is the square from x = 2 to 6 and y = 8 to 12; the centres inside are
columns 2 to 5 of rows 8 to 11. That point and three more, sizes 1, 3 and 5, on the course's GPU (`#` is a lit pixel of a
16 by 16 picture):

@terminal renders/make.out 1-20

Lines 2 and 3 are *limits*, numbers the GPU reports among its properties (Lesson 10, Step 28's `Properties()`): a size
is clamped into `pointSizeRange`, and only steps of `pointSizeGranularity` are promised.

A *feature* is an ability a GPU may have, off unless the device is created with it (Lesson 06, Step 6). A point bigger
than 1 needs the device's `largePoints` feature: without it, only size 1 is promised.

Whether a pixel centre exactly on the square's edge is covered, the specification does not say. A size-4 point at
(8.5, 8.5) has centres on all four edges:

@figure pointsquare

@terminal renders/make.out 21-37

The course's GPU lit the top and left edges' centres, not the bottom and right ones; another GPU may decide otherwise,
and both are right. So a test of a GPU places its points with no centre on an edge, and `PointCovers` (Step 12) answers
`OnEdge` there rather than guessing.

@details Deeper: a point list whose vertex shader writes no size
Without `gl_PointSize` the pipeline is invalid (`VUID-VkGraphicsPipelineCreateInfo-topology-08773`; a VUID is the
specification's name for one rule, Lesson 03, Step 6), unless the device has the `maintenance5` feature on. That
feature makes the size 1, and no device of this lesson turns it on. FRG's `Build` (Lesson 21, Step 24) cannot check
it: whether a shader writes `gl_PointSize` is in its SPIR-V (Lesson 17, Step 2), which `Validate` does not read. With
FRG's own messenger (Step 7), the course's GPU builds the pipeline, and only the validation layer notices (layer
1.4.357, the last line of this lesson's measurements):

@terminal renders/make.out 196-198

Under the tests' messenger, which stops the call (Step 7), `vkCreateGraphicsPipelines` returns an error instead:

@terminal renders/make.out 211-213
@end

## Step 2 · gl_PointCoord {background}

**What it is for.** A round point, or one drawn with a small picture on it. Every pixel of a point gets the same
outputs from the vertex shader, because there is one vertex. So the fragment shader (Lesson 02, Step 1) needs another
way to know where in the square it is. (Where it sits: Step 1's table.)

`gl_PointCoord` is that way. It holds two numbers, s across and t down, each 0 at one edge of the square and 1 at the
other. Here s = 1/2 + (x - pointX) / size, and t = 1/2 + (y - pointY) / size.

@figure pointcoord

**One pixel, by numbers.** A size-4 point at (8, 8). The centre of pixel (6, 6) is (6.5, 6.5): s = 1/2 + (6.5 - 8) / 4
= 0.125, and so is t. The course's GPU, its fragment shader writing `gl_PointCoord` as red and green out of 255:

@terminal renders/make.out 38-42

The first pair is 32: 0.125 times 255, rounded. A shader that discards where `length(gl_PointCoord - 0.5) > 0.5` draws a
disc.

## Step 3 · A line, as a rectangle {background}

**What it is for.** Wireframes, debug arrows, graphs. (Where it sits: Step 1's table.)

**One line, by numbers.** A line from the centre of pixel (0, 1) to the centre of (15, 9). On the course's GPU it is a
rectangle: the segment widened by half the line width to either side, its ends cut square. The pixels whose centres
are inside are lit:

@figure rectangle

@terminal renders/make.out 95-111

Two pixel centres lie exactly on the rectangle's cut ends, those of (0, 1) and (15, 9). The GPU lit the first and not
the second: the specification leaves a centre exactly on a rectangle's edge to the GPU, as it leaves a point's.

The rectangle is the default only where the device's `strictLines` limit is true, as on the course's GPU (Step 1's
third line). The extension `VK_EXT_line_rasterization` (since promoted to `VK_KHR_line_rasterization`, and that to
Vulkan 1.4's core) lets a pipeline ask for a line mode by name: rectangular, Bresenham (next), or smooth.

@details Deeper: where strictLines is false
A device whose `strictLines` is false may draw the default line as a parallelogram instead, or by Bresenham's rule; the
specification leaves the choice to it. A Vulkan 1.4 device reports its choice in two properties of
`VK_KHR_maintenance5`, `nonStrictSinglePixelWideLinesUseParallelogram` and `nonStrictWideLinesUseParallelogram`. For a
parallelogram the specification does decide a centre on its edge: the rule for triangles' edges, Lesson 25.
@end

## Step 4 · A line, by Bresenham's diamonds {background}

**What it is for.** Lines drawn by a rule that names each pixel, which every GPU must keep to within one pixel, as
drawings made for older APIs expect: the
{{diamond-exit rule|diamond-exit-rule|diamond-exit rule|Vulkan's definition of a Bresenham line: a pixel is produced when the segment passes through the diamond |x - xf| + |y - yf| < 1/2 around its centre, unless the segment ends inside it.}}.

Around each pixel centre stands a diamond: the points less than 1/2 from the centre, counting the x and y distances
together. A pixel is produced when the segment passes through its diamond, unless the segment ends inside it:

@figure diamonds

**One pixel, by numbers.** Step 3's line, at the centre of pixel (2, 2), (2.5, 2.5). There the line is at y = 1.5 + 2
times 8/15 = 2.57, so 0 + 0.07 = 0.07 from the centre, less than 1/2. The line passes through the diamond, and (2, 2) is
produced.

Three things follow:

- A line whose slope is between -1 and 1, both included, is *x-major*: it passes through one diamond in each column,
  so it has one pixel a column. A steeper line is *y-major*, one pixel a row.
- A line that ends on a pixel centre, as every line in this lesson does, ends inside that pixel's diamond, so the end
  pixel is never produced. Two lines joined end to end then draw the pixel they share once.
- At a *tie* the line passes exactly through the corner between two diamonds. There the specification shifts both ends
  by a tiny number e, as (-e, -e times e), and takes the diamond the shifted line enters. For an x-major line that is
  the larger y if the slope is positive and the smaller if it is negative; for a y-major line, the smaller x.

Step 3's line, in Bresenham mode on the course's GPU: one pixel a column, columns 0 to 14, and (15, 9) left out.

@terminal renders/make.out 112-128

**A GPU may stray from the rule.** "Ideally" the rule, the specification says; a GPU may use another algorithm, within
limits. One new word for them: a *fragment* is one pixel a primitive covers, with the values the fragment shader is run
for there.

- each pixel must not "deviate by more than one unit in either x or y framebuffer coordinates from a corresponding
  fragment produced by the diamond-exit rule" (Vulkan-Docs 1.4.357), which does not say which pixel corresponds;
- a count within one of the rule's;
- never two pixels in one column of an x-major line (one row of a y-major one);
- two lines joined end to end, going the same way, sharing no pixel and leaving no gap.

The course's GPU drew 400 lines between pixel centres in Bresenham mode, compared here with the rule (`BresenhamLine`,
Step 13) and with those limits (`CheckBresenhamLine`, Step 14):

@terminal renders/make.out 166-171

Fourteen lines differ from the rule, only at ties, and all 400 are within the limits. The first line of that output is
one: at row 6 the line from (5, 11) to (4, 1) passes exactly between columns 4 and 5, and the GPU took 5. Demanding
equality would fail this correct GPU fourteen times in 400, so a test of a GPU checks the limits.

## Step 5 · Wide lines {background}

**What it is for.** Lines that stay visible when the picture is large: a thick outline, a highlighted path.

A line width other than 1 needs the device's `wideLines` feature. A wide rectangular line is a wider rectangle. A wide
Bresenham line is the thin one with a column of w pixels at each step, centred on the thin line's pixel for an odd w.
Here w is the width rounded and clamped to the device's `lineWidthRange` (Step 15's contract has the rule in full).
Step 3's line at width 3, both ways, on the course's GPU:

@terminal renders/make.out 129-162

## Step 6 · Polygon mode {background}

**What it is for.** A wireframe debug [[view]]: a mesh drawn as its triangles' edges.

**Where it sits.** `SetPolygonMode` (Lesson 21, Step 17) sets a pipeline's polygon mode: `Fill`, the default, or
`Line` or `Point`. The mode changes only the last step. A triangle is assembled (Lesson 22), clipped against the edges of
what can be seen (Lesson 24) and culled, exactly as if it were filled. Culling drops a triangle facing away when the
pipeline asks (Lesson 21, Step 17). Only then is the triangle drawn as its edges, or as its corners:

@figure modes

@terminal renders/make.out 43-76

**Each triangle draws its own edges**, so two triangles that share an edge draw it twice. Two triangles in polygon mode
`Line`, each pixel adding a quarter of white, so a pixel drawn twice is twice as bright (1 where one edge was drawn, 2
where two were):

@terminal renders/make.out 77-94

The shared diagonal is 2 all along. Each edge ends on a corner pixel's centre, a line's cut end, which Step 3 showed is
the GPU's choice: (2, 13) is drawn three times, (13, 13) not at all.

Both modes need the device's `fillModeNonSolid` feature.

@details Deeper: counting edges, and the size of the points
A pixel drawn twice matters wherever drawing adds up. Blending mixes a new colour into the one already there
(Lesson 44). A stencil keeps a count per pixel (Lesson 21, Step 19). With either, a wireframe is not the same as
drawing each edge once.

In polygon mode `Point` the points take their size from `gl_PointSize` on a GPU whose `polygonModePointSize` property is
true, and are 1 pixel where it is false. On the course's GPU it is true: line 203 of this lesson's measurements. The
property comes with `VK_KHR_maintenance5` (core in Vulkan 1.4); on a GPU with neither, the specification leaves the
size open: `gl_PointSize` or 1.
@end

## Step 7 · Three features, and what happens without them {background}

`fillModeNonSolid`, `wideLines` and `largePoints` are features (Step 1) of Vulkan 1.0, and Lesson 10's
`Device::Create` never asks for them. What happens without them depends on the messenger, the object the validation
layer calls with each report (Lesson 10, Steps 5 and 9): its answer decides what happens to the call.

| Messenger | Its answer | So the call |
|---|---|---|
| FRG's own (Lesson 10, Step 24) | `VK_FALSE`, after logging the report | goes on to the driver |
| the tests' own (in their `GpuDevice.hpp`) | `VK_TRUE` for every error | is stopped in the layer, and fails with `VK_ERROR_VALIDATION_FAILED_EXT` |

The tests' messenger works only where the validation layer and `VK_EXT_debug_utils` are present.

Two pipelines that need the features, made by hand on a device without them so nothing of FRG checks first, and a
point list built as usual on the same device, under FRG's messenger. The layer names each rule broken by its VUID, the
specification's name for one rule (Lesson 03, Step 6):

@terminal renders/make.out 172-195

The driver made both pipelines and drew the point 4 pixels wide; the layer (1.4.357) said nothing about the point:
`largePoints` is no rule a pipeline breaks, only a promise about which sizes work. Another GPU might draw thin lines,
filled triangles, or nothing. Under the tests' messenger the two pipelines are never made:

@terminal renders/make.out 205-210

This lesson gives FRG the three features by name, and makes `Build` refuse a pipeline the device cannot draw, with the
fix in the message:

@terminal renders/make.out 199-202

# Part 2 · Where the code goes

## Step 8 · Three files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Devices/Device.cpp` (yours, from Lessons 06 and 10) | three setters; Vulkan 1.0's features in `Device::Create` | 9, 10 |
| `frg/src/Pipelines/GraphicsPipelineBuilder.cpp` (yours, from Lesson 21) | `MissingDeviceFeatures`, and one more check in `Build` | 11 |
| `frg/src/Rasterizer/LinesAndPoints.cpp` (new) | the six functions of `LinesAndPoints.hpp` | 12 to 15 |

The new file starts the way `frg/src/README.md` shows: its module's `Pch.hpp`, its header, and its definitions inside
`namespace FRG::Rasterizer { ... }`. It needs no `using namespace` line: a `Pixel` and a `PointCoverage` are the
[[Rasterizer]] module's own. `DeviceFeatures`, in `Device.hpp`, already has the three fields; the headers are given.

Run `TestEngine.bat 23` before writing anything. Twenty tests wait for the ten new functions:

@terminal sim/step-0.txt 4-9

Three fail rather than wait, because the code they run is yours already:

- Lesson 10's `Create` drops the structure on your `VkPhysicalDeviceFeatures2`'s `pNext`, and hands Vulkan a feature
  the GPU lacks (Step 10).
- Lesson 21's `Build` hands Vulkan a pipeline the device cannot draw, which the tests' messenger stops (Step 7).

@terminal sim/step-0.txt 14-18

@terminal sim/step-0.txt 30-33

@terminal sim/step-0.txt 45-60

@terminal sim/step-0.txt 103-124

# Part 3 · Build it

## Step 9 · Three setters {quick sim=9} `DeviceBuilder& SetFillModeNonSolid(bool enabled);   DeviceBuilder& SetWideLines(bool enabled);   DeviceBuilder& SetLargePoints(bool enabled);`

Three setters on Lesson 06's `DeviceBuilder` record whether the device is to be made with each of Step 7's features.
They are Lesson 06, Step 15's feature setters again: each stores its value in the builder's description, `desc_`, and
hands the builder back, so calls chain. Nothing reaches Vulkan yet: that is Step 10.

```
DeviceBuilder builder;             // Desc().features: fillModeNonSolid, wideLines, largePoints all false
builder.SetFillModeNonSolid(true)
       .SetWideLines(true)
       .SetLargePoints(true);      // all three true
builder.SetWideLines(false);       // wideLines false again; the other two still true
```

**The contract.** Each setter stores the flag it is given, true or false, in its own field of `desc_.features`. Each
returns the builder itself.

**Write** the three setters.

@mine

@seen One: the setters. Three more GPU tests fail rather than wait, now that they can run: two because
`fillModeNonSolid` never reaches the device (Lesson 10's `Create` knows nothing of it). One fails because
`EnabledFeatures` does not report what your own structures turned on (`wideLines` on the test's first device,
`fillModeNonSolid` on its second, which has no setter). With Step 8's three, six fail. The first shows only the
stopped call (Step 7); the layer's report is not printed, and the test's own text names the rule it reports, the one
in Step 8's output:

@terminal sim/step-9.txt 7-21

## Step 10 · Vulkan 1.0's features in Create {think sim=10} `static Core::Result<Device> Create(const Instance& instance, const DeviceDesc& desc);`

Lesson 10's `Device::Create` learns Vulkan 1.0's features. What it already does, from Lesson 10 (Steps 29 to 31):

- `Lacking(want, have)` names each feature asked for that the GPU lacks, and `Create` refuses those by name as
  `FeatureUnsupported`, before `vkCreateDevice` is called.
- `Wanted(want)` makes `Create`'s own feature structures, one for each of Vulkan 1.1, 1.2 and 1.3.
- A feature structure of yours of one of those three types is not chained but merged.
  `Merge(into, from, have, first, end, version, lacking)` walks the fields by byte offset, from `first` to `end`. It
  turns on in `Create`'s structure each field yours has on, and adds `feature K of VERSION` to `lacking` for each one
  the GPU lacks.
- `FeatureChain` (Lesson 06, Step 12) links `Create`'s structures, each type once.

Vulkan 1.0's features are not in those three structures. They are the fields of a `VkPhysicalDeviceFeatures`, which
travels 16 bytes into a `VkPhysicalDeviceFeatures2` (Lesson 06, Step 6), and `vkGetPhysicalDeviceFeatures(gpu, &f)`
fills one with what the GPU has, on every Vulkan version.

These run in an app, under FRG's own messenger (Step 7). `instance` is made as in Lesson 10, Step 25. `wire` is a
pipeline description made with Lesson 21's setters: a vertex and a fragment shader, a colour attachment, and polygon
mode `Line`.

```
auto device = DeviceBuilder().SetPresentRequired(false)
                  .SetFillModeNonSolid(true)
                  .Build(instance);
        // a device: EnabledFeatures().fillModeNonSolid true, wideLines and largePoints false
auto pipeline = wire.Build(*device);
        // a pipeline, and no validation error: fillModeNonSolid reached the device
```

A structure of yours, beside a setter:

```
VkPhysicalDeviceFeatures2 yours{};
yours.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
yours.features.wideLines = VK_TRUE;                  // asked for in your own structure
auto both = DeviceBuilder().SetPresentRequired(false)
                .SetFillModeNonSolid(true)           // asked for by a setter
                .AddExtensionStruct(&yours)
                .Build(instance);
        // a device: EnabledFeatures() has fillModeNonSolid and wideLines on, and no validation error
```

**The contract.** `Create` hands the device one `VkPhysicalDeviceFeatures2`, with the setters' requests and yours merged
in, chained when anything in it is asked for. `EnabledFeatures` gives Lesson 10's features as the setters asked, and each
Vulkan 1.0 feature with a row as that structure turned it on (yours merged in); one with no row, false. Before `vkCreateDevice` it refuses a Vulkan 1.0 feature the GPU lacks, by name, and any structure it would merge that has
a `pNext`.

Further cases:

| Asked for, with no feature setter of this lesson | What `Build` gives |
|---|---|
| a `VkPhysicalDeviceFeatures2` of yours with `fillModeNonSolid` on | a device whose `EnabledFeatures().fillModeNonSolid` is true; `wire` builds on it with no validation error |
| a `VkPhysicalDeviceFeatures2` of yours with `inheritedQueries` on, which this GPU lacks | `FeatureUnsupported`: `llvmpipe (LLVM 21.1.7, 256 bits) lacks: feature 54 of Vulkan 1.0 (0 is robustBufferAccess)` |
| a `VkPhysicalDeviceFeatures2` of yours whose `pNext` points at another structure | `InvalidArgument`, naming its type (1000059000) and saying to give each structure to `AddExtensionStruct` on its own |
| a `VkPhysicalDeviceVulkan12Features` of yours with the same `pNext` | `InvalidArgument`, the same words with its type, 51 |
| `SetFeatures` (Lesson 06, Step 15) with `depthClamp` on: a Vulkan 1.0 feature with no row yet (Lesson 24 adds it) | a device whose `EnabledFeatures().depthClamp` is false: it was never sent |

`inheritedQueries` is the last of Vulkan 1.0's 55 features: number 54, counted from `robustBufferAccess` as 0. A
structure merged is never linked, so whatever hangs off its `pNext` would never reach the device: refused, not dropped
without a word.

@byhand
Q: A version that chains your `VkPhysicalDeviceFeatures2` beside `Create`'s own instead of merging it. What does the second trace give?
A: A device, and a report from the validation layer: `VUID-VkDeviceCreateInfo-sType-unique`, two structures of one type in the chain. The course's GPU made the device anyway; what a driver does with it is undefined.
Q: The same version, the `inheritedQueries` row?
A: `VulkanCallFailed`, `vkCreateDevice`: the driver's `VK_ERROR_FEATURE_NOT_PRESENT`, which does not say which feature. Merged, the feature is named before the driver is asked.
Q: A version that chains `Create`'s own structure only when a setter asked for one of the three. The first row of the table?
A: `EnabledFeatures` still says `fillModeNonSolid` is on, but the device never got it: building `wire`, the layer reports `VUID-VkPipelineRasterizationStateCreateInfo-polygonMode-01507`.
Q: A merge whose walk ends at `inheritedQueries`'s offset, not just past it. The `inheritedQueries` row?
A: A device, made without the feature you asked for, and no word of it: no error logged, no report from the layer.
Q: A version that copies the whole request into what `EnabledFeatures` reports, and lets the rows correct their own fields. The `depthClamp` row?
A: `EnabledFeatures().depthClamp` says true, though no row sent it: a device that claims a feature it does not have, and a later `Build` that trusts it.
Q: A version that also points the create-info's `pEnabledFeatures` at its structure's features, beside the chain. The first trace?
A: The layer reports `VUID-VkDeviceCreateInfo-pNext-00373`: with a `VkPhysicalDeviceFeatures2` in the chain, `pEnabledFeatures` must be null.

**Also required.**

- One table, `kFeatures10`, a row per feature: its `DeviceFeatures` field, `VkPhysicalDeviceFeatures` field, and name.
- Lessons 24, 25, 26 and 45 add rows; the functions that walk them (`Lacking10`, `Wanted10`, `AnyWanted10`, `Report10`
  in my code) need nothing more.
- The GPU's refusal comes right after Lesson 10's, in the same words: the GPU's name, `" lacks: "`, the names.
- The `pNext` refusal covers all four merged types.
- Chained only when something in it is asked for: enabling a feature you do not use can cost performance.
- The Vulkan 1.2 structure as enabled, `pNext` cleared, kept in `enabledVulkan12_` for [Lesson 42](lesson:42).

No test of this lesson can see four things: the GPU's refusal (this GPU has all three), the words in brackets of the
merge's label, the 1.1 and 1.3 types, and the "only". Each, left out, passes every test (measured,
`renders/mutations.out`): checked only by reading it. `enabledVulkan12_` is read only by Lesson 42's tests.

@details Need a reminder? A pointer to a member
Lesson 06, Step 6 named a feature as `&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader`: a pointer to a member, of
type `VkBool32 VkPhysicalDeviceMeshShaderFeaturesEXT::*`. It names a field without naming an object; given a structure
`s`, `s.*p` is that field of `s`. `.*` binds more loosely than `!`, so `!s.*p` applies `!` to `s` itself and does not
compile (MSVC 19.51: `error C2678: binary '!': no operator found which takes a left-hand operand of type 'const
VkPhysicalDeviceMeshShaderFeaturesEXT'`), and `!(s.*p)` does.
@end

@details Need a reminder? offsetof, and an unnamed namespace
`offsetof(S, m)` is the number of bytes from the start of a structure of type `S` to its member `m`: Lesson 10's
`offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge)` is 16 on this machine. `namespace { ... }`, with
no name, holds [[helpers]] that only this `.cpp` file can see.
@end

@details Deeper: why refuse a chain, rather than follow it
FRG writes the `pNext` of the structures it links (Lesson 06, Step 14's `LinkExtensionStructs`). So on a second
`Create` with the same structures, a chain followed from one of yours could lead into structures of the first call that
no longer exist. Lesson 10's merge of the 1.1, 1.2 and 1.3 structures had the same gap; this check closes it for all
four.
@end

@nudge
Each of the three features is needed in four places: asked for? lacking? turned on? reported? What keeps you from
forgetting one in one place?

@nudge
After `sType` and `pNext`, a `VkPhysicalDeviceFeatures2` is 55 `VkBool32`s. Which two offsets give `Merge` its
`first` and `end`?

@nudge
A structure of yours reaches `Create` as a `void*`. What tells you its type, and its `pNext`, before the `switch`?

@nudge
`Create`'s own structure has two reasons to be chained. What are they?

@nudge
What must the reported features start from, so that a feature never sent cannot read true?

@mine

@seen Six: five of Step 9's six failures pass (the two that draw, with no validation error; your
`VkPhysicalDeviceFeatures2` merged; the missing feature named; the refusal of a chained structure); the sixth, `Build`
refusing what the device cannot draw, is Step 11's.

## Step 11 · What a pipeline needs of the device {think sim=11} `std::vector<std::string> MissingDeviceFeatures(const GraphicsPipelineDesc& desc, const Devices::DeviceFeatures& enabled);   Core::Result<Pipeline> Build(const Devices::Device& device) const;`

`Validate` (Lesson 21, Step 21) says whether a description is right in itself, with no device. Whether a device can draw
it depends on its enabled features, so `MissingDeviceFeatures` takes them as an argument: still testable with no GPU,
from a `DeviceFeatures` filled in by hand.

```
DeviceFeatures none;                       // fillModeNonSolid, wideLines, largePoints all false
GraphicsPipelineBuilder wide;              // the defaults: polygon mode Fill, line width 1
wide.SetPolygonMode(PolygonMode::Line).SetLineWidth(3.0f);
auto missing = MissingDeviceFeatures(wide.Desc(), none);
    // two messages:
    // "polygon mode LINE needs the fillModeNonSolid feature: DeviceBuilder::SetFillModeNonSolid(true)"
    // "a line width of 3 needs the wideLines feature: DeviceBuilder::SetWideLines(true)"
```

**The contract.** One message for each feature the description needs and `enabled` lacks, naming the setting and the
setter that turns the feature on; empty when the device can draw it.

Further cases, each against `none` unless the row says otherwise:

| The description | `missing` |
|---|---|
| polygon mode `Point` | `polygon mode POINT needs the fillModeNonSolid feature: DeviceBuilder::SetFillModeNonSolid(true)` |
| line width 2.5 | `a line width of 2.5 needs the wideLines feature: DeviceBuilder::SetWideLines(true)` |
| line width 3, with `AddDynamicState(VK_DYNAMIC_STATE_LINE_WIDTH)` | empty |
| `wide`, against a `DeviceFeatures` with all three on | empty |
| the defaults, or a point list | empty |

Two of those rows need a word. A *dynamic state* (Lesson 21, Step 20) is a setting left out of the pipeline and given by
a command while recording. With the line width dynamic, `vkCmdSetLineWidth` sets it at draw time, under its own rule
(`VUID-vkCmdSetLineWidth-lineWidth-00788`), and the pipeline's width is not used. And nothing in a description says how
big a point will be, because the vertex shader writes it: so no message for `largePoints`.

### In Build

Lesson 21, Step 24's `Build` runs `Validate` first: any problem stops it before anything is made, as one
`InvalidArgument` holding every message, through its `fail`, which adds "Could not build the pipeline" and logs. The
new check comes right after that one. Here `wide` has Step 10's shaders and colour attachment too, so `Validate` finds
nothing wrong, and the device has none of the three:

```
auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
auto pipeline = wide.Build(*device);
    // FeatureUnsupported, its detail:
    //   "the device lacks what the pipeline needs:
    //      polygon mode LINE needs the fillModeNonSolid feature: DeviceBuilder::SetFillModeNonSolid(true)
    //      a line width of 3 needs the wideLines feature: DeviceBuilder::SetWideLines(true)"
    // logged once, and no validation error: Vulkan was never asked
```

**The contract.** After `Validate`'s check and before any Vulkan call, a non-empty list from `MissingDeviceFeatures`
with the device's `EnabledFeatures()` is `FeatureUnsupported` through `fail`, each message on its own line.

@byhand
Q: A version that stops at the first feature it finds missing. How many messages in the first trace?
A: One, `polygon mode LINE ...`: the width's is lost, and the caller fixes one thing, runs again, and meets the other.
Q: A version that asks for `wideLines` however the width is given. The dynamic-width row?
A: `a line width of 3 needs the wideLines feature: DeviceBuilder::SetWideLines(true)`, for a pipeline that is fine on that device.
Q: A version that prints the width with `"%f"`. The first trace's second message?
A: `a line width of 3.000000 needs the wideLines feature: ...`. With `"%g"`, 3 is `3` and 2.5 is `2.5`.
Q: A description that is wrong in itself (no shaders) and in polygon mode `Line`, on the device with none of the three. What does `Build` give? And a version that asks the device's features before `Validate`?
A: `InvalidArgument`, `Validate`'s. The version gives `FeatureUnsupported`. No test gives such a description (that version passes every test: measured), so the order is checked only by reading it.

@details Need a reminder? std::find and std::snprintf
`std::find(v.begin(), v.end(), x)` returns where `x` is first found in `v`, or `v.end()` when it is not there.
`std::snprintf(text, sizeof text, "%g", value)` writes `value` into the `char` array `text` as the shortest of its usual
forms; `%g` takes a `double`, so a `float` is converted first.
@end

@nudge
Which field of the description holds the polygon mode, and which the line width?

@nudge
When is the pipeline's own width not used at all?

@nudge
In `Build`, the `Validate` check just above is the pattern. What changes: the code, the words, or the list?

@mine

@seen Eight: every feature test.

## Step 12 · Points {quick sim=12} `PointCoverage PointCovers(float x, float y, float pointX, float pointY, float size) noexcept;   PointCoordinate PointCoord(float x, float y, float pointX, float pointY, float size) noexcept;`

Two functions, in the new `LinesAndPoints.cpp`, that a test of a GPU asks what each pixel of a point should be: Step 1's
square and Step 2's `gl_PointCoord`.

```
PointCoverage in = PointCovers(8.5f, 8.5f, 8.0f, 8.0f, 4.0f);     // Inside: 0.5 from the point each way, under half a side (2)
PointCoverage out = PointCovers(10.5f, 8.5f, 8.0f, 8.0f, 4.0f);   // Outside: 2.5 from it in x
PointCoverage edge = PointCovers(6.5f, 8.5f, 8.5f, 8.5f, 4.0f);   // OnEdge: exactly 2 from it in x
PointCoordinate c = PointCoord(6.5f, 6.5f, 8.0f, 8.0f, 4.0f);     // s 0.125, t 0.125: Step 2's pixel (6, 6)
```

**The contract.** `Inside` strictly inside the square, `OnEdge` exactly on its boundary, `Outside` anywhere else.
`PointCoord` is Step 2's two formulas.

Further cases, against a size-4 point at (8.5, 8.5) unless the row says otherwise:

| The call | The answer | Why |
|---|---|---|
| `PointCovers(9.5f, 6.5f, 8.0f, 8.0f, 4.0f)` | `Inside` | 1.5 from the point each way |
| `PointCovers(8.5f, 6.5f, ...)` | `OnEdge` | on the top edge: y decides, though x is inside |
| `PointCovers(10.5f, 10.5f, ...)` | `OnEdge` | the bottom right corner |
| `PointCovers(6.5f, 3.0f, ...)` | `Outside` | level with the left edge, and 5.5 above the point |
| `PointCovers(2.5f, 2.5f, 2.5f, 2.5f, 1.0f)` | `Inside` | a size-1 point's own centre |
| `PointCovers(3.5f, 2.5f, 2.5f, 2.5f, 1.0f)` | `Outside` | the next pixel's centre |
| `PointCoord(8.0f, 8.0f, 8.0f, 8.0f, 4.0f)` | s 0.5, t 0.5 | the point itself |
| `PointCoord(9.5f, 6.5f, 8.0f, 8.0f, 4.0f)` | s 0.875, t 0.125 | top right pixel: s runs across, t down |
| `PointCoord(10.0f, 10.0f, 8.0f, 8.0f, 4.0f)` | s 1, t 1 | the bottom right corner |

@byhand
Q: A version that asks "exactly half a side away, in x or in y?" before anything else. The `(6.5f, 3.0f)` row?
A: `OnEdge`, where it should be `Outside`: 6.5 is level with the left edge, though the sample is far above the square. No test asks this (that version passes every test: measured), so only reading your code catches it.
Q: A version that decides "on an edge" by x alone. The `(8.5f, 6.5f)` row?
A: `Inside`: x is 0 from the point, and only y lies on the edge.

**Also required.** `==` is the right comparison here: pixel centres and positions on halves and wholes are exact in a
`float`. A point at an arbitrary position would need a tolerance, so a test does not place its points there.

**Write** `PointCovers` and `PointCoord`.

@details Need a reminder? std::fabs
`std::fabs(x)`, from `<cmath>`, is the absolute value of a floating-point number: `std::fabs(-1.5f)` is 1.5.
@end

@mine

@seen Twelve: the point tests, two of them on the GPU.

## Step 13 · The diamond-exit rule {think sim=13} `std::vector<Pixel> BresenhamLine(Pixel from, Pixel to);`

`BresenhamLine` lists, in order, the pixels Step 4's rule produces for a line between the centres of two pixels: the
reference a GPU is compared with (Step 14).

```
std::vector<Pixel> line = BresenhamLine(Pixel{0, 1}, Pixel{15, 9});
    // 15 pixels, one in each of columns 0 to 14: (0, 1), (1, 2), (2, 2), ... (14, 8); (15, 9) left out
std::vector<Pixel> back = BresenhamLine(Pixel{15, 9}, Pixel{0, 1});
    // 15 pixels, from (15, 9) to (1, 2); (0, 1) left out
std::vector<Pixel> steep = BresenhamLine(Pixel{2, 0}, Pixel{4, 6});
    // y-major: 6 pixels, one in each of rows 0 to 5: (2, 0), (2, 1), (3, 2), (3, 3), (3, 4), (4, 5)
std::vector<Pixel> none = BresenhamLine(Pixel{3, 3}, Pixel{3, 3});
    // empty
```

**One pixel, by numbers.** For a line between pixel centres, the pixel the rule produces in a column is the one nearest
the line there. At column x the line's y, counted in pixels from `from`'s, is from.y + (x - from.x) times dy over dx,
where dx and dy are `to` minus `from`. For the first line, column 2: 1 + 2 times 8/15 = 2.07, so (2, 2). As one
fraction, (from.y times dx + (x - from.x) times dy) / dx = 31 / 15: 2, remainder 1. Twice the remainder is less than 15,
so 2. Twice the remainder equal to the bottom is a tie.

**The contract.** One pixel at each step along the major axis, from `from` towards `to`, and never `to` itself; at each
step the other coordinate rounded to the nearest whole number, a tie as Step 4 says.

Further cases:

@figure ties

| The call | The pixels | Why |
|---|---|---|
| `(1, 1)` to `(5, 3)` | (1, 1), (2, 2), (3, 2), (4, 3) | ties at columns 2 and 4 |
| `(5, 3)` to `(1, 1)` | (5, 3), (4, 3), (3, 2), (2, 2) | the same ties, drawn the other way |
| `(1, 3)` to `(5, 1)` | (1, 3), (2, 2), (3, 2), (4, 1) | ties at columns 2 and 4 |
| `(1, 1)` to `(3, 5)` | (1, 1), (1, 2), (2, 3), (2, 4) | ties at rows 2 and 4 |
| `(0, 0)` to `(22, 13)`, pixel 11 | (11, 7) | 11 times 13/22 is 6.5 exactly: a tie |
| `(0, 0)` to `(7, 3)`, then `(7, 3)` to `(15, 5)` | 7 and 8 pixels, none shared; the second starts at (7, 3) | joined end to end |

@byhand
Q: A version whose loop also draws `to`, with dx at the bottom of the fraction as above. How many pixels in `line`? In the joined lines of the last row? And `none`?
A: 16, the last (15, 9). The joined lines have 8 and 9, (7, 3) in both. `none` has 0 steps, so the loop runs once and divides by a dx of 0: undefined in C++. On the course's machine (MSVC 19.51, x64) the program dies of an integer division by zero, exception code `0xC0000094`. At this step, `TestEngine.bat 23` reports the grid test, whose first line runs from (0, 0) to itself, as `CRASHED` with `Divide by zero error`, the test framework's name for that exception, and 12 of 23 pass (`renders/lastdrawn.out`).
Q: A version that rounds down rather than to the nearest. Pixel 1 of `line`?
A: (1, 1), where it should be (1, 2): at column 1 the line is at 1 + 8/15 = 1.53.
Q: A version that works the line's y out in `float`, slope first: `11 * (13.0f / 22)`. Pixel 11 of the `(22, 13)` row?
A: (11, 6). That `float` is 6.49999952, so it rounds down where the tie rule gives 7. In whole numbers the tie is a remainder of exactly half the bottom, seen exactly.
Q: A version that takes every tie as the larger y. The `(1, 3)` to `(5, 1)` row?
A: (1, 3), (2, 3), (3, 2), (4, 2).
Q: In C++, what are `-7 / 2` and `-7 % 2`? What quotient and remainder do you want instead, so the remainder runs from 0 up whatever the sign?
A: -3 and -1: C++ division rounds toward 0. You want -4 and 1, the floor: one down for the quotient, and the bottom added to the remainder.
Q: `(0, -4)` to `(4, -3)`, a line at negative coordinates, so the top of the fraction is negative. With the floor, and with a version that has none?
A: With it, (0, -4), (1, -4), (2, -3), (3, -3): the line from (0, 0) to (4, 1), [[moved]] up 4. Without it, pixel 1 is (1, -3). At column 1 the top is -15 over 4, and C++ gives -3 remainder -3. Twice -3 is not above 4, so -3, where the nearest to -3.75 is -4. No test draws at negative coordinates: without the floor every test passes (measured), so it is checked only by reading it.

**Also required.**

- The arithmetic in `int64_t`: `from.y * dx` of two 32-bit coordinates can need more than 32 bits.
- Each coordinate cast to `int32_t` inside the braces of a `Pixel`: from an `int64_t`, the conversion is narrowing.

No test uses coordinates that large: in 32 bits every test passes (measured), so that is checked only by reading it.
Narrowing in braces is ill-formed C++, and MSVC 19.51 refuses it: `error C2397: conversion from 'int64_t' to 'int32_t'
requires a narrowing conversion`. A diagonal (|dy| equal to |dx|) has no tie, so either axis gives the same pixels:
taken as y-major, every test passes (measured), and no mistake is made.

@details Need a reminder? int64_t and std::llabs
`int64_t`, from `<cstdint>`, is a 64-bit signed integer. `int64_t(a) * b` converts first, so the multiplication is
done in 64 bits. `std::llabs(n)` is the absolute value of a `long long`, which `int64_t` is here.
@end

@details Deeper: checked against exact fractions
The course also checked this answer's `BresenhamLine` against the rule worked in exact fractions, for all 2,401 lines of
a 7 by 7 grid, with e = 1/10,000 and 1/10,000,000: no line differs (`renders/exact_grid.out`). The tests check every
line of an 8 by 8 grid, 4,096 of them, against a version of the diamonds in `double`.
@end

@nudge
Which of |dx| and |dy| decides the axis, and how many pixels does the line have?

@nudge
How do you make the bottom of the fraction positive, whichever way the line goes?

@nudge
C++'s `/` and `%` round toward 0. What do you do to the quotient and the remainder when the remainder is negative?

@nudge
At a tie, which line shapes need one more than the nearest-below?

@mine

@seen Sixteen: the four line tests, the 4,096-line comparison among them.

## Step 14 · How far a GPU may stray {think sim=14} `std::vector<std::string> CheckBresenhamLine(Pixel from, Pixel to, std::span<const Pixel> drawn);`

`CheckBresenhamLine` judges the pixels a GPU drew for a line by Step 4's limits, against `BresenhamLine`. Each message
names the pixel, the column or the count: a failure report from a nightly run is read by someone who never saw the
picture.

```
std::vector<Pixel> rule = BresenhamLine(Pixel{0, 1}, Pixel{15, 9});    // 15 pixels; rule[5] is (5, 4)
auto fine = CheckBresenhamLine(Pixel{0, 1}, Pixel{15, 9}, rule);       // empty: the rule's own line
std::vector<Pixel> far = rule;
far[5].y += 2;                                                         // (5, 4) moved to (5, 6)
auto one = CheckBresenhamLine(Pixel{0, 1}, Pixel{15, 9}, far);
    // "pixel (5, 6) is more than one unit from every pixel of the diamond-exit rule's line"
```

**The contract.** A message when the count differs from the rule's by more than one, either way. One for each pair of
drawn pixels in one column (one row, for a y-major line). One for each drawn pixel with no pixel of the rule's line
within one unit, in x and in y. Empty when the specification allows the line.

Further cases, `drawn` made from `rule` unless the row says otherwise:

| `drawn` | The messages |
|---|---|
| `rule` without its last pixel, 14 | none: within one |
| `rule` and (15, 9) after it, 16 | none |
| `rule` without its last two, 13 | `13 pixels, where the diamond-exit rule makes 15: more than one apart` |
| pixel 5 [[moved]] down a row, then (5, 4) added again | `two pixels in column 5` |
| `(2, 0)` to `(4, 6)`'s line, with (3, 1) added beside its pixel 1 | `two pixels in row 1` |
| the GPU's line from (5, 11) to (4, 1) (Step 4): the rule's, with (5, 6) where the rule has (4, 6) | none |

Step 4's first limit does not name the "corresponding" pixel. The check takes the most lenient
reading, any pixel of the rule's line, so no correct GPU is refused (the last row). The fourth limit, joined lines,
holds no GPU here: `CheckBresenhamLine` judges one line, and Step 13's test checks only that the rule's own lines keep
it.

@byhand
Q: A version that subtracts the two sizes as they are, unsigned. The first row of the table?
A: `14 pixels, where the diamond-exit rule makes 15: more than one apart`: 14 minus 15 wraps round to 18,446,744,073,709,551,615, far above 1.
Q: A version that judges every line by its columns. The `(2, 0)` to `(4, 6)` line as `BresenhamLine` draws it, with nothing added?
A: Four messages for the rule's own line: `two pixels in column 2` once, `two pixels in column 3` three times.
Q: A version that allows two units in y. The trace's `one`?
A: Empty: (5, 6) is two rows from (6, 4) and one column away, so it passes.
Q: The lenient reading has a price. The rule's line with its pixel 7 removed, from the middle?
A: Empty: 14 pixels is within one, and every pixel left is near the rule's. A check that must catch that needs a particular GPU's stricter limits.

@details Need a reminder? std::span, std::any_of, and a lambda
`std::span<const Pixel>` is a [[view]] of pixels kept elsewhere: a `std::vector<Pixel>` passed to it is not copied, and
`drawn.size()` and `drawn[i]` work as on the vector. `std::any_of(v.begin(), v.end(), test)` is true when `test(element)`
is true for at least one element. A lambda writes `test` in place: `[&](int n) { return n > limit; }` reads `limit` from
the code around it. `std::to_string(5)` is `"5"`.
@end

@nudge
Which pixel of the rule's line does a drawn pixel have to be near?

@nudge
`drawn.size()` is unsigned. What happens when you subtract a bigger size from it?

@nudge
A small function giving a pixel's x for an x-major line and its y otherwise: where does it make the column test one
comparison?

@mine

@seen Nineteen: the two checker tests, and sixty lines drawn by the GPU, every one within the limits.

## Step 15 · Width and stipple {quick sim=15} `uint32_t BresenhamWidth(float lineWidth, float rangeMin, float rangeMax) noexcept;   bool StippleKeeps(uint16_t pattern, uint32_t factor, uint32_t counter) noexcept;`

Two functions: the width a Bresenham line is drawn at (Step 5), for a `lineWidthRange` from `rangeMin` to `rangeMax`,
and whether a stipple keeps a fragment.

**Stipple** draws a line dashed. Each fragment (Step 4) of a Bresenham line has a *stipple counter*: 0 for the first and
one more for each after it along the line (a rectangular line counts unit lengths instead). The stipple is a 16-bit
*pattern* and a *factor*. Each bit is used factor times, so fragment s reads bit (s / factor) mod 16 of the pattern,
bit 0 being the lowest, and is kept when that bit is 1. Pattern 0x0F0F, factor 1: fragments 0 to 3 read bits 0 to 3,
which are 1, and are kept; 4 to 7 read bits 4 to 7, which are 0. On the course's GPU:

@figure stipple

@terminal renders/make.out 163-165

Stipple comes with `VK_EXT_line_rasterization`, with a feature of its own for each mode (`stippledBresenhamLines` for
Bresenham lines). The factor must be 1 to 256 (`VUID-VkGraphicsPipelineCreateInfo-stippledLineEnable-02767`).

```
uint32_t w = BresenhamWidth(3.4f, 1.0f, 255.0f);    // 3
uint32_t half = BresenhamWidth(3.5f, 1.0f, 255.0f); // 4: a half rounds away from 0
bool kept = StippleKeeps(0x0F0F, 1u, 2u);           // true: bit 2 of 0x0F0F is 1
bool gap = StippleKeeps(0x0F0F, 1u, 5u);            // false: bit 5 is 0
```

**The contract.** `BresenhamWidth` rounds the width and both ends of the range, clamps the one between the others, and
answers at least 1. `StippleKeeps` is true when bit (counter / factor) mod 16 of the pattern is 1, and false for every
fragment when the factor is outside Vulkan's 1 to 256.

Further cases:

| The call | The answer | Why |
|---|---|---|
| `BresenhamWidth(10.0f, 1.0f, 8.0f)` | 8 | clamped to the range |
| `BresenhamWidth(2.6f, 1.0f, 2.4f)` | 2 | 3, clamped to 2.4 rounded |
| `BresenhamWidth(3.0f, 1.0f, 2.6f)` | 3 | the range's end rounds too: 2.6 is 3 |
| `BresenhamWidth(1.0f, 1.6f, 8.0f)` | 2 | and its start: 1.6 is 2 |
| `BresenhamWidth(0.2f, 1.0f, 8.0f)` | 1 | 0, clamped up to the range's start |
| `BresenhamWidth(0.2f, 0.0f, 8.0f)` | 1 | 0 after the clamp, but never 0 pixels wide |
| `StippleKeeps(0x0F0F, 1u, 8u)` | true | bit 8: the pattern's upper byte |
| `StippleKeeps(0x0003, 2u, 3u)` | true | 3 / 2 is 1: bit 1 |
| `StippleKeeps(0x0003, 2u, 4u)` | false | bit 2 |
| `StippleKeeps(0x0001, 1u, 16u)` | true | 16 mod 16 is 0: the pattern repeats |
| `StippleKeeps(0x8000, 3u, 45u)` | true | 45 / 3 is 15, the last bit |
| `StippleKeeps(0xFFFF, 0u, 0u)`, and factor 257 | false | a factor Vulkan forbids keeps nothing; 0 would divide by 0 |

@byhand
Q: A version that counts the pattern's bits from the highest, so bit 0 is the top one. `StippleKeeps(0x0003, 2u, 3u)`?
A: False: it reads bit 14 of 0x0003, which is 0, where it should read bit 1.

**Also required.** A half rounds away from 0, as `std::round` does: the test expects 4 for 3.5. The specification
(1.4.357) says only "rounding the line width to the nearest integer", so the GPU test draws a width of 3.

**Write** `BresenhamWidth` and `StippleKeeps`.

@details Need a reminder? std::round, std::clamp, and a shift
`std::round(2.5f)` is 3 and `std::round(-2.5f)` is -3: a half goes away from 0. `std::clamp(v, lo, hi)` is `v` kept
between `lo` and `hi`. `pattern >> n` [[moves]] the bits of `pattern` down by `n`, so bit n becomes bit 0, and `& 1u`
keeps bit 0 alone.
@end

@mine

@seen All 23: the width and stipple tests, two of them on the GPU.

# Run the tests

## Step 16 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 23
REM this lesson and every one before it
TestEngine.bat 23 upto
```

@tests
The device builder records Vulkan 1.0's three features for lines and points | the three setters
A device with fillModeNonSolid draws a triangle's edges, with no validation error | `Create`'s own structure in the chain
Polygon mode POINT draws a triangle's corners only | the same
A VkPhysicalDeviceFeatures2 of yours is merged with the engine's, not chained twice | yours merged, and reported
A feature structure of yours with more structures on its pNext is refused, not half used | the check before the `switch`
A Vulkan 1.0 feature the GPU lacks is refused by name, also through your own structure | the merge, field 54
MissingDeviceFeatures names each feature a description needs and the device lacks | one message per feature
Build refuses a pipeline the device cannot draw, before Vulkan sees it | the check after `Validate`
A sample inside a point's square is covered, one outside is not, and one on its edge is the GPU's choice | three answers
gl_PointCoord runs from 0 to 1 across a point, left to right and top to bottom | the two formulas
Points of size 1, 3, 4 and 5 cover the pixels PointCovers says | the GPU agrees with `PointCovers`
Each pixel of a point gets the gl_PointCoord PointCoord says | the GPU agrees with `PointCoord`
A Bresenham line has one pixel a column and leaves its last pixel out | the end pixel left out
A line passing exactly between two pixels goes the way the specification's tie rule says | the slope's sign
BresenhamLine makes the diamond-exit rule's pixels for every line in an 8 by 8 grid | rounding in whole numbers
Two lines joined end to end share no pixel | the end pixel left out
CheckBresenhamLine accepts the rule's own line, and one that differs from it at a tie | the nearest rule pixel
CheckBresenhamLine names each limit a line breaks | one message per limit
The GPU's Bresenham lines are ones the specification allows | sixty lines on the GPU
A Bresenham line's width is rounded, clamped to the device's range, and at least 1 | round, clamp, at least 1
A stipple keeps a fragment where its pattern's bit is 1 | bit (s / factor) mod 16
A stippled Bresenham line keeps the pixels StippleKeeps says | the GPU agrees with `StippleKeeps`
A Bresenham line of width 3 is three pixels tall in every column | the GPU agrees with `BresenhamWidth`

**Done when** all 23 pass, and `TestEngine.bat 23 upto` passes too. Eleven need a GPU; on a machine without one they
are skipped, and say so. Three of them need `VK_EXT_line_rasterization` too, the test of a missing feature needs a GPU
that lacks `inheritedQueries`, and the width-3 test a `lineWidthRange` that reaches 3: on a GPU without what a test
needs, it is skipped, and the reason is printed beside it.

@details Deeper: how the tests themselves were tested
Two paths of Step 10 no test can fail on the course's GPU, and so they were not checked here. It has all three
features, so the refusal of a feature asked for by a setter is never reached. And it draws large points without
`largePoints` (Step 7), so the point tests would pass with the feature missing (inferred from Step 7's run; no
mutation leaves it out). On a GPU that lacks a feature, or keeps to the size-1 promise, they would show.

Of 51 small changes to the reference code for this lesson, each aimed at one rule of Steps 9 to 15, 42 are caught by
these tests (`renders/mutations.py`, `renders/mutations.out`). Eight of the 9 that pass are the rules the steps call
"checked only by reading it"; the ninth, a diagonal taken as y-major, is no mistake at all (Step 13).
@end

@box At work
This lesson's last three steps are a common shape for rasterisation tests in a driver's test suite. They are the
specification's rule written out as a reference, a checker for the tolerance the specification allows, and a draw
whose every pixel is compared. The tolerance is the part that is easy to get wrong in both directions. Demand
equality and the suite fails correct hardware (Step 4); allow anything and it passes broken hardware. Read the
specification's "must not deviate by more than" and write each limit as its own check, with a message that names
the pixel.
@end

# Going deeper

@details Why Bresenham, and why diamonds
Jack Bresenham's 1965 algorithm draws a line with a few integer additions and one comparison a pixel, which mattered
on plotters and early displays. The diamond rule is a way of stating, without an algorithm, which pixels it produces,
so that any hardware can be held to it. The diamond is chosen because a line whose slope is between -1 and 1 passes
through at most one diamond in a column (through none at a tie, which the shift of Step 4 settles). But it can pass
through two squares. A rectangle, Step 3, is not diamonds, which is why it can light two pixels in a column.
@end

# Where this shows up next

- Lesson 24 follows every primitive through clipping, depth clamp and the viewport.
- Lesson 25 is the rule for a pixel centre exactly on a triangle's edge, sample locations, and depth bias.
