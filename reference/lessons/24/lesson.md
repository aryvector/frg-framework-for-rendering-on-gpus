lesson: 24
title: Clipping, depth clamp and the viewport
emoji: ✂️
kind: Engine
time: about two hours: fifteen minutes of warm-up, forty-five of reading and pictures, then six steps, each checked.
shape: 4

# Warm-up

One fixit from Lesson 23, about fifteen minutes. A colleague's nightly line test has started failing on a new GPU:
before you change anything, find what the check demands of a line, and what the specification promises.

@fixit 23a

# Before you start

@outcome
What happens to `gl_Position` between the vertex shader and the pixels: clipping, the divide by w, and the viewport
transform to pixels and depth. Then depth clamp, a viewport turned upside down, and planes of your own. Your FRG gains
three more Vulkan 1.0 features and six functions that write the specification's rules out; the GPU's pictures are
checked against them.

**Time:** about two hours: fifteen minutes of warm-up, forty-five of reading and pictures, then six steps, each
checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · From gl_Position to a pixel {background}

Lesson 03, Step 2: a vertex shader writes its position to `gl_Position` in clip space, and after a division by w,
Vulkan shows what lands in a box. Three fixed steps, which no shader of yours runs, take the four numbers to a place on
the screen:

@figure stages

The four numbers are
{{clip coordinates|clip-coordinates|clip coordinates|The four numbers (x, y, z, w) a vertex shader writes to gl_Position: the space in which primitives are clipped, before the divide by w.}}:
x, y, z and w. Where do they come from? A vertex shader usually multiplies each position by a **matrix**, a 4 by 4
grid of numbers. A camera's is two matrices multiplied: its [[view]] matrix (where the camera is and where it looks)
and its **projection** (how it sees). A perspective projection puts a point's distance in front of the camera into w
(Lesson 83, Step 19 builds both with glm, projection times [[view]]). Dividing by w then makes far things small: x = 1 with w = 2
lands at 0.5, with w = 4 at 0.25, nearer the middle ("Why w", under Going deeper).

Dividing x, y and z by w gives
{{normalised device coordinates|ndc|normalised device coordinates|Clip coordinates divided by w: x and y from -1 to 1 across the viewport, z from 0 to 1, where the viewport transform turns them into pixels and depth.}}:
x and y from -1 to 1 across the picture, z from 0 to 1, whatever the window's size.

The **viewport transform** then maps them onto a rectangle of pixels, and z onto a depth (Step 5).

**One vertex, by numbers:**

| Stage | x | y | z | w |
|---|---|---|---|---|
| `gl_Position`: clip coordinates | 1 | -1 | 1 | 2 |
| divided by w: normalised device coordinates | 0.5 | -0.5 | 0.5 | |

y = -0.5 is a quarter of the way down: y runs down (Lesson 03, Step 2). Step 5 takes this vertex on to a pixel. Before
the divide comes **clipping**, which cuts away what lies outside the box (Steps 2 and 3); this vertex is inside.

Every picture of `#` and `.` on this page was drawn by the course's GPU on a **canvas** of 16 by 16 pixels: `#` is a
pixel drawn, `.` one left black. That GPU is Mesa's lavapipe (a GPU in software), here on Windows 11 as
`llvmpipe (LLVM 21.1.7, 256 bits)`; what the pictures show rests on it alone, and no hardware GPU was tried.

## Step 2 · The view volume {background}

A position is inside the
{{view volume|view-volume|view volume|The region of clip space that can be seen: -w <= x <= w, -w <= y <= w, 0 <= z <= w. Primitives are clipped to it.}}
when -w <= x <= w, -w <= y <= w and 0 <= z <= w.

@figure volume

The six inequalities (two in each of the three) are one **plane** each: x = -w is the left plane, x = w the right,
y = -w the top, y = w the bottom. The **near plane**, z = 0, is nearest the camera; the **far plane** is z = w. A
position exactly on a plane is inside.

**Four positions, by numbers:**

| Position (x, y, z, w) | -w <= x <= w | -w <= y <= w | 0 <= z <= w | Inside? |
|---|---|---|---|---|
| (1, -1, 1, 2), Step 1's | -2 <= 1 <= 2 | -2 <= -1 <= 2 | 0 <= 1 <= 2 | yes |
| (3, 0, 0.5, 2) | 3 is above 2 | yes | yes | no: right of the picture |
| (0, 0, -0.1, 1) | yes | yes | -0.1 is below 0 | no: nearer than the near plane |
| (0, 0, 0.5, -1) | -w is 1, w is -1: no x between | no | 0.5 is above w | no: behind the viewer |

The last row is what a point behind a perspective camera looks like; Step 3 meets one.

@details Deeper: OpenGL's depth range in Vulkan
OpenGL's z starts at -w, not 0, so a projection made for OpenGL puts part of what it means to show in front of
Vulkan's near plane. A pipeline can ask for OpenGL's range with `VK_EXT_depth_clip_control`, so that the depth of matrices made for OpenGL
works unchanged. The course's GPU offers it (line 201 of this lesson's measurements, `renders/make.out`); FRG does not
use it. Such matrices' y still runs up, which needs Step 5's flipped viewport.
@end

## Step 3 · Clipping comes before the divide {background}

A triangle whose third vertex is (0, 2, -0.5, -1): w is -1, behind the viewer. The other two are (-0.5, -0.5, 0.5, 1)
and (0.5, -0.5, 0.5, 1). The course's GPU:

@terminal renders/make.out 138-154

It runs from row 4 down to the bottom, widening as it goes. Divide first and see what goes wrong. Follow the edge
from the second vertex to the third, s of the way along, each point divided by its own w:

| s | y | w | y / w |
|---|---|---|---|
| 0, the second vertex | -0.5 | 1 | -0.5 |
| 1/3 | 0.333 | 0.333 | 1: the bottom edge of the picture |
| 0.45 | 0.625 | 0.1 | 6.25 |
| 0.5 | 0.75 | 0 | none: a division by 0 |
| 1, the third vertex | 2 | -1 | -2: above the picture, so the triangle would point up |

