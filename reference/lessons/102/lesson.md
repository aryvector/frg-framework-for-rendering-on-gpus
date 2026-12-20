lesson: 102
title: Variable rate shading
emoji: 📐
kind: Shader
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 101, about ten minutes. A colleague's check of a pipeline link refuses a link that is right.
Before you open a hint, say how many parts one pipeline library can hold.

@fixit 101a

# Before you start

@outcome
Two apps that shade coarsely where it does not show, on your framework, and `RunApps` checks both. App A lights a
cobbled street at night with one lamp. Each frame a compute shader reads the lamp's beam (a 1D image) and decides each
tile's rate: full rate in the pool of light, 2 by 2 in the dark. It writes them into a rate image. App B draws a
mandala at four samples a pixel, at full rate in the middle and coarser ring by ring outwards, rates made once on the
CPU. Its ground and three rings are four slices of one buffer. Each app has two paths: a GPU that offers
`VK_KHR_fragment_shading_rate` applies the rates itself; elsewhere the fragment shader emulates them. The course's GPU
has no such extension, so every run here is emulated. The checks read only what the Vulkan specification promises, so
your GPU's path is judged by them too. Measured first, on the course's GPU: how coarse is too coarse, the rates
decided over a frame of four quadrants, and each mistake of that decision.

**Time:** about three hours. Ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Shading coarsely {background}

**What it is for.** A frame shaded at one rate runs the fragment shader once for every pixel: the middle of a flat sky
as often as the edge of an eye. *Variable rate shading* lets parts of the screen be shaded once for a block of pixels,
where the eye would not see the difference.

**Where it sits.** The rasterizer still decides pixel by pixel which pixels a triangle covers, and depth is still
tested for each pixel. What changes is the fragment shader. It runs once for a **fragment area**, a block of pixels,
and every pixel of the area that the triangle covers takes its colour. The sizes go up to 4 by 4: 1 by 1 (full rate),
2 by 1, 1 by 2, 2 by 2, and the others up to 4 by 4. This lesson uses 1 by 1, 2 by 1 and 2 by 2.

@figure areas

**One tile, by numbers.** The rates come from a small image, the **shading rate attachment**, one texel for each tile
of the framebuffer. Each texel holds a code. The specification decodes a texel as a width of 2^((texel / 4) & 3) and a
height of 2^(texel & 3): written, `(log2(width) << 2) | log2(height)`. For a tile of 8 by 8 pixels (arithmetic):

| Fragment area | Its code | Fragment shader runs for the tile |
|---|---|---|
| 1 by 1 | `(0 << 2) \| 0` = 0 | 64 |
| 2 by 1 | `(1 << 2) \| 0` = 4 | 32 |
| 2 by 2 | `(1 << 2) \| 1` = 5 | 16 |
| 4 by 4 | `(2 << 2) \| 2` = 10 | 4 |

All of that is `VK_KHR_fragment_shading_rate`. The course's GPU does not offer it; yours, an RX 9070 XT, does (Step 5).
Part 1 measures the half that runs anywhere, deciding the rates; Step 5 says how the apps apply them, on a GPU that
can and on one that cannot.

## Step 2 · How coarse is too coarse {background}

@figure budget

**The error one rate allows.** A fragment area gives each of its pixels the colour worked out at its centre. So in an
area of size s, a pixel's centre is up to (s - 1) / 2 pixels from that point, each way. At 2 by 2, the top left
pixel's centre is half a pixel left of and above the area's centre. At 4 by 4, one and a half each way.

**The step, measured on the frame before.** Where the colour changes by at most a *step* from one pixel to the next,
a pixel is wrong by at most that distance times the step. The step is a difference of **luminance**, a colour's
brightness as one number: 0.2126 of its red, 0.7152 of its green and 0.0722 of its blue; for a grey it is the grey
itself. A tile's step is the largest difference between a pixel and its neighbour to the right or below, a pair
counting only when both pixels are in the tile. It is measured on the previous frame: the rates are decided before
this frame is shaded, so its colours do not exist yet.

**The budget.** With at most two levels of an 8-bit colour, 2/255, a tile may take:

- 4 by 4 when its step is at most (2/255) / 1.5;
- 2 by 2 when it is at most (2/255) / 0.5;
- otherwise full rate.

The frame, 128 by 128, is four quadrants: a flat colour; a grey gradient across, 0.2 to 0.6; horizontal stripes two
pixels high; and vertical stripes two pixels wide. The gradient's neighbouring pixels differ by 1 or 2 levels, its 0.4
over 63 pixels rounded to 8 bits. So its step is 2/255, 0.0078: over the 4 by 4 limit and under the 2 by 2 one. The
stripes change by 0.6 at every edge. And one thing more, a **speck**: a single black pixel at (47, 23) in the flat
quadrant, the last pixel, row 7 and column 7, of tile (5, 2). A frame can hold a speck this small: a bird far off in a
flat sky, or a crack in a wall. A tile that holds one must stay at full rate, or the speck is lost.

@details Deeper: a colour that changes both ways
The rule takes a colour that changes only across, or only down. One that changes both ways can be wrong by up to one
and a half steps across plus one and a half down at 4 by 4, twice as much. A frame of diagonal gradients would need
the limits halved. Each quadrant of this frame changes one way, or not at all.
@end

## Step 3 · Measured: the rates {background}

The decision as this lesson writes it, run on the GPU over the frame, the 16 by 16 rate image read back. Then the
emulation: each pixel given the scene's colour at the centre of its fragment area, the areas laid from the framebuffer's
origin, and compared with the frame. The scene is the frame's own description in code; at each pixel's centre it gives
the frame's pixel exactly (the first line below). The program is `renders/measure102.cpp`, run by `renders/make.py` with
validation layer 1.4.357 on the course's GPU, lavapipe (llvmpipe, LLVM 21.1.7, a software GPU; Vulkan 1.4.318). Both
read the frame, `previous_frame.png`, which is not in your copy. Everything the program printed is in
`renders/make.out`. Its messenger takes the layer's errors only and returns `VK_FALSE`, so each call goes on; every
error it got would be in `renders/words.out`, which is empty:

@terminal renders/make.out 1-10

Flat tiles 4 by 4 but the speck's, the gradient 2 by 2, the stripes full rate: 9532 fragment shader invocations where
one a pixel is 16384, 58 in every 100. Shaded at those rates, no pixel was more than 1 level off, in the gradient, under
the budget of 2. A GPU that applies the rates itself may draw it differently: that depends on the rates it supports
and how it clamps the others.

## Step 4 · Measured: the rule's mistakes {background}

The same, with the rule changed one way at a time:

@terminal renders/make.out 11-28

@figure grids

Compared only across, the horizontal stripes looked flat and took 4 by 4: in each fragment area two rows light and two
dark, one colour, 2048 pixels 153 levels off. Compared only down, the vertical stripes did the same, and the gradient,
which changes only across, took 4 by 4 and came out up to 3 levels off: over the budget.

@details Deeper: three more mistakes, and the speck
@terminal renders/make.out 29-46

Compared past the tile's edge, every tile whose neighbour to the right or below is in another quadrant saw that
quadrant's pixels. So 15 flat tiles and 8 of the gradient's went to full rate; with the speck's, 16 of the flat
quadrant's. That is 10816 invocations instead of 9532, for a picture hardly better (the most 1 level off in both). And
with the sizes written as they are, `(4 << 2) | 4` is 20, which the specification decodes as 2 by 1, and the
gradient's `(2 << 2) | 2` is 10, 4 by 4: up to 3 levels off. Full rate written as `(1 << 2) | 1` is 5, 2 by 2. In
`make.out`'s case 5, the line "by quadrant, over 2 levels: 3, 1024, 0, 0; the most: 204, 3, 0, 0" says 3 pixels of the
flat quadrant went over the budget. The worst is 204 off. The speck is the last pixel of a 2 by 2 area. The area's
centre, (47, 23), is the speck's corner, where the scene is black. So the area's three other pixels turn black too;
the flat colour's blue is 204. The stripes' 5 is 2 by 2 as well. On this frame that happens to cover each stripe
exactly, two pixels wide from an even pixel. There, nothing but the codes says the rule is wrong.

Case 6 leaves out every pair that starts from the tile's last row or last column (the pair's left or upper pixel);
`make.out` calls it loops over the tile stopped at 7:

@terminal renders/make.out 47-55

Every tile's rate came out as the lesson's but the speck's: its tile took 4 by 4, and the speck was lost, 204 levels
off. Inside its tile the speck has two pairs, with the pixel to its left and with the pixel above it, and the first
starts in the tile's last row, the second in its last column. Over all 256 tiles, the largest step differs in 1 tile
of 256, the speck's (`renders/last_row.out`, by `renders/last_row.py`): without the speck, this frame could not tell
the two rules apart.
@end

## Step 5 · Two apps, and two ways to apply a rate {background}

