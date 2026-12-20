lesson: 25
title: Rasterisation rules, sample locations and depth bias
emoji: 🔺
kind: Engine
time: about two and a half hours, in two sittings: the warm-up and Steps 1 to 9 (the rules, each measured on a GPU), then Steps 10 to 19 (the code). Step 9 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 24, about fifteen minutes. A colleague's tile binner loses the ground when the camera looks down:
before you change anything, find which of the three triangles has a vertex behind the eye, and what the binner does
with it.

@fixit 24a

# Before you start

@outcome
Which samples a triangle covers, exactly, down to a sample on an edge. Where the samples of a pixel are when there are
several. What Vulkan adds to a depth so that one of two surfaces in one plane wins. Ten functions write
the specification's rules out, and one more Vulkan 1.0 feature reaches the device. Seven of the 19 tests need a GPU,
and six of those check the rules against what it draws.

**Time:** about two and a half hours, in two sittings: the warm-up and Steps 1 to 9 (the rules, each measured on a
GPU), then Steps 10 to 19 (the code). Step 9 is a good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Which samples a triangle covers {background}

**What it is for.** Two triangles that share an edge must leave no crack between them and draw no pixel twice.

**Where it sits.** The rasteriser is the fixed stage between the vertex and fragment shaders that finds the pixels a
triangle covers ([Lesson 03, Step 4](lesson:3#step-4)). It works in *framebuffer coordinates*, which Lesson 24, Step
12 brings a vertex to. They are pixels, x to the right and y down the screen. Pixel (x, y) covers x to x + 1 across
and y to y + 1 down. In each pixel it tests one point, the pixel's *sample*. With one sample a pixel, the sample is
the pixel's centre, (x + 0.5, y + 0.5), and the pixel is drawn when its centre is inside the triangle.

**One triangle, by numbers.** The triangle (2.5, 2.5), (10.5, 2.5), (2.5, 10.5) has rows of centres on all three of
its edges. Drawn into a 16 by 16 image on the course's GPU (`#`: lit):

@terminal renders/make.out 4-20

@figure coverage

The GPU lit the centres on the top edge (row 2) and the left edge (column 2), and none on the long edge. Steps 2 to 4
are why. (The course's GPU is lavapipe, Mesa's Vulkan 1.4.318 driver, `llvmpipe (LLVM 21.1.7, 256 bits)`, which draws
on the CPU; every run on this page is on it, on Windows 11, with validation layer 1.4.357.)

## Step 2 · The subpixel grid {background}

**What it is for.** "Is this centre exactly on that edge?" needs a yes or no. Positions with rounding in them cannot
give one.

**Where it sits.** Before it tests any sample, a GPU rounds every vertex position onto a fine grid, a fixed number of
steps a pixel. The number of steps is its
{{subpixel precision|subpixel-precision|subpixel precision|The number of bits of a framebuffer position a GPU keeps below the pixel (VkPhysicalDeviceLimits::subPixelPrecisionBits): with 8, positions are rounded to steps of 1/256 of a pixel before rasterisation.}},
given as a number of bits, `VkPhysicalDeviceLimits::subPixelPrecisionBits`. With 8 bits a pixel has 2^8 = 256 steps,
and x = 640 steps is 640 / 256 = 2.5 pixels. Vulkan asks every GPU for at least 4 bits, sixteenths of a pixel. The
course's GPU has 8:

@terminal renders/make.out 1-3

@figure snap

**One position, by numbers.** A left edge put a hair to the right of column 2's centres, at x = 2.501, is 2.501 x 256
= 640.256 steps. The nearest step is 640, which is 2.5 exactly: the edge lands on the centres again. At 2.503, 640.768
steps, the nearest is 641, one step to the right of them. On the course's GPU:

@terminal renders/make.out 123-128

So this GPU rounds to the nearest step; the specification gives only the number of bits. The one half-way value
measured, 640.5 steps, went to 640, the lower and also the even step. FRG sends a half-way value to the even step
(Step 13): a choice that agrees with this run, not a measured rule. From here on, x and y are whole numbers of steps.

@details Deeper: who asks for 8 bits
Vulkan's minimum is 4. Its Roadmap 2026 profile asks for 8 (`VP_KHR_roadmap_2026`, in `VP_KHR_roadmap.json` of the
1.4.357 registry the course installs; its 2022 and 2024 profiles set no number). A profile is a list of features and
limits a GPU of a given generation promises, beyond the minimum.
@end

## Step 3 · The edge function {background}

**What it is for.** It tells which side of an edge a sample is on, and gives exactly 0 on the edge.

**Where it sits.** For an edge from a to b and a sample p, all three on the grid:

E(a, b, p) = (b.x - a.x)(p.y - a.y) - (b.y - a.y)(p.x - a.x)

It is twice the signed area of the triangle a, b, p. With y running down the screen, E is positive when a, b, p run
clockwise on the screen, and negative when they run the other way. E is 0 when p is on the line through a and b.

@figure edge

**One edge, by numbers.** a = (0, 0) and b = (256, 0): one pixel long, running right, in steps of 1/256.

| p | (b.x - a.x)(p.y - a.y) | (b.y - a.y)(p.x - a.x) | E | Where p is |
|---|---|---|---|---|
| (128, 256) | 256 x 256 | 0 x 128 | 65536 | below the edge: a, b, p clockwise |
| (128, -256) | 256 x -256 | 0 x 128 | -65536 | above it |
| (128, 0) | 256 x 0 | 0 x 128 | 0 | on it |

Turn the edge round, from b to a, and every sign turns with it: p = (128, 256) gives -65536.

**From one edge to a triangle.** A triangle a, b, c is clockwise when E(a, b, c) is above 0. A sample is then:

- *inside* when the edge functions of all three edges (a to b, b to c, c to a) are above 0;
- *on an edge* when none is below 0 and one or two are 0;
- *outside* when any is below 0.

A counter-clockwise triangle is turned round first, by swapping b and c, so one test serves both windings. A triangle
whose E(a, b, c) is 0 has no area, and covers nothing:

@terminal renders/make.out 106-122

Step 1's triangle, as FRG's `ClassifySample` (Step 14) sees each centre (`+` inside, `e` on an edge):

@terminal renders/make.out 21-37

21 centres inside, 24 on an edge. The GPU lit the 21, and 15 of the 24.

@details Deeper: why 64-bit integers are exact here
The course's GPU accepts viewports from -32768 to 32768 pixels (Lesson 24's measurements, its `viewportBoundsRange`):
65536 pixels, which is 2^24 steps of 1/256. So each difference in E is at most 2^24, each product at most 2^48, and
their difference below 2^49: all exact in `int64_t`. A `float` keeps 24 bits, and would round them.
@end

## Step 4 · A sample on an edge {background}

**What it is for.** Step 1's two needs, no crack and nothing twice, for a sample exactly on a shared edge.

**Where it sits.** The specification's whole rule for it is one sentence: "if two polygons lie on either side of a
common edge (with identical endpoints) on which a sample point lies, then exactly one of the polygons must result in a
covered sample for that fragment during rasterization" (Vulkan 1.4.357).

**One edge, by numbers.** Step 1's triangle and the other half of its square, sharing the long edge, on the course's
GPU:

@terminal renders/make.out 55-71

@terminal renders/make.out 72-88

Each centre on the long edge went to the second triangle, and the square is covered once everywhere.