As w nears 0, y / w runs off downwards without end, and comes back from above: no edge between the divided ends is
the true one.

**Clipping** is done before the divide, where an edge is still a straight line in x, y, z and w. Where an edge crosses
a plane, a new vertex is made on it, in all four coordinates; the shader's other outputs (a colour) are mixed the same
way. This edge leaves the volume at s = 1/3, w still 1/3: the picture's bottom-right corner.

The near plane cuts the same way. A triangle whose third vertex, at the bottom (y = 0.8), has z = -0.6:

@terminal renders/make.out 155-171

The part where z is below 0 is gone: a straight new edge along z = 0. Step 13 writes the clipper; a test compares
its polygons with the GPU's pictures of these triangles, away from their edges.

@details Deeper: the specification's words for the new vertex
The specification (Vulkan-Docs 1.4.357, the version this page cites throughout, "Primitive Clipping") gives the new
point of a clipped line segment as P = t P1 + (1 - t) P2. It clips a polygon one half-space at a time with the same t.
Step 13 writes the same point as a + t (b - a): its t runs from a to b, which is the specification's rule with t and
1 - t swapped.
@end

## Step 4 · Off the sides {background}

One vertex at (-100, -1), fifty picture widths to the left (the picture is 2 wide, from -1 to 1), the others at
(1, -1) and (-1, 1):

@terminal renders/make.out 70-86

Inside the canvas it is exactly the triangle's own shape there, its upper-left half: the long edge from (-100, -1) to
(-1, 1) meets the canvas only at its bottom-left corner. The specification defines what is covered, not how a GPU gets
there.

What a program can get wrong is the viewport itself (Step 5): its corners must stay within the device's
`viewportBoundsRange`, and its size within `maxViewportDimensions`. On the course's GPU:

@terminal renders/make.out 1-3

Step 14 checks a viewport against those rules.

@details Deeper: guard-band clipping
A GPU may rasterise a primitive that runs off the sides without making new vertices, and let the edge of the picture do
the cutting; this is often called guard-band clipping. The pixels covered are the clipped triangle's either way. Which
way the course's GPU does it cannot be seen from its pictures, and was not measured.
@end

## Step 5 · The viewport transform {background}

Lesson 18, Step 1 called the rectangle of pixels that the -1 to 1 square is mapped onto the viewport. A `VkViewport` is
six numbers: `x` and `y`, its top-left corner; `width` and `height`; and `minDepth` and `maxDepth`, the range that z is
mapped onto.

@figure viewport

From normalised device coordinates (x_d, y_d, z_d) to the framebuffer, the picture being drawn:

- x_f = (width / 2) x_d + x + width / 2
- y_f = (height / 2) y_d + y + height / 2
- z_f = minDepth + (maxDepth - minDepth) z_d

Step 1's vertex, through a viewport at (0, 0), 16 by 16, depth 0 to 1:

- x_f = 8 × 0.5 + 0 + 8 = 12
- y_f = 8 × (-0.5) + 0 + 8 = 4
- z_f = 0.5

Pixel 12 of 16 across, 4 down, at depth 0.5.

A **depth image** holds one number per pixel: the z_f of what was drawn there (Lesson 21, Step 19's depth test reads
it). Two triangles whose depth runs from -0.5 at the left edge to 1.5 at the right, read back along row 8 (0.500 is the
clear value, nothing drawn):

@terminal renders/make.out 4-23

Columns 0 to 3 and 12 to 15 are clipped by the near and far planes. A depth range of 0.25 to 0.75 squeezes the same
depths into it:

@terminal renders/make.out 27-29

`minDepth` may be larger than `maxDepth`: a range from 1 to 0 turns the depths round (Step 6 shows one).

A negative height turns the picture over. Take y at the bottom edge (y = 16) and a height of -16. Step 1's vertex,
y_d = -0.5, lands at (-8) × (-0.5) + 16 - 8 = 12, 4 rows from the bottom. A triangle in the top half, with the usual
viewport and with the flipped one:

@terminal renders/make.out 36-69

So projection matrices made for OpenGL, whose y runs up, draw unchanged. Negative heights are allowed since Vulkan 1.1;
FRG runs on 1.3 or later.

@details Deeper: a depth range from 1 to 0 is not reversed depth
Reversed depth (Lesson 43) needs the projection itself to put near at 1. Turning only the viewport's range round turns
the stored values round without making them any more precise, because z_d has already been rounded to a float by the
time the viewport maps it.
@end

## Step 6 · Depth clamp {background}

**What it is for.** A shadow map is a depth image drawn from a light's point of [[view]]. A [[surface]] farther from the
light than the depth stored there is in shadow (Lesson 25 meets them again, with depth bias). An object between the
light and the near plane would be clipped away and cast no shadow.

With
{{depth clamp|depth-clamp|depth clamp|A pipeline setting that turns off clipping at the near and far planes and instead clamps each fragment's depth to the viewport's depth range.}}
on, nothing is cut at the near or far plane (the side planes still cut). Instead, the depth of each fragment (each
pixel it covers, Lesson 02) is clamped to the viewport's depth range. Lesson 21, Step 17's
`GraphicsPipelineBuilder::SetDepthClamp` turns it on in a pipeline. Step 5's ramp:

@figure clamp

@terminal renders/make.out 24-26

@terminal renders/make.out 30-32

The cut columns are drawn, at the near or far depth. The clamp runs from the smaller of `minDepth` and `maxDepth` to
the larger, so a range from 1 to 0 clamps too:

@terminal renders/make.out 33-35

Step 3's triangle across the near plane, with depth clamp on, is drawn whole:

@terminal renders/make.out 172-188

@details Deeper: clipping and clamping apart
Depth clipping and depth clamping can be set apart with `VK_EXT_depth_clip_enable`, which the course's GPU offers
(line 202 of the measurements) and FRG does not use.
@end

## Step 7 · Planes of your own {background}

A **clip distance** is a plane of your own. A vertex shader writes a number to `gl_ClipDistance[0]` at each vertex; it
is mixed across the primitive like any output, and the part where it is below 0 is clipped away. The canvas covered,
the distance x + 0.25 at each vertex:

@terminal renders/make.out 87-103

Columns 0 to 5, left of x = -0.25, are gone.

A **cull distance**, `gl_CullDistance[0]`, never cuts. A primitive is thrown away whole when its cull distance is
below 0 at every vertex, and kept whole otherwise. Two triangles, the left one -1 at all three vertices, the right one
-1 at two and 1 at one:

@terminal renders/make.out 104-120

Written as a clip distance instead, the same values cut the right triangle down to its corner where the distance is
above 0:

@terminal renders/make.out 121-137

Clip distances cut a model open; cull distances throw away what a cheap test says cannot be seen.

# Part 2 · Where the code goes

## Step 8 · Three more features, and three files {background}

Depth clamp needs the device's `depthClamp` feature, and the two distances `shaderClipDistance` and
`shaderCullDistance`: Vulkan 1.0 features, like Lesson 23's three, off unless the device is made with them.

A messenger is the object the validation layer calls with each report (Lesson 10, Step 9). FRG's own logs the
report and lets the call go on, as in an app. The tests add one of their own that answers `VK_TRUE`, which stops the
call in the layer. Here is what happens without the features on the course's GPU, with the tests' messenger switched
off. Depth clamp's pipeline is made by hand, past `Build`; the two shaders go through `Build`:

@terminal renders/make.out 189-200

The course's GPU made each pipeline; with a rule broken, the specification does not say what a driver does. The
validation layer (Lesson 10, Step 5; 1.4.357) checks every call against the specification's rules. It names each rule
broken: depth clamp's, and the distances' (`pCode-08740`, a shader using a SPIR-V capability the device has not
enabled). This lesson makes `Build` refuse depth clamp, with the fix in the message (the last three lines).

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Devices/Device.cpp` (yours, from Lesson 23) | three setters, and three rows in Lesson 23's table | 9 |
| `frg/src/Pipelines/GraphicsPipelineBuilder.cpp` (yours, from Lesson 23) | one more rule in `MissingDeviceFeatures` | 10 |
| `frg/src/Rasterizer/Clipping.cpp` (new) | the six functions of `Clipping.hpp` | 11 to 14 |

The new file starts the way `frg/src/README.md` shows: its module's `Pch.hpp`, its header, and the definitions inside
`namespace FRG::Rasterizer { ... }`. It needs no `using namespace` line: `ClipPosition`, `FramebufferPosition` and the
plane bits (`ClipPlane::MinusX` and the rest) are the [[Rasterizer]] module's own, and `VkViewport` is Vulkan's.

Run `TestEngine.bat 24` before writing anything. Sixteen tests wait for the nine new functions; the first three:

@terminal sim/step-0.txt 4-11

Two fail rather than wait: Lesson 23's `MissingDeviceFeatures` and `Build` are yours already, and neither knows depth
clamp. The second shows the tests' messenger at work. The layer's report stops the call, and no pipeline is made:

@terminal sim/step-0.txt 26-40

The end of the run counts them, and lists the nine functions:

@terminal sim/step-0.txt 76-94

Eleven of the tests need no GPU; seven need one, and five of those draw.

# Part 3 · Build it

## Step 9 · Three rows and three setters {quick sim=9} `DeviceBuilder& SetDepthClamp(bool enabled);   DeviceBuilder& SetShaderClipDistance(bool enabled);   DeviceBuilder& SetShaderCullDistance(bool enabled);`

Three setters on Lesson 06's `DeviceBuilder`, the same shape as Lesson 23, Step 9's, and three rows in a table, both in
your `frg/src/Devices/Device.cpp`.

The table is Lesson 23, Step 10's: Vulkan 1.0's features, one row each. A row names its feature three times: as a field
of FRG's `DeviceFeatures`, as a field of Vulkan's `VkPhysicalDeviceFeatures`, and as text for a message. Each field is
named through a pointer to a member: which field, of any such object. Four small functions, in my code `Lacking10`,
`Wanted10`, `AnyWanted10` and `Report10`, walk the rows: for each, `Create` refuses a GPU that lacks it, turns it on,
and reports it in `EnabledFeatures`. A feature with a row reaches the device; one without a row does not. Lesson 23's
table:

```
struct Feature10
{
    bool DeviceFeatures::*want;                                 // a pointer to a member: which field, of any DeviceFeatures
    VkBool32 VkPhysicalDeviceFeatures::*vulkan;
    const char* name;
};
constexpr Feature10 kFeatures10[] = {
    {&DeviceFeatures::fillModeNonSolid, &VkPhysicalDeviceFeatures::fillModeNonSolid, "fillModeNonSolid"},
    {&DeviceFeatures::wideLines, &VkPhysicalDeviceFeatures::wideLines, "wideLines"},
    {&DeviceFeatures::largePoints, &VkPhysicalDeviceFeatures::largePoints, "largePoints"},
};
```

The trace makes a device on the course's GPU. `instance` is an `Instance` made as Lesson 10, Step 25 makes one, with the
validation layer on and FRG's own messenger.

```
DeviceBuilder builder;                       // builder.Desc().features: depthClamp, shaderClipDistance and
                                             // shaderCullDistance all false
builder.SetPresentRequired(false);           // no window here: Build need not find a queue that presents
builder.SetDepthClamp(true).SetShaderClipDistance(true);
                                             // depthClamp true, shaderClipDistance true, shaderCullDistance false
Result<Device> made = builder.Build(instance);
                                             // a device, made with depthClamp and shaderClipDistance turned on
const DeviceFeatures& enabled = made.Value().EnabledFeatures();
                                             // enabled: depthClamp true, shaderClipDistance true,
                                             // shaderCullDistance false
