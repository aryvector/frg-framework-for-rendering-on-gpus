lesson: 104
title: Conservative rasterisation, enabled
emoji: 🔲
kind: Engine
shape: 4
time: about ninety minutes: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 103, about ten minutes. A colleague's overlap test covers 96 pixels for a triangle and none for
its mirror image. Before you open a hint, say what mirroring a triangle does to the order its corners go round in.

@fixit 103a

# Before you start

@outcome
The rasterizer itself covering every pixel a triangle touches, or only the pixels it covers whole:
`VK_EXT_conservative_rasterization`. The course's GPU does not offer it (Step 2). Then
`ConservativeRasterization.cpp`: what the device supports, the rules of the state as a check, the state, and a CPU
model of both modes to check a GPU's pixels against.

**Time:** about ninety minutes. Ten minutes of warm-up, thirty of reading with measurements, then three steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Three rules for one pixel {background}

**What it is for.** The rasterizer normally covers a pixel when the triangle holds the pixel's centre
([Lesson 25](lesson:25#step-1), Step 1). [Lesson 103](lesson:103#step-1), Step 1, needed every pixel a triangle
touches at all, for light tiles and voxels, and wrote that test in its own shaders, by separating [[axes]]. The
extension `VK_EXT_conservative_rasterization` asks the rasterizer to do it instead.

**Where it sits.** The extension gives the rasterizer two new modes. The first is **overestimation**. Every quotation
here is from Vulkan-Docs 1.4.357. In the words of the extension's appendix to the specification: "if any part of the
primitive, including its edges, covers any part of the rectangular pixel area, including its sides, then a fragment
is generated with all coverage samples turned on". Coverage samples are the points of a pixel the
rasterizer tests ([Lesson 25](lesson:25#step-5), Step 5); with one sample, the centre.

The second is **underestimation**: "fragments are only generated if the rectangular pixel area is fully covered by the
generating primitive".

**One pixel, by numbers.** Lesson 103's needle starts at (2, 3), exactly the corner of pixel (1, 2), the square from
(1, 2) to (2, 3). The needle runs right from there, so it shares that one point with the pixel and nothing more.

| Rule | Pixel (1, 2) | Why |
|---|---|---|
| the centre | not covered | its centre, (1.5, 2.5), is outside the needle |
| overestimation | covered | the needle touches the square, at its corner: "including its sides" |
| underestimation | not covered | the square is not inside the needle |

Over a whole triangle the three rules give three sets of pixels:

@figure modes

**What a pipeline asks for.** One structure, `VkPipelineRasterizationConservativeStateCreateInfoEXT`, chained to the
pipeline's rasterization state, picks the mode. A device offers underestimation only if its property
`primitiveUnderestimation` is true. Overestimation may also grow the triangle: a device's own
`primitiveOverestimationSize` at each edge, and, on top, an extra size the pipeline asks for, up to the device's
`maxExtraPrimitiveOverestimationSize`.

## Step 2 · Measured: the course's GPU, and the layer {background}

What does the course's GPU offer, and what happens to a pipeline that chains the structure on a device made without
the extension? A program in plain Vulkan, built with cl (MSVC 19.51), asked; it is not in your copy, because it
holds Step 8's model. It ran on the course's GPU, lavapipe (a software GPU), with validation layer 1.4.357, and
everything it printed is `renders/make.out`. Its own messenger takes the layer's errors
and warnings and returns `VK_FALSE`: the layer reports, and the call still goes on to the driver. First a control: a
pipeline without the structure, with a line width of 2 and the `wideLines` feature not enabled, a mistake the layer
must report. If it does, the layer is listening, and its silence about the structure is a measurement:

@terminal renders/make.out 1-12

- **The extension**: not among the GPU's {os|156|185} device extensions.
- **The control**: the layer reported the line width (VUID 00749, its rule in `renders/words.out`), so it was
  listening.
- **The structure**: the layer said nothing, error or warning, and the driver made the pipeline. Nothing was drawn
  with it, so nothing here says whether the driver used the state or ignored it.

That pipeline is not valid Vulkan, though nothing said so. A structure in a `pNext` chain must come from a Vulkan
version the device supports or from an extension enabled on the device, and the conservative state is neither here.
Enabled, not only offered: on a GPU that lists the extension, its name must also be among the extensions given when
the device is made. So code that asks for conservative rasterization must check the extension itself.

@details Deeper: the specification's rule for a pNext chain
"Valid Usage for Structure Pointer Chains": "Each structure included in the pNext chain must be defined at runtime by
either: a core version which is supported", "an extension which is enabled", or "a supported device extension in the
case of physical-device-level functionality added by the device extension". The extension's names go in
`VkDeviceCreateInfo`'s `ppEnabledExtensionNames`.
@end

**What was not run here**: no GPU drew a pixel with conservative rasterization for this course. What follows is
measured on the CPU, from the specification's words. On a GPU that offers the extension, Step 8's model is what its
pixels can be checked against.

## Step 3 · Measured: what each rule covers, on the CPU {background}

The same program counted, in double precision, the pixels each rule covers of Lesson 103's three triangles on its 32
by 32 grid. "Overestimate" here is the triangle clipped to the pixel's square with the square's sides included, so
that a pixel the triangle only touches counts:

@terminal renders/make.out 13-23

@figure counts

- **Touching counts.** Overestimation covers 5, 7 and 3 pixels more than Lesson 103's area test. Every one of the 15
  is a pixel whose corner or side a vertex or an edge only touches, listed by name in the output. Pixel (1, 2) of
  Step 1 is the first.
- **Growing.** Each 0.25 of a pixel added at each side of the square covered another 10 to 16 pixels of each
  triangle.
- **Underestimation** kept 52 of the ordinary triangle's pixels, and none of the needle's or the spike's: a thin
  triangle covers no pixel whole, however many it touches.

Last, the arithmetic. Step 8's model was run in float, in double, and exactly, on these triangles and on one more, the
near miss, (19, 7), (13.9, 7.9), (25.9, 27.7), whose long edge heads for pixel corners:

@terminal renders/make.out 35-48

The near miss's long edge passes six pixel corners by less than a millionth of a pixel. **Float** rounds those gaps
away: it covers 94 pixels where the exact count is 88. **Double** gave the exact pixels on all four triangles, both
modes. That is why Step 8 works in double: a coordinate times an edge's x or y needs up to about twice the 24 bits a
float keeps (arithmetic).

@details Deeper: growing the pixel is not growing the triangle
`primitiveOverestimationSize` is "the size in pixels the generating primitive is increased at each of its edges": the
device grows the triangle. Step 8's `grow` grows the pixel's square instead. The same program compared the two, and
small growths:

@terminal renders/make.out 24-34

Grown 0.01 a side, the counts are those of no growth. At 0.25, growing the pixel gives 56, 115 and 48; pushing each
edge out gives 56, 112 and 54. A level or upright edge [[moves]] the same either way. A slanted edge does not: growing
the square by 0.25 acts like [[moving]] an edge at 45 degrees out by 0.25 times the square root of 2, about 0.35
(arithmetic). At a sharp corner the pushed edges meet far away: the needle's corner (2, 3) goes to (-20.6, 1.1), off
the grid. `grow` stands in for a device's own growth, at the edges and at the corners, which no run here measured.
@end

@details Deeper: what a GPU does with a gap of a millionth of a pixel
A GPU first rounds every vertex to its subpixel grid: with 8 bits, steps of 1/256 of a pixel
([Lesson 25](lesson:25#step-2), Step 2). The extension's appendix speaks of triangles after "the rasterizer quantizes
them to the fixed-point pixel grid". A gap of a millionth of a pixel does not survive that rounding. So double is here
for the model to agree with exact arithmetic on the floats it is given. It does not predict what a GPU does with a
pixel whose answer hangs on a gap smaller than its grid. Double is not exact for every triangle either: on these four
it gave the exact pixels, and that is all this measured.
@end

## Step 4 · What the framework decides {background}

Four pieces, one per need that Steps 1 to 3 found:

| Piece | What it answers | Step |
|---|---|---|
| `QueryConservative` | what the device offers: the extension, then its properties, only with it | 6 |
| `ValidateConservative` | what is wrong with a mode, an extra size and a topology on that device, since the layer said nothing | 7 |
| `ConservativeState` | the structure a pipeline chains | 7 |
| `OverestimateCovers`, `UnderestimateCovers`, `CountCovered` | the pixels each mode covers, on the CPU, in double | 8 |

The check knows what the device offers, not what was enabled when the device was made: that stays the caller's.

# Part 2 · Where the code goes

## Step 5 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Rasterizer/ConservativeRasterization.cpp` (new) | the support; the rules and the state; the CPU model | 6 to 8 |

Conservative rasterization belongs to the Rasterizer module, the one that answers how primitives become pixels. The
file starts as frg/src/README.md shows: the module's `Pch.hpp`, then its own header,
`Rasterizer/ConservativeRasterization.hpp`. Its functions go inside the module's namespace, `FRG::Rasterizer`.

`ConservativeRasterization.hpp` is given, with `ConservativeSupport`. Run `TestEngine.bat 104` before writing
anything. All 5 tests wait:

@terminal sim/step-0.txt 4-17

# Part 3 · Build it

## Step 6 · What the device supports {quick sim=6} `ConservativeSupport QueryConservative(VkPhysicalDevice physical);`

`QueryConservative` says what a GPU offers of conservative rasterization, in a `ConservativeSupport` (given): whether
it has the extension, and seven of the extension's properties. It cannot fail.

Re-explained from [Lesson 100](lesson:100#step-9), Step 9: `vkEnumerateDeviceExtensionProperties`, called once for the
count and once for the list, gives the GPU's extensions. A property comes in an extension's structure put in the
`pNext` chain of a `VkPhysicalDeviceProperties2` ([Lesson 06](lesson:6#step-5), Step 5), filled by
`vkGetPhysicalDeviceProperties2`; each structure carries its own `sType`. [Lesson 78](lesson:78#step-7)'s
`QueryRobustness` has this shape, and compares names as taught there: `std::strcmp(a, b)` is 0 when two C strings
are equal. New here: the structure, `VkPhysicalDeviceConservativeRasterizationPropertiesEXT`.

With `device` an FRG device on the course's GPU:

```
ConservativeSupport s = QueryConservative(device.PhysicalHandle());
// s.extension: false; the three sizes 0, the four answers false
```

**The contract.** `extension` is true exactly when `VK_EXT_conservative_rasterization` is in the GPU's list. Only
then are the properties asked for: the three sizes copied as they are, and `primitiveUnderestimation`,
`conservativePointAndLineRasterization`, `degenerateTrianglesRasterized` and `fullyCoveredFragmentShaderInputVariable`
each true exactly when the GPU's field is `VK_TRUE`.

Without the extension the support stays as `ConservativeSupport{}` makes it: every field 0 or false, so it never
claims a growth or a mode the device does not have.

@details Deeper: what each field says
From the specification's description of the properties structure (Vulkan-Docs 1.4.357), shortened:

| Field | What it says |
|---|---|
| `primitiveOverestimationSize` | the size in pixels the device grows each edge of a primitive by, in overestimation |
| `maxExtraPrimitiveOverestimationSize` | the most extra size a pipeline may ask for on top; 0: none |
| `extraPrimitiveOverestimationSizeGranularity` | the step in which that extra size can be given; 0: the subpixel grid's smallest |
| `primitiveUnderestimation` | `UNDERESTIMATE` is supported, not only `OVERESTIMATE` |
| `conservativePointAndLineRasterization` | points and lines too, not only triangles |
| `degenerateTrianglesRasterized` | false: a triangle of zero area once its corners are rounded to the subpixel grid is culled |
| `fullyCoveredFragmentShaderInputVariable` | a fragment shader can read the built-in `FullyCoveredEXT`, true when the pixel is covered whole |

The structure has two more fields, `degenerateLinesRasterized` and `conservativeRasterizationPostDepthCoverage`: the
support keeps neither, and no step here uses them.
@end

@byhand
Q: The extension taken as found on the course's GPU: `extension` set to true where the list is searched. What does the support's test say?
A: It fails. The test lists the GPU's extensions itself, finds none of this name, and compares ("6 support: extension always found" in `renders/mutations.out`).
Q: Without the extension, `maxExtraPrimitiveOverestimationSize` set to 0.5 before returning?
A: The test fails: it checks every one of the seven fields is 0 or false ("6 support: a size without the extension").
Q: The name never compared, the properties asked for without the extension, or `degenerateTrianglesRasterized` not copied. What does the course's GPU show?
A: Nothing: it has no such extension, so every field reads 0 or false either way, the layer reports nothing, and all 5 tests pass (the three "(passes)" lines). On a GPU that lists the extension the test compares all seven fields with Vulkan's own answer (Step 9). Here: checked only by reading your code.

**Also required.** Each structure value-initialised (`{}`) with its `sType`. No validation error: the test listens to
the layer.

**Write** `QueryConservative`, the first function of the new `ConservativeRasterization.cpp`.

@mine

@seen One of the 5: the support.

## Step 7 · The rules, and the state {quick sim=7} `std::vector<std::string> ValidateConservative(const ConservativeSupport& support, VkConservativeRasterizationModeEXT mode, float extraSize, VkPrimitiveTopology topology);   VkPipelineRasterizationConservativeStateCreateInfoEXT ConservativeState(VkConservativeRasterizationModeEXT mode, float extraSize) noexcept;`

`ValidateConservative` says what is wrong with drawing `topology` in `mode` with an extra size of `extraSize`, on a
device that supports what `support` says: one sentence for each rule broken, none when nothing is. Step 2 is why:
the layer said nothing. `ConservativeState` makes the structure a pipeline chains. Neither calls Vulkan.

Two rules carry VUIDs. **01769** holds the extra size to 0 to `maxExtraPrimitiveOverestimationSize`, both ends
included, with no condition on the mode. **08892** forbids conservative rasterization of points and lines on a device
without `conservativePointAndLineRasterization`. The specification sorts topologies into classes: `POINT_LIST` is the
point class; `LINE_LIST`, `LINE_STRIP` and the two with adjacency are the line class.

A **NaN**, "not a number", met in [Lesson 06](lesson:6#step-15), Step 15, is a float such as `std::nanf("")`. Every
comparison with a NaN is false: `x < 0` and `x > 1` are both false for it.

```
ConservativeSupport none;                       // a device that offers nothing: every field 0 or false
std::vector<std::string> p = ValidateConservative(none, VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT, 0.0f,
                                                  VK_PRIMITIVE_TOPOLOGY_LINE_LIST);
// p: 3 problems, one naming VK_EXT_conservative_rasterization, one primitiveUnderestimation, one 08892
ConservativeSupport some = none;
some.extension = true;
some.maxExtraPrimitiveOverestimationSize = 0.75f;
p = ValidateConservative(some, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.8f,
                         VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
// p: "an extra size of 0.800000, outside 0 to 0.750000 (VUID-VkPipelineRasterizationConservativeStateCreateInfoEXT-extraPrimitiveOverestimationSize-01769)"
VkPipelineRasterizationConservativeStateCreateInfoEXT state =
    ConservativeState(VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.5f);
// state: sType ..._CONSERVATIVE_STATE_CREATE_INFO_EXT, pNext null, flags 0, OVERESTIMATE, 0.5
```

**The contract.** `DISABLED` gives no problems, whatever else is passed. Otherwise every rule broken adds its own
problem and none stops the others:

- without the extension, one naming `VK_EXT_conservative_rasterization`;
- an extra size not both at least 0 and at most the maximum, one containing "01769", in the trace's words;
- `UNDERESTIMATE` without `primitiveUnderestimation`, one containing "underestimation" and that property's name;
- a point or line topology without `conservativePointAndLineRasterization`, one containing that name and "08892".

`ConservativeState` sets the `sType`, the mode and the extra size as given, with `pNext` null and `flags` 0.

More cases, on the tests' device that offers everything with a maximum of 0.75 unless the row says otherwise:

| The call | Problems | Why |
|---|---|---|
| `none`, `DISABLED`, 9, `POINT_LIST` | none | nothing conservative is asked, so nothing the device lacks matters |
| `OVERESTIMATE`, 0 or 0.75 | none | both ends are in range |
| `OVERESTIMATE`, -0.25 | 01769 | below 0 |
| `OVERESTIMATE`, NaN | 01769 | a NaN is not "at least 0 and at most 0.75" |
| `UNDERESTIMATE`, 5 | 01769 | underestimation ignores the size, but 01769 has no condition on the mode |
| `UNDERESTIMATE`, 0, the device without `primitiveUnderestimation` | underestimation | the device offers only overestimation |
| `POINT_LIST`, `LINE_LIST`, `LINE_STRIP` or either with adjacency, the device without points and lines | 08892 | the point and line classes |
| `TRIANGLE_FAN`, the same device | none | the triangle class |

The tests read only these words, not the order of the problems, and not the rest of the first one's sentence.

@byhand
Q: A version that returns the list as soon as it adds the extension's problem. What does the trace's first call give?
A: 1 problem where there should be 3: the test counts three and fails ("7 rules: extension problem returns early" in `renders/mutations.out`).
Q: The range asked as "below 0, or above the maximum?". Which row of the table changes?
A: The NaN row: no problem. Both comparisons are false for a NaN, so it passes. The test fails ("7 rules: NaN let through").
Q: The range checked only in `OVERESTIMATE`?
A: The `UNDERESTIMATE`, 5 row gives nothing. The test fails ("7 rules: extra size only in OVERESTIMATE").
Q: `DISABLED` not returned early. What does the first row give?
A: 3 problems: the extension, 01769 (9 is above the maximum 0) and 08892. The test expects none ("7 rules: disabled checked").
Q: `ConservativeState` defined without `noexcept`?
A: {os|It does not build.|GCC builds it with a warning, "has a different exception specifier", and all 5 tests pass (`renders/mutations.out`, "7 state: noexcept dropped"). clang and MSVC refuse it.} MSVC 19.51 says "error C2382: 'FRG::Rasterizer::ConservativeState': redefinition; different exception specifications"{os| (`renders/mutations.out`: "(does not build)")|}.

**Also required.** A `ConservativeState` value-initialised (`{}`), so `pNext` and `flags` are zero: a test checks
them, but memory left uninitialised may hold zero by chance, so this is checked only by reading.

**Write** `ValidateConservative` and `ConservativeState`.

@details Need a reminder? std::to_string
`std::to_string(0.8f)` turns a number into text, a `float` with six decimals: `"0.800000"`. `+` joins
`std::string`s, and a `std::string` with a quoted text.
@end

@mine

@seen Three of the 5 now: the rules and the state.

## Step 8 · A CPU model of both modes {think sim=8} `bool OverestimateCovers(std::span<const float, 6> triangle, uint32_t x, uint32_t y, float grow = 0.0f) noexcept;   bool UnderestimateCovers(std::span<const float, 6> triangle, uint32_t x, uint32_t y) noexcept;   uint32_t CountCovered(std::span<const float, 6> triangle, uint32_t width, uint32_t height, VkConservativeRasterizationModeEXT mode, float grow = 0.0f) noexcept;`

Three functions that say, on the CPU, what each mode covers, so that a GPU's pixels can be checked against them. The
triangle is six numbers, x0, y0, x1, y1, x2, y2, in pixels; pixel (x, y) is the square from (x, y) to (x + 1, y + 1).

**Overestimation: separating [[axes]].** Re-explained from [Lesson 103](lesson:103#step-1), Step 1: two convex shapes
share no point exactly when some [[axis]] separates them, a gap between their shadows on it. For a triangle and a
square, five [[axes]] are enough: x, y, and the normals of the triangle's three edges, worked out in
[Lesson 103](lesson:103#step-8), Step 8. New here: a touch is covered, so only a real gap separates.

@figure touch

**Underestimation: four corners.** A triangle is convex. What must hold of the pixel's four corners for it to hold
the whole square? Re-explained from [Lesson 25](lesson:25#step-3), Step 3: the edge function of an edge from a to b
at a point q is the cross product of b - a with q - a. It is 0 on the edge's line, and its sign says which side q is
on. A triangle's corners may go round either way, which the warm-up's fixit 103a was about.

```
const std::array<float, 6> needle{2.0f, 3.0f, 29.0f, 5.0f, 29.0f, 5.6f};   // Lesson 103's needle
bool touch = OverestimateCovers(needle, 1u, 2u);   // touch: true, its corner (2, 3) is the pixel's corner
bool grown = OverestimateCovers(needle, 1u, 2u, 0.25f);   // grown: true
bool whole = UnderestimateCovers(needle, 2u, 3u);   // whole: false, the needle is at most 0.6 of a pixel high
uint32_t n = CountCovered(needle, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT);   // n: 43
n = CountCovered(needle, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.25f);   // n: 56
```

**The contract.** `OverestimateCovers` is true when no [[axis]] of the five separates the triangle from the square. The
square is pixel (x, y) grown by `grow` at each side, from (x - grow, y - grow) to (x + 1 + grow, y + 1 + grow).
`UnderestimateCovers` is true when all four corners of the pixel are inside, a corner on an edge counting as inside.
`CountCovered` asks the mode's function once for each pixel with x below `width` and y below `height`, and gives 0 for
`DISABLED`, which this model does not cover.

More cases, all of them Step 3's counts on the 32 by 32 grid unless the row says otherwise:

| The call | Result | Why |
|---|---|---|
| overestimate: the triangle, the spike | 103, 32 | touches count |
| overestimate grown 0.25: the triangle, the spike | 115, 48 | a square grown 0.25 a side reaches more pixels (Step 3) |
| overestimate grown 0.5: the needle, the triangle, the spike | 71, 130, 58 | grown further, more again |
| `OverestimateCovers` on the spike, pixels (16, 13) and (0, 0) | true, false | (16, 13) touched only at the spike's corner (17, 14) |
| underestimate: the needle, the triangle, the spike | 0, 52, 0 | a thin triangle holds no pixel whole |
| underestimate: the triangle with two corners swapped | 52 | either way round |
| `UnderestimateCovers`, triangle (0, 0), (4, 0), (0, 4), pixels (0, 0), (1, 1), (2, 2) | true, true, false | three corners of (0, 0), and (2, 2) of (1, 1), lie on edges |
| the near miss: pixel (20, 9); overestimate; underestimate | false; 88; 26 | the exact counts (Step 3) |
| the triangle on a 15 by 15 grid: overestimate, underestimate | 34, 15 | the grid cuts the triangle |
| `DISABLED`, the triangle | 0 | the model covers only the two modes |

And every pixel underestimation covers, overestimation covers too.

@byhand
Q: `<=` in place of `<` where the shadows are compared. What do the needle, the triangle and the spike give?
A: 38, 96 and 29: Lesson 103's area counts. Every touch is taken for a gap ("8 over: touching separates" in `renders/mutations.out`).
Q: The corners tested with one sign only: all three edge functions at least 0. What do the triangle, the triangle with two corners swapped, and the near miss give underestimated?
A: 52, 0 and 0. The swapped triangle and the near miss go round the other way. Both model tests fail ("8 under: one winding").
Q: A corner on an edge counted as outside?
A: Pixels (0, 0) and (1, 1) of the triangle (0, 0), (4, 0), (0, 4) are no longer covered, and the ordinary triangle gives 50 ("8 under: edges excluded").
Q: Only the pixel's centre tested for underestimation?
A: 7 for the needle and 76 for the triangle: the centre rule of Step 3, not underestimation ("8 under: centre only").
Q: The edges' normals left out, or the square's two [[axes]] left out?
A: Without the normals, the needle gives 116 and the spike 240: their bounding boxes. Without x and y, the needle still gives 43 but the spike 45. Each is caught ("8 over: edge normals skipped", "8 over: square [[axes]] skipped").
Q: The grid loops written with `<=`. What does the 15 by 15 row give?
A: 43 and 22: a 16 by 16 grid ("8 count: grid one too large").

**Also required.** The arithmetic in double, the square's corners included: on the near miss float covers 94 pixels
(Step 3), and the test expects 88 ("8 model: float not double"). All three `noexcept`, as the header declares them:
without it {os|`CountCovered` does not build ("8 count: noexcept dropped (does not build)")|GCC builds `CountCovered` with a warning, and every test passes ("8 count: noexcept dropped"); clang and MSVC refuse it}.

**Write** `OverestimateCovers`, `UnderestimateCovers` and `CountCovered`.

@details Need a reminder? std::span with a size
`std::span<const float, 6>` is a [[view]] of exactly six `float`s that someone else owns: `t[0]` to `t[5]`, read-only. A
`std::array<float, 6>` converts to it by itself, as the trace's `needle` does.
@end

@nudge
On one [[axis]], put the triangle's three corners and the square's four through the same dot product. Which of
those numbers say where each shadow starts and ends?

@nudge
On the x [[axis]], the needle's shadow starts at 2 and pixel (1, 2)'s ends at 2. Is that a gap, and which comparison
says so?

@nudge
What is the edge function at a corner that lies on the edge, and must that corner count as inside?

@nudge
A triangle whose corners go round the other way turns every edge function's sign. What must the three signs have in
common for a corner to be inside?

@mine

@seen All 5 pass.

# Run the tests

## Step 9 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 104
REM this lesson and every one before it
TestEngine.bat 104 upto
```

@tests
The support is what Vulkan reports for it | support
Overestimation covers every pixel a triangle touches, edges and corners included | overestimate
Underestimation covers only pixels inside the triangle whole | underestimate
Each rule of conservative rasterization's state is reported | the rules
The state carries the mode and the extra size | the state

**Done when** all 5 pass, and `TestEngine.bat 104 upto` passes too. The support's test needs a GPU, and runs on any
GPU, lavapipe included.

**What the tests do not pin**: Step 6 on a device with the extension (on yours, test 1 compares all seven fields;
that run was not made here); whether the extension was enabled when the device was made, which `ValidateConservative`
is not told; the order of Step 7's problems; how a device grows a triangle (Step 3); and points or lines that a
geometry, tessellation or mesh shader makes, or a polygon mode of lines or points: only the topology is given. For the
same reason the check refuses lines that a geometry shader turns into triangles, which 08892 allows, since it judges
"the effective rasterization input topology".

@details Deeper: what these tests catch
Of 31 small changes to the [[reference]] FRG's code for this lesson, 26 were caught by these tests
(`renders/mutations.py`, `renders/mutations.out`). Two {os|do not build|build with a warning from GCC and pass every test, though clang and MSVC refuse them}:
`noexcept` left out of `ConservativeState` and of `CountCovered`. The three {os|missed|others missed} need a GPU with the extension
(Step 6, By hand): the extension never found, its properties read without it, and `degenerateTrianglesRasterized`
not copied all leave the support reading 0 or false here.
@end

@box At work
Conservative rasterization is what voxelizers use so that a thin triangle leaves no holes, and what occlusion and
light-binning passes use to mark every tile a triangle could touch. On a device with the extension, check it so: draw,
read back, and compare pixel by pixel with Step 8's model. Where the device's
`primitiveOverestimationSize` is not 0, `grow` is only near the device's own growth (Step 3), so pixels near the edges
may differ without either being wrong. The same holds for a pixel an edge passes within the GPU's subpixel step: the
GPU decides it after rounding the vertices to its grid, and the model decides it from the floats.
@end

# Where this shows up next

- [Lesson 105](lesson:105) is coverage and sample masks. Its warm-up, fixit 104a, returns to Step 8's comparison: a
  touch taken for a gap. No later lesson builds on `ConservativeRasterization.hpp`.
