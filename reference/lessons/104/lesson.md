lesson: 104
title: Conservative rasterisation, enabled
emoji: 🔲
kind: Engine
time: about ninety minutes: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 103, about ten minutes. A colleague's overlap test covers 96 pixels for a triangle and none for
its mirror image. Before you open a hint, say what mirroring a triangle does to the order its corners go round in.

@fixit 103a

# Before you start

@outcome
The rasterizer itself covering every pixel a triangle touches, or only the pixels it covers whole:
`VK_EXT_conservative_rasterization`. The course's GPU does not offer it, so this lesson measures what can be measured
here, and says plainly what cannot: what the device and the layer say, and, on the CPU, what each mode covers of Lesson
103's triangles. Then `ConservativeRasterization.cpp`: what the device supports, the rules of the state as a check, the
state, and a CPU model of both modes to check a GPU's pixels against.

**Time:** about ninety minutes: ten minutes of warm-up, thirty of reading with measurements, then three steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Three rules for one pixel {background}

@figure modes

The rasterizer normally covers a pixel when its centre is inside the triangle (Lesson 25). Lesson 103 needed every
pixel a triangle overlaps, for light binning, voxels and occlusion tests, and wrote the test in its shaders. The
extension asks the rasterizer instead, in one of two modes. In the words of the extension's own description, an
appendix of the specification (Vulkan-Docs 1.4.357, the edition every quotation in this lesson is from):

- **Overestimation**: "if any part of the primitive, including its edges, covers any part of the rectangular pixel
  area, including its sides, then a fragment is generated with all coverage samples turned on". A device may grow the
  primitive further, by up to its `primitiveOverestimationSize` at each edge, and a pipeline may ask for more, up to
  `maxExtraPrimitiveOverestimationSize`.
- **Underestimation**: "fragments are only generated if the rectangular pixel area is fully covered by the generating
  primitive". A device offers it only with `primitiveUnderestimation`.

The mode goes in a `VkPipelineRasterizationConservativeStateCreateInfoEXT`, chained to the pipeline's rasterization
state.

## Step 2 · Measured: the course's GPU, and the layer {background}

What the course's GPU offers, and a pipeline made with the structure chained on a device made without the extension
(`renders/measure104.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`). Before that, a
control: the same pipeline without the structure, with a line width of 2 and the `wideLines` feature not enabled, a
mistake the layer must report. If it does, the layer is listening, and its silence afterwards means something:

@terminal renders/make.out 1-12

- **The extension**: the course's GPU offers 161 device extensions, and not this one. The course's GPU is lavapipe
  (llvmpipe, a software GPU; Vulkan 1.4.318).
- **Who listened**: the validation layer, version 1.4.357, through the measuring program's own messenger. That
  messenger takes errors and warnings, of the validation, general and performance types, and returns `VK_FALSE`: the
  layer reports, and the call still goes on to the driver.
- **The control**: the layer reported the line width (VUID 00749), so it was listening.
- **The structure**: the layer said nothing, error or warning, of a structure from an extension the device was made
  without, and the driver made the pipeline. Nothing was drawn with it, so nothing here says whether the driver used
  the state or ignored it.

The program was run again with only the layer swapped for the system's older one, version 1.3.275
(`bash make.sh 1.3.275`, into `renders/make-1.3.275.out`). Every line is the same but the one that names the layer:
the control reported, and the structure not.