```

**The contract.** Each setter stores the flag it is given in its own field of the description's features, and returns
the builder. Each new row makes `Create` check, turn on and report its feature, as the first three rows do.

@byhand
Q: A `SetShaderCullDistance` that writes `shaderClipDistance`. After the trace's first two lines and `builder.SetShaderCullDistance(true);`, what are the three fields?
A: `depthClamp` true, `shaderClipDistance` true, `shaderCullDistance` false: the cull feature is never asked for. In the tests, a pipeline with the cull-distance shader then stops at its shader module: the layer reports `pCode-08740`.
Q: The setters written, but the `depthClamp` row left out. Is the device made with depth clamp? What is `enabled.depthClamp`, and what does `Build` do with a pipeline that asks for depth clamp?
A: No, and false: nothing turned the feature on, and `EnabledFeatures` reports only what was. At this point `Build` does not know depth clamp yet (Step 10 teaches it), so it hands Vulkan the pipeline: the layer reports `VUID-VkPipelineRasterizationStateCreateInfo-depthClampEnable-00782`, and in the tests their messenger stops `vkCreateGraphicsPipelines`. After Step 10, `Build` refuses it first, with Step 10's message, whose fix is already made: the missing row is what is wrong.
Q: The `shaderClipDistance` row left out. Where does a pipeline with the clip-distance shader stop, in the tests?
A: At the shader module: the layer reports `VUID-VkShaderModuleCreateInfo-pCode-08740`, the tests' messenger stops the call, and `Build` fails with `vkCreateShaderModule`. It cannot be refused earlier: whether a shader writes `gl_ClipDistance` is in its SPIR-V, which `Build` does not read.

**Also required.**

- Store `false` too: no test turns a feature off again (a `SetDepthClamp` that can only turn it on passes every test,
  `renders/mutations.out`), so this is checked only by reading your code.
- Spell each row's name as Vulkan's field is: the course's GPU has all three features, so no test sees it.

**Write** the three setters, and the three rows at the end of `kFeatures10`.

@details Need a reminder? A pointer to a member
`&DeviceFeatures::wideLines` names a field without naming an object. Given an object `f`, `f.*want` is that field of
`f`: with `want` holding `&DeviceFeatures::wideLines`, `f.*want` is `f.wideLines`.
@end

@nudge
Lesson 23's setters are each two lines. Which two?

@nudge
A row names its feature three ways. The compiler checks two of them for you. Which one does it not check?

@mine

@seen Three: the setters, and the two distance tests, which draw now that the features reach the device. The two that
failed before still fail: they are Step 10's.

## Step 10 · Depth clamp in MissingDeviceFeatures {quick sim=10} `std::vector<std::string> MissingDeviceFeatures(const GraphicsPipelineDesc& desc, const Devices::DeviceFeatures& enabled);`

`MissingDeviceFeatures` (Lesson 23, Step 11) reads a pipeline description and the features a device has enabled, and
returns one message for each feature the description needs that the device lacks. Lesson 23's `Build` calls it before
any Vulkan call, and refuses whatever it names, every message in one `FeatureUnsupported` error. So one more rule here
is one more refusal there, and `Build` stays as it is.

There are two `SetDepthClamp`s. Step 9's, on `DeviceBuilder`, lets a device do depth clamp. Lesson 21, Step 17's, on
`GraphicsPipelineBuilder`, asks a pipeline to: it sets `depthClampEnable` in the description's `rasterization`, a
`VkBool32` (true when not 0).

```
GraphicsPipelineBuilder clamped;                // a new description: depth clamp off
clamped.SetDepthClamp(true);                    // clamped's description: depthClampEnable VK_TRUE
DeviceFeatures without;                         // the defaults: depthClamp false
DeviceFeatures with;                            // the defaults: depthClamp false
with.depthClamp = true;                         // with: depthClamp true
std::vector<std::string> missing = MissingDeviceFeatures(clamped.Desc(), without);
                                                // missing: one message, "depth clamp needs the depthClamp
                                                // feature: DeviceBuilder::SetDepthClamp(true)"
std::vector<std::string> fine = MissingDeviceFeatures(clamped.Desc(), with);
                                                // fine: empty
```

**The contract.** `depthClampEnable` on and the enabled features without `depthClamp`: one more message, naming
`depthClamp` and `SetDepthClamp`. Otherwise the new rule adds nothing.

Further cases:

| The description | The features | What comes back |
|---|---|---|
| a new one, depth clamp off | `without` | an empty list |
| depth clamp on, and polygon mode LINE (Lesson 23) | `without` | two messages: Lesson 23's for `fillModeNonSolid`, then depth clamp's |
| `clamped`, through `Build` on a device made without `depthClamp` | its `EnabledFeatures()` | an error, `FeatureUnsupported`, whose detail holds the message; no pipeline |

The messages come in the order the rules are written; no test depends on that order.

@byhand
Q: A rule that asks only whether the description has depth clamp on. What is `fine` in the trace?
A: The message: depth clamp refused on a device that has the feature.
Q: Why is there no rule here for a shader that writes `gl_ClipDistance`?
A: This function sees only the description, not the shader's SPIR-V (Step 9's last question).

**Write** the rule, at the end of `MissingDeviceFeatures`, before its return.

@nudge
Lesson 23's rule for polygon mode is above it in the same function. What does it ask of the description, and what of
`enabled`?

@mine

@seen Five: the feature tests.

## Step 11 · The view volume, and clamping {quick sim=11} `uint32_t OutsidePlanes(const ClipPosition& p, bool depthClip = true) noexcept;   float ClampDepth(float depth, const VkViewport& viewport) noexcept;`

`OutsidePlanes` is Step 2's table as a function: one bit for each plane a clip position is outside. `ClampDepth` is
Step 6's clamp. Both go in the new `frg/src/Rasterizer/Clipping.cpp`, and neither can fail.

The bits are `ClipPlane::MinusX`, `PlusX`, `MinusY`, `PlusY`, `Near` and `Far`, `uint32_t` constants in `Clipping.hpp`,
one bit each, combined with `|`. `depthClip` false means depth clamp is on (Step 6): then only the four side planes
count. A clip position is a `ClipPosition`: x, y, z and w. Step 2's four rows are the first examples: 0, `PlusX`,
`Near`, and for the point behind the viewer every bit but `Near`.

```
uint32_t corner = OutsidePlanes(ClipPosition{2.f, 2.f, 2.f, 1.f});
                                              // corner: PlusX | PlusY | Far