The specification does not say which of the two triangles gets the sample. One rule that meets it is the
{{top-left rule|top-left-rule|top-left rule|A sample exactly on a triangle's edge is covered only if the edge is a top edge (level, with the triangle below it) or a left edge (with the triangle to its right). Two triangles sharing an edge see it from opposite sides, so exactly one covers the sample.}}:
a sample on an edge is covered only if every edge it is on is a top edge or a left edge of the triangle. For a
triangle whose vertices run clockwise on the screen:

- a **top edge** is level and runs to the right, with the triangle below it;
- a **left edge** runs up the screen, with the triangle to its right.

Two clockwise triangles sharing an edge run along it in opposite directions, so it is top or left for one of them.

@figure topleft

Direct3D's documentation describes the same rule
([Rasterization Rules](https://learn.microsoft.com/en-us/windows/desktop/direct3d11/d3d10-graphics-programming-guide-rasterizer-stage-rules)),
and the course's GPU follows it. Eight triangles round a point that is itself a pixel centre, their corners on centres too,
each centre counted:

@terminal renders/make.out 89-105

Every centre inside the fan is covered once. Over 1000 random triangles with vertices on the half-pixel grid, where
1844 centres fell exactly on an edge, the GPU lit every centre the top-left rule covers and no other:

@terminal renders/make.out 129-132

Inside lit and outside not is the specification's rule, for every GPU. The top-left rule on an edge is this GPU's
choice; another may settle edges another way, as long as a shared edge's centres are covered once. So the tests check
the first on every GPU, and the second only as "exactly once".

@details Deeper: the dots round the fan's border
53 centres round the fan stay at 0. 37 are outside it. The other 16 lie exactly on its outer edges:

- column 15 from row 1 to row 8 (x = 15.5), on its right edge;
- row 15 from column 8 to column 14 (y = 15.5), on its bottom edge;
- its top corner, (8.5, 0.5).

Right and bottom edges are not kept. The top corner is on two edges of each of the two triangles
that meet there, and in each, one of the two runs down. The centres on its left edge (x = 0.5, rows 8 to 14) and at
its corner (1.5, 1.5) are lit. The vertex order does not change a picture either: Step 1's triangle, its vertices in
the other order, is `renders/make.out` lines 38 to 54, the same as Step 1's.
@end

## Step 5 · Sample locations {background}

**What it is for.** With one sample, a slanting edge is a staircase. With several samples a pixel, a pixel can be a
quarter covered, or half, and the edge gets shades in between.

**Where it sits.** Testing several samples in each pixel is *multisampling*; [Lesson 45](lesson:45) builds it into
FRG. Here only where the samples are matters. When `VkPhysicalDeviceLimits::standardSampleLocations` is true (true on
the course's GPU, Step 2's measurement), they are at fixed places in the pixel, given in a table of the
specification. (0, 0) is the pixel's top-left corner and (1, 1) its bottom-right:

@figure samples

**One pixel, by numbers.** A program, as the tests do, draws into an image of 4 samples a pixel, and then *resolves* it: average each
pixel's 4 samples into one value of an ordinary image. A pixel then shows 0, 64, 128, 191 or 255 for 0 to 4 samples
covered. A rectangle whose right edge steps across pixel (5, 5), at x = 5 + t, in sixteenths of a pixel:

@terminal renders/make.out 133-151

The count steps up just after t = 0.125, 0.375, 0.625 and 0.875: the x of the four samples. At exactly t = 0.125 the
edge runs through sample 2, and that sample is not covered: it is on a right edge. The count is what the top-left rule
gives at the table's [[locations]], at every step.

An upright edge finds the samples' x, a level one their y. Which x goes with which y needs a slanting edge, x + 2y =
15 + 3t:

@terminal renders/make.out 188-205

The samples' x + 2y are 0.625, 1.375, 1.625 and 2.375, for samples 0, 2, 1 and 3, and the count steps up just after 3t
passes each.

@details Deeper: the level and the x + y sweeps
They agree with the table too.
@terminal renders/make.out 152-169
@terminal renders/make.out 170-187
@end

## Step 6 · Two surfaces in one plane {background}

**What it is for.** A decal, a poster on a wall or a road marking on a road, is drawn in the same plane as the
[[surface]] under it, and must show.

**Where it sits.** The depth test, which Lesson 21, Step 19 turns on with `SetDepthTest`, keeps for each pixel the
depth of what was drawn there last. A *fragment* is Lesson 23's word (its Step 4): one pixel a primitive covers, with
the values the fragment shader is run for there. With several samples a pixel, it also carries a bit for each sample it
covers (the specification, Vulkan 1.4.357: "Each fragment includes a coverage mask with a single bit for each sample in
the fragment"). A fragment is drawn only if its depth passes the comparison with the depth kept. With
`VK_COMPARE_OP_LESS`, it passes only when it is less, that is nearer. So the decal wins a pixel only where its depth is
less than the wall's.

**One decal, by numbers.** A wall over the whole image, then a decal over part of it, in the same plane, on the
course's GPU (`d`: the decal won, `w`: the wall stayed):

@terminal renders/make.out 224-241

The decal won 26 of the 45 centres it covers, in no simple pattern. This is
{{z-fighting|z-fighting|z-fighting|Two surfaces at the same depth, each winning the depth test at some pixels and losing at others, because their depths differ only by rounding: a speckle that changes as the camera moves.}}.
The two are one plane, but not the same triangles. The decal's corners are other points of the plane, each depth
rounded to a float. Each triangle's depth at a pixel is worked out from its own corners. The decal's depth minus the
wall's, at each centre, in steps of 2^-24:

@terminal renders/make.out 263-266

@figure decal

The fix is to move the decal towards the viewer by a little more than the rounding:
{{depth bias|depth-bias|depth bias|A value Vulkan adds to the depth of every fragment of a triangle, set in the pipeline: depthBiasConstantFactor times the depth format's smallest step, plus depthBiasSlopeFactor times the triangle's depth slope, optionally clamped.}},
a value Vulkan adds to the depth of every fragment of a triangle. The same decal, with Lesson 21's
`SetDepthBias(-1.0f, 0.0f)`:

@terminal renders/make.out 242-262

All 45.

@details Deeper: why not LESS_OR_EQUAL, and the other everyday use
None of the differences came out above the wall here, so `VK_COMPARE_OP_LESS_OR_EQUAL` would have drawn this decal
whole on this GPU (reasoned from these numbers, not drawn). Vulkan promises nothing about which way the roundings go,
so that would be luck, not a fix.

A shadow map stores the depth of what a light sees; a [[surface]] then compares its own depth with the one it stored
itself, and fights with itself the same way. This course traces its shadows instead ([Lesson 129](lesson:129)).
@end

## Step 7 · What depth bias adds {background}

Vulkan adds o to the depth of every fragment of a triangle:

o = dbclamp(m x depthBiasSlopeFactor + r x depthBiasConstantFactor)

m is the triangle's depth slope (Step 8), and dbclamp the clamp (Step 18). This step is r.

**What r is for.** r is the smallest difference in depth the depth image keeps apart, so a constant factor of 1 asks
for one r. On the course's GPU, with `D32_SFLOAT`, that is one step of the image (below; the whole-number formats are
in the Deeper box).

**Where it sits.** r depends on the depth format (Lesson 21's `SetDepthFormat`):

| Format | Depth stored as | r |
|---|---|---|
| `VK_FORMAT_D16_UNORM` (and `_S8_UINT`) | a 16-bit whole number, 0 to 65535 for depths 0 to 1 | 2^-16, at every depth |
| `VK_FORMAT_X8_D24_UNORM_PACK32`, `VK_FORMAT_D24_UNORM_S8_UINT` | a 24-bit whole number | 2^-24, at every depth |
| `VK_FORMAT_D32_SFLOAT` (and `_S8_UINT`) | a `float` | 2^(e - 23), where e is the exponent of the triangle's largest depth |

The `S8_UINT` part is a stencil value beside the depth, and does not count.

@details Deeper: what the specification allows for r
For the whole-number formats a GPU may use an r of up to twice 2^-n (n the bits); it must use exactly 2^-n only when
`VK_EXT_depth_bias_control`'s `depthBiasExact` asks for it. FRG returns 2^-n. For a float the specification's words
are 2^(e - n) with n "the number of bits in the floating-point mantissa"; FRG takes n as 23, the bits a float stores.
A GPU that counted the hidden bit too, 24, would apply half that r; the course's GPU applies 2^(e - 23) (below).
@end

@details Need a reminder? A float's exponent
A `float` is stored as 1.f x 2^e: a sign, an exponent e, and 23 bits f after the point. 0.5 is 1.0 x 2^-1, so its e is
-1; 0.9 is 1.8 x 2^-1, e = -1 too; 0.25 is 1.0 x 2^-2. Neighbouring floats with exponent e are 2^(e - 23) apart, so the
steps halve with each halving of the number.
@end

**One depth, by numbers.** A flat triangle at depth 0.5, constant factor 1: e is -1, so r = 2^(-1 - 23) = 2^-24, about
5.96 x 10^-8. On the course's GPU, at depths from 0.9 down to 0:

@terminal renders/make.out 206-213

@figure rfloat

Each halving of the depth halves r, as FRG's `MinimumResolvableDifference` (Step 18) says in the last column. At
depth 0 the GPU added nothing: a float 0 has no exponent to take.

r comes from the triangle's largest depth, not the pixel's. A triangle from depth 0.25 at the left of the image to 0.75
at the right gets 2^-24 everywhere, from 0.75, even at pixel (0, 8), whose depth 0.265625 has its own step of 2^-25:

@terminal renders/make.out 219-223

Other constant factors at depth 0.5:

@terminal renders/make.out 214-218

A factor of 0.5 changed nothing. Half of 2^-24 added to 0.5 is exactly half-way between two floats, and rounds back to
0.5: a bias smaller than one step of the image may be lost in it.

The lesson's GPU tests read the bias back from a `D32_SFLOAT` depth image, where the course's GPU matches the formula
exactly; the whole-number formats are less tidy on it (Deeper, below).

@details Deeper: the whole-number formats on the course's GPU
The same flat triangle, at a depth that is a whole number of the format's steps:
@terminal renders/make.out 267-272
Large factors shift the depth one step each. Small ones land on whole steps, up to about one more than the factor:

- 0.25 and 0.5 add 1;
- factors 1, 1.5 and 2 all add 2;
- 3 and 4 both add 4;
- a factor of -1 takes it 2 down on D16 but 1 down on D24.

What this GPU does fits no single r, and why was not found out here. On such an image, a factor of a few is the
safe way to be sure of a step.
@end

## Step 8 · The slope {background}

**What m is for.** On a [[surface]] seen at a slant, depth changes fast across a pixel. So a small difference in where
two triangles' depths are worked out is a large difference in depth. A constant may then not be enough (reasoning: on
this GPU a constant of -1 was enough for Step 6's decal).

**Where it sits.** m is how fast the triangle's depth changes per pixel at its steepest. With dz/dx the change of
depth for one pixel to the right and dz/dy for one pixel down:

m = sqrt((dz/dx)^2 + (dz/dy)^2), or, as Vulkan allows, max(|dz/dx|, |dz/dy|)

@figure slope

**One slope, by numbers.** A pair of triangles whose depth is 0.125 + x / 32 + y / 64 across the image: dz/dx = 1/32 =
0.03125 and dz/dy = 1/64. The length is 0.0349, the larger part 0.03125. On the course's GPU, against FRG's
`DepthBias` (Step 18) with the larger part:

@terminal renders/make.out 273-280

The GPU added 0.03125 for a slope factor of 1: the larger part, not the length. `DepthBias` agrees on every line.
Because the specification allows either form, FRG's `MaxDepthSlope` (Step 17) gives both. (The lines with a clamp
are Step 18's.)

@details Deeper: a decal off the coarsest grid, on another GPU
The GPU test of the decal (Step 18) puts its corners on the grid of sixteenths of a pixel, the coarsest grid Vulkan
allows (Step 2). It puts them there so that no GPU's snapping [[moves]] them and the decal's plane is the wall's on
every GPU. Its first decal had corners off that grid, at (3.3, 2.7), (13.1, 4.9) and (6.2, 12.6). On the learner's
AMD Radeon RX 9070 XT (9 November) that decal came out 0.030011 in front of the wall, where `DepthBias` gives
0.030000; the test allows a difference of 10^-5. That GPU is not here: the number is the one that run reported, and
it was not repeated.

`renders/snapdecal.py` works out what snapping would do, under stated assumptions:

- the corners snapped to steps of 1/256, their depths left as given;
- the depth taken at pixel (5, 3)'s centre from the plane through the snapped corners;
- a bias of -1 and -1 with the larger part of the slope;
- r = 2^-24.

@terminal renders/snapdecal.out 1-3
With the slope taken from the snapped corners too, 0.0300109, near the 0.030011 reported: a GPU that works out depth
from the snapped corners tilts the decal's plane a little. That run did not print the GPU's `subPixelPrecisionBits`,
and which pixel it reported is not kept, so this fits one number; it does not measure that GPU's grid.
@end

## Step 9 · The clamp's feature {background}

**What it is for.** Vulkan 1.0 left some abilities optional, as *features*. A device has only those it was created
with, which `DeviceBuilder` asks for one setter at a time (Lesson 06, Step 15; Lessons 23 and 24 added six, from
`SetFillModeNonSolid` to `SetShaderCullDistance`). A clamp other than 0 needs one more: `depthBiasClamp`.

**Where it sits.** A pipeline that breaks a rule of the specification is reported by the validation layer, Khronos's
layer that checks every call and names each broken rule by its VUID ([Lesson 10, Step 5](lesson:10#step-5)). It
reports through a *messenger*, the object it calls with each message (Lesson 10, Step 9). What happens to the call
then depends on the messenger. The tests' messenger stops every call the layer reports as an error. FRG's own, the one
an app has, lets the call go on.

**One pipeline, by numbers.** A clamp of 0.01, on a device made without `depthBiasClamp`, the pipeline made by hand on
the course's GPU, first under the tests' messenger, then under FRG's:

@terminal renders/make.out 281-290

Under the tests' messenger the layer names the rule broken, `VUID-VkGraphicsPipelineCreateInfo-pDynamicStates-00754`,
and the call returns -1000011001, `VK_ERROR_VALIDATION_FAILED_EXT`. Under FRG's, the driver makes the pipeline, and
only the layer's message says something is wrong. The last part is FRG's `Build` once Step 12 is written.

# Part 2 · Where the code goes

## Step 10 · One feature, and three files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Devices/Device.cpp` (yours, from Lesson 24) | a setter, and a row in Lesson 23's table of features | 11 |
| `frg/src/Pipelines/GraphicsPipelineBuilder.cpp` (yours, from Lesson 24) | one more rule in `MissingDeviceFeatures` | 12 |
| `frg/src/Rasterizer/Rasterization.cpp` (new) | the ten functions of `Rasterization.hpp`, inside `namespace FRG::Rasterizer` | 13 to 18 |

Run `TestEngine.bat 25` before writing anything. Seventeen tests wait for the eleven new functions, each naming the
first it needs:

@terminal sim/step-0.txt 4-9

Two fail rather than wait, because your `MissingDeviceFeatures` and `Build` exist already and do not know the clamp.
The `MissingDeviceFeatures` test gets no message for it. The `Build` test's pipeline goes to Vulkan, and the tests'
messenger stops the call (Step 9), so `Build` gets `VulkanCallFailed`:

@terminal sim/step-0.txt 33-38

@terminal sim/step-0.txt 91-91

# Part 3 · Build it

## Step 11 · A setter and a row {quick sim=11} `DeviceBuilder& SetDepthBiasClamp(bool enabled);`

The setter asks for Step 9's feature, as Lesson 24's three setters ask for theirs (Lesson 24, Step 9). The row is what
makes the device really get it. `builder.Desc().features` is the `DeviceFeatures` the builder will ask for:

```
DeviceBuilder builder;                                  // features.depthBiasClamp: false, as every 1.0 feature starts
builder.SetDepthClamp(true).SetDepthBiasClamp(true);    // features.depthClamp: true   features.depthBiasClamp: true
```

**The row.** `kFeatures10`, in `Device.cpp` (Lesson 23, Step 10), has one row for each Vulkan 1.0 feature FRG asks for:
the feature's field in `DeviceFeatures`, its field in Vulkan's `VkPhysicalDeviceFeatures`, and its name. In my code
four [[helpers]] walk the rows (yours may be named otherwise):

- `Lacking10` names what the GPU lacks;
- `Wanted10` switches on what was asked for;
- `AnyWanted10` says whether anything was;
- `Report10` fills in, row by row, what `EnabledFeatures` reports.

So a new feature is one row, and no line more in `Create`.

**The contract.** `SetDepthBiasClamp` stores its flag in the description's features and returns the builder. One more
row in `kFeatures10` pairs `DeviceFeatures::depthBiasClamp` with `VkPhysicalDeviceFeatures::depthBiasClamp`, named
`"depthBiasClamp"`.

@byhand
Q: The setter written, the row left out. A device made with `SetDepthBiasClamp(true)`: what does its `EnabledFeatures().depthBiasClamp` say? Does the device have the feature?
A: It says false, and the device does not have it: `Wanted10` never switches on a feature with no row, and `EnabledFeatures` reports only what `Create` sent (Lesson 23, Step 10).
Q: Then Step 9's pipeline, a clamp of 0.01, built on that device, now, before Step 12. What happens in an app, and what in the tests? And once Step 12 is written?
A: Now your `MissingDeviceFeatures` has no clamp rule, so nothing asks: `Build` hands the pipeline to Vulkan, the device lacks the feature, and the layer reports `VUID-VkGraphicsPipelineCreateInfo-pDynamicStates-00754`. In an app, under FRG's messenger, the pipeline is made all the same. Step 9's run is this case, a device without the feature and a pipeline handed to Vulkan. So is the measured "rule left out" of Step 12's By hand. In the tests their messenger stops the call: the clamp test stops at "Build failed: vkCreateGraphicsPipelines" (`renders/rowleftout-step-11.txt`, a run of the lesson with the row left out). Once Step 12 is written, both refuse before any Vulkan call: `FeatureUnsupported`, "a depth bias clamp of 0.01 needs the depthBiasClamp feature: DeviceBuilder::SetDepthBiasClamp(true)", the fix you already made. The missing row is what is wrong (`renders/rowleftout-step-12.txt`).
Q: The row's name misspelt, `"depthBiasClmap"`. Which test fails?
A: None. The name is used only in the refusal for a GPU that lacks the feature, and the course's GPU has it (Step 2's measurement, its third line). It is checked only by reading it.

**Write** the setter and the row, in `frg/src/Devices/Device.cpp`.

@details Need a reminder? A pointer to a member
`&DeviceFeatures::depthClamp` names a field of the struct, not of one object: it is the field's place in any
`DeviceFeatures`. Given one, `features.*want` reads that field of `features`. That is how one loop over the rows reaches
a different field at each row.
@end

@nudge
Lesson 24's three setters each end the same way. How, and why does that let calls chain?

@nudge
Where in `kFeatures10` do the other rows sit, and in what form? Yours is one more of the same.

@mine

@seen

## Step 12 · The clamp in MissingDeviceFeatures {quick sim=12} `std::vector<std::string> MissingDeviceFeatures(const GraphicsPipelineDesc& desc, const Devices::DeviceFeatures& enabled);`

`MissingDeviceFeatures` (Lesson 23, Step 11) returns one message for each thing a pipeline description needs that the
device has not enabled. `Build` calls it, and turns a list that is not empty into a `FeatureUnsupported` error, every
message in its detail, before any Vulkan call, so the layer has nothing to report. So one more rule here, and `Build`
refuses Step 9's pipeline on every GPU.

One condition is new. A clamp may be given as *dynamic state*: a value left out of the pipeline and set while
recording instead, here with `vkCmdSetDepthBias` (Lesson 21, Step 20's `AddDynamicState`; [Lesson 100](lesson:100) in
full). Then the pipeline's clamp is not used, and the rule is that call's
(`VUID-vkCmdSetDepthBias-depthBiasClamp-00790`), which `Build` cannot see.

```
DeviceFeatures none;                                // a device with no feature enabled
GraphicsPipelineBuilder b;
b.SetDepthBias(0.0f, 1.0f, 0.01f);                  // the bias on: constant factor 0, slope factor 1, clamp 0.01
std::vector<std::string> missing = MissingDeviceFeatures(b.Desc(), none);
                                                    // missing: one message, "a depth bias clamp of 0.01 needs the
                                                    // depthBiasClamp feature: DeviceBuilder::SetDepthBiasClamp(true)"
```

**The contract.** One message more, exactly that one with the clamp's value in it, when the VUID's four conditions
hold:

- the bias is on;
- its clamp is not 0;
- `VK_DYNAMIC_STATE_DEPTH_BIAS` is not among the dynamic states;
- the device lacks `depthBiasClamp`.

Otherwise the list is what it was.

Further cases, each a change to the trace:

| The change | `missing` |
|---|---|
| a `DeviceFeatures` with `depthBiasClamp = true` in place of `none` | empty |
| `SetDepthBias(1.0f, 1.0f)`: no clamp | empty |
| the trace's bias, then `b.SetDepthBias(false)`: the bias off, its clamp left behind | empty |
| `b.AddDynamicState(VK_DYNAMIC_STATE_DEPTH_BIAS)` | empty: the clamp is set when drawing |
| a clamp of -0.01, a floor | the message, with `-0.01` |
| a clamp of NaN ("not a number") | the message: NaN is not 0 either |

@byhand
Q: A version that asks "clamp above 0" in place of "clamp not 0". Which rows of the table come out wrong?
A: The floor and the NaN: empty, where the message should be. Every comparison with a NaN is false, so "above 0" says no to it.
Q: A version that forgets to ask about dynamic state. Which row?
A: The dynamic one: it gets the message, and a valid pipeline is refused.
Q: The rule left out altogether. `Build` on a device without the feature, in an app?
A: `Build` hands the pipeline to Vulkan; the layer reports `VUID-VkGraphicsPipelineCreateInfo-pDynamicStates-00754`, and under FRG's messenger the pipeline is made (measured here). In the tests their messenger stops it, as Step 10's run shows.
Q: The clamp printed with `"%f"` in place of `"%g"`. What does the message hold, and does the test notice?
A: `0.010000`. The test looks for `0.01`, which `0.010000` holds, so it passes: the `"%g"` is checked only by reading it.

**Write** the rule, at the end of `MissingDeviceFeatures` in `frg/src/Pipelines/GraphicsPipelineBuilder.cpp`. Leave
`Build` as it is.

@nudge
Lesson 23's line-width rule sits a few lines above, in the same function. It too has a value that counts only when it
is not dynamic state. How does it find out, and how does it print the width?

@nudge
The description's rasterisation state holds the bias's three numbers and whether it is on. Which four questions must
all say yes, and which one asks the device?

@mine

@seen

## Step 13 · The grid and the edge function {quick sim=13} `SubpixelPosition SnapToSubpixel(float x, float y, uint32_t bits) noexcept;   int64_t EdgeFunction(SubpixelPosition a, SubpixelPosition b, SubpixelPosition p) noexcept;`

`SnapToSubpixel` is Step 2's rounding onto the grid; `EdgeFunction` is Step 3's E, on positions already there. A
`SubpixelPosition` is two `int64_t`s, x and y, in steps of the grid:

```
SubpixelPosition a = SnapToSubpixel(2.5f, 10.5f, 8u);      // a: (640, 2688), in steps of 1/256
SubpixelPosition b = SnapToSubpixel(2.501f, 0.0f, 8u);     // b.x: 640, the same step as 2.5
SubpixelPosition c = SnapToSubpixel(2.503f, 0.0f, 8u);     // c.x: 641, one step to the right
int64_t e = EdgeFunction(SubpixelPosition{0, 0}, SubpixelPosition{256, 0}, SubpixelPosition{0, 256});
                                                           // e: 65536, p below an edge that runs right
```

**The contract.** `SnapToSubpixel` gives x and y times 2^`bits`, each rounded to the nearest whole number, and a value
exactly half-way to the even one. `EdgeFunction` gives Step 3's E, exactly.

Further cases:

| The call | Gives | Why |
|---|---|---|
| `SnapToSubpixel(-0.001f, 0.0f, 8u)` | x 0 | -0.256 steps: the nearest is 0 |
| `SnapToSubpixel(-1.0f, -0.25f, 8u)` | (-256, -64) | negative positions round too |
| `SnapToSubpixel(2.5f, 0.0f, 4u)` | x 40 | 4 bits: sixteenths |
| `SnapToSubpixel(2.5f + 0.5f / 256.0f, 0.0f, 8u)` | x 640 | 640.5: half-way, to the even step |
| `SnapToSubpixel(2.5f + 1.5f / 256.0f, 0.0f, 8u)` | x 642 | 641.5: to the even step, up this time |
| `SnapToSubpixel(20000.0f, 0.0f, 8u)` | x 5120000 | a large position: 20000 x 256 |
| `EdgeFunction({0, 0}, {256, 0}, {0, -256})` | -65536 | p above the edge |
| `EdgeFunction({256, 0}, {0, 0}, {0, 256})` | -65536 | the edge turned round |
| `EdgeFunction({0, 0}, {256, 0}, {512, 0})` | 0 | on the line, beyond b |
| `EdgeFunction({100, 50}, {300, 250}, {200, 150})` | 0 | on a slanting line: two products of 20000 cancel |
| a = (-2^23, -2^23), b = (2^23, -2^23 + 1), p = (2^23 - 1, 2^23) | 2^48 - 16777215 = 281474959933441 | a difference of 2^24, a product of 2^48: exact |

@byhand
Q: A version that cuts off the fraction (`static_cast<int64_t>`) in place of rounding. What is `c.x`?
A: 640: 640.768 cut to 640. The edge at 2.503 would land on the centres, where the GPU puts it beside them.
Q: A version that rounds with `std::llround`, which takes a half-way value away from 0. The fourth row?
A: 641, where it should be 640.
Q: A version that always snaps with 8 bits. The third row?
A: 640, where it should be 40.
Q: A version with the two products the other way round. What is `e`?
A: -65536: every sign turned, so every clockwise triangle looks counter-clockwise.
Q: A version that multiplies in `float`. The last row?
A: 281474959933440, 1 less. A `float` keeps 24 bits; the product 2^48 is exact, but the difference rounds.

**Also required.** The file includes its module's `Pch.hpp`, then `<Rasterizer/Rasterization.hpp>`, and puts Steps 13
to 18 inside `namespace FRG::Rasterizer { ... }` (`frg/src/README.md` shows the shape; no `using namespace` line is
needed). Outside it, `SubpixelPosition` is not a name MSVC 19.51 knows, and it stops: `error C4430: missing type
specifier - int assumed`. `noexcept` goes on every definition (Lesson 01, Step 4); without it cl says `error C2382:
'FRG::Rasterizer::EdgeFunction': redefinition; different exception specifications`.

**Write** both, in the new file.

@details Need a reminder? std::ldexp
`std::ldexp(3.0, 2)` is 3.0 x 2^2, 12.0, as a `double`. Multiplying by a power of two is exact in a `float` or a
`double`, as long as the result is in range. So a `float` scale is exact too, and passes this lesson's tests as well
(`renders/mutations.out`, "13 snap: a float scale (passes)"). My code multiplies in `double`.
@end

@nudge
Which standard function rounds to the nearest whole number, and a half-way value to the even one? (`std::round` and
`std::llround` take half-way away from 0.)

@nudge
In `EdgeFunction`, what type are the four differences already, and is there anything left to convert?

@mine

@seen

## Step 14 · Inside, outside, on an edge {think sim=14} `SampleCoverage ClassifySample(const std::array<FramebufferPosition, 3>& triangle, float x, float y, uint32_t bits = 8u) noexcept;`

`ClassifySample` is Step 3's test of a sample against a triangle, as a GPU sees them: everything snapped first. A
triangle is three `FramebufferPosition`s, Lesson 24's x, y and depth z. The answer is a `SampleCoverage`: `Inside`,
`Outside` or `OnEdge`.

```
std::array<FramebufferPosition, 3> tri{{{2.5f, 2.5f, 0.5f}, {10.5f, 2.5f, 0.5f}, {2.5f, 10.5f, 0.5f}}};
                                                       // Step 1's triangle; z, its depth, is not used here
SampleCoverage in = ClassifySample(tri, 4.5f, 4.5f);   // Inside
SampleCoverage on = ClassifySample(tri, 6.5f, 2.5f);   // OnEdge: on the top edge, y = 2.5
SampleCoverage out = ClassifySample(tri, 8.5f, 8.5f);  // Outside: beyond the long edge, x + y = 13
```

**The contract.** The three vertices and the sample are snapped with `bits`, and a counter-clockwise triangle is turned
round. Then: no area, `Outside`; any edge function below 0, `Outside`; one or two exactly 0, `OnEdge`; else `Inside`.

Further cases:

| The call | Gives |
|---|---|
| the vertices in the other order, `{tri[0], tri[2], tri[1]}`, at every centre | the same answers: 21 `Inside`, 24 `OnEdge` (Step 3) |
| `ClassifySample(tri, 2.5f, 2.5f)`, a corner | `OnEdge`: on two edges |
| (2.5, 2.5), (10.5, 10.5), (6.5, 6.5), all on one line, at (4.5, 4.5) | `Outside`: no area |
| a left edge at x = 2.501, the sample (2.5, 8.5) | `OnEdge`: 2.501 snaps to 2.5 |
| a left edge at x = 2.503, the same sample | `Outside` |
| `ClassifySample(tri, 2.5f - 0.4f / 256.0f, 5.5f)`, 0.4 of a step left of the left edge | `OnEdge`: 639.6 steps rounds to 640 |
| the same, 0.4 of a step right of it | `OnEdge`: 640.4 rounds to 640 |
| a left edge at x = 2.52, the sample (2.5, 8.5), `bits` 4 | `OnEdge`: 2.52 x 16 = 40.32 snaps to 40, 2.5 |
| the same with `bits` 8 | `Outside`: 645.12 snaps to 645, right of 640 |

@byhand
Q: A version that never turns the triangle round. The first row's triangle, at (4.5, 4.5)?
A: `Outside`, where it should be `Inside`: counter-clockwise, every edge function is below 0.
Q: A version that does not refuse a triangle of no area. The third row?
A: `OnEdge`: every point of the line is exactly on all three of its edges, so all three edge functions are 0.
Q: A version that rounds the sample down in place of to the nearest. The sixth row?
A: `Outside`: 639.6 floored is 639, one step left of the edge. A sample must be rounded as a vertex is.
Q: A version that snaps the vertices with 8 bits whatever `bits` says. The eighth row?
A: `Outside`, where it should be `OnEdge`.

**Also required.** The default argument `= 8u` is written in the header only (Lesson 01, Step 4). On the definition
again, MSVC 19.51 refuses it: `error C2572: 'FRG::Rasterizer::ClassifySample': redefinition of default argument:
parameter 1`. The 1 is not the parameter's place: cl counts only the default arguments written again, and `= 8u` is
the first.

**Write** `ClassifySample`.

@details Need a reminder? std::swap
`std::swap(x, y)` exchanges two values. It comes from `<utility>`.
@end

@nudge
Step 15 needs the same snapped, clockwise vertices. Where can that part go so it is written once? A function in an
unnamed namespace is private to the file.

@nudge
How does that part tell its caller "this triangle has no area"?

@nudge
In the loop over the three edges, which answer can be given at once, and which must wait for all three?

@mine

@seen

## Step 15 · The top-left rule {think sim=15} `bool IsTopLeftEdge(SubpixelPosition from, SubpixelPosition to) noexcept;   bool TopLeftCovers(const std::array<FramebufferPosition, 3>& triangle, float x, float y, uint32_t bits = 8u) noexcept;`

`IsTopLeftEdge` is Step 4's test of one edge of a clockwise triangle, from its direction alone. `TopLeftCovers` is
`ClassifySample` with an answer for a sample on an edge. `tri` is Step 14's triangle:

```
SubpixelPosition o{0, 0};
bool top = IsTopLeftEdge(o, SubpixelPosition{256, 0});      // true: level, running right
bool left = IsTopLeftEdge(o, SubpixelPosition{0, -256});    // true: running up the screen
bool down = IsTopLeftEdge(o, SubpixelPosition{0, 256});     // false: running down
bool corner = TopLeftCovers(tri, 2.5f, 2.5f);   // true: on the top edge and the left edge, both kept
bool right = TopLeftCovers(tri, 10.5f, 2.5f);   // false: on the top edge, and on the long edge too
bool lng = TopLeftCovers(tri, 6.5f, 6.5f);      // false: on the long edge, which runs down and left
```

**The contract.** `IsTopLeftEdge` is true when the edge runs up the screen, or is level and runs right. `TopLeftCovers`
is false for no area or an edge function below 0, false when one is 0 on an edge that is not top or left, else true.

Further cases:

| The call | Gives |
|---|---|
| `IsTopLeftEdge(o, {-256, 0})`, level, running left | false |
| `IsTopLeftEdge(o, {100, -1})`, up a little | true |
| `IsTopLeftEdge(o, {-100, 1})`, down a little | false |
| `TopLeftCovers` at every centre, `tri` in either order | true at 36: the 21 inside and the 15 on its top and left edges |
| the square from (2, 2) to (10, 10) cut along x + y = 12, at every centre | each centre inside the square covered by one half, none outside |
| the tests' fan: eight triangles round (8, 8), corners at 0, 8 and 16 on each side, covering the image, at every centre | each covered by exactly one |
| Step 14's left edge at 2.52, the sample (2.5, 8.5) | true with `bits` 4 (snapped onto it, a left edge), false with 8 |
| `tri`, 0.4 of a step left of the left edge | true: rounded onto it |
| the triangle of no area, at a centre on its line | false |

@byhand
Q: A version that returns true at the first edge with an edge function of 0 on a top or left edge, without looking at the others. What is `right`?
A: true. (10.5, 2.5) is on the top edge, met first, and on the long edge as well, which is not kept. Every edge a sample is on must be top or left.
Q: A version that covers a sample on any edge. What is `lng`? How often is a centre on the square's diagonal covered?
A: `lng` is true, and each of the 8 centres on the diagonal inside the square is covered twice: drawn by both halves.
Q: A version that takes "up" as y growing, as if y ran up the screen. What are `left` and `corner`?
A: Both false: the left edge from (2.5, 10.5) to (2.5, 2.5) runs up the screen, y falling, and is no longer kept, so the corner is lost too.

**Write** `IsTopLeftEdge` and `TopLeftCovers`.

@nudge
`TopLeftCovers` starts as `ClassifySample` does. What can it take from Step 14 as it is?

@nudge
For each edge, there is one condition for "not covered". It has two parts, joined by "or". What are they?

@mine

@seen

## Step 16 · The standard sample locations {quick sim=16} `std::span<const SampleLocation> StandardSampleLocations(VkSampleCountFlagBits samples) noexcept;`

`StandardSampleLocations` gives Step 5's table for a sample count. A `SampleLocation` is two floats, x then y, from
(0, 0), the pixel's top-left corner, to (1, 1), its bottom-right:

```
std::span<const SampleLocation> four = StandardSampleLocations(VK_SAMPLE_COUNT_4_BIT);
                                     // four.size(): 4   four[0]: (0.375, 0.125)   four[3]: (0.625, 0.875)
std::span<const SampleLocation> none = StandardSampleLocations(VK_SAMPLE_COUNT_32_BIT);
                                     // none.size(): 0, no standard locations
```

**The contract.** For 1, 2, 4, 8 and 16 samples, the specification's table "Standard Sample [[Locations]]" (in its
Multisampling section), sample 0 first. For anything else, an empty span.

The tables, each place written (x, y):

| Samples | The places |
|---|---|
| 1 | (0.5, 0.5) |
| 2 | (0.75, 0.75), (0.25, 0.25) |
| 4 | (0.375, 0.125), (0.875, 0.375), (0.125, 0.625), (0.625, 0.875) |
| 8 | (0.5625, 0.3125), (0.4375, 0.6875), (0.8125, 0.5625), (0.3125, 0.1875), (0.1875, 0.8125), (0.0625, 0.4375), (0.6875, 0.9375), (0.9375, 0.0625) |
| 16 | (0.5625, 0.5625), (0.4375, 0.3125), (0.3125, 0.625), (0.75, 0.4375), (0.1875, 0.375), (0.625, 0.8125), (0.8125, 0.6875), (0.6875, 0.1875), (0.375, 0.875), (0.5, 0.0625), (0.25, 0.125), (0.125, 0.75), (0.0, 0.5), (0.9375, 0.25), (0.875, 0.9375), (0.0625, 0.0) |
| 32, 64, or a value that is not one count, such as 3 | none: 32 and 64 have no standard places |

The order is the numbering: sample i is row i. A shader (Lesson 45's `gl_SampleID`) and a sample mask (Lesson 21,
Step 18: one bit per sample that may be covered) name samples by that number.

@byhand
Q: A version with the 4-sample table's entries 1 and 2 swapped. What is `four[1]`? Which tests notice?
A: (0.125, 0.625), and only "StandardSampleLocations holds the specification's table" (`renders/mutations.out`). The pixel's set of places is unchanged, and the GPU test counts how many samples an edge covers, which cannot tell which sample is which.

**Write** `StandardSampleLocations`.

@details Need a reminder? std::span
A `std::span<const SampleLocation>` is a [[view]] of a run of `SampleLocation`s that something else owns: a pointer and a
count, nothing copied. A C array turns into one by itself. The elements must outlive the span: a span of a
function's local array points at nothing once the function returns.
@end

@nudge
A `switch` on `samples` has five cases and a `default`. Where do the five arrays live, so that the span still points
at them after the return?

@mine

@seen The GPU test is skipped, with its reason, on a GPU whose `standardSampleLocations` is false or that cannot draw 4
samples a pixel.

## Step 17 · The depth slope {think sim=17} `std::optional<DepthSlope> DepthSlopeOf(const std::array<FramebufferPosition, 3>& triangle) noexcept;   float MaxDepthSlope(const DepthSlope& slope, bool approximate = false) noexcept;`

`DepthSlopeOf` finds Step 8's dz/dx and dz/dy of the plane through a triangle's three corners. `MaxDepthSlope` turns
them into m, either form. A `DepthSlope` is the two numbers, `dzdx` and `dzdy`:

```
std::array<FramebufferPosition, 3> tri{{{0, 0, 0.125f}, {16, 0, 0.625f}, {16, 16, 0.875f}}};
                                                   // depth 0.125 + x / 32 + y / 64 (Step 8's triangle)
std::optional<DepthSlope> s = DepthSlopeOf(tri);   // s: dzdx 0.03125 (1/32), dzdy 0.015625 (1/64)
float m = MaxDepthSlope(*s);                       // m: 0.0349386, the slope's length
float larger = MaxDepthSlope(*s, true);            // larger: 0.03125, the larger part
```

**The plane, by numbers.** Through vertex 0, a plane is z - z0 = a (x - x0) + b (y - y0): a is dz/dx and b is dz/dy.
Measure the other two vertices from vertex 0: (x1, y1, z1) = (16, 0, 0.5) and (x2, y2, z2) = (16, 16, 0.75). Each
gives one equation:

- 0.5 = 16 a + 0 b
- 0.75 = 16 a + 16 b

Two equations in two unknowns are solved by *Cramer's rule*:

- det = x1 y2 - x2 y1;
- a = (z1 y2 - z2 y1) / det;
- b = (x1 z2 - x2 z1) / det.

Here:

- det = 16 x 16 - 16 x 0 = 256;
- a = (0.5 x 16 - 0.75 x 0) / 256 = 8 / 256 = 1/32;
- b = (16 x 0.75 - 16 x 0.5) / 256 = 4 / 256 = 1/64.

det is Step 3's edge function of the three vertices again: twice
the area. At 0 there is no area and no plane, and nothing comes back.

**The contract.** `DepthSlopeOf` gives a and b by Cramer's rule, or nothing for a triangle of no area. `MaxDepthSlope`
gives Step 8's length, or, with `approximate`, its larger part.

Further cases:

| The call | Gives |
|---|---|
| `DepthSlopeOf` of Step 8's other triangle, (0, 0, 0.125), (16, 16, 0.875), (0, 16, 0.375) | the same: one plane |
| `DepthSlopeOf` of `tri` in the other winding | the same: det and both top lines turn sign together |
| `DepthSlopeOf` of (0, 0, 0.9), (10, 0, 0.9), (0, 10, 0.4) | dzdx 0, dzdy -0.05: depth falling down the screen |
| `DepthSlopeOf` of (2.5, 2.5, 0.1), (10.5, 10.5, 0.2), (6.5, 6.5, 0.3) | nothing (`std::nullopt`): no area |
| `MaxDepthSlope({3.0f / 32, 4.0f / 32})` | 5/32 |
| `MaxDepthSlope({3.0f / 32, 4.0f / 32}, true)` | 4/32 |
| `MaxDepthSlope({-0.3f, -0.4f})` | 0.5 |
| `MaxDepthSlope({-0.5f, 0.25f}, true)` | 0.5: sizes, so the sign goes |
| `MaxDepthSlope({})`, no slope | 0 |

@details Deeper: why double
A large triangle has long edges and small depth changes, and a `float` product of the two keeps only 24 bits. So the
answer works in `double` until the result. That is a margin, not a measured need: a `float` version passes this
lesson's tests (`renders/mutations.out`).
@end

@byhand
Q: A version with dz/dx and dz/dy swapped. What is `s`?
A: dzdx 1/64 and dzdy 1/32. The length and the larger part do not change, so of the 19 tests only "DepthSlopeOf finds how fast depth changes across a triangle" sees it (`renders/mutations.out`).
Q: A version whose approximate form adds the two parts' sizes in place of taking the larger. What is `larger`? Is that one of Vulkan's forms, and which tests notice?
A: 3/64 = 0.046875, and no. It fails "MaxDepthSlope is the slope's length, or the larger of its two parts". It also fails both GPU tests, "The GPU adds the depth bias DepthBias computes" and "A depth bias lets a decal win over the wall it lies on". They fail because the course's GPU applies the larger part (Step 8), and neither form now gives it (`renders/mutations.out`).
Q: A version that ignores `approximate`. What is `larger`?
A: 0.0349386, the length again.

**Write** `DepthSlopeOf` and `MaxDepthSlope`.

@details Need a reminder? std::optional
A `std::optional<DepthSlope>` holds a `DepthSlope` or nothing. `return DepthSlope{...};` gives one with a value,
`std::nullopt` is the nothing. `s.has_value()` asks which, and `*s` is the value.
@end

@nudge
`double(triangle[1].x) - triangle[0].x`: what type is the subtraction done in, and why does that matter here?

@nudge
What must be checked before either division?

@mine

@seen

## Step 18 · r, and the bias {quick sim=18} `float MinimumResolvableDifference(VkFormat format, float maxDepth) noexcept;   float DepthBias(float maxSlope, float r, float constantFactor, float slopeFactor, float clamp) noexcept;`

`MinimumResolvableDifference` is Step 7's r; `maxDepth` is the triangle's largest depth. `DepthBias` is Step 7's o,
with dbclamp, the clamp, which is the last argument of Lesson 21's `SetDepthBias(constant, slope, clamp)`. It has three
cases, and Step 8's run has all three on the GPU. Its lines with a clamp of 0.01 or -0.01 show the ceiling and the
floor, and its lines with a clamp of 0 show no clamp:

- above 0, a ceiling: the bias is at most the clamp;
- below 0, a floor: at least the clamp;
- 0: no clamp at all, not a clamp to 0.


```
float r = MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.5f);   // r: 2^-24, about 5.96e-08
float o = DepthBias(0.03125f, r, 100.0f, 1.0f, 0.0f);    // o: 0.03125 + 100 r, about 0.031256; clamp 0: none
float c = DepthBias(0.03125f, r, 100.0f, 1.0f, 0.01f);   // c: 0.01, the clamp a ceiling on the whole sum
```

**The contract.** `MinimumResolvableDifference` is Step 7's table: 2^-16, 2^-24, or 2^(e - 23) with e the exponent of
`maxDepth`, and 0 for a format with no depth. `DepthBias` is maxSlope x slopeFactor + r x constantFactor, then the
clamp.

Further cases:

| The call | Gives |
|---|---|
| `VK_FORMAT_D16_UNORM` at 0.5; `VK_FORMAT_D16_UNORM_S8_UINT` at 0.1 | 2^-16 |
| `VK_FORMAT_X8_D24_UNORM_PACK32` at 0.9; `VK_FORMAT_D24_UNORM_S8_UINT` at 0 | 2^-24 |
| `VK_FORMAT_D32_SFLOAT` at 0.9 / at 0.25 / at 1 | 2^-24 / 2^-25 / 2^-23 |
| `VK_FORMAT_D32_SFLOAT_S8_UINT` at 0.0625 | 2^-27 |
| `VK_FORMAT_D32_SFLOAT` at 0, at infinity, at NaN | 0 |
| `VK_FORMAT_R8G8B8A8_UNORM` | 0: no depth |
| `DepthBias(0.0f, r, 1.0f, 0.0f, 0.0f)` / with -2 | r / -2r |
| `DepthBias(0.03125f, r, 0.0f, 2.0f, 0.0f)` | 0.0625 |
| `DepthBias(0.03125f, r, 0.0f, -1.0f, -0.01f)` | -0.01: a floor |
| `DepthBias(0.03125f, r, 0.0f, 1.0f, -0.01f)` | 0.03125: a floor below a positive bias does nothing |
| `DepthBias(0.03125f, r, 0.0f, -1.0f, 0.01f)` | -0.03125: nor a ceiling above a negative one |
| `DepthBias(0.03125f, r, 0.0f, 1.0f, NaN)` | 0.03125: a NaN clamp is no clamp |
| `DepthBias(0.0f, r, 1000000.0f, 0.0f, 0.01f)` | 0.01: the constant part alone, clamped |

@byhand
Q: A version that takes e from `std::frexp`, which writes 0.5 as 0.5 x 2^0. What is `r`?
A: 2^-23, twice what it should be: `std::frexp` counts e one higher than `std::ilogb`, which writes 0.5 as 1.0 x 2^-1.
Q: A version that counts the hidden bit, 2^(e - 24). What is `r`, and which test notices?
A: 2^-25. "MinimumResolvableDifference: 2^-n for a fixed-point format, 2^(e - 23) for a float one", and "The GPU adds the depth bias DepthBias computes": the course's GPU applies 2^-24 at 0.5 (Step 7; `renders/mutations.out`).
Q: A version that asks `maxDepth == 0` in place of "not a normal number". `D32_SFLOAT` at infinity?
A: Infinity, where it should be 0. `std::ilogb` of infinity is `INT_MAX` (the Deeper box below), and 2 to nearly that power is infinite.
Q: A version that takes a clamp of 0 as a ceiling. What is `o`?
A: 0. A clamp of 0 is no clamp at all.
Q: A version that clamps only the slope part, then adds the constant's. What is `c`?
A: 0.01 + 100 r, above the ceiling. The clamp is on the whole sum.

@details Deeper: why one check covers four values
0, infinity and NaN have no exponent to take. `std::ilogb` returns numbers at the ends of an `int` for them
(`INT_MIN` for 0, `INT_MAX` for infinity and NaN, as measured here with MSVC 19.51 and its C library, the UCRT).
Taking 23 from `INT_MIN` overflows, while 2 to the power `INT_MAX` - 23 is infinite. A denormal, a float too small to
be written 1.f x 2^e, has an e of -127 or below. Its r, 2^-150 or less, is below the smallest float there is, 2^-149,
so it would round to 0 anyway. `std::isnormal` is false for all four, so one check gives 0 for each.
@end

**Write** both.

@nudge
Two formats share each answer. How can one `switch` give both the same `return`?

@nudge
For a float format, which standard function gives e with 1 <= |maxDepth| / 2^e < 2, and what must be true of
`maxDepth` before you ask it?

@nudge
The clamp has three cases. Which of them returns the sum as it is?

@mine

@seen Three tests read a `D32_SFLOAT` depth image, and are skipped, with that reason, on a GPU that cannot draw into
one.

# Run the tests

## Step 19 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 25
TestEngine.bat 25 upto
```

@tests
The device builder records depthBiasClamp | the setter
A depth bias clamp reaches the device, and holds the bias at the clamp | the row in the table
MissingDeviceFeatures names depthBiasClamp for a depth bias clamp other than 0 | the new rule: not 0, not dynamic
Build refuses a depth bias clamp on a device without depthBiasClamp | the new rule, through Lesson 23's `Build`
SnapToSubpixel rounds a position to the nearest step of the subpixel grid | to the nearest, half-way to even
EdgeFunction is 0 on the line, and its sign tells the side | whole numbers, `int64_t`
ClassifySample finds each centre inside, outside or exactly on an edge | snapped, turned clockwise, area 0
The GPU lights every centre inside a triangle and none outside | the GPU agrees with `ClassifySample`
IsTopLeftEdge: a level edge running right is a top edge, an edge running up is a left edge | up, or level and right
TopLeftCovers settles each centre on a shared edge for exactly one of the two triangles | every edge the sample is on
The GPU covers each centre on a shared edge exactly once | the GPU agrees with `TopLeftCovers`'s counts
StandardSampleLocations holds the specification's table | the five tables
With 4 samples, the GPU's samples are where the table says | the GPU agrees with the 4-sample table
DepthSlopeOf finds how fast depth changes across a triangle | Cramer's rule
MaxDepthSlope is the slope's length, or the larger of its two parts | both forms of m
MinimumResolvableDifference: 2^-n for a fixed-point format, 2^(e - 23) for a float one | `std::ilogb`'s e, not `std::frexp`'s
DepthBias scales the slope and r, adds them, then clamps | the clamp's three cases
The GPU adds the depth bias DepthBias computes | the GPU agrees with Steps 17 and 18
A depth bias lets a decal win over the wall it lies on | depth bias, used for what it is for

**Done when** all 19 pass, and `TestEngine.bat 25 upto` passes too. On a machine without a GPU, the GPU tests are
skipped, and say so.

@details Deeper: how the tests themselves were tested
`renders/mutations.py` makes 46 small changes to the reference implementation's code for this lesson. Each is aimed at
one thing Steps 11 to 18 ask (a sample floored instead of rounded, `!std::isnormal` written as `== 0`, a floor clamp
left out, among them). The script runs these tests on each; `renders/mutations.out` says which test caught it. 42 were
caught. The four that pass are the ones the steps say no test can tell apart:

- the row's name misspelt (Step 11);
- the clamp printed with `"%f"` (Step 12);
- the snap's scale and the slope's arithmetic in `float` instead of `double` (Steps 13 and 17).
@end

@box At work
A GPU test may demand what the specification requires of every GPU. It must accept every form of what is left to the
GPU (the edge rule, the form of m), or it fails a correct GPU, as fixit 23a's line check did. And for decals: give
one of the two [[surfaces]] a bias, and choose the factors by measuring, as Step 6 did.
@end

# Going deeper

@details Why whole numbers
With floats, "is this centre exactly on the edge?" depends on the order of the multiplications. Two triangles that
share an edge could each work out the edge function with a different rounding. A centre could then fall outside both,
a crack, or inside both. On the grid of Step 2 the edge function is exact, so the two triangles get exactly opposite
values for every sample, and the top-left rule (or any rule like it) settles a 0 once. This is why the grid exists, and
why it is a limit of the device: more bits are finer positions, but larger products to keep exact.
@end

@details What a GPU does with all those samples
Testing every sample of every pixel one by one would be slow. The edge functions are linear: along a row, each changes
by the same amount per pixel, so one addition per edge moves to the next sample, and many samples can be tested at once.
That is the method of Pineda's paper "A Parallel Algorithm for Polygon Rasterization" (SIGGRAPH 1988). How a particular
GPU walks a triangle (in tiles, in what order) is not documented here and was not measured. The rules say which
samples must be covered, not how a GPU gets there, and the course's GPU is a CPU rasteriser.
@end

# Where this shows up next

- [Lesson 26](lesson:26) is images: the ones this lesson's tests draw into by hand, with their layouts.
- [Lesson 43](lesson:43) is depth precision and reversed depth: why a float depth image's steps are where Step 7's
  figure puts them.
- [Lesson 45](lesson:45) is multisampling and resolve: the 4-sample image of Step 5, built into FRG, and `gl_SampleID`.