That pipeline is not valid Vulkan, though nothing said so. The specification's rule for every `pNext` chain ("Valid
Usage for Structure Pointer Chains"): "Each structure included in the pNext chain must be defined at runtime by either:
a core version which is supported", "an extension which is enabled", or "a supported device extension in the case of
physical-device-level functionality added by the device extension". The conservative state is none of the three on
this device. And the middle one says enabled, not offered: on a GPU that does list the extension, its name must also
be among the extensions given when the device is made (`VkDeviceCreateInfo`'s `ppEnabledExtensionNames`) before the
structure may be chained.

So code that asks for conservative rasterization must check the extension itself. A later layer may report it;
neither of these two does.

**What was not run here**: no GPU drew a pixel with conservative rasterization for this course. What follows is
measured on the CPU, from the specification's words; on a GPU that offers the extension, the model of Step 8 is what
its pixels can be checked against.

## Step 3 · Measured: what each rule covers, on the CPU {background}

Lesson 103's three triangles on its 32 x 32 grid, in double: Lesson 103's clipping, which kept a pixel when what was
left of the triangle in it had an area; then the triangle clipped to the pixel with the boundaries included, so that a
pixel it only touches is kept; the same with the pixel grown by 0.25 and 0.5 at each side; the whole pixel inside; and
the pixel's centre inside:

@terminal renders/make.out 13-23

@figure counts

- **Touching counts**: overestimation, as worded, covered 5, 7 and 3 pixels more than Lesson 103's area test. Every one
  of the 15 is a pixel whose corner or side a vertex or an edge only touches: the needle's first vertex, (2, 3), is the
  corner of four pixels, and touches three of them only there (Step 8's figure draws them).
- **Growing**: each 0.25 of a pixel added at each side covered another 10 to 16 pixels of each triangle here.
- **Underestimation** kept 52 of the ordinary triangle's pixels, and none of the needle's or the spike's: a thin
  triangle covers no pixel whole, however many it touches.
- **The centre**: 7, 76 and 0, what Lesson 103 measured the course's rasterizer drawing.

Growing needed a closer look, in two ways: a small growth, and the growth as the specification words it.
`primitiveOverestimationSize` is "the size in pixels the generating primitive is increased at each of its edges": the
triangle grows, where the measurement above grew the pixel. So the same triangles, the pixel grown by less, and then
each edge of the triangle pushed out instead, the pushed edges extended until they meet:

@terminal renders/make.out 24-34

- **A small growth adds nothing**: grown 0.01 a side, the counts are those of no growth, 43, 103 and 32. Grown 0.0625,
  a sixteenth, they are 2, 1 and 4 more. A device whose `primitiveOverestimationSize` is not 0 covers at least the
  pixels the specification's words cover, and more once the growth reaches a pixel the triangle did not touch.
- **Growing the pixel is not growing the triangle**: at 0.25, 56, 115 and 48 against 56, 112 and 54. The needle's two
  counts are equal, and its pixels are not: four differ, (0, 2) and (0, 3) covered only by the pushed edges, and
  (19, 3) and (19, 5) only by the grown pixel. A level or
  upright edge [[moves]] the same either way. A slanted edge does not: growing the pixel by 0.25 acts as if the edge
  [[moved]] out by up to 0.35, 0.25 times the square root of 2, for an edge at 45 degrees, where pushing it [[moves]] it 0.25.
  And at a sharp corner the pushed edges meet far away: the needle's corner,
  (2, 3), [[moves]] to (-20.6, 1.1), off the grid.
- **What a device does was not measured**: how a device that has the extension grows a triangle, and what it does at
  the corners, nothing here shows. Step 8's `grow` grows the pixel: it stands in for a device's growth, and is not it.

Last, the arithmetic. Step 8's model on these triangles, and on one more, the near miss, (19, 7), (13.9, 7.9),
(25.9, 27.7), whose long edge heads for pixel corners: in float, in double, and exact. Exact means every coordinate
counted in whole numbers of 2^-21 pixel, which these floats are, so that every product is a whole number in 64 bits:

@terminal renders/make.out 35-48

- **Double**: the same pixels as exact, all four triangles, both modes.
- **Float**: right on Lesson 103's three, wrong on the near miss. Its long edge passes six pixel corners by less than a
  millionth of a pixel. A float keeps 24 bits; a coordinate times an edge's x or y needs up to about twice that. Float
  rounds the gap away: it covers six pixels the triangle does not touch, and takes one pixel for covered whole that is
  not.
- **Double is not exact for every triangle** either: on these four it gave the exact pixels, and that is all this
  measured.
- **A GPU does not see such gaps at all**: it first rounds every vertex to its subpixel grid, steps of 1/256 of a
  pixel with 8 bits ([Lesson 25](lesson:25#step-2), Step 2), and the extension's description speaks of triangles
  after "the rasterizer quantizes them to the fixed-point pixel grid". A gap of a millionth of a pixel does not
  survive that rounding. So double is here for the model to agree with exact arithmetic on the floats it is given. It
  does not predict what a GPU does with a pixel whose answer hangs on a gap smaller than the GPU's grid.

## Step 4 · What the framework decides {background}

- **Ask first**: the extension, and only with it, seven of its nine properties (Step 6 names the two left out): among
  them the base growth, the extra a pipeline may ask for, underestimation, and points and lines.
- **Check the state itself**, since Step 2 showed layers 1.4.357 and 1.3.275 and the driver letting it through on a device without
  the extension: the extension, the extra size's range (01769), underestimation, points and lines (08892). The check
  knows what the device offers, not what was enabled when the device was made: that stays the caller's (Step 7).
- **The state**, made in one place. Only overestimation uses the extra size, but in every mode it must be in range
  (01769 has no condition on the mode).
- **A CPU model of both modes**, in double: overestimation by separating axes, a touch counting as covered;
  underestimation by all four corners inside, a corner on an edge counting as inside. Step 3's counts are what it must
  give, and what a GPU's pixels can be compared with.

# Part 2 · Where the code goes

## Step 5 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Rasterizer/ConservativeRasterization.cpp` (new) | the support; the rules and the state; the CPU model | 6 to 8 |

Conservative rasterization belongs to the Rasterizer module, the one that answers how primitives become pixels. The
file starts as frg/src/README.md shows: the module's `Pch.hpp`, then its own header,
`Rasterizer/ConservativeRasterization.hpp`. Its functions go inside the module's namespace, `FRG::Rasterizer`. It needs
no `using namespace` line: it uses Vulkan's types and the standard library's, and no other module's.

`ConservativeRasterization.hpp` is given, with `ConservativeSupport`. Run `TestEngine.bat 104` (Linux:
`./TestEngine.sh 104`) before writing anything. All 5 tests wait:

@terminal sim/step-0.txt 3-16

# Part 3 · Build it

## Step 6 · What the device supports {quick} `ConservativeSupport QueryConservative(VkPhysicalDevice physical);`

@job
`QueryConservative` reports what a physical device offers of conservative rasterization: whether it has
`VK_EXT_conservative_rasterization`, and, only then, seven of the extension's nine properties, copied into a
`ConservativeSupport`: the three sizes (the base growth, the most extra growth a pipeline may ask for, and the step of
that extra growth) and four yes-or-no answers. The two it leaves out are `degenerateLinesRasterized` (whether a line
that rounds to zero length is still drawn) and `conservativeRasterizationPostDepthCoverage` (whether the mode works
together with a fragment shader's post-depth-coverage execution mode): `ConservativeSupport` has no field for them, and nothing in this lesson reads
them. It cannot fail: a device without the extension answers with every field
0 or false. It is the first function of the new file `frg/src/Rasterizer/ConservativeRasterization.cpp`.

@idea
1. **Which extensions the GPU has.** `vkEnumerateDeviceExtensionProperties` answers in two calls: given no list, it
   gives the count; given a list of that many `VkExtensionProperties`, it fills it. Lesson 10's
   `DescribePhysicalDevice` listed a GPU's extensions this way ([Lesson 10](lesson:10#step-27), Step 27), and Lesson
   74's `QueryHeapBudgets` looked for its own extension in the list ([Lesson 74](lesson:74#step-10), Step 10). This
   question comes first for a reason: the properties live in a structure that belongs to the extension, and the
   specification forbids a device extension's structures with a GPU that does not list the extension (the rule
   below quotes it).
2. **Find it by name.** Each entry's name is compared with `VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME` by
   `std::strcmp`, which returns 0 when the two texts are the same. The course's GPU does not list it (Step 2), so on it
   the next station is the whole answer.
3. **Without it, stop.** A `ConservativeSupport` made with no arguments already says "none of it": the header gives
   every field 0 or false. Returned as it is, it never claims a growth, or a mode, the device does not have.
4. **With it, one more question.** The properties come in a
   `VkPhysicalDeviceConservativeRasterizationPropertiesEXT`, chained in the `pNext` of a `VkPhysicalDeviceProperties2`
   (the `pNext` chain, [Lesson 06](lesson:6#step-5), Step 5);
   `vkGetPhysicalDeviceProperties2` fills both and returns nothing. [Lesson 78](lesson:78#step-7)'s `QueryRobustness`
   has this shape: it returns what a GPU offers of robust access, the extension asked for first and its structures
   only then.
5. **Seven fields across, of the structure's nine.** The three sizes are `float`s, copied as they are. The four answers are each a `VkBool32`, a
   32-bit `VK_TRUE` or `VK_FALSE`; compared with `VK_TRUE`, each becomes the `bool` the structure holds.

@plan
1. In `ConservativeRasterization.cpp`, `QueryConservative`: start from a `ConservativeSupport` made with no arguments,
   every field 0 or false.
2. Ask `vkEnumerateDeviceExtensionProperties` for the number of the GPU's extensions, then for the list itself, into
   that many `VkExtensionProperties`.
3. If any entry's name is `VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME`, set the support's `extension` to true.
4. Without the extension, return the support as it is.
5. Otherwise give a `VkPhysicalDeviceConservativeRasterizationPropertiesEXT`, with its `sType`, as the `pNext` of a
   `VkPhysicalDeviceProperties2`, with its own `sType`, to `vkGetPhysicalDeviceProperties2`.
6. Copy `primitiveOverestimationSize`, `maxExtraPrimitiveOverestimationSize` and
   `extraPrimitiveOverestimationSizeGranularity` as they are. Set `primitiveUnderestimation`,
   `conservativePointAndLineRasterization`, `degenerateTrianglesRasterized` and
   `fullyCoveredFragmentShaderInputVariable` each to whether the device's field of that name is `VK_TRUE`. Return the
   support.

@rules
`extension` is true exactly when `VK_EXT_conservative_rasterization` is in the GPU's list of extensions | the header: `extension` is "the device has VK_EXT_conservative_rasterization", and everything else hangs on it. The test lists the GPU's extensions itself and compares. The course's GPU does not have it, so an extension never found passes every test here (`renders/mutations.out`): finding it when it is there is checked only by reading it here. On a GPU that lists the extension, as Lesson 103's Step 1 says your AMD Radeon RX 9070 XT does, the same test compares the two and would fail; that was not run here. Its absence is tested: the extension taken as found on the course's GPU is caught (`renders/mutations.out`).
the properties structure goes into the query only when the GPU has the extension | the header: "the properties are asked for only when it has the extension"; the specification: "Physical-device-level functionality or behavior added by a device extension to the API must not be used unless the conditions described in Extending Physical Device From Device Extensions are met", and that section's condition is that the functionality "can be used with a physical device if the corresponding extension is enumerated by `vkEnumerateDeviceExtensionProperties` for that physical device". The test watches the validation layer and fails on any error it reports. On the course's GPU, asking anyway passed every test (`renders/mutations.out`): checked only by reading it.
without the extension, all seven fields stay 0 or false | the header: "all 0 or false without the extension", never a limit the device does not have. The test checks every one of the seven on the course's GPU; a size set without the extension is caught (`renders/mutations.out`).
with it, the three sizes as the GPU reports them, and the four answers `true` exactly when the GPU's field is `VK_TRUE` | the header: "What the device supports of conservative rasterization: its properties". Step 3: the base growth changes what overestimation covers, and Step 7 checks the extra size against the maximum. The test asks Vulkan for the same structure and compares each field, but that branch runs only on a GPU with the extension: here `degenerateTrianglesRasterized` left uncopied passes too (`renders/mutations.out`), so on the course's GPU this rule is checked only by reading it. On a GPU with the extension (yours, by Lesson 103's Step 1) the test compares all seven fields; that was not run here.

@checks

@hint
`vkEnumerateDeviceExtensionProperties` is called twice, for the count and then for the list; `std::strcmp` against
`VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME` finds it. The properties: a
`VkPhysicalDeviceConservativeRasterizationPropertiesEXT` in the `pNext` of a `VkPhysicalDeviceProperties2`, given to
`vkGetPhysicalDeviceProperties2`. Each structure needs its `sType`, and each yes-or-no property comes back as a
`VkBool32`: compare it with `VK_TRUE`. Lesson 78's `QueryRobustness` has the same shape.

@pseudo
support = ConservativeSupport{}           (every field 0 or false)
list the device's extensions (count, then the list)
support.extension = VK_EXT_conservative_rasterization is among them
if not support.extension: return support
props = { sType of the conservative rasterization properties }
p2 = { sType of VkPhysicalDeviceProperties2, pNext = &props }
vkGetPhysicalDeviceProperties2(physical, &p2)
copy primitiveOverestimationSize, maxExtraPrimitiveOverestimationSize,
     extraPrimitiveOverestimationSizeGranularity as they are
copy primitiveUnderestimation, conservativePointAndLineRasterization,
     degenerateTrianglesRasterized,
     fullyCoveredFragmentShaderInputVariable as (field == VK_TRUE)
return support

@mine

@seen

## Step 7 · The rules, and the state {quick} `std::vector<std::string> ValidateConservative(const ConservativeSupport& support, VkConservativeRasterizationModeEXT mode, float extraSize, VkPrimitiveTopology topology);   VkPipelineRasterizationConservativeStateCreateInfoEXT ConservativeState(VkConservativeRasterizationModeEXT mode, float extraSize) noexcept;`

@job
`ValidateConservative` says what is wrong with drawing `topology` in `mode` with an extra size of `extraSize` on a
device that supports what `support` says: one sentence for each rule broken, and an empty list when nothing is.
`ConservativeState` makes the structure a pipeline chains to its rasterization state to ask for `mode` and
`extraSize`. Neither calls Vulkan, and neither returns an error.

@idea
1. **Why the check exists.** Step 2 measured layers 1.4.357 and 1.3.275 saying nothing of the structure chained on a
   device without the extension, and the driver making the pipeline. Nothing else said it, so this function does. What it knows of
   the device comes from Step 6: `QueryConservative` returns a `ConservativeSupport`, which holds every answer the
   questions below need. One thing it cannot know: `extension` says the GPU offers the extension, and the
   specification needs it enabled on the device too (Step 2's `pNext` rule). Whoever makes the device must have
   passed the extension's name; nothing in this check sees whether they did.
2. **`DISABLED` first.** With nothing conservative asked, nothing the device lacks matters: the empty list goes back at
   once. A structure chained anyway with `DISABLED` is still bound by the extra size's rule, 01769, which this early
   return does not look at: pass 0 then.
3. **Four questions, every one asked.** Does the device have the extension; is the extra size in its range; can the
   device underestimate, if that is the mode; can it rasterize points and lines conservatively, if the topology is
   one. They do not depend on one another, so each "no" adds its own sentence and the next question is still asked: a
   pipeline with three things wrong needs three fixes, and stopping at the first hides two. Their order is free; this
   lesson follows the header's list.
4. **The range, in every mode, and safe from NaN.** 01769 holds the extra size to 0 to the device's maximum with no
   condition on the mode: `UNDERESTIMATE` ignores the size, yet a structure holding 5 still breaks the rule. The trap
   is NaN, which compares false with everything: asked as "below 0, or above the maximum?", a NaN says no to both and
   passes; asked as "not (at least 0, and at most the maximum)?", it is refused.
5. **Points and lines, by the topology's class.** The specification sorts topologies into classes: `POINT_LIST` is the
   point class; `LINE_LIST`, `LINE_STRIP` and the two with adjacency are the line class. Rule 08892 forbids
   conservative rasterization of the point and line classes on a device without
   `conservativePointAndLineRasterization`. The function is given the topology and nothing else, so the topology is
   what it judges: what a geometry, tessellation or mesh shader makes of it, and a polygon mode of lines or points,
   it cannot see. That cuts both ways. It misses points or lines made after the topology. And it refuses a pipeline
   the specification allows: `LINE_LIST` into a geometry shader that outputs triangle strips, the polygon mode left at
   fill, is in the triangle class by the time it is rasterized (08892 judges "the effective rasterization input
   topology"), yet this check sees `LINE_LIST` and reports it. The header says so too.
6. **The state: a plain translation.** A structure with every field zero, then its `sType`, the mode and the extra
   size, as given. The check above is what keeps a wrong one from being made.

@plan
1. In `ValidateConservative`: start an empty list of problems. If the mode is
   `VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT`, return it at once.
2. If the support's `extension` is false, add
   `"the device lacks VK_EXT_conservative_rasterization; layer 1.3.275 does not say so"`. The sentence names the
   layer the course first measured; 1.4.357 does not say so either (Step 2).
3. If the extra size is not both at least 0 and at most the support's `maxExtraPrimitiveOverestimationSize`, add one
   problem made of `"an extra size of "`, the size turned into text by `std::to_string`, `", outside 0 to "`, the
   maximum by `std::to_string`, and
   `" (VUID-VkPipelineRasterizationConservativeStateCreateInfoEXT-extraPrimitiveOverestimationSize-01769)"`. Ask it in
   exactly that form, "not both", whatever the mode, so that a NaN fails it.
4. If the mode is `VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT` and the support's `primitiveUnderestimation`
   is false, add `"underestimation, which the device does not support (primitiveUnderestimation)"`.
5. If the topology is `VK_PRIMITIVE_TOPOLOGY_POINT_LIST`, `VK_PRIMITIVE_TOPOLOGY_LINE_LIST`,
   `VK_PRIMITIVE_TOPOLOGY_LINE_STRIP`, `VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY` or
   `VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY`, and the support's `conservativePointAndLineRasterization` is
   false, add
   `"points or lines, which the device rasterizes conservatively only with conservativePointAndLineRasterization (VUID-VkGraphicsPipelineCreateInfo-conservativePointAndLineRasterization-08892)"`.
6. Return the list.
7. `ConservativeState`, `noexcept` as the header declares it: make a
   `VkPipelineRasterizationConservativeStateCreateInfoEXT` with every field zero; set its `sType` to
   `VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_CONSERVATIVE_STATE_CREATE_INFO_EXT`, its `conservativeRasterizationMode` to
   the mode and its `extraPrimitiveOverestimationSize` to the extra size; return it.

@rules
`DISABLED` gives no problems at all, whatever else is passed | the header: "Nothing at all for VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT": nothing conservative is asked of the device, so nothing it lacks matters. The test passes a device with nothing, an extra size of 9 and `POINT_LIST`, and expects an empty list; checking on past `DISABLED` is caught (`renders/mutations.out`).
every rule broken is its own problem, and none stops the others | the header lists them as separate problems; a pipeline with three things wrong needs three fixes. The test breaks three rules at once (a device with nothing, `UNDERESTIMATE`, `LINE_LIST`) and counts exactly three; returning after the extension's problem is caught (`renders/mutations.out`). No test reads the order of the problems.
without the extension, a problem that names `VK_EXT_conservative_rasterization` | the header's first problem: the framework checks it itself (Step 2). The test reads only that name, not the layer's version in the rest of the sentence; leaving the check out is caught (`renders/mutations.out`). `extension` means offered by the GPU; that the device was made with the extension enabled, which the specification also needs (Step 2), is the caller's to see to, and no test here checks it.
in every mode but `DISABLED`, an extra size outside 0 to `maxExtraPrimitiveOverestimationSize`, both ends included, is a problem containing "01769" | `VUID-VkPipelineRasterizationConservativeStateCreateInfoEXT-extraPrimitiveOverestimationSize-01769`: the size "must be in the range of 0.0 to ... maxExtraPrimitiveOverestimationSize inclusive", with no condition on the mode. The specification also says of it, "If conservativeRasterizationMode is not VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, this value is ignored": no effect then, but no exemption from 01769. The test, on a device whose maximum is 0.75, expects nothing for 0 and for 0.75, "01769" for 0.8 and for -0.25, and in `UNDERESTIMATE` "01769" for 5 and nothing for 0. Checking only the upper end, and checking only in `OVERESTIMATE`, are each caught (`renders/mutations.out`).
a NaN extra size is outside the range | the header: "a NaN included". The test passes a NaN and expects "01769"; the check asked as "below 0, or above the maximum" lets it through, and is caught (`renders/mutations.out`).
`UNDERESTIMATE` without `primitiveUnderestimation` is a problem containing "underestimation" | the header's third problem: a device offers underestimation only with that property (Step 1). The test reads "underestimation", in lower case; leaving the check out is caught (`renders/mutations.out`).
`POINT_LIST`, `LINE_LIST`, `LINE_STRIP`, `LINE_LIST_WITH_ADJACENCY` and `LINE_STRIP_WITH_ADJACENCY` without `conservativePointAndLineRasterization` are a problem containing "conservativePointAndLineRasterization" and "08892" | `VUID-VkGraphicsPipelineCreateInfo-conservativePointAndLineRasterization-08892`, in the 1.4.357 registry: without that property, "and the effective rasterization input topology is in line or point topology class", the mode "must be VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT". These five are the point and line classes of the specification's Topology Class table; without a geometry shader the two with adjacency are drawn as lines. (The 1.3.275 registry's 08892 named only the first three, without a geometry shader; refusing the other two is stricter than that edition and what 1.4.357 asks.) The test reads "conservativePointAndLineRasterization" for `LINE_STRIP` and "08892" for the other four, and expects nothing for `TRIANGLE_FAN`. The check left out, and `POINT_LIST`, `LINE_LIST` or the two with adjacency left out of it, are each caught (`renders/mutations.out`).
`ConservativeState` sets the `sType`, the mode and the extra size as given, and leaves `pNext` null and `flags` 0 | the specification: the structure's `sType` "must be VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_CONSERVATIVE_STATE_CREATE_INFO_EXT" (`VUID-VkPipelineRasterizationConservativeStateCreateInfoEXT-sType-sType`) and its `flags` "must be 0" (`...-flags-zerobitmask`); a mode left at 0 is `DISABLED`, nothing conservative at all. The extra size is stored as given, whatever the mode: the check above holds it to 01769 before the state is made. The test checks all five fields; no `sType`, the mode dropped, and the extra size dropped, are each caught (`renders/mutations.out`). `pNext` and `flags` have no mutation: a structure not value-initialised leaves them holding whatever was in that memory, so a test may pass or fail by chance, and no run can show it reliably. That half is checked only by reading it: the `{}`.
`ConservativeState` is `noexcept`, as the header declares it | a definition whose exception specification differs from its declaration's does not compile: without it, the code does not build (`renders/mutations.out`). It fills five fields of a structure, and nothing in it can throw.

@checks

@hint
Compare `mode` with `VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT` first and return the empty list. Each later
rule is one `if` and one `push_back`, none of them returning. The numbers go into the sentence with `std::to_string`,
which prints a `float` with six decimals ("0.800000"). Value-initialise the state (`{}`) so the fields you do not set
are zero.

@pseudo
ValidateConservative(support, mode, extra, topology):
    problems = []
    if mode is DISABLED: return problems
    if not support.extension:
        add "the device lacks VK_EXT_conservative_rasterization;
             layer 1.3.275 does not say so"
    if not (extra >= 0 and extra <= support.maxExtra...Size):
        add "an extra size of E, outside 0 to M (VUID-...-01769)"
        (in every mode; written this way, a NaN fails it)
    if mode is UNDERESTIMATE and not support.primitiveUnderestimation:
        add "underestimation, which the device does not support
             (primitiveUnderestimation)"
    pointsOrLines = topology is POINT_LIST, LINE_LIST, LINE_STRIP,
                    LINE_LIST_WITH_ADJACENCY or LINE_STRIP_WITH_ADJACENCY
    if pointsOrLines and not support.conservativePointAndLine...:
        add "points or lines, which the device rasterizes conservatively
             only with conservativePointAndLineRasterization
             (VUID-...-08892)"
    return problems

ConservativeState(mode, extra):
    state = zeroed, sType set
    state.conservativeRasterizationMode = mode
    state.extraPrimitiveOverestimationSize = extra
    return state

@mine

@seen

## Step 8 · A CPU model of both modes {think} `bool OverestimateCovers(std::span<const float, 6> triangle, uint32_t x, uint32_t y, float grow = 0.0f) noexcept;   bool UnderestimateCovers(std::span<const float, 6> triangle, uint32_t x, uint32_t y) noexcept;   uint32_t CountCovered(std::span<const float, 6> triangle, uint32_t width, uint32_t height, VkConservativeRasterizationModeEXT mode, float grow = 0.0f) noexcept;`

@job
Three functions that say, on the CPU, what each mode covers, so that a GPU's pixels can be checked against them.
`OverestimateCovers` says whether the triangle (x0, y0, x1, y1, x2, y2, in pixels) and pixel (x, y) share any point at
all, the pixel's square grown by `grow` at each side. `UnderestimateCovers` says whether the triangle covers the pixel
whole. `CountCovered` counts the pixels of a `width` by `height` grid that one mode covers. None can fail.

@idea
1. **Two questions of one triangle and one square.** Overestimation asks "do they share a point?"; underestimation
   asks "is the square inside?" (Step 1). Pixel (x, y) is the square from (x, y) to (x + 1, y + 1).
2. **Sharing a point: separating axes.** Two convex shapes share no point exactly when some direction separates them:
   project both onto that axis, and there is a gap between their shadows. For a triangle and a square, five axes are
   enough: the square's two, x and y, and the normals of the triangle's three edges (an edge going (ex, ey) has the
   normal (-ey, ex)). [Lesson 103](lesson:103#step-1) used the same five axes, with a touch counted as a gap (its
   Step 8's shader: "On the line counts as outside"): on these three triangles it covered 38, 96 and 29 (its Step 2).
3. **A touch is covered.** The specification's "including its edges ... including its sides": a pixel the triangle
   only touches, at a corner or along a side, is covered. So only a real gap separates: one shadow's largest value
   strictly below the other's smallest. The figure is that touch, at the needle's first corner.
4. **The grown square.** `grow` widens the square by that much at each side. It stands in for a device's growth of the
   triangle (Step 3): the same for a level or upright edge, not for a slanted one. The figure's dashed square is
   pixel (1, 2) grown by 0.25: grown, it holds a sliver of the needle, where the pixel itself held one point.
5. **Inside, by four corners.** A triangle is convex, so it holds the square exactly when it holds the square's four
   corners. A corner is inside when it is on the inner side of all three edges, or on one. The tool is Lesson 25's
   edge function ([Lesson 25](lesson:25#step-3), Step 3): for an edge from a to b and a point q, the cross product of
   the edge, b - a, with q - a. It is 0 when q is on the edge's line, and its sign says which side q is on. So: the
   three edge functions, one per edge, all at least 0 or all at most 0. Both signs, because the corners may go round either way: the
   warm-up's fixit 103a lost a mirrored triangle by keeping one.
6. **In double.** Step 3: a coordinate times an edge's x or y needs up to about twice a float's 24 bits, and float
   lost the near miss's six gaps, each under a millionth of a pixel. So the six floats become doubles before any arithmetic, and
   the square's corners are made in double too: a `uint32_t` minus a `float` is computed in float.
7. **Counting.** `CountCovered` asks the mode's function about every pixel of the grid once. `DISABLED` is the ordinary
   rasterizer, which this model does not cover: its count is 0.

@figure touch

@plan
1. In an unnamed namespace, write a helper `Separated`. Given the triangle's six coordinates as doubles, the square's
   two opposite corners and an axis, it projects the three vertices and the square's four corners onto the axis, each
   by a dot product, and returns whether the triangle's largest value is strictly below the square's smallest, or the
   square's largest strictly below the triangle's smallest.
2. `OverestimateCovers`: copy the six floats into doubles. Make the square, in double, from the pixel's corner less
   `grow` in x and in y to the pixel's corner plus 1 plus `grow`. If `Separated` says so on the x axis or on the y axis,
   return false. For each edge, from each vertex to the next and from the third back to the first, if `Separated` says
   so on the edge's normal, return false. Otherwise return true.
3. `UnderestimateCovers`: copy the six floats into doubles. A point is inside when its three edge functions are all at
   least 0 or all at most 0. Return whether all four corners of the pixel are inside.
4. `CountCovered`: for `VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT`, return `0u`. Otherwise visit every pixel
   with x below the width and y below the height, and count those for which `OverestimateCovers`, given `grow`, says
   yes when the mode is `VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT`, or `UnderestimateCovers` otherwise.
   Return the count.
5. All three are `noexcept`, as the header declares them.

@rules
overestimation covers a pixel when no axis separates the triangle from the square, the axes being x, y and each edge's normal | the header: "By separating axes". Two convex shapes are apart if, and only if, some axis separates them, and for a triangle and a square these five axes are enough. Leaving out the square's two axes, or the edges' normals, covers pixels the triangle does not reach; the tests count each triangle's pixels exactly, and catch both (`renders/mutations.out`).
a touch is not a gap: separated only when one shadow's largest value is strictly below the other's smallest | the header: "the triangle and the square share a point, edges and corners included". Measured (`renders/make.out`, section 6): the model with `<=` covers 38, 96 and 29, Lesson 103's area counts, not 43, 103 and 32. The test expects 43, 103 and 32, and checks pixel (1, 2) of the needle and pixel (16, 13) of the spike, both touched only at a corner, as covered, and pixel (0, 0) of the spike as not; a touch taken for a gap is caught (`renders/mutations.out`). The figure shows the touch at pixel (1, 2).
the square is pixel (x, y) grown by `grow` at each side: from (x - grow, y - grow) to (x + 1 + grow, y + 1 + grow) | the header: "the pixel's square grown by" `grow` "at each side", the model's stand-in for a device's growth (Step 3), checked against no device. The test expects 56, 115 and 48 pixels grown 0.25, and 71, 130 and 58 grown 0.5, Step 3's counts; `grow` ignored is caught (`renders/mutations.out`).
the arithmetic is in double | the header: "in double". Step 3: on the near miss, float covers 6 pixels that exact arithmetic does not; double gave the exact pixels on all four triangles. The test checks the near miss: pixel (20, 9) not covered, 88 pixels overestimated and 26 underestimated, the exact counts. The model in float is caught (`renders/mutations.out`).
underestimation covers a pixel when all four of its corners are inside the triangle, a corner on an edge counting as inside | the header: "all four of its corners inside it, edges included"; the specification's "fully covered by the generating primitive". The test makes a right triangle (0, 0), (4, 0), (0, 4) and expects pixel (0, 0), three of whose corners lie on the triangle's edges, and pixel (1, 1), whose corner (2, 2) lies on the long edge, covered, and pixel (2, 2) not. It expects 0, 52 and 0 for Lesson 103's three triangles, and checks that every pixel of the ordinary triangle that underestimation covers, overestimation covers too. The centre alone tested, and a corner on an edge counted as outside, are each caught (`renders/mutations.out`).
a corner is inside when the three edge functions, `(b - a) x (q - a)` for each edge from a to b, are all at least 0 or all at most 0 | the corners may go round either way: the warm-up's fixit 103a lost a mirrored triangle by keeping one sign. The test counts the triangle with two corners swapped and expects 52 again; one sign alone is caught (`renders/mutations.out`).
`CountCovered` with `DISABLED` is 0 | the header: "0 for DISABLED, which this model does not cover": a count for `DISABLED` would pass a meaningless number on. The test expects 0; counting anyway is caught (`renders/mutations.out`).
`CountCovered` visits the pixels with x below `width` and y below `height`, each once | the header: a `width` x `height` grid. The test counts the ordinary triangle on a 15 by 15 grid, smaller than the triangle, and expects 34 overestimated and 15 underestimated. Those two numbers were also counted another way, by Step 3's clipping, which the model does not use: 34 and 15 again (`renders/make.out`, section 6). A grid one row and column too large gives 43 and 22 (the same section), and is caught (`renders/mutations.out`).
all three are `noexcept`, as the header declares them | a definition whose exception specification differs from its declaration's does not compile: `CountCovered` without it does not build (`renders/mutations.out`). Arithmetic over numbers it is given: nothing can throw.

@checks

@hint
A helper in an unnamed namespace, `Separated`, can take the triangle as six `double`s, the square's two opposite
corners and an axis `(ax, ay)`, project the three vertices and the four corners they make with a dot product, and compare the two ranges with
`std::min` and `std::max`. Copy the `std::span<const float, 6>` into a `double[6]` before any arithmetic, and make
the square's corners `double(x) - grow` and so on: a `uint32_t` minus a `float` would be computed in float. Edge `e`
runs from vertex `e` to vertex `(e + 1) % 3`; its normal is `(-ey, ex)`.

@pseudo
Separated(v, x0, y0, x1, y1, ax, ay):        (unnamed namespace)
    t = the three vertices projected on (ax, ay): v.x * ax + v.y * ay
    s = the square's four corners projected the same way
    return max(t) < min(s) or max(s) < min(t)    (a touch is no gap)

OverestimateCovers(triangle, x, y, grow):
    v = the six coordinates as doubles
    x0, y0 = x - grow, y - grow;  x1, y1 = x + 1 + grow, y + 1 + grow
    if Separated on (1, 0) or on (0, 1): return false
    for each edge e, from vertex e to vertex (e + 1) mod 3, as (ex, ey):
        if Separated on (-ey, ex): return false
    return true

UnderestimateCovers(triangle, x, y):
    v = the six coordinates as doubles
    inside(q): for each edge a -> b, s = (b - a) x (q - a)
               true if all three s >= 0, or all three s <= 0
    return inside at (x, y), (x + 1, y), (x, y + 1) and (x + 1, y + 1)

CountCovered(triangle, width, height, mode, grow):
    if mode is DISABLED: return 0
    count the pixels (x < width, y < height) where
        OVERESTIMATE: OverestimateCovers(triangle, x, y, grow)
        otherwise:    UnderestimateCovers(triangle, x, y)

@mine

@seen

# Run the tests

## Step 9 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 104)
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

**Done when** all 5 pass, and `TestEngine.bat 104 upto` passes too. One needs a GPU, and runs on any. No test draws with
conservative rasterization: the course's GPU cannot, and a test that never ran here is not shipped as one that did.

The maintainer made 31 small changes to the reference implementation's code for this lesson, one at a time, and ran
these tests on each (`renders/mutations.py`; its output, `renders/mutations.out`, 9 tests in each run: the 5 here and
the 4 of TestCraft.cpp, linked into every run). 26 were caught by at least one test. Two do not compile, as the rules
say: `noexcept` left out of `ConservativeState` and of `CountCovered`. The three missed cannot be seen on the course's
GPU, which has no `VK_EXT_conservative_rasterization`: the extension never found, its properties read without it, and
`degenerateTrianglesRasterized` not copied all leave the support reading what it reads here, nothing.

`renders/mutations.out` is the full run of 23 November, with validation layer 1.4.357 on the course's GPU (the file
itself does not name the layer). Two of its lines depend on what the layer says, through the tests' own messenger: the
properties read without the extension, and the extension taken as found. An earlier full run, whose layer was not
recorded (`renders/mutations.21nov.out`), gave every mutation the same result. The two lines that depend on the
layer were also run alone on 22 November with layer 1.4.357 (`mutations.py` with `ONLY` naming the two), with the
same results: `renders/mutations-1.4.357.out`.

**What the tests do not pin**: Step 6's rules for a device with the extension, which need such a device (on yours,
test 1 does check them; that run was not made here); whether the extension was enabled when the device was made, which
`ValidateConservative` is not told (Steps 2 and 7); the layer's
version in the first problem's words, which the test does not read; the order of Step 7's problems; how a device grows a
triangle (Step 3: no device here was measured); and points or lines that a geometry, tessellation or mesh shader makes,
or a polygon mode of lines or points (Step 7: only the topology is given); for the same reason the check refuses
lines or points that a geometry shader turns into triangles, which the specification allows. The NaN, the three problems at once, the
adjacency topologies and double each have a test, and a change above that the test catches.

@box At work
Conservative rasterization is what voxelizers use so that a thin triangle leaves no holes, and what occlusion and
light-binning passes use to mark every tile a triangle could touch. On a device with the extension, the check this
lesson could not run is: draw, read back, and compare pixel by pixel with Step 8's model. Where the device's
`primitiveOverestimationSize` is not 0, `grow` is only near the device's own growth (Step 3), so pixels near the edges
may differ without either being wrong. The same holds for a pixel an edge passes within the GPU's subpixel step: the
GPU decides it after rounding the vertices to its grid (Lesson 25, Step 2), and the model decides it from the floats.
@end

# Where this shows up next

- [Lesson 105](lesson:105) is coverage and sample masks. Its warm-up, fixit 104a, returns to Step 8's comparison: a
  touch taken for a gap. No later lesson builds on `ConservativeRasterization.hpp`.