uint32_t nearer = OutsidePlanes(ClipPosition{0.f, 0.f, -0.1f, 1.f}, false);
                                              // nearer: 0: with depthClip false there is no near plane
VkViewport range{0.f, 0.f, 16.f, 16.f, 0.25f, 0.75f};
                                              // range: depth 0.25 to 0.75
float low = ClampDepth(0.1f, range);          // low: 0.25
```

**The contract.** `OutsidePlanes` sets one bit for each of Step 2's six inequalities the position breaks, strictly
beyond, with w as it is; with `depthClip` false, never `Near` or `Far`. `ClampDepth` holds
the depth between the smaller and the larger of `minDepth` and `maxDepth`.

Further cases:

| The call | The result |
|---|---|
| `OutsidePlanes` of (1, -1, 1, 1) | 0: on three planes at once |
| `OutsidePlanes` of (0, 0, 0, 1) | 0: on the near plane |
| `OutsidePlanes` of (0, 0, 1.5, 2) | 0: the far plane is z = w, here 2, not z = 1 |
| `OutsidePlanes` of (0, 0, 2.5, 2) | `Far` |
| `OutsidePlanes` of (-1.5, 0, 5, 1), `depthClip` false | `MinusX`: the side planes still count |
| `ClampDepth` of 0.5 and of 0.9, through `range` | 0.5, and 0.75 |
| `ClampDepth` of -0.2, of 1.3 and of 0.3, depth range 1 to 0 | 0, 1 and 0.3 |

@byhand
Q: A version whose near test is "z at most 0". What does it give for (0, 0, 0, 1)?
A: `Near`, where it should be 0.
Q: A version that compares x with the size of w, |w|, rather than with w. Which x bits does it give the position behind the viewer, (0, 0, 0.5, -1)?
A: Neither: 0 lies between -1 and 1, so the point behind the viewer passes the x planes, as it would once divided. With w as it is, it is outside both.
Q: A `ClampDepth` whose lower bound is `minDepth` as it is, and whose upper bound is the larger of the two. Depth range 1 to 0: what does 0.3 give?
A: 1: both bounds are 1. 0.3 is inside the range and should stay.

**Also required.** `noexcept` again on both definitions, and no `= true` on `depthClip` (Lesson 01, Step 4: a
definition repeats no default argument).

**Write** `OutsidePlanes` and `ClampDepth`, in the new file.

@details Need a reminder? Bits and |=
`ClipPlane::PlusX` is `1u << 1`, the number 2: one bit set. `a | b` has every bit of either, so `PlusX | Far` is
2 + 32 = 34; `bits |= PlusX` sets that bit in `bits`. `(bits & PlusX) != 0u` asks whether it is set.
@end

@details Need a reminder? std::clamp, std::min and std::max
`std::clamp(v, lo, hi)` gives `lo` if `v` is below it, `hi` if above, else `v`; it requires `lo` not above `hi`, and
with them the wrong way round its behaviour is undefined. `std::min(a, b)` and `std::max(a, b)` give the smaller and the
larger. All three come from `<algorithm>`.
@end

@nudge
Each of Step 2's inequalities has two sides. For each side, what is compared with what, and which comparison makes "on
the plane" count as inside?

@nudge
Which two of the six tests are the ones `depthClip` turns off?

@nudge
`std::clamp` needs its lower bound first. Which of `minDepth` and `maxDepth` is lower?

@mine

@seen Eight: the plane and clamp tests.

## Step 12 · The viewport transform {quick sim=12} `FramebufferPosition ToFramebuffer(const ClipPosition& p, const VkViewport& viewport) noexcept;   VkViewport FlippedViewport(float width, float height, float minDepth = 0.0f, float maxDepth = 1.0f) noexcept;`

`ToFramebuffer` takes a clip position through the last two of Step 1's three steps: the divide by w, then Step 5's
formulas, to x and y in pixels and a depth. `FlippedViewport` makes Step 5's upside-down viewport. Both are arithmetic,
and cannot fail. A `FramebufferPosition` is x, y and z.

```
VkViewport canvas{0.f, 0.f, 16.f, 16.f, 0.f, 1.f};      // canvas: corner (0, 0), 16 by 16, depth 0 to 1
FramebufferPosition p = ToFramebuffer(ClipPosition{1.f, -1.f, 1.f, 2.f}, canvas);
                                                        // p: x 12, y 4, z 0.5 (Step 1's vertex)
VkViewport flipped = FlippedViewport(16.f, 16.f);       // flipped: corner (0, 16), 16 by -16, depth 0 to 1
FramebufferPosition q = ToFramebuffer(ClipPosition{1.f, -1.f, 1.f, 2.f}, flipped);
                                                        // q: x 12, y 12, z 0.5: row 4 from the bottom