Steps 2 to 4 decided the rates from the frame before. The two apps decide from what they know before they draw. App A
draws a street at night under one lamp. Where the lamp's light falls the stones are bright and finely grained; in the
dark there is little to see. So a compute shader works out each tile's rate from the light, every frame. App B draws
what a headset would show. The eye looks at the middle, so the middle is shaded at full rate and the rings around it
more coarsely, with rates worked out once, on the CPU. Both write Step 1's codes into a **rate image** of
`VK_FORMAT_R8_UINT`, one texel for each tile of 8 by 8 pixels. 8 by 8 is the only texel size your GPU takes: its
smallest and its largest are both 8 by 8. Every number of your GPU on this page comes from a report of your card's
Vulkan capabilities, not from a run here. `vulkaninfo` prints the same fields on your PC
(`minFragmentShadingRateAttachmentTexelSize` and `maxFragmentShadingRateAttachmentTexelSize` for these two).

@figure paths

**The GPU's path.** On a GPU with the extension, the rendering names the rate image as its shading rate attachment, and
the rasterizer runs the fragment shader once for each fragment area. Step 13 writes it; it cannot run here.

**The other path.** On a GPU without the extension, the fragment shader does the rasterizer's part itself. Each pixel
reads its tile's code, works out its fragment area, laid from the target's corner, and shades at that area's centre.
So every pixel of an area gets one colour. The picture is the coarse one; the work is not saved,
since the shader still runs once for every pixel. That is how everything in this lesson was run. Each app looks at the
device it was given, takes the GPU's path when it can, and logs which: "rates: applied by the GPU" or "rates: emulated
in the fragment shader". The option `--vrs emulate` takes the emulation on any GPU, so on yours you can run both.