```

**The contract.** `ToFramebuffer` divides x, y and z by w, then applies Step 5's three formulas, with no clamp.
`FlippedViewport` is x 0, y `height`, the width, the height negated, and the depth range as given.

Further cases:

| The call | The result |
|---|---|
| (1, 1, 1, 1) through a viewport at (100, 50), 200 by 100, depth 0.25 to 0.75 | x 300, y 150, z 0.75 |
| (-2, -2, 0, 2) through `canvas` | x 0, y 0, z 0: the top-left corner |
| (0, 0, 1, 2) through `canvas` | z 0.5: z is divided by w too |
| (0, 0, 0.25, 1) through depth range 1 to 0 | z 0.75 |
| (0, -1, 0.5, 1) and (0, 1, 0.5, 1) through `flipped` | y 16, the bottom edge; y 0, the top |
| `FlippedViewport(800, 600, 0.1, 0.9)` | x 0, y 600, 800 by -600, depth 0.1 to 0.9 |

@details Deeper: the one position clipping lets through with w = 0
The header says `ToFramebuffer` is meant only for positions clipping kept, with w above 0. One position slips through:
(0, 0, 0, 0) passes every plane of `OutsidePlanes`, each comparison being 0 against 0, and the divide gives NaN ("not a
number"). What a GPU does with such a point was not measured; the GPU test of Step 13 clips first, then transforms.
@end

@byhand
Q: A version that takes the viewport's x as its centre: x_f = (width / 2) x_d + x. Through `canvas`, what x does (0, 0, 0.5, 1) get?
A: 0, where it should be 8: the picture [[moves]] half a canvas to the left.
Q: A `FlippedViewport` with y = 0 and the height negated. Where does y_d = 1 land through it, on a 16 by 16 canvas?
A: At y = -16, and y_d = -1 at 0: the whole picture lands above the window.
Q: A version that clamps the depth it returns with `ClampDepth`. Which test sees it?
A: None (`renders/mutations.out`): the one test that gives it a depth outside the range, the GPU depth test with depth clamp on, clamps the result itself. So "no clamp" is checked only by reading your code.

**Also required.**

- Write the halves as `0.5f` (or `/ 2`): `0.5` is a `double`, and a `double` inside the braces of
  `FramebufferPosition{...}` is a narrowing conversion. MSVC 19.51 stops with an error: `error C2397: conversion from
  'double' to 'float' requires a narrowing conversion`.
- No default arguments on `FlippedViewport`'s definition.

**Write** `ToFramebuffer` and `FlippedViewport`.

@details Need a reminder? Braces for a struct
`VkViewport{0.f, 16.f, 16.f, -16.f, 0.f, 1.f}` fills the fields in their order: x, y, width, height, minDepth,
maxDepth. `FramebufferPosition{a, b, c}` fills x, y and z the same way.
@end

@nudge
Step 5 gives three formulas in normalised device coordinates. What must happen to the clip position before any of them?

@nudge
For `FlippedViewport`: with a negative height, which edge of the picture must y name?

@mine

@seen Twelve: the transform tests, and two on the GPU: the flipped picture, and every depth the GPU stores along the
ramp, under three depth ranges, with depth clamp off and on, as `ToFramebuffer`, `OutsidePlanes` and `ClampDepth` say.

## Step 13 · Clipping a polygon {think sim=13} `std::vector<ClipPosition> ClipPolygon(std::span<const ClipPosition> polygon, bool depthClip = true);`

`ClipPolygon` is Step 3's cut, written out. A **polygon** is a closed shape given by its vertices in order, each joined
to the next and the last to the first. A **convex** one has no corner pointing inwards: every
triangle is convex, an arrowhead is not. It returns the part inside the
view volume, its vertices in order.

### A plane as a distance

Write each plane's inside as a **distance** d of 0 or more, d being a sum of x, y, z and w:

| Plane | Inside when | d |
|---|---|---|
| left | -w <= x | w + x |
| right | x <= w | w - x |
| top, bottom | -w <= y, y <= w | w + y, w - y |
| near | 0 <= z | z |
| far | z <= w | w - z |

An OpenGL clipper's near plane is w + z (its z starts at -w): wrong for Vulkan.

### One edge, one plane, by numbers

The edge from a = (0, 0, 0.5, 1) to b = (3, 0, 0.5, 1), and the right plane: d(a) = 1, d(b) = 1 - 3 = -2. Along the
edge d changes evenly, so it is 0 at t = d(a) / (d(a) - d(b)) = 1/3 of the way. The new vertex is a + t (b - a) =
(1, 0, 0.5, 1), on the plane x = w. Its w is mixed too: from (0, 0, 0.5, 1) to (4, 0, 0.5, 3), t is 1/2, and the new
vertex is (2, 0, 0.5, 2).

@figure cut

### The function

One plane at a time: what is left after one plane is still convex and in order, so the next plane takes it the same
way (Sutherland and Hodgman's method).

```
std::vector<ClipPosition> triangle{{-0.8f, -0.8f, 0.5f, 1.f}, {0.8f, -0.8f, 0.5f, 1.f}, {0.f, 0.8f, -0.6f, 1.f}};
                                        // Step 3's triangle across the near plane
std::vector<ClipPosition> cut = ClipPolygon(triangle);
                                        // cut: 4 vertices, in order: (-0.8, -0.8, 0.5, 1), (0.8, -0.8, 0.5, 1),
                                        // (0.436, -0.073, 0, 1), (-0.436, -0.073, 0, 1)
std::vector<ClipPosition> whole = ClipPolygon(triangle, false);
                                        // whole: the 3 vertices as they were: no near plane
```

**The contract.** Returns the polygon's part inside the view volume, its vertices in order. They are the vertices
inside (on a plane counts), and a new vertex wherever an edge crosses a plane, at a + t (b - a). Empty when nothing is
inside; with `depthClip` false, only the four side planes cut.

Further cases:

| The polygon (x, y, z, w) | What `ClipPolygon` returns |
|---|---|
| (-0.5, -0.5, 0.5, 1), (0.5, -0.5, 0.5, 1), (0, 0.5, 0.5, 1): inside | the same 3, in order |
| (2, 2, 0.5, 1), (3, 2, 0.5, 1), (2, 3, 0.5, 1): outside | an empty list |
| (0, 0), (1, 0), (2, 0.5), (0, 0.5), z 0.5, w 1: (1, 0) is on x = w | (0, 0), (1, 0), (1, 0.5), (0, 0.5) |
| (0, 0, 0.5, 1), (3, 0, 0.5, 1), (0, 0.5, 0.5, 1) and (0, 0, 0.5, 1), (4, 0, 0.5, 3), (0, 0.5, 0.5, 1) | among them the two new vertices worked out above |
| (0, 0, 0.5, 1), (0, -3, 0.5, 1), (0.5, 0, 0.5, 1) | among them (0, -1, 0.5, 1), on y = -w |
| (0, 0, 0.5, 2), (0.5, 0, 3, 2), (0, 0.5, 0.5, 2) | among them (0.3, 0, 2, 2), on z = w |
| Step 3's triangle with a vertex behind the viewer | 4 to 6 vertices, every w above 0: the two in front, and the picture's two lower corners |

Worked exactly, each lower corner comes once: 4 vertices. My code gives 6, each corner twice, a few hundred-millionths
apart. Each corner is made by a side plane's pass. In floats it comes out a hair inside the bottom plane, y = w, not on
it. So at the bottom plane's pass the edge from it strictly crosses, and the strict test of the By-hand questions below
makes it again. Your code may round otherwise: 4, 5 or 6 are all right. The test asks only that every vertex has w
above 0 and lies in the view volume, to within a float's rounding.

@byhand
Q: A version whose near plane is OpenGL's, w + z. What does `cut` hold in the trace?
A: The 3 vertices as they were: w + z is 0.4 at the third vertex, inside. Nothing is cut where Vulkan cuts.
Q: A version that walks the edges from each vertex to the next, but never the edge from the last back to the first. What does `cut` hold?
A: 3 vertices: (-0.8, -0.8), (0.8, -0.8) and (0.436, -0.073). The cut on the closing edge, at (-0.436, -0.073), is never made.
Q: A version that adds an edge's new vertex before the edge's first vertex, a. What does `cut` hold?
A: The same 4 vertices out of order: (-0.8, -0.8), (0.436, -0.073), (0.8, -0.8), (-0.436, -0.073). Drawn in that order, two of its edges cross.
Q: A version that counts an edge as crossing when one end has d of 0 or more and the other not. What does it return for the polygon with (1, 0) on the plane?
A: 5 vertices: (1, 0) twice. The edge from (1, 0), where d is 0, to (2, 0.5) "crosses", with t = 0, at (1, 0) itself. Crossing needs one end strictly inside and the other strictly outside.
Q: A version that keeps a vertex only when d is above 0. The same polygon?
A: 3 vertices, (0, 0), (1, 0.5) and (0, 0.5): the corner (1, 0), on the plane, is lost.
Q: A version that mixes x, y and z but keeps w from a. The edge from (0, 0, 0.5, 1) to (4, 0, 0.5, 3)?
A: (2, 0, 0.5, 1), where x - w is 1: not on the plane at all.
Q: A version with t = d(b) / (d(b) - d(a)). The edge from (0, 0, 0.5, 1) to (3, 0, 0.5, 1)?
A: t = 2/3, and the new vertex (2, 0, 0.5, 1): outside the plane it was meant to lie on.

**Also required.** Not `noexcept`: it makes a new `std::vector`. No `= true` on the definition.

**Write** `ClipPolygon`.

@details Need a reminder? std::span
A `std::span<const ClipPosition>` is a [[view]] of a run of `ClipPosition`s that someone else owns: a pointer and a count,
nothing copied. A `std::vector<ClipPosition>` turns into one by itself. `polygon.size()` and `polygon[i]` work as a
vector's do, and `std::vector<ClipPosition> v(polygon.begin(), polygon.end())` copies it.
@end

@details Need a reminder? The next index, round to the first
`(i + 1) % n` is `i + 1` for every `i` below `n - 1`, and 0 for the last, since `n % n` is 0.
@end

@nudge
The function makes six passes, or four. What does each pass start from, and what does it hand to the next?

@nudge
Six planes, one loop over them. What small function would let the loop ask any plane for a distance by its number?

@nudge
For one edge from a to b: when is a kept, and when is a new vertex made? In which order do they go into the result?

@nudge
Changing a vector while walking it goes wrong. Where does each pass put what it makes?

@mine

@seen Sixteen: the clipping tests, and the GPU test. Four triangles, among them Step 3's, clipped by `ClipPolygon` and
taken through `ToFramebuffer`: every pixel centre 0.01 or more from an edge is lit on the GPU exactly when it is
inside the polygon.

## Step 14 · A viewport's own rules {quick sim=14} `std::vector<std::string> ViewportProblems(const VkViewport& viewport, const VkPhysicalDeviceLimits& limits);`

`ViewportProblems` checks a viewport against `VkViewport`'s valid usage and the device's limits (Step 4), one message
per rule broken, each naming the rule's VUID (Lesson 03, Step 6: the specification's name for one rule). It neither
logs nor refuses: that is the caller's choice. In the trace, `limits` is made up: `maxViewportDimensions` 4096 by
4096, `viewportBoundsRange` -8192 to 8191.

```
std::vector<std::string> fine = ViewportProblems(VkViewport{0.f, 0.f, 1920.f, 1080.f, 0.f, 1.f}, limits);
                                             // fine: empty
std::vector<std::string> wide = ViewportProblems(VkViewport{0.f, 0.f, 5000.f, 1080.f, 0.f, 1.f}, limits);
                                             // wide: one message, ending "(VUID-VkViewport-width-01771)"