@details Deeper: what the specification asks of the GPU's path
- The device has the extension `VK_KHR_fragment_shading_rate` and its feature `attachmentFragmentShadingRate`. Asked
  for as optional ([Lesson 06](lesson:6#step-16), Step 16), the GPU is still chosen without them, and
  `Features().IsEnabled()` ([Lesson 10](lesson:10#step-37), Step 37) says, after the device is made, whether it has
  them.
- The format: "VK_FORMAT_FEATURE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR must be supported for the following formats
  if the attachmentFragmentShadingRate feature is supported: VK_FORMAT_R8_UINT". The image is made with the usage
  `VK_IMAGE_USAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR`
  (`VUID-VkRenderingFragmentShadingRateAttachmentInfoKHR-imageView-06148`) and read in
  `VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR` or `GENERAL` (`-06147`), its texel size within the
  device's smallest and largest (`-06150`, `-06151`, and the same for the height).
- Which texel a pixel takes: "x' = floor(x / region_x)", the same down, the region being the texel size.
- The rendering names the rate image in a `VkRenderingFragmentShadingRateAttachmentInfoKHR`, and the pipeline it draws
  with is made with `VK_PIPELINE_CREATE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR`
  (`VUID-vkCmdDraw-imageView-06183`).
- A rate can come from three places: the pipeline, the primitive, and the attachment. "Two combine operations are
  performed, first with A_xy equal to the pipeline fragment shading rate and B_xy equal to the primitive fragment
  shading rate", with `combinerOps[0]`; then the result and the attachment's rate, with `combinerOps[1]`. KEEP is
  "combine(A_xy, B_xy) = A_xy" and REPLACE "combine(A_xy, B_xy) = B_xy": so the pipeline's own rate, 1 by 1, kept, then
  replaced by the attachment's, leaves the rate image's. Without the feature, `combinerOps[1]` must be KEEP
  (`VUID-VkGraphicsPipelineCreateInfo-pDynamicState-04502`).
- The rate used "must be one of the rates returned by vkGetPhysicalDeviceFragmentShadingRatesKHR", and any other is
  clamped to one of them. The apps use 1 by 1, 2 by 1 and 2 by 2, and "Implementations must support at least the
  following shading rates". Those are 2 by 2 and 2 by 1 at one sample and at four, and 1 by 1. So none of the apps'
  rates is ever changed into another, on any GPU with the extension, App B's four samples included. A 4 by 4 would be:
  your GPU's largest fragment is 2 by 2.
@end

**What a check can rely on.** One set of checks has to judge both paths, so each reads only what the specification
promises. The one point it pins down at every rate is `gl_FragCoord`, the centre of the fragment, so both apps take
every colour from it and interpolate nothing.

@details Deeper: what the specification promises, and what it leaves open
- Where a fragment is: "the x and y components of FragCoord reflect the location of the center of the fragment", when
  sample shading is off. So a shader that works everything out from `gl_FragCoord` gets the area's centre on the GPU's
  path, and the emulation gives itself the same point.
- Not the shader's inputs: "Interpolation of input variables is performed at an implementation-defined position within
  the fragment area being shaded". Neither app interpolates anything: every colour comes from that one point,
  `gl_FragCoord`.
- Not where an area starts: the specification makes fragments "for any fragment area groups of pixels" and does not say
  which pixels group together. The emulation lays them from the target's corner; the checked pixels were chosen so that
  every check still passes wherever an area starts. Measured: each finished app was built with the emulation's areas
  started one pixel to the right, one pixel down, and both, and run as `RunApps` runs it. All nine checks of App A and
  all seven of App B pass each time (`renders/starts.out`).
- Not with sample shading: "If any of the following conditions are met, C_xy' is set to {1,1} by the implementation: If
  Sample Shading is enabled." Neither app turns it on.

Where the inputs are interpolated: the specification goes on, "The position is further constrained as follows". With one
sample a pixel, it puts the point "at the center of the fragment area" only on a device whose limit
`sampleLocationSampleCounts` does not include one sample. Where it does, the point "must be at the position of the
sample being shaded". Your RX 9070 XT's report lists 1, 2, 4 and 8 samples in that limit, so on your GPU it is the
second case: not the area's centre. That is why the apps take every colour from `gl_FragCoord`.
@end

How can a picture show a rate? Both apps multiply their colours by a **grain** finer than a pixel, +1 or -1 at a
pixel's centre and 0 on a whole number, each way: a fine chequer at full rate. A fragment area 2 wide has its centre on
a whole number across, wherever it starts, and on a pixel's centre down; 2 by 2, on whole numbers both ways:

@figure grain

So a pixel's colour tells its rate: 1 by 1, the grain of its own centre; 2 by 1, only the rows' part of it; 2 by 2,
none. App A's rates, worked out by its rule (one square for each tile), and the pixels its checks read:

@figure street

The rule, written again in Python with the street's shading, gives every pixel of the finished app's picture within 2
levels (`renders/figures.out`):

@terminal renders/figures.out

App B's rings, the counts its own log line gives (Step 15; the line is kept in `renders/appvariants.out`, under
[[reference]]-b), and the pixels its checks read:

@figure rings

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the [[reference]] framework and
validation layer 1.4.357 on the course's GPU. So the rates were emulated. The mistakes are patches in
`renders/variants/`, their output in `renders/appvariants.out`. Each run's messenger is FRG's own, which
logs what the layer reports and lets the call go on. So a mistake shows in one of three ways:

- **Stage 3** stops: a shader the spec checks is missing an instruction it looks for.
- **Stage 4** stops: the layer reported something, the frame was drawn anyway, and the run fails at its end on the
  count of errors; or `Setup` refused to go on.
- **Stage 5** fails some of the checks of the picture (nine for App A, seven for App B), and names them.

Three mistakes pass every check, each for a reason measured and said where the code is written (a12, b09, b14). The
build steps' By hand answers name each run; the table has all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (102), or an older one the apps use.

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 102 | the codes written with the sizes, `(2 << 2) \| 2` and `(2 << 2) \| 1` | stage 5, 8 of 9 | at the edge of the light: 4 by 2 |
| a02 | 102 | every tile written as 1 by 1 | stage 5, 6 of 9 | the edge, and both of the dark |
| a03 | 102 | a tile's light measured at its centre, not its nearest point | stage 5, 8 of 9 | the tile the light only touches |
| a04 | 102 | the emulation reads the rate, then shades at the pixel's centre | stage 5, 6 of 9 | the edge, and both of the dark |
| a05 | 102 | the emulation shades at the area's corner | stage 5, 2 of 9 | seven: the corner's grain is 0 |
| a06 | 102 | 2 by 1 written as 1 by 2 | stage 5, 8 of 9 | at the edge of the light |
| a07 | 102 | the code's width and height swapped when it is read | stage 5, 8 of 9 | at the edge of the light |
| a08 | 102 | no barrier between the decision and the street | stage 4 | a hazard: READ_AFTER_WRITE |
| a09 | 102 | the rate image `R8_UNORM`, the shaders' `r8ui` | stage 4 | a validation error at the dispatch and the draw |
| a10 | 102 | no guard of the rate image's size | stage 3, 1 of 2 | "The decision asks the rate image's size" |
| a11 | 102 | the code worked out, never stored | stage 3, 1 of 2 | "The rates are written into the rate image with imageStore" |
| a12 | 102 | the device without `shaderStorageImageExtendedFormats` | passes, 9 of 9 | none |
| a13 | 09 | the stone's normal not made unit length | stage 5, 3 of 9 | six, the normal's among them |
| a14 | 09 | Phong's [[reflected]] vector for the halfway vector | stage 5, 4 of 9 | five, Blinn's highlight among them |
| a15 | 09 | the highlight multiplied by the stone's albedo | stage 5, 4 of 9 | five, the lamp's colour among them |
| a16 | 48 | the beam read at u x 256 | stage 5, 2 of 9 | seven, the 1D image's among them |
| a17 | 48 | the beam a 2D image of 256 by 1 | stage 4 | a validation error at the dispatch and the draw |
| a18 | 48 | the beam a 1D image with a 2D view | stage 4 | validation errors at the view, the dispatch and the draw |
| b01 | 102 | the codes written with the sizes | stage 5, 3 of 7 | the middle, the middle ring, teal and gold |
| b02 | 102 | every tile written as 1 by 1 | stage 5, 3 of 7 | the middle ring, outside, gold and red |
| b03 | 102 | the rate read at the pixel, not its tile | stage 5, 3 of 7 | the middle ring, outside, gold and red |
| b04 | 102 | the code's height in bits 2 and 3, its width in 0 and 1 | stage 5, 5 of 7 | the middle ring, and gold |
| b05 | 102 | the rate read with `texture()`, not `texelFetch` | stage 3, 0 of 1 | "The emulation reads its tile's rate with texelFetch" |
| b15 | 45 | one sample a pixel, drawn straight into the target | stage 5, 6 of 7 | the petal's edge |
| b06 | 45 | the resolve taking sample 0, not the average | stage 4 | a validation error at the rendering |
| b07 | 45 | the pipeline at one sample, the image at four | stage 4 | a validation error at every draw |
| b08 | 45 | the image at one sample, the pipeline at four | stage 4 | validation errors at the rendering and every draw |
| b09 | 45 | sample shading on, with its feature | passes, 7 of 7 | none |
| b10 | 32 | every draw bound with the offset 0 | stage 5, 0 of 7 | every one: the ground four times |
| b11 | 32 | the offsets in the reverse order | stage 5, 0 of 7 | every one |
| b12 | 32 | the slice written with the whole buffer as its range | stage 4 | a validation error at each bind with an offset but 0 |
| b13 | 32 | a plain uniform buffer, bound with an offset | stage 4, exit code 1 | the app's own `ValidateDynamicOffsets` |
| b14 | 32 | the stride the slice's size, not rounded to the alignment | passes, 7 of 7 | none |

Every check of both apps fails for at least one mistake aimed at it. Every older lesson has mistakes that are caught:
by a check of the picture, at stage 3, or at stage 4.
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, and their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/102a/Source/` (new) | `main.cpp`, `Spotlight.hpp`, `Spotlight.cpp`, `Shaders/rates.comp`, `Shaders/street.vert`, `Shaders/street.frag` | 8 to 13 |
| `Apps/102b/Source/` (new) | `main.cpp`, `Mandala.hpp`, `Mandala.cpp`, `Shaders/petal.vert`, `Shaders/petal.frag` | 14 to 18 |

Given: each app's `README.md` and `expected.spec` (the checks). The README is the whole assignment: what the app
draws, its numbers, options and checks. For App A it also gives the beam and the stones' hash to copy, which the
checks depend on to the level; this lesson is not about them. Each app is a class of yours in `namespace Apps`,
derived from your framework's `FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what
every frame uses, `ExecuteIteration` records and submits one frame, and `main.cpp` is the one line that runs it. Each
app also uses two older lessons, where it needs them:

- App A uses [Lesson 09](lesson:9), Blinn-Phong: the lamp's light on each stone, the normal unit length, the highlight
  from the halfway vector, added after the stone's colour. It also uses [Lesson 48](lesson:48), a 1D image: the lamp's
  beam, 256 texels read from 0 to 1, its view 1D, filled by a copy of its one level.
- App B uses [Lesson 45](lesson:45), four samples a pixel, averaged into the target when the rendering ends. It also
  uses [Lesson 32](lesson:32), dynamic offsets: one buffer of four slices, one set bound four times, each draw with
  its own offset.

`RunApps.bat 102` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 102a` runs only App A. Run `RunApps.bat 102a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and its device {quick sim=8}

App A's first form runs: it makes a device that can draw, and each frame clears the whole target to the night's colour.
The night, by numbers:

```
VkClearColorValue night{{0.03f, 0.03f, 0.05f, 1.f}};  // the night: red 0.03, green 0.03, blue 0.05, alpha 1
long red  = std::lround(night.float32[0] * 255.f);    // 8: the target keeps a byte; green 8 too
long blue = std::lround(night.float32[2] * 255.f);    // 13
```

**The contract.** `Setup` runs one named step, `"device"`: a device that can draw. Each frame clears the whole target
to the night, leaves it in `FinalLayout()`, and submits once.

`main.cpp` hands the class to `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and
`ExecuteIteration` once a frame ([Lesson 37](lesson:37#step-21), Step 21). The lamp's place is two options of the app's
own, `--lamp_x` (300) and `--lamp_y` (228). In the constructor, `AddOption` ([Lesson 37](lesson:37#step-17), Step 17)
takes a name, a line of help and the variable, whose value now is the default. `RunSteps`
([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and logs the first that fails. A
`DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) with `GraphicsOperations()` asks for a queue that can draw,
and `CreateDevice` makes the device from it.

The target is in `UNDEFINED` at the start of every frame. From there `TransitionImage`
([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `TRANSFER_DST_OPTIMAL`, where `vkCmdClearColorImage` may
write ("imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or
VK_IMAGE_LAYOUT_GENERAL", `VUID-vkCmdClearColorImage-imageLayout-01394`), over its one level and one layer. Then to
its `FinalLayout()`, where the framework captures it. Step 11 draws the street in its place.

**Also required.** The class `Apps::Spotlight` in `Source/Spotlight.hpp` and `Source/Spotlight.cpp`, and `main.cpp`
only running it, by the README's names: stage 2 builds every `.cpp` of `Source/`. Floats `lamp_x` and
`lamp_y`, 300 and 228 by default: every pixel the checks read was worked out for the lamp there. One `Submit` a frame
(`Framework/App.hpp` refuses a second). All checked only by reading: no run here changed them.

**Write** `main.cpp`, `Spotlight.hpp` and `Spotlight.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@nudge
Which layout may `vkCmdClearColorImage` write in, and from which one does the framework capture the target?

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · The beam: a 1D image {quick sim=9}

The lamp's light is brightest on its beam's [[axis]] and falls to nothing at the edge of its pool. The README gives the
curve, `Beam(u)`, with u from 0 on the [[axis]] to 1 at the pool's edge. "A 1D image is a lookup table: a colour ramp, a
falloff curve" ([Lesson 48](lesson:48#step-1), Step 1). The curve is worked out once on the CPU into 256 texels, and
every shader reads it with one sampled read. A coordinate from 0 to 1 spans the 256 texels, so texel i holds the curve
at its centre, u = (i + 0.5) / 256, as a byte:

```
long axis = std::lround(Beam((0 + 0.5f) / 256.f) * 255.f);       // 255: texel 0, full light on the beam's axis
long falling = std::lround(Beam((64 + 0.5f) / 256.f) * 255.f);    // 202: texel 64, falling from the axis
long edge = std::lround(Beam((255 + 0.5f) / 256.f) * 255.f);     // 0: texel 255, the pool's edge, no light
Resources::ImageBuilder builder;
builder.SetType(VK_IMAGE_TYPE_1D).SetExtent(256u, 1u).SetFormat(VK_FORMAT_R8_UNORM);
VkImageViewType view = Resources::ViewTypeFor(builder.Desc());                         // VK_IMAGE_VIEW_TYPE_1D
VkBufferImageCopy region = Resources::MakeBufferImageCopy(builder.Desc(), 0u, 0u, 1u);  // 256 x 1 x 1 texels, from byte 0
```

**The contract.** A second step of `Setup`, `"beam"`, makes the 1D image of the curve at its 256 texels' centres, in
`SHADER_READ_ONLY_OPTIMAL`, and its sampler. It logs "beam: a 1D image of 256 texels".

@details Deeper: the tools the step uses
A failure of any of them comes back as it was. `ImageBuilder` ([Lesson 26](lesson:26#step-16), Step 16) describes the
image: `SetType` of `VK_IMAGE_TYPE_1D`, 256 by 1, `R8_UNORM`, usage sampled and transfer destination. The view it makes
follows the image's type: `ViewTypeFor` of its description is 1D, which the shaders' `sampler1D` needs. The copy's
region comes from the same description, through `MakeBufferImageCopy` ([Lesson 48](lesson:48#step-11), Step 11). So
keep the builder in a variable and take its `Desc()` before `Build`. The bytes go into a staging buffer with
`HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19). `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16)
records the image to `TRANSFER_DST_OPTIMAL`, the copy, then `SHADER_READ_ONLY_OPTIMAL`, and waits. The staging buffer
may go when it returns. The sampler ([Lesson 26](lesson:26#step-24), Step 24) is linear between texels, the nearest
level (there is one), clamped to the edge.
@end

@byhand
Q: What does texel 200 hold?
A: 100: u = 200.5 / 256 = 0.783, where the beam is 0.394 of its light.
Q: A shader reads the beam at u = 1, or past it. What does it get?
A: 0: clamped to the edge, every read from texel 255's centre on is the last texel, no light. The builder's own address
mode is repeat (`Resources/Sampler.hpp`, `SamplerDesc`), which wraps past the last texel to the first. At u = 1 a
linear read would be halfway between texel 255's 0 and texel 0's 255, so half the [[axis]]'s light at the pool's edge
(arithmetic). No run here left the sampler at repeat: checked only by reading.
Q: The beam made a 2D image of 256 by 1, with the shaders still reading a `sampler1D`?
A: Stage 4 stops (run a17). The layer (1.4.357) reports at the dispatch and the draw that the beam's "VkImageViewType is
VK_IMAGE_VIEW_TYPE_2D but the OpTypeImage has (Dim = 1D) and (Arrayed = 0)" (`VUID-vkCmdDispatch-viewType-07752`,
`VUID-vkCmdDraw-viewType-07752`).
Q: A 1D image given a 2D view?
A: The same two, and before them, at the view: "pCreateInfo->viewType (VK_IMAGE_VIEW_TYPE_2D) is not compatible with
image type VK_IMAGE_TYPE_1D." (`VUID-VkImageViewCreateInfo-subResourceRange-01021`, run a18).

**Also required.** Texel i is `Beam((i + 0.5) / 256)` rounded, as the README gives it; and the image in
`SHADER_READ_ONLY_OPTIMAL` after the copy, the layout Step 10's set names. Both checked only by reading.

**Write** the step `"beam"`: `Smooth` and `Beam` copied from the README, the image, the copy and the sampler.

@details Need a reminder? std::span
A `std::span<const T>` is a view of elements that live elsewhere: a pointer and a count, nothing copied.
`std::span<const uint8_t>(bytes)` views a vector's bytes; `HostBuffer` takes one and writes those bytes into the buffer
it makes.
@end

@nudge
`MakeBufferImageCopy` and the image both need the builder's description. Before which call do you take it?

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the beam is first made at Step 10.

## Step 10 · The rate image, and the decision {think sim=10}

A new shader, `Shaders/rates.comp`, and in `Spotlight.cpp` the rate image, its set and the decision's pipeline. Each
frame, before the night's clear, the decision works out every tile's rate from the lamp's light and writes its code
into the rate image. Nothing reads it yet: the street is Step 11's.

**The maths, whole.** One invocation decides one tile. A group of 8 by 8 invocations decides 8 by 8 tiles, and the
dispatch is the tiles over 8, rounded up, each way: the rounding [Lesson 55](lesson:55#step-9)'s `DispatchFor` (Step 9)
does. A target whose tiles are not a multiple of 8 leaves invocations past the image's edge, so each first asks
`imageSize` and returns if it is past it, either way.

Which light decides a tile? The beam never rises as u grows. So the brightest point of a tile is the one nearest the
lamp's foot (the point of the street under the lamp). It is the foot clamped to the
tile's square, from its corner, the tile times 8, to that plus 8. A tile the pool only touches is decided by that
point, and stays at full rate where its pixels are lit. Its u is the distance from that point to the foot over the
pool's radius, 210, and the light is the beam's red read at u, at level 0. Then three rates, as Step 1's codes:

| The light | The rate | The code |
|---|---|---|
| at least 0.30 | 1 by 1 | 0 |
| at least 0.04 | 2 by 1 | 4 |
| less | 2 by 2 | 5 |

@figure street

One tile at the pool's edge, worked on the CPU:

```
glm::vec2 foot{300.f, 228.f};                           // the lamp's foot; its pool's radius is 210
glm::ivec2 tile{58, 33};                                // a tile at the pool's edge
glm::vec2 lo = glm::vec2(tile) * 8.f;                   // (464, 264): its top-left corner
glm::vec2 nearest = glm::clamp(foot, lo, lo + 8.f);     // (464, 264): of its points, the nearest to the foot
float u = glm::distance(nearest, foot) / 210.f;         // 0.800
float light = Sample(u);                                // 0.351: at least 0.30, so 1 x 1, code 0
float atCentre = Sample(glm::distance(lo + 4.f, foot) / 210.f);  // 0.290: under 0.30, so 2 x 1 there
```

(`Sample(u)` is the sampler's linear read of the beam's 256 texels, worked on the CPU.)

@question 0.857 0.001
**Another tile.** Tile (60, 28), further along the same row as the foot. What is u at its point nearest the foot?
@hint
The foot's y, 228, is inside the tile's rows; across, the nearest point is the tile's left edge.
@worked
The tile spans x 480 to 488 and y 224 to 232, so the nearest point is (480, 228): 180 pixels from the foot. 180 / 210 =
0.857.
@end

@question 4 0
**Its code.** The light there is 0.204. Which code does the tile get?
@hint
The table above.
@worked
0.204 is at least 0.04 and under 0.30: 2 by 1, code 4.
@end

@question 63 0
**Another target.** For a target of 500 by 500 pixels, how many tiles does the rate image have across?
@hint
Every pixel's tile must be a texel: round up.
@worked
500 / 8 = 62.5, rounded up: 63. The last tile is half outside the target.
@end

@question 1 0
**Past the edge.** With 63 tiles across, how many invocations of each row of the dispatch are past the last tile?
@hint
How many groups across, and how many invocations is that?
@worked
63 / 8 rounded up is 8 groups, 64 invocations: 1 is past the last tile, and returns at the guard. At 512 by 512 the 64
tiles are 8 groups exactly.
@end

**Write** `rates.comp` as the README declares it: local size 8 by 8, the rate image at binding 0 (`r8ui`, `writeonly
uimage2D`), the beam at binding 1 (`sampler1D`), and the push-constant block `Lamp` (`vec2 foot`, `float height`,
`float radius`). Its edge cases:

- an invocation past `imageSize` either way returns before it reads or writes;
- the light is taken at the tile's nearest point, not its centre;
- a light of exactly 0.30 is full rate and exactly 0.04 is 2 by 1;
- every other tile gets one `imageStore` of its code.

In `Spotlight.cpp`, the device requires `shaderStorageImageExtendedFormats` and asks for `ComputeOperations()` too;
three more steps of `Setup`, `"rate image"`, `"set"` and `"pipelines"`; and each frame, the decision before the clear.

@details Deeper: the three steps, and the frame
The feature: a GPU that has it promises storage-image support for `R8_UINT`. The steps, after the beam:

- `"rate image"`: the target's width and height over 8, rounded up, logged as "rate image: 64 x 64 tiles"; an image of
  that size, `VK_FORMAT_R8_UINT`, usage storage.
- `"set"`: binding 0 a storage image, binding 1 a combined image sampler, each for the compute and the fragment stage,
  since the street reads them too. It reads the beam from Step 11 on and the rate image from Step 12 on. The set's
  writes, as in [Lesson 31](lesson:31#step-11), Step 11, name the rate image's view in `GENERAL`, the beam's view and
  sampler in `SHADER_READ_ONLY_OPTIMAL`.
- `"pipelines"`: `ComputePipelineBuilder` ([Lesson 55](lesson:55#step-13), Step 13) of `rates.comp`, with the set's
  [[layout]] and a push constant range of the 16-byte `Lamp`, a public struct. Its four floats are `x`, `y`, `height`
  (260) and `radius` (210).

Each frame, first, a barrier [[moves]] the rate image from `UNDEFINED` to `GENERAL`, where a storage image is written.
The barrier is from no stage to the compute shader's storage writes. What the image held is dropped, and every tile is
written again. Then the pipeline, the set, the lamp pushed, the dispatch, and the night's clear as before.
@end

@byhand
Q: The rate image made `R8_UNORM`, the shaders still `r8ui`?
A: Stage 4 stops (run a09). The layer (1.4.357) reports at the dispatch and at the draw: "the storage image descriptor
[VkDescriptorSet 0x120000000012, Set 0, Binding 0, Index 0, variable "rates"] requires UINT component type, but bound
descriptor format is VK_FORMAT_R8_UNORM." (`VUID-vkCmdDispatch-format-07753`, `VUID-vkCmdDraw-format-07753`).
Q: The device asked for without `shaderStorageImageExtendedFormats`?
A: All nine checks pass (run a12): the course's GPU has storage on `R8_UINT` either way, and "Enabling or disabling the
feature via vkCreateDevice has no practical effect", the specification says. What the feature buys is the choice: the
framework then picks only a GPU that promises it. Checked only by reading.
Q: No guard: every invocation stores?
A: Stage 3 stops (run a10): its check "The decision asks the rate image's size" looks for the instruction `imageSize`
compiles to. At 512 by 512 no invocation is past the edge, so what an unguarded store would do is checked only by
reading.
Q: The light measured at the tile's centre?
A: Tile (58, 33) gets 0.290 there, under 0.30: 2 by 1 where its corner pixels are lit, and "A tile the light only
touches is decided by its brightest point" fails (run a03).
Q: The sizes written as they are, `(2 << 2) | 2` and `(2 << 2) | 1`?
A: 10, 4 by 4, in the dark, and 9, 4 by 2, at the edge: "At the edge of the light" fails (run a01). 2 by 1 written as 1
by 2, `(0 << 2) | 1`, fails the same check (run a06).
Q: The code worked out, never stored?
A: Stage 3 stops (run a11): "The rates are written into the rate image with imageStore" looks for that instruction, and
nothing else writes the rate image.

**Also required.** The push block's three members in the order of the C++ `Lamp`, 16 bytes: the shader finds the foot
at byte 0, the height at 8 and the radius at 12. The rate image [[moved]] from `UNDEFINED` each frame: the framework
waits for each frame's fence before the next, which orders this frame's writes after the last frame's reads. Both
checked only by reading.

@nudge
Which built-in variable says which tile an invocation is, and what type does `imageSize` give back?

@nudge
The nearest point of a square to a point: what does `clamp` do to each coordinate?

@nudge
In GLSL, an unsigned constant is written with a `u`. What does `imageStore` of an `r8ui` image take as its value?

@mine

@seen Every stage runs now. The rates are decided, but nothing reads them: the picture is still the night's clear, rgb(8, 8, 13), and only the dark stone's check passes, its 64 pixels one colour because every pixel is.

## Step 11 · The street, at full rate {think sim=11}

Two new shaders, `Shaders/street.vert` and `Shaders/street.frag`, and a second pipeline: each frame draws the street
over the whole target in place of the night's clear. The fragment shader, `street.frag`, works everything out at one
point, `ShadingPoint()`, which for now returns `gl_FragCoord.xy`, the pixel's own centre. One pixel on a stone, worked
on the CPU:

```
glm::vec2 p{385.5f, 357.5f};                              // pixel (385, 357)'s centre: its shading point, for now
float row = std::floor(p.y / 32.f);                       // 11: an odd row, shifted half a cell across
glm::vec2 q{p.x + 16.f, p.y};                             // (401.5, 357.5)
glm::vec2 cell = glm::floor(q / 32.f);                    // (12, 11)
glm::vec2 local = q - (cell + 0.5f) * 32.f;               // (1.5, -10.5): 10.6 from the cell's centre, inside 14
glm::vec3 slope(2.f * 6.f * local / (14.f * 14.f), 1.f);  // (0.092, -0.643, 1): 1.19 long
glm::vec3 N = glm::normalize(slope);                      // (0.077, -0.539, 0.839): 1 long
float grain = Grain(p);                                   // -1: at a pixel's centre the grain is +1 or -1 each way
```

(`Grain(p)` is the README's grain, 0.5 (sin(π mod(p.x, 2)) + sin(π mod(p.y, 2))).)

**The contract.** `street.vert`'s one triangle covers the target; `street.frag` colours each pixel from
`ShadingPoint()` alone, as the README's formula gives it, with nothing interpolated. Each frame draws it over the whole
target in one rendering, then leaves the target in `FinalLayout()`.

The stones are rows of cells 32 pixels high, every other row shifted by half a cell; within 14 pixels of a cell's
centre is a domed stone, outside it the mortar. A dome of height `6 (1 - r² / 14²)` slopes by `-2 x 6 x local / 14²`,
so its normal is `(2 x 6 x local / 14², 1)` made unit length ([Lesson 09](lesson:9#step-4), Step 4: only unit vectors
give cosines). Each stone's shade comes from the README's integer hash of its cell, the same on every GPU. The light
is Blinn-Phong ([Lesson 09](lesson:9#step-7), Step 7): `L` to the lamp at its height, `V` straight up (the camera
looks down), `H = normalize(L + V)`, and `(moon + max(N . L, 0) x light) x albedo + pow(max(N . H, 0), 32) x light x
0.5`. There, light is the lamp's colour times the beam at u. The albedo is multiplied by `1 + 0.3 Grain(p)`: at
full rate a fine chequer. Step 12 is where it tells the rate.

`street.vert` makes the corners (-1, -1), (-1, 3) and (3, -1) from `gl_VertexIndex`: one triangle that covers every
pixel, no vertex buffer.

@details Deeper: the pipeline, and the frame
The pipeline is a `GraphicsPipelineBuilder` ([Lesson 21](lesson:21#step-14), Steps 14 to 24)
with the two shaders, the target's format, the set's [[layout]] and a push constant range of `Lamp` for the fragment
stage. Each frame: the target to `COLOR_ATTACHMENT_OPTIMAL`, a rendering not loaded (the triangle covers it) and
stored, the draw of 3 vertices, then the target to `FinalLayout()`.
@end

@byhand
Q: The stone's normal left as it is made, not normalized?
A: It is up to 1.32 long at a stone's rim. At pixel (385, 357) it is 1.19 long and its N . H to the 32nd is 17 where it
should be 0.06 (`renders/normal_length.out`): the pixel turns white, and six checks fail (run a13).
Q: Phong's [[reflected]] vector in place of the halfway vector?
A: Five checks fail (run a14), "The highlight is Blinn's" among them, whose pixel (166, 300) is at the edge of a glint:
Phong's glint is smaller.
Q: The highlight multiplied by the stone's albedo?
A: Five checks fail (run a15), "The highlight is the lamp's colour" among them: its pixel (257, 239), in a glint, is
121, 100, 75 where 192, 163, 122 is expected.
Q: The beam read at u x 256, as if its coordinate counted texels?
A: Every point past the first texel's width reads the clamped last texel, 0: the pool goes dark, and seven checks fail
(run a16).

**Also required.** The README's hash, in integer arithmetic: a hash made of `sin` and `fract` gives other numbers on
another GPU, and the stones other shades, while the checks read exact colours. Checked by the picture.

**Write** `street.vert`, plumbing: the one triangle above. `street.frag` as the README gives it, with
`ShadingPoint()` returning `gl_FragCoord.xy` for now. In `Spotlight.cpp`, the street's pipeline in `"pipelines"`, and
the frame's rendering in place of the clear.

@nudge
Which is shifted on odd rows, the point or the cell, and by how much?

@nudge
`L` goes from the street to the lamp. The street is at height 0: what are the two points as `vec3`?

@mine

@seen The street, lit, and every pixel shaded on its own: six checks pass. The three that need coarse rates fail: pixel (472, 181) is 71, 64, 60, the grain at its own centre, where 2 by 1 would make it 61, 55, 52; pixel (142, 6) in the dark is 35, 36, 47; and the dark stone's pixels scatter by 0.0273.

## Step 12 · The rates, emulated {think sim=12}

`ShadingPoint()` in `street.frag` again, and one barrier in `Spotlight.cpp`: the street shaded at the rates `rates.comp`
decided, the way a GPU without the extension must do it.

**The maths, whole.** A pixel at `gl_FragCoord` p (its centre, x.5 and y.5) takes the texel "x' = floor(x / region_x)",
the same down: its tile, `ivec2(p) / 8`. It reads the code there and decodes it as Step 1 does: the width
`2^((code >> 2) & 3)`, the height `2^(code & 3)`. With the areas laid from the target's corner, the pixel is in area
`floor(p / size)`, counted from the corner, and that area's centre is half a size on: `(floor(p / size) + 0.5) x size`.
Every pixel of an area works out the same point, so every one gets the same colour, as one invocation would give them
all. At full rate the size is 1 and the point is the pixel's own centre.

One pixel at the pool's edge, worked on the CPU:

```
glm::vec2 frag{472.5f, 181.5f};                                        // gl_FragCoord of pixel (472, 181)
glm::ivec2 tile = glm::ivec2(frag) / 8;                                 // (59, 22)
uint32_t code = 4u;                                                     // what rates.comp wrote there: 2 x 1
uint32_t width = 1u << ((code >> 2) & 3u);                              // 2
uint32_t height = 1u << (code & 3u);                                    // 1
glm::vec2 size{float(width), float(height)};                            // (2, 1)
glm::vec2 area = glm::floor(frag / size);                               // (236, 181): the 237th area of its row
glm::vec2 point = (area + 0.5f) * size;                                 // (473, 181.5): between pixels 472 and 473
float grain = Grain(point);                                             // -0.5: x on a whole number gives 0
```

@question 143 0
**In the dark.** Pixel (142, 6) is in tile (17, 0), whose code is 5. What is the x of its shading point?
@hint
Code 5 is 2 by 2. Which area of 2 pixels across holds x 142.5?
@worked
floor(142.5 / 2) = 71; (71 + 0.5) x 2 = 143. Its y is 7, the same way.
@end

@question 0 0
**Its grain.** What is the grain at (143, 7)?
@hint
The grain is 0 on a whole number, each way.
@worked
0: both coordinates are whole numbers. That is why the dark is plain: 2 by 2 leaves none of the grain.
@end

@question 473 0
**The neighbour.** Pixel (473, 181), in the same tile as (472, 181). What is the x of its shading point?
@hint
floor(473.5 / 2).
@worked
236 again, so 473: the two pixels share one point and one colour.
@end

@question 16 0
**Areas in a tile.** How many fragment areas does one 8 by 8 tile at 2 by 2 hold?
@hint
How many across, how many down?
@worked
4 across and 4 down: 16, one shading each where a GPU applies the rate (Step 1's table).
@end

**Write** `ShadingPoint()` in `street.frag`: the rate image at binding 0, `r8ui`, `readonly uimage2D`, read with
`imageLoad` at the pixel's tile. Its edge cases: code 0 gives the pixel's own centre; the width comes from bits 2 and
3, the height from bits 0 and 1; the point is the area's centre, never its corner.

In `Spotlight.cpp`, after the dispatch, a barrier on the rate image, in `GENERAL`, from the compute shader's writes to
the fragment shader's reads. Steps 1 and 2 of [Lesson 68](lesson:68#step-1) say what is made available, and who waits.

@byhand
Q: The code's width and height swapped when it is read?
A: The 2 by 1 tiles shade as 1 by 2, and "At the edge of the light" fails (run a07).
Q: The area's corner, `floor(p / size) x size`, in place of its centre?
A: At full rate every pixel is shaded at its corner, a whole number, where the grain is 0: seven checks fail (run a05).
Q: The code read, and the pixel's own centre used anyway?
A: The dark keeps its grain: three checks fail (run a04).
Q: The barrier left out?
A: Stage 4 stops (run a08). The layer (1.4.357, with synchronization validation, which FRG turns on) reports:
"vkCmdDraw(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_FRAGMENT_BIT reads VkImageView
0xf000000000f, which was previously written by vkCmdDispatch."

@nudge
`1u << n` is 2 to the n as a `uint`. What turns it into the float a `vec2` needs?

@nudge
`floor(p / size)` is which area. How do you get from an area's number to its centre, in pixels?

@mine

@seen All five stages, all nine checks: the street at the rates the decision chose, emulated. Look at the pool's edge: the fine grain turns to rows of stripes, then to nothing in the dark.

## Step 13 · The rates, applied by the GPU {think sim=13}

The GPU's path: an option `--vrs`, `auto` or `emulate`; the extension and its feature asked for without being
required; and, when the GPU has them, the rate image handed to the rasterizer. A rate can come from the pipeline, the
primitive and the attachment, and two combiners join them (Step 5's Deeper box). One pixel at the pool's edge:

```
VkExtent2D pipeline{1u, 1u}, primitive{1u, 1u}, attachment{2u, 1u};                  // a pixel at the pool's edge
VkExtent2D first = Combine(VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR, pipeline, primitive);    // 1 x 1: the pipeline's
VkExtent2D used = Combine(VK_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE_KHR, first, attachment);    // 2 x 1: the rate image's
VkExtent2D kept = Combine(VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR, first, attachment);       // 1 x 1: KEEP twice
```

(`Combine(op, a, b)` is the specification's combine of two rates: KEEP gives `a`, REPLACE gives `b`.)

**The contract.** A step `"rates"`, right after `"device"`, takes the GPU's path when `--vrs` is `auto` and the device
has the extension, `attachmentFragmentShadingRate` and 8 by 8 rate image texels. It logs which path, and why.

@details Deeper: the GPU's path, piece by piece
The log line is "rates: applied by the GPU (VK_KHR_fragment_shading_rate), tiles of 8 x 8" or "rates: emulated in the
fragment shader (why)". On the GPU's path:

- the rate image is also a shading rate attachment;
- the street's pipeline takes the attachment's rate;
- `street.frag` is built with `DEVICE_RATES` defined;
- each frame hands the rate image to the rasterizer.

Elsewhere nothing changes.

- **Asked for, not required.** `OptionalExtension` and `Optional` ([Lesson 06](lesson:6#step-16), Step 16) let the
  framework choose a GPU without them; `Features().IsExtensionEnabled()` and `IsEnabled()`
  ([Lesson 10](lesson:10#step-37), Step 37) say, after the device is made, what it has. The option is
  `AddChoiceOption` of an enum `Rates` (`Auto`, `Emulate`) with the table `"auto"` and `"emulate"`.
- **8 by 8, or not at all.** The device's smallest and largest rate image texels are in
  `VkPhysicalDeviceFragmentShadingRatePropertiesKHR`, read through `vkGetPhysicalDeviceProperties2` with it chained.
  If 8 by 8 is outside them, the app emulates, and says why.
- **One shader, two builds.** On the GPU's path `gl_FragCoord` is already the area's centre (Step 5), so
  `ShadingPoint()` returns `gl_FragCoord.xy`. Built with `DEVICE_RATES` defined, `street.frag` is that; without, it is
  Step 12's emulation. `AddShader` takes a file, a stage and defines.
- **The pipeline.** Made with `VK_PIPELINE_CREATE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR`, and a
  `VkPipelineFragmentShadingRateStateCreateInfoKHR` chained to it, which sets its own rate 1 by 1, and combiners KEEP
  then REPLACE. `AddExtensionStruct` keeps only the structure's address, and `Build` reads it later. So keep the
  structure a member.
- **The rate image, handed over.** Usage `FRAGMENT_SHADING_RATE_ATTACHMENT` as well as storage. After the dispatch, the
  barrier goes to the stage `FRAGMENT_SHADING_RATE_ATTACHMENT`, the access `FRAGMENT_SHADING_RATE_ATTACHMENT_READ`, the
  layout `FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR`, in place of Step 12's. The rendering names the rate image's
  view in a `VkRenderingFragmentShadingRateAttachmentInfoKHR`, in that layout, with texels of 8 by 8, in its `pNext`.
@end

@byhand
Q: Run with `--vrs emulate` on the course's GPU. What does the log say?
A: "rates: emulated in the fragment shader (--vrs emulate)", and all nine checks pass (run [[reference]]-a-emulate).
Without the option, the reason is "VK_KHR_fragment_shading_rate not offered" (run [[reference]]-a).
Q: The extension and the feature required, not optional?
A: The framework would choose no GPU here at all, where the app must still run, emulated. No run here made them
required: checked only by reading.
Q: Combiners KEEP both times?
A: The pipeline's 1 by 1 is kept (the trace's last line), so the picture is full rate everywhere and "In the dark" would
fail on your GPU. REPLACE needs `attachmentFragmentShadingRate`
(`VUID-VkGraphicsPipelineCreateInfo-pDynamicState-04502`). Not run here.
Q: The usage, the layout, the texel size, the flag: what if one is missing?
A: Each is a rule of the GPU's path (Step 5's Deeper box). They are the usage (`-06148`), the layout (`-06147`),
texels within the device's (`-06150`, `-06151`; the app checks them in `"rates"`), and the flag
(`VUID-vkCmdDraw-imageView-06183`). The feature is needed for `R8_UINT` with the attachment usage
(`VUID-VkImageViewCreateInfo-attachmentFragmentShadingRate-12386`), and for the barrier's stage
(`VUID-VkImageMemoryBarrier2-dstStageMask-07316`). So all of it is done only on the GPU's path. Not run here.
Q: `street.frag` left as the emulation on the GPU's path?
A: The GPU has shaded each area at its centre already; the emulation would work out a centre from the pixel and read a
rate image that is now an attachment. Both builds compile and pass `spirv-val` here (`renders/shaders.out`, Step 19);
neither ran on a GPU with the extension.

**Write** the option, the step `"rates"`, and the GPU's path in `MakeRateImage`, `MakePipelines`, `ExecuteIteration`
and `street.frag`.

@nudge
Where does the rendering's shading rate attachment go: into `VkRenderingInfo` itself, or chained to it?

@nudge
On the course's GPU every `if` of the GPU's path is false. What in your log says which way the app went?

@mine

@seen The same picture, all nine checks: on the course's GPU the app takes the emulation, and its log, `Apps/102a/Output/RunApps/Spotlight.log`, says "rates: emulated in the fragment shader (VK_KHR_fragment_shading_rate not offered)".

## Step 14 · App B: the app, its device, and four samples a pixel {quick sim=14}

App B's first form runs: a device that can draw, then the image it draws into, four samples a pixel, the target's
size and format. Each frame begins a rendering into it that clears its samples and, when the rendering ends, resolves
them into the target: nothing is drawn yet, so the frame is black. The attachment that does both:

```
VkRenderingAttachmentInfo colour = Rasterizer::MakeResolvingColorAttachment(samplesView, targetView, VkClearColorValue{});
// colour.loadOp: CLEAR; colour.storeOp: DONT_CARE, the samples are not kept; colour.resolveMode: AVERAGE
// colour.imageLayout and colour.resolveImageLayout: COLOR_ATTACHMENT_OPTIMAL
```

(`samplesView` is the view of the image of four samples a pixel, `targetView` the target's.)

**The contract.** `Setup` runs `"device"`, as App A's, then `"samples"`: four samples a pixel, or `NotSupported` if the
target's format cannot be drawn with four. The framework logs that before it ends the run with code 1. Each frame
clears the samples, resolves them into the target, leaves it in `FinalLayout()`, and submits once.

@details Deeper: the tools the step uses
`ChooseSampleCount` ([Lesson 45](lesson:45#step-13), Step 13) gives the highest count, at most the one wanted, that
every attachment's format can be drawn with: here the one format `TargetFormat()`. Anything but 4 is refused: the
checks read edges blended from four samples. The samples' image is an `ImageBuilder` of the target's size and format,
`SetSamples` of 4, usage colour attachment. Nothing reads it but the resolve. The attachment above comes from
`MakeResolvingColorAttachment` ([Lesson 45](lesson:45#step-15), Step 15). Both images go to `COLOR_ATTACHMENT_OPTIMAL`
for the rendering, then the target to its `FinalLayout()`. The log line is "4 samples a pixel, resolved into the
target".
@end

@byhand
Q: One sample a pixel, drawn straight into the target?
A: The petal's edge pixel (136, 62) is all ground, and "A petal's edge is a blend of its samples" fails (run b15).
Q: The resolve taking sample 0 in place of the average?
A: Stage 4 stops (run b06). The layer (1.4.357) reports at the rendering: "vkCmdBeginRendering():
pRenderingInfo->pColorAttachments[0].resolveMode (VK_RESOLVE_MODE_SAMPLE_ZERO_BIT) must be VK_RESOLVE_MODE_NONE or
VK_RESOLVE_MODE_AVERAGE_BIT for non-integer formats (VK_FORMAT_R8G8B8A8_UNORM)."
(`VUID-VkRenderingAttachmentInfo-imageView-06129`).

**Also required.** The class `Apps::Mandala` in `Source/Mandala.hpp` and `Source/Mandala.cpp`, `main.cpp` only running
it, and one `Submit` a frame. Checked only by reading.

**Write** `main.cpp`, `Mandala.hpp` and `Mandala.cpp`.

@details Need a reminder? std::array as a span
`ChooseSampleCount` takes its formats as a `std::span<const VkFormat>`. A `std::array<VkFormat, 1>` of one format
converts to one: the span then views that array's one element.
@end

@nudge
`ChooseSampleCount` can give back fewer than 4. What does `Setup` return then?

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/petal.frag`, Step 16's.

## Step 15 · The rings: a rate image made on the CPU {quick sim=15}

App B's rates never change, so they are worked out once, on the CPU: each 8 by 8 tile gets a code by how far its
centre is from the target's centre. A small function `RateCode(width, height)` says Step 1's encoding once:

```
uint8_t full = RateCode(1u, 1u);                                          // 0
uint8_t wide = RateCode(2u, 1u);                                          // 4: log2 of 2 is 1, shifted left by 2
uint8_t coarse = RateCode(2u, 2u);                                        // 5: 4, ORed with 1
float d = std::hypot((31 + 0.5f) * 8.f - 256.f, (20 + 0.5f) * 8.f - 256.f);  // 92.1: tile (31, 20), 1 x 1
```

**The contract.** A step `"rate image"` gives each tile a code by its centre's distance from the target's centre:

- nearer than 100 pixels, 1 by 1;
- nearer than 180, 2 by 1;
- the rest 2 by 2.

It logs how many tiles have each, copies the codes into an `R8_UINT` image, and makes the sampler the shader reads it
through. A failure comes back as it was.

@details Deeper: the step, piece by piece
Of a power of two, the logarithm is the count of zero bits below its one bit: `std::countr_zero`. The codes go row
after row, `codes[ty * width + tx]`, as the copy reads a tightly packed buffer. The log line is "rate image: 64 x 64
tiles, 484 at 1 x 1, 1092 at 2 x 1, 2520 at 2 x 2". The upload is as for App A's beam: one region from
`MakeBufferImageCopy`, a staging buffer from `HostBuffer`, `ImmediateSubmit` with `TRANSFER_DST_OPTIMAL`, the copy,
then `SHADER_READ_ONLY_OPTIMAL`, the layout its reader needs (Step 17). The image's usage is transfer destination and
sampled. The sampler is of nearest texels, clamped to the edge: the shader reads with `texelFetch`, which filters
nothing, but a combined image sampler still needs a sampler.
@end

@byhand
Q: Tile (31, 10)?
A: Its centre, (252, 84), is 172.0 from the middle: under 180, so 2 by 1, code 4.
Q: The sizes written as they are, `(w << 2) | h`?
A: 1 by 1 becomes 5, 2 by 2, and the middle loses its grain: four checks fail (run b01).
Q: The height's logarithm in bits 2 and 3?
A: 2 by 1 becomes 1 by 2: two checks fail, on the middle ring and on gold (run b04).
Q: Every tile 1 by 1?
A: The middle ring and the outside keep their grain: four checks fail (run b02).

**Also required.** The rate image in `SHADER_READ_ONLY_OPTIMAL` after the copy, the layout Step 17's set names.
Checked only by reading.

**Write** `RateCode` and the step `"rate image"`.

@details Need a reminder? std::countr_zero
`std::countr_zero(x)`, from `<bit>`, counts the zero bits of an unsigned `x` below its lowest one bit: 0 for 1, 1 for
2, 2 for 4. For a power of two, that is its logarithm.
@end

@nudge
Tile (tx, ty) spans pixels tx x 8 to tx x 8 + 8 across. Where is its centre?

@mine

@seen Still stage 3. The app is not run until stage 3 passes, so its log line is first seen at Step 17.

## Step 16 · Four slices, one set, and the mandala at full rate {think sim=16}

Two new shaders, `Shaders/petal.vert` and `Shaders/petal.frag`, and in `Mandala.cpp` the buffer, the set and the
pipeline. One uniform buffer holds four slices, the ground's and each ring's: a colour and a shape. One set holds one
slice at a time; each of the four draws binds it with its own slice's offset. The offsets, by numbers:

```
VkDeviceSize stride = Descriptors::DynamicStride(sizeof(Mandala::Slice), 16u);   // 32: already a multiple of 16
std::array<uint32_t, 1> gold{static_cast<uint32_t>(2u * stride)};                // 64: slice 2, the gold ring's
std::vector<std::string> problems = Descriptors::ValidateDynamicOffsets(bindings, gold, limits);  // none
```

(`bindings` is the set's one binding, a `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC`; `limits` a device's, with
`minUniformBufferOffsetAlignment` 16 on the course's GPU and yours.)

**The contract.** Three more steps:

- `"slices"`: the README's four slices one stride apart in a uniform buffer;
- `"set"`: one set of a dynamic uniform buffer, with every offset checked first;
- `"pipeline"`: a pipeline at the image's sample count.

Each frame draws the ground and the three rings, each bound with its slice's offset.

@details Deeper: the step, piece by piece
The first step logs "slices: 4 of 32 bytes, 32 apart".

- **The slices** ([Lesson 32](lesson:32#step-10), Step 10). A `struct Slice { glm::vec4 colour; glm::vec4 shape; }`,
  public in `Mandala`, is 32 bytes in std140 and in C++, with a `static_assert` that it is. The stride comes from
  `DynamicStride`: the slice's size rounded up to the device's `minUniformBufferOffsetAlignment`. Slice k is copied at
  k times the stride.
- **One set, bound four times.** Binding 0 is a `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC` for the vertex and
  fragment stages, written once with the buffer and a range of one slice. In `Setup`, `ValidateDynamicOffsets`
  ([Lesson 32](lesson:32#step-11), Step 11) checks each offset, each problem a `Failed` of `InvalidArgument`. The set
  is bound with one offset through `BindDescriptorSet` ([Lesson 32](lesson:32#step-12), Step 12).
- **Petals from numbers.** A ring's petal is 12 slices along it, two triangles each, 72 vertices; `petal.vert` makes
  each corner from `gl_VertexIndex` (which slice, which corner) and `gl_InstanceIndex` (which petal), as the README
  gives it. A ring is a draw of 72 vertices and one [[instance]] a petal; the ground (petals 0) is one triangle of 3.
- **Colour from the point.** `petal.frag` works everything out from `ShadingPoint()` alone, as the README gives it.
  It finds the angle round the centre, which petal's middle line the point is nearest, how far across the petal it
  is, and how far out. Nothing is interpolated (Step 5). The grain, as App A's.
- **The pipeline.** Both shaders, `CullMode::None`, the target's format, `SetSampleCount` of the image's 4, the set's
  [[layout]], and a push constant range of a `glm::vec2`, the target's centre, for the vertex and fragment stages.
@end

@byhand
Q: Binding 0 a plain `UNIFORM_BUFFER`, still bound with an offset?
A: `ValidateDynamicOffsets` stops `Setup`: "dynamic offsets: 1 given, 0 needed, one per dynamic descriptor
(VUID-vkCmdBindDescriptorSets-dynamicOffsetCount-00359)", and stage 4 stops with exit code 1 (run b13).
Q: The descriptor written with `VK_WHOLE_SIZE` as its range?
A: Stage 4 stops (run b12). The layer (1.4.357) reports each bind with an offset but 0, "vkCmdBindDescriptorSets():
pDynamicOffsets[0] is 32, but must be zero since the buffer descriptor's range is VK_WHOLE_SIZE in descriptorSet #0
binding #0 descriptor[0]." (`VUID-vkCmdBindDescriptorSets-pDescriptorSets-06715`), then 64 and 96.
Q: Every draw bound with the offset 0? The offsets in the reverse order?
A: The ground four times, all seven checks fail (run b10); reversed, every check fails too (run b11).
Q: The stride the slice's size, not rounded to the alignment?
A: All seven pass (run b14): 32 is already a multiple of 16, the alignment of both the course's GPU and yours. A slice
of 40 bytes would need a stride of 48. Checked only by reading here.
Q: The pipeline left at one sample, the image at four?
A: Stage 4 stops (run b07): the layer (1.4.357) reports at every draw that
"VkRenderingInfo::pColorAttachments[0].imageView was created with an image sample count (VK_SAMPLE_COUNT_4_BIT) which
does not match the corresponding VkPipelineMultisampleStateCreateInfo::rasterizationSamples (VK_SAMPLE_COUNT_1_BIT)."
(`VUID-vkCmdDraw-multisampledRenderToSingleSampled-07285`). The other way round, the image at one sample, adds the
resolve's "must not have a VK_SAMPLE_COUNT_1_BIT when resolveMode is VK_RESOLVE_MODE_AVERAGE_BIT"
(`VUID-VkRenderingAttachmentInfo-imageView-06861`, run b08). The framework's messenger lets the calls go on; each run
fails at its end on the count.

**Also required.** The order of `Slice`'s two members as the shaders' block declares them: std140 lays two `vec4` at 0
and 16. Checked only by reading.

**Write** `petal.vert` and `petal.frag` as the README gives them, `ShadingPoint()` returning `gl_FragCoord.xy` for now,
and the three steps and the draws in `Mandala.cpp`.

@details Need a reminder? std::memcpy
`std::memcpy(to, from, n)`, from `<cstring>`, copies `n` bytes from one address to another, whatever they hold.
`bytes.data() + k * stride` is the address of slice k's place in a vector of bytes.
@end

@nudge
`BindDescriptorSet` takes its offsets as a span. What holds exactly one offset?

@nudge
`atan(d.x, -d.y)` is the angle from straight up, clockwise, on a target whose y grows down. How does `mod` turn it into
the angle from the nearest petal's middle line?

@mine

@seen Stage 3 stops: `petal.frag` has no `OpImageFetch` yet, and `RunApps` checks the shader before it runs the app. The mandala is first drawn at Step 17.

## Step 17 · The rates, emulated {quick sim=17}

App A's emulation, read another way. App A's rate image was a storage image, read with `imageLoad`. This one was
copied in once and is a sampled image, read with `texelFetch`, which takes integer texel coordinates and a level
and filters nothing. One pixel of the middle ring:

```
glm::vec2 frag{256.5f, 100.5f};                             // gl_FragCoord of pixel (256, 100)
glm::ivec2 texel = glm::ivec2(frag) / 8;                     // (32, 12): texelFetch's coordinates, at level 0
uint32_t code = 4u;                                          // what Step 15 wrote there: the middle ring, 2 x 1
glm::vec2 size{2.f, 1.f};                                    // decoded as in Step 12
glm::vec2 point = (glm::floor(frag / size) + 0.5f) * size;   // (257, 100.5): pixels 256 and 257 share it
```

(Tile (32, 12)'s centre, (260, 100), is 156.1 from the middle: under 180, so 2 by 1.)

**The contract.** The set gains binding 1, the rate image and its nearest sampler for the fragment stage, in
`SHADER_READ_ONLY_OPTIMAL`. Each pixel's `ShadingPoint()` reads its tile's code with `texelFetch` (a `usampler2D`) and
returns the centre of its fragment area, as App A's. Each pixel's four samples all take that colour: inside a petal
all four agree, on an edge the resolve blends the petal's with the ground's.

@byhand
Q: The code read with `texture()` at the tile's centre?
A: Stage 3 stops (run b05): "The emulation reads its tile's rate with texelFetch" looks for `OpImageFetch`.
Q: The code read at the pixel, not its tile?
A: Most pixels read outside the 64 by 64 image, which holds no rate for them; here the middle ring and the outside were
shaded at full rate, and four checks fail (run b03).

**Write** binding 1 in `"set"` (the allocator one combined image sampler more) and `ShadingPoint()` in `petal.frag`.

@nudge
`texelFetch` takes an `ivec2` and a level. What turns `gl_FragCoord.xy` into its tile's texel?

@mine

@seen All five stages, all seven checks: the mandala at its rings' rates, emulated. Its log, `Apps/102b/Output/RunApps/Mandala.log`, has "rate image: 64 x 64 tiles, 484 at 1 x 1, 1092 at 2 x 1, 2520 at 2 x 2" (the [[reference]] app's line is in `renders/appvariants.out`, under [[reference]]-b).

## Step 18 · The rates, applied by the GPU {quick sim=18}

App B's path for a GPU that applies the rates, as App A's Step 13:

- the option `--vrs`;
- the extension and the feature optional;
- the step `"rates"` with its log line;
- the pipeline's flag and combiners;
- `petal.frag` built with `DEVICE_RATES`;
- the rendering naming the rate image.

Four samples a pixel and a coarse rate together, by numbers:

```
uint32_t samples = 4u;                // App B's samples a pixel
uint32_t covered = 2u * 2u * samples; // 16: one 2 x 2 fragment covers 16 samples
bool fits = covered <= 32u;           // true: your GPU's maxFragmentShadingRateCoverageSamples is 32
```

**The contract.** As App A's Step 13, and on the GPU's path:

- the rate image's usage adds the attachment usage to `SAMPLED`;
- the copy leaves it in `FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR`;
- binding 1 is not written.

Elsewhere it is as at Step 17.

@details Deeper: why no barrier, and why `SAMPLED` stays
Here nothing writes the rate image after its copy, and one thing reads it: the GPU, or the shader. So the copy leaves
it in the layout of its one reader, and no barrier is needed in the frames. The usage keeps `SAMPLED` on both paths,
since the rendering names the rate image by its view. A view is made by `Image::Create`
([Lesson 26](lesson:26#step-19), Step 19) only when the usage has one of six (sampled, storage, colour attachment,
depth and stencil attachment, transient attachment, input attachment). The attachment usage is not one of them.
"Implementations must support at least the
following shading rates": 2 by 2 and 2 by 1 at four samples (Step 5). Your GPU's
`maxFragmentShadingRateRasterizationSamples` is 16 samples a pixel, "the maximum sample rate supported when a fragment
covers multiple pixels".
@end

@byhand
Q: Run with `--vrs emulate` on the course's GPU?
A: "rates: emulated in the fragment shader (--vrs emulate)", and all seven checks pass (run [[reference]]-b-emulate).
Q: The attachment usage alone with the copy's, `SAMPLED` dropped?
A: `View()` would be null, the rendering would have no shading rate attachment, and the GPU would shade every pixel
1 by 1. No rule is broken then, so the layer says nothing (`VUID-vkCmdDraw-imageView-06183` applies only when the view
is not null); "In the middle ring" and "Outside" would fail on your GPU. Not run here.
Q: Sample shading turned on, with its feature?
A: Emulated, all seven checks pass (run b09): the emulation does not know. On the GPU's path the rate "is set to {1,1}
by the implementation" (Step 5), every area 1 by 1, and "In the middle ring" and "Outside" would fail. Not run here.

**Write** the GPU's path of App B, as App A's.

@nudge
Nothing writes the rate image after its copy. Which layout should the copy leave it in, on each path?

@mine

@seen The same picture, all seven checks: the course's GPU takes the emulation, and the log says "rates: emulated in the fragment shader (VK_KHR_fragment_shading_rate not offered)".

# Run it

## Step 19 · Run it {quick}

```
RunApps.bat 102
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's [[reference]] framework in place of yours, every time with the rates emulated: the course's GPU has no
`VK_KHR_fragment_shading_rate`. The GPU's path of either app has not been run. What was checked of it here:

- both apps build with it (it is the same C++);
- `street.frag` and `petal.frag` built with `DEVICE_RATES` defined, and every other shader, compile and pass
  `spirv-val`;
- every rule of Steps 13 and 18 is quoted from the specification (1.4.357):

@terminal renders/shaders.out

On your GPU, an RX 9070 XT, both apps should log "rates: applied by the GPU (VK_KHR_fragment_shading_rate), tiles of 8 x
8" and pass the same checks. Then run each with `--vrs emulate` and compare the two pictures. They should match pixel
for pixel, or within a level or two: where a GPU starts its fragment areas, and how it rounds, are its own. If a
check fails on the GPU's path and passes emulated, look at the GPU's path: Step 13's By hand.

In a window, `RunApps.bat 102a window` and `RunApps.bat 102b window`; both finished apps ran so here, each capture
checked against its spec, with nothing from the validation layer (1.4.357; `renders/window.out`):

@terminal renders/window.out

Then play: `--lamp_x 120 --lamp_y 400` [[moves]] App A's lamp, and its pool of full rate [[moves]] with it.

@box At work
A renderer chooses its rates from whatever says detail will not be seen: little light, as App A's street, or motion,
or depth of field, or the edge of a lens, as App B's mandala. Headsets with eye tracking shade that way, around where
the eye looks. The rate image is often written each frame by a compute pass like App A's, from the frame before
(Part 1's measure, the step between neighbours). And it keeps a fallback: a GPU without the extension
draws the same frame at full rate, or emulates the rate where the coarse look matters, as these apps do to be checked.
@end

# Where this shows up next

- [Lesson 103](lesson:103) is conservative rasterisation.