```

**The contract.** One message for each rule below that the viewport breaks, each ending with its VUID; the words are
yours. An empty list when it breaks none.

| The rule | Its VUID | A viewport (x, y, width, height, minDepth, maxDepth) that breaks it |
|---|---|---|
| the width more than 0 | `VUID-VkViewport-width-01770` | (0, 0, 0, 1080, 0, 1), and a width that is NaN |
| the width at most `maxViewportDimensions[0]` | `width-01771` | (0, 0, 5000, 1080, 0, 1) |
| the height's size at most `maxViewportDimensions[1]` | `height-01773` | (0, 0, 100, -5000, 0, 1) |
| x at least `viewportBoundsRange[0]` | `x-01774` | (-9000, 0, 100, 100, 0, 1) |
| x + width at most `viewportBoundsRange[1]` | `x-01232` | (8100, 0, 100, 100, 0, 1) |
| y at least the low bound | `y-01775` | (0, -9000, 100, 100, 0, 1) |
| y at most the high bound | `y-01776` | (0, 9000, 100, -100, 0, 1) |
| y + height at least the low bound | `y-01777` | (0, -5000, 100, -4000, 0, 1) |
| y + height at most the high bound | `y-01233` | (0, 8100, 100, 100, 0, 1) |
| `minDepth` from 0 to 1 | `minDepth-01234` | `minDepth` -0.5, and 1.5 |
| `maxDepth` from 0 to 1 | `maxDepth-01235` | `maxDepth` 1.5, and -0.5 |

With a negative height (Step 5), either y or y + height can be the lower edge. Depth outside 0 to 1 needs
`VK_EXT_depth_range_unrestricted`, which FRG does not enable. Further cases, each an empty list: depth 1 to 0;
`FlippedViewport(1920, 1080)`; and, on the course's GPU limits, that and the 16 by 16 canvas.

@byhand
Q: The width check written as "the width is at most 0". What does a NaN width give?
A: No message. Every comparison with a NaN is false (Lesson 06, Step 15), so "at most 0" is false and the NaN slips through. Asked as "is the width more than 0?", the answer is no, and it is reported.
Q: A version that also refuses a negative height. What does `FlippedViewport(1920, 1080)` give?
A: A message, for a valid viewport (Step 5).
Q: A version that writes each check after the first as an `else if`. What does (0, 0, 0, 1080, -0.5, 1) give?
A: Only 01770: the width's message. Its `minDepth` -0.5 is never reported.

**Also required.** Nothing about a height of 0: no rule of the versions FRG runs on forbids it, and refusing it passes
every test (`renders/mutations.out`), so that is checked only by reading your code.

**Write** `ViewportProblems`.

@details Deeper: the one rule about the height's sign
`VUID-VkViewport-apiVersion-07917` limits the height's sign, but only on Vulkan 1.0 with neither `VK_KHR_maintenance1`
nor `VK_AMD_negative_viewport_height` enabled: none of the versions FRG runs on.
@end

@details Need a reminder? static_cast and std::fabs
`maxViewportDimensions` is two `uint32_t`s and `viewportBoundsRange` two `float`s: `static_cast<float>(n)` turns a
`uint32_t` into a `float`. `std::fabs(h)`, from `<cmath>`, is the size of `h`: `std::fabs(-5000.f)` is 5000.
@end

@nudge
Eleven rules, and a viewport can break several at once. What does that say about how the checks are joined?

@nudge
The width rule must report a NaN. Which way round must its question be asked?

@mine

@seen All 18, among them `FlippedViewport` and a viewport of the canvas's size checked against the GPU's own limits.

# Run the tests

## Step 15 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 24
REM this lesson and every one before it
TestEngine.bat 24 upto
```

@tests
The device builder records the three features for clipping and depth clamp | the three setters
gl_ClipDistance cuts a triangle where the clip distance, mixed across the triangle, falls below 0 | the `shaderClipDistance` row
gl_CullDistance discards a triangle only when it is negative at every vertex | the `shaderCullDistance` row
MissingDeviceFeatures names depthClamp for a pipeline with depth clamp | the new rule
Build refuses depth clamp on a device without depthClamp | the new rule, through Lesson 23's `Build`
OutsidePlanes names each plane of the view volume a position is outside | one bit per plane
A position with w below 0 is outside the view volume, and depth clamp drops only near and far | w as it is; `depthClip`
ClampDepth clamps to the viewport's depth range, whichever way it runs | `std::min`, `std::max`
ToFramebuffer divides by w, then maps -1 to 1 onto the viewport's pixels and depth range | the formulas
FlippedViewport starts at the bottom edge and has a negative height | `y = height`
A flipped viewport draws the picture upside down | the GPU agrees with `FlippedViewport`
The depth stored is the viewport transform's, cut or clamped as the view volume says | the GPU agrees with Steps 11 and 12
ClipPolygon keeps what is inside, and cuts what crosses a plane, with new vertices on the plane | one plane at a time
A new vertex lies on the plane and on the edge it cut | `t = d(a) / (d(a) - d(b))`, in all four coordinates
A triangle with a vertex behind the eye is clipped to the part in front | clipped before the divide
The GPU covers the pixels ClipPolygon's polygon covers | the GPU agrees with `ClipPolygon`
ViewportProblems names each rule a viewport breaks | one message per rule
A flipped viewport and the course's GPU's own limits are valid | no rule against a negative height

**Done when** all 18 pass, and `TestEngine.bat 24 upto` too. Without a GPU, the seven that need one are skipped, and
say so. The GPU test of `ClipPolygon` skips pixel centres within 0.01 of a pixel of an edge: there the GPU's snapping of
vertices to 1/256 of a pixel (`subPixelPrecisionBits` 8, Step 4) and its rule for a centre on an edge decide, both
Lesson 25's.

@details Deeper: how the tests themselves were tested
Each of 38 small changes to the reference engine's code for this lesson is a mistake a learner could make. Among them
are the near plane at z <= 0, a NaN width let through, a negative height refused, the closing edge left out and a
feature's row left out. These tests catch 35 of them (`renders/mutations.py`, `renders/mutations.out`). The 3 that
pass are the ones the steps call "checked only by reading". Two of the 35, a distance feature's row left out, are
caught only through the validation layer's report: with layer 1.4.357 they are caught (`renders/mutations-rows.out`),
and with no layer they pass (`renders/mutations-nolayer.out`). All of it ran on lavapipe; no hardware GPU was tried.
@end

@box At work
A clipper has awkward cases that a test with friendly triangles never meets. They are a vertex behind the eye, an edge
exactly on a plane, w close to 0, and a triangle with all three vertices outside but its middle on the screen. This
lesson's tests show the habit that finds them. Write the specification's rule as a reference, draw the awkward case,
and compare every pixel. Leave out only what the specification leaves to the GPU. The same goes for depth. Read the
depth image back and compare numbers, because a picture of depth hides errors smaller than a colour step. Those errors
turn into z-fighting: two [[surfaces]] at nearly the same depth, each winning the depth test at some pixels (Lesson 25,
Step 6).
@end

# Going deeper

@details Why w, and what the divide does
A perspective projection puts a vertex's distance from the viewer into w. Dividing x and y by it is what makes far
things small; dividing z by it is what gives depth its uneven precision, fine near the viewer and coarse far away. Clip
coordinates are the last place where everything is still linear: a straight edge is a straight line in x, y, z and w
together, so cutting it there with a plane is exact. After the divide, an edge through w = 0 is not a line segment any
more, but two pieces running off to opposite infinities. No rule in normalised device coordinates can put it back
together.
@end

# Where this shows up next

- Lesson 25 is the rule for a pixel centre exactly on a triangle's edge, which this lesson's GPU test leaves out,
  sample locations, and depth bias.
- Lesson 43 is the depth precision Step 5 mentions, and reversed depth.
