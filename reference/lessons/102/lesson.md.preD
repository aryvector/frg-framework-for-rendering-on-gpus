lesson: 102
title: Variable rate shading
emoji: 📐
kind: Shader
time: about three hours: ten minutes of warm-up, forty-five of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 101, about ten minutes. A colleague's check of a pipeline link refuses a link that is right.
Before you open a hint, say how many parts one pipeline library can hold.

@fixit 101a

# Before you start

@outcome
Two apps that shade coarsely where it does not show, on your framework, and `RunApps` checks both. App A lights a
cobbled street at night with one lamp: each frame a compute shader decides, tile by tile, from the lamp's beam (a 1D
image), that the pool of light is shaded at full rate and the dark at 2 by 2, and writes the decision into a rate image.
App B draws a mandala at four samples a pixel, at full rate in the middle and coarser ring by ring outwards, its rates
made once on the CPU, its ground and its three rings four slices of one buffer. Each app has two paths: a GPU that
offers `VK_KHR_fragment_shading_rate` applies the rates itself; elsewhere the fragment shader emulates them. The course's
GPU has no such extension, so every run here is emulated, and the checks read only what the Vulkan specification
promises, so that your GPU's path is judged by the same checks. Measured first, on the course's GPU: how coarse is too
coarse, the rates decided over a frame of four quadrants, and each mistake of that decision.

**Time:** about three hours: ten minutes of warm-up, forty-five of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Shading coarsely {background}

A frame shaded at one rate runs the fragment shader once for every pixel, the middle of a flat sky as often as the edge
of an eye. Variable rate shading lets parts of the screen be shaded once for each block of pixels up to 4 by 4: 2 by 2 and 4 by 4
here, though 2 by 1, 1 by 2, 4 by 2 and 2 by 4 are rates too. The
rasterizer still decides pixel by pixel which pixels a triangle covers, and depth is still tested for each pixel; what
changes is the fragment shader. It runs once for a **fragment area**, and every pixel of the area that the triangle
covers takes its colour. Where in the area the shader's inputs are interpolated depends on the GPU. With one sample a
pixel, the Vulkan specification puts the point "at the center of the fragment area" only on a device whose limit
`sampleLocationSampleCounts` does not include one sample; where it does, the point "must be at the position of the
sample being shaded". Your RX 9070 XT's report lists 1, 2, 4 and 8 samples in that limit, so on your GPU it is the
second case. Step 5 shows how the apps are written so that neither case matters.

@figure areas

The rates come from a small image, the **shading rate attachment**, one texel for each tile of the framebuffer. The tile's
size is the application's choice, between the device's `minFragmentShadingRateAttachmentTexelSize` and
`maxFragmentShadingRateAttachmentTexelSize`, each a power of two. The specification
decodes each texel's value as a width of 2^((texel / 4) & 3) and a height of 2^(texel & 3): written,
`(log2(width) << 2) | log2(height)`, so 1 by 1 is 0, 2 by 2 is 5 and 4 by 4 is 10. It says two things more: "Applications
must not specify a width or height greater than 4", and the rate used must be one that
`vkGetPhysicalDeviceFragmentShadingRatesKHR` lists, a rate it does not list being clamped to one it does.

All of that is `VK_KHR_fragment_shading_rate`, and the course's GPU does not offer it: this lesson's two apps ask, and
each writes "rates: emulated in the fragment shader (VK_KHR_fragment_shading_rate not offered)" in its log (App A
from Step 13 on, App B from Step 18). Your GPU does: the RX 9070 XT's report lists the extension, its three features, fragment sizes up to 2 by
2, and rate image texels of 8 by 8 and no other size. Part 1 measures the half that runs anywhere, deciding the rates;
Step 5 says how the apps apply them, on a GPU that can and on one that cannot.

## Step 2 · How coarse is too coarse {background}

A fragment area of size s puts a pixel up to (s - 1) / 2 pixels from where its colour was computed, in each direction:
half a pixel across and half down at 2 by 2, one and a half each way at 4 by 4. Where the colour changes by at most a
step from one pixel to the next, a pixel is wrong by at most that distance times the step, for each direction the colour
changes in: a colour that changes only across, or only down, by one and a half steps at 4 by 4; one that changes both
ways, by up to one and a half steps across plus one and a half down, twice as much. The rule below takes the first case,
and the frame has only that: each of its quadrants changes one way, or not at all. A frame of diagonal gradients would
need the limits halved. With a budget of two levels of an 8-bit colour, 2/255, a tile may take 4 by 4 when
its step is at most (2/255) / 1.5, 2 by 2 at most (2/255) / 0.5, and otherwise full rate. The step is measured on the
previous frame: the largest difference in luminance, in each 8 by 8 tile, between a pixel and its neighbour to the right
or below. (Luminance is a colour's brightness as one number: 0.2126 of its red, 0.7152 of its green and 0.0722 of its
blue. For a grey it is the grey itself.)

@figure budget

The frame, 128 by 128, is four quadrants: a flat colour; a grey gradient across, 0.2 to 0.6; horizontal stripes two
pixels high; and vertical stripes two pixels wide. The gradient's neighbouring pixels differ by 1 or 2 levels, its 0.4
over 63 pixels rounded to 8 bits: a step of 2/255, 0.0078, over the 4 by 4 limit and under the 2 by 2 one. The stripes
change by 0.6 at every edge. And one thing more, a **speck**: a single black pixel at (47, 23) in the flat quadrant, the
last pixel, row 7 and column 7, of tile (5, 2). A speck so small is a real thing in a frame, a bird far off in a flat sky
or a crack in a wall, and a tile that holds one must stay at full rate, or the speck is lost. It is in the tile's last
pixel on purpose: Step 4 says why.

## Step 3 · Measured: the rates {background}

The decision as this lesson writes it, run on the GPU over the frame, the 16 by 16 rate image read back. Then the
emulation: each pixel given the scene's colour at the centre of its fragment area, laid from the framebuffer's origin
(the specification does not say where a GPU starts them: Step 5), and compared with the frame. The scene is the frame's own description in code; at each
pixel's centre it gave every pixel of `previous_frame.png` (`renders/measure102.cpp`, run by `renders/make.sh`;
everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-10

`renders/make.out` is the run of 20 November: `renders/make.sh`, measured with validation layer 1.4.357 on the course's
GPU, lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318), reading the copy of `previous_frame.png` kept beside it in
`renders/`. The program makes its instance with the validation layer and stops if the layer is missing; the layer's own
words go to `renders/words.out`, which is empty: it said nothing.

Flat tiles 4 by 4 but the speck's, the gradient 2 by 2, the stripes full rate: 9532 fragment shader invocations where
one a pixel is 16384, 58 in every 100. Shaded at those rates, no pixel was more than 1 level off, in the gradient, under
the budget of 2. The emulation is this course's, not a GPU's: what a real one draws depends on the rates it supports and
how it clamps the others.

## Step 4 · Measured: the rule's mistakes {background}

The same, with the rule changed one way at a time:

@terminal renders/make.out 11-28

@figure grids

Compared only across, the horizontal stripes looked flat and took 4 by 4: in each fragment area two rows light and two
dark, one colour, 2048 pixels 153 levels off. Compared only down, the vertical stripes did the same, and the gradient,
which changes only across, took 4 by 4 and came out up to 3 levels off: over the budget.

@terminal renders/make.out 29-46

Compared past the tile's edge, every tile whose neighbour to the right or below is another quadrant's saw that quadrant's
pixels: 15 flat tiles and 8 of the gradient's at full rate, with the speck's 16 of the flat quadrant's, 10816
invocations instead of 9532. The picture was hardly better: no pixel over the budget in either, the most 1 level off in
both; 3024 pixels off by that level instead of 3456.
And with the sizes written as they are, `(4 << 2) | 4` is 20, which the specification decodes as 2 by 1; the gradient's
`(2 << 2) | 2` is 10, which is 4 by 4, and it came out up to 3 levels off; the stripes' 5 is 2 by 2, which on this frame
happens to cover each stripe exactly, two pixels wide, starting at an even pixel; and the speck's tile, full rate written
as `(1 << 2) | 1`, is 5 too, 2 by 2, and 3 of its pixels came out 204 levels off (case 5's line "by quadrant, over 2
levels: 3, 1024, 0, 0; the most: 204, 3, 0, 0": 3 pixels over the budget in the flat quadrant, the worst of them 204
off). All three are 204 off for one reason: the speck is the last pixel of a 2 by 2 area, that area's centre, (47, 23),
is the speck's corner, where the scene is black, so the area's three other pixels turn black too, and the flat colour's
blue is 204. The stripes alone draw right at the wrong code: there, nothing but the codes says the rule is wrong.

@terminal renders/make.out 47-55

With the loops stopped at 7, so that the tile's last row and last column are never the pixel compared from, every tile's
rate came out as the lesson's but the speck's: its tile took 4 by 4, and the speck was lost, 204 levels off. Inside its
tile, the speck has only two neighbours, the pixel to its left and the pixel above it (the ones to its right and below
are in other tiles). The first pair lies along the tile's row 7, the second down its column 7, and loops that stop at 7
reach neither. Without the speck, the frame could not tell the two loops apart: the stripes change every two pixels and
the gradient by 1 or 2 levels at every step across, so a tile's first seven rows and columns already hold its largest
step. Over all 256 tiles, the loops stopped at 7 give another step in 1, the speck's (`renders/last_row.py`,
`renders/last_row.out`).

## Step 5 · Two apps, and two ways to apply a rate {background}

Steps 2 to 4 decided the rates from the frame before. The two apps decide from what they know before they draw. App A
draws a street at night under one lamp: where the lamp's light falls the stones are bright and finely grained, and in
the dark there is little to see, so a compute shader works out each tile's rate from the light, every frame. App B
draws what a headset would show: the eye looks at the middle, so the middle is shaded at full rate and the rings around
it more coarsely, with rates worked out once, on the CPU. Both write Vulkan's code, Step 1's, into a **rate image** of
`VK_FORMAT_R8_UINT`, one texel for each tile of 8 by 8 pixels. 8 by 8 is the only texel size your GPU takes: its
smallest and its largest are both 8 by 8.

**The GPU's path.** What the specification asks of an app whose GPU applies the rate image:

- The device has the extension `VK_KHR_fragment_shading_rate` and its feature `attachmentFragmentShadingRate`. Asked
  for as optional ([Lesson 06](lesson:6#step-16), Step 16), the GPU is still chosen without them, and
  `Features().IsEnabled()` ([Lesson 10](lesson:10#step-37), Step 37) says, after the device is made, whether it has
  them.
- The format: "VK_FORMAT_FEATURE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR must be supported for the following formats
  if the attachmentFragmentShadingRate feature is supported: VK_FORMAT_R8_UINT". The image is made with the usage
  `VK_IMAGE_USAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR` (`VUID-VkRenderingFragmentShadingRateAttachmentInfoKHR-imageView-06148`)
  and read in `VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR` or `GENERAL` (`-06147`), its texel size
  within the device's smallest and largest (`-06150`, `-06151`, and the same for the height).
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
  following shading rates": 2 by 2 and 2 by 1 at one sample and at four, and 1 by 1. So none of the apps' rates is ever
  changed into another, on any GPU with the extension, App B's four samples included. A 4 by 4 would be: your GPU's
  largest fragment is 2 by 2.

@figure paths

**The other path.** On a GPU without the extension, the fragment shader does the rasterizer's part itself: each pixel
reads its tile's code, works out the fragment area it would be in, laid from the target's corner, and shades at that
area's centre, so that every pixel of an area gets one colour. The picture is the coarse one; the work is not saved,
since the shader still runs once for every pixel. That is how everything in this lesson was run: the course's GPU
(lavapipe) has no `VK_KHR_fragment_shading_rate`. Each app looks at the device it was given, takes the GPU's path when it
can, and logs which: "rates: applied by the GPU" or "rates: emulated in the fragment shader". The option `--vrs
emulate` takes the emulation on any GPU, so on yours you can run both.

**What a check can rely on.** One set of checks has to judge both paths, so each reads only what the specification
promises:

- Where a fragment is: "the x and y components of FragCoord reflect the location of the center of the fragment", when
  sample shading is off. So a shader that works everything out from `gl_FragCoord` gets the area's centre on the GPU's
  path, and the emulation gives itself the same point.
- Not the shader's inputs: "Interpolation of input variables is performed at an implementation-defined position within
  the fragment area being shaded". The specification goes on, "The position is further constrained as follows", with
  Step 1's two cases among the constraints, but they do not pin the position to one point on every GPU: on yours it is
  the position of the sample being shaded, not the area's centre. Neither app interpolates anything: every colour comes
  from that one point, `gl_FragCoord`.
- Not where an area starts: the specification makes fragments "for any fragment area groups of pixels" and does not say
  which pixels group together. The emulation lays them from the target's corner; the checked pixels were chosen so that
  every check still passes wherever an area starts. Measured: each finished app built with the emulation's areas
  started one pixel to the right, one pixel down, and both, and run as `RunApps` runs it; all nine checks of App A and
  all seven of App B pass each time (`renders/starts.sh`, `renders/starts.out`).
- Not with sample shading: "If any of the following conditions are met, C_xy' is set to {1,1} by the implementation: If
  Sample Shading is enabled." Neither app turns it on.

How can a picture show a rate? Both apps multiply their colours by a **grain** finer than a pixel, +1 or -1 at a
pixel's centre and 0 on a whole number, a fine chequer at full rate. A fragment area 2 wide has its centre on a whole
number across, wherever it starts, and a pixel's centre down; 2 by 2, on whole numbers both ways:

@figure grain

So a pixel's colour tells its rate: 1 by 1, the grain of its own centre; 2 by 1, only the rows' part of it; 2 by 2,
none. App A's rates, worked out by its rule (one square for each tile), and the pixels its checks read:

@figure street

Each tile asks how much light reaches its brightest point. The beam never gets brighter as it goes out from the lamp,
so the brightest point of a tile is its point nearest the lamp: for a tile at the pool's edge, a corner, not the
middle. The rule, written again in Python with the street's shading, gives every pixel of the finished app's picture
within 2 levels (`renders/check_figures.py`, `renders/figures.out`):

@terminal renders/figures.out

App B's rings, the counts its own log line gives (Step 15; the line is kept in `renders/appvariants.out`, under
reference-b), and the pixels its checks read:

@figure rings

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework, on the
course's GPU, so with the rates emulated (`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`,
written by `renders/make_variants.py`; every line of what was said is in `renders/appvariants.out`):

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
| a11 | 102 | the code worked out, never stored | stage 3, 1 of 2 | "The rates are written ... with imageStore" |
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

The lessons are those each mistake belongs to: this lesson's (102), and the older ones the apps use.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4. Three mistakes pass, each for a reason measured and said
where the code is written: the device asked for without `shaderStorageImageExtendedFormats` (a12: the course's GPU has
storage on `R8_UINT` anyway, Step 10), sample shading (b09: the emulation does not know it is on; your GPU's path
would shade every pixel, Step 18), and the stride (b14: 32 bytes is already a multiple of both GPUs' 16, Step 16).
None of these runs is of the GPU's path: on the course's GPU there is none.

# Part 2 · Where the code goes

## Step 7 · Two apps, and their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/102a/Source/` (new) | `main.cpp`, `Spotlight.hpp`, `Spotlight.cpp`, `Shaders/rates.comp`, `Shaders/street.vert`, `Shaders/street.frag` | 8 to 13 |
| `Apps/102b/Source/` (new) | `main.cpp`, `Mandala.hpp`, `Mandala.cpp`, `Shaders/petal.vert`, `Shaders/petal.frag` | 14 to 18 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks, and for App A
the beam and the stones' hash to copy, which the checks depend on to the level and which this lesson is not about) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, and `main.cpp` is the one line that runs it. Each app also uses two
older lessons, where it needs them:

- App A uses [Lesson 09](lesson:9) (Blinn-Phong: the lamp's light on each stone, the normal unit length, the highlight
  from the halfway vector, added after the stone's colour) and [Lesson 48](lesson:48) (a 1D image: the lamp's beam, 256
  texels read from 0 to 1, its view 1D, filled by a copy of its one level).
- App B uses [Lesson 45](lesson:45) (four samples a pixel, averaged into the target when the rendering ends) and
  [Lesson 32](lesson:32) (dynamic offsets: one buffer of four slices, one set bound four times, each draw with its own
  offset).

`RunApps 102` runs both apps, App A and then App B, each through the five stages; `RunApps 102a` runs only App A. Run
`RunApps.bat 102a` (Linux: `./RunApps.sh 102a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and its device {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Spotlight.hpp` and `Spotlight.cpp`. The class
`Apps::Spotlight` has two options, where the lamp hangs (`--lamp_x`, 300, and `--lamp_y`, 228); `Setup` makes a device
that can draw; each frame clears the whole target to the night's colour and leaves it in the layout the framework
expects. Its input is the command line, which the framework reads; its result, a captured frame of one dark colour. A
device that cannot be made comes back from `Setup` as an error, which the framework logs before it ends the run with
code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **Two options.** `AddOption` ([Lesson 37](lesson:37#step-17), Step 17), called in the constructor, declares an
   option whose default is the variable's value now, and writes what the command line says into it before `Setup`.
   The checks' pixels are worked out for the lamp at (300, 228).
3. **A device that can draw.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and
   logs the first that fails. The one step, `"device"`, gives `CreateDevice` a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) that asks for a queue that can draw. Step 10 asks for more.
4. **The night, for now.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `TRANSFER_DST_OPTIMAL`, where a clear may write;
   `vkCmdClearColorImage` fills it with (0.03, 0.03, 0.05); then it goes to its `FinalLayout()`, where the framework
   captures it. Step 11 draws the street in its place.
5. **One submission.** The frame's command buffer is begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Spotlight.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Spotlight`.
2. `Spotlight.hpp`: the class `Spotlight`, final, in the namespace `Apps`, derived from `FRG::Framework::App`: a
   constructor, the overrides `Setup` and `ExecuteIteration`; the members `lampX_`, `300.f`, and `lampY_`, `228.f`.
3. `Spotlight.cpp`: the constructor passes the name `"Spotlight"` and a one-line brief to `App`, then declares the
   options `"lamp_x"` and `"lamp_y"` with `AddOption()`, each with a line of help and its member.
4. `Setup`: return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`, its `GraphicsOperations()`; return
   `CreateDevice()` given the set, moved in.
5. `ExecuteIteration`: begin the frame's command buffer for one submission; move the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage()`, colour aspect.
6. `vkCmdClearColorImage()` to red `0.03f`, green `0.03f`, blue `0.05f`, alpha `1.f`, over its one level and one
   layer; move it on to `FinalLayout()`; end the buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::Spotlight`, derived from `FRG::Framework::App`, in `Source/Spotlight.hpp` and `Source/Spotlight.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the options `lamp_x` and `lamp_y`, floats, 300 and 228 by default | the checks run with the defaults, and every pixel they read was worked out for the lamp at (300, 228).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()` | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework reads the target from `FinalLayout()` after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`).
one `Submit` a frame | "Once per frame: a second Submit is refused (InvalidArgument: "Frame::Submit called twice in frame N: a frame submits once") and submits nothing; none is reported by ExecuteIteration's caller" (`Framework/App.hpp`, `Frame::Submit`).

@checks Stage 3 first looks for `Source/Shaders/rates.comp`, which Step 10 writes: no check is read until then.

@hint
Lesson 76's App A started the same way, and the sample in `Framework/App.hpp`'s comment is the shape. `AddOption`
takes a name, a line of help and the variable. A `VkClearColorValue` holds its four floats in `float32`; a
`VkImageSubresourceRange` of the colour aspect, level 0, one level, layer 0, one layer, is the whole target. The trap:
`DeviceFeatureSet` cannot be copied, so make it, call its setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Spotlight>(argc, argv)

Spotlight(): App("Spotlight", "A cobbled street under one lamp: ...")
    AddOption("lamp_x", "Where the lamp hangs, across, in pixels", lampX_)
    AddOption("lamp_y", "Where the lamp hangs, down, in pixels", lampY_)

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet; features.GraphicsOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST, (0.03, 0.03, 0.05, 1),
                         the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · The beam: a 1D image {quick}

@job
`Spotlight.hpp` and `Spotlight.cpp` again: the shape of the lamp's beam, as a table the shaders read. The README gives
`Beam(u)`: how bright the lamp's light is at u, from the beam's axis (0) to the edge of its pool (1). A second step of
`Setup`, `"beam"`, fills 256 bytes with it, makes a 1D image of 256 texels, copies the bytes into it, leaves it where
a shader may sample it, makes the sampler it is read through, and logs "beam: a 1D image of 256 texels". A failure to
make the image, the staging buffer or the sampler, or of the copy, comes back as it was.

@idea
1. **A curve as a table.** "A 1D image is a lookup table: a colour ramp, a falloff curve" ([Lesson 48](lesson:48#step-1),
   Step 1). The lamp's falloff is worked out once on the CPU, and every shader reads it with one sampled read.
2. **Texel i holds the curve at its centre.** A texture coordinate from 0 to 1 spans the 256 texels, and texel i's
   centre is at (i + 0.5) / 256: so texel i holds `Beam((i + 0.5) / 256)`, and a linear read at u gives the curve
   between two texels' centres. Past u = 1 the sampler clamps to the last texel, whose value is 0: no light.
3. **A 1D image, a 1D view.** `ImageBuilder` ([Lesson 26](lesson:26#step-16), Step 16) with `SetType` of
   `VK_IMAGE_TYPE_1D`, 256 by 1, `R8_UNORM`, sampled and transfer destination. The view it makes follows the image's
   type: a 1D view, which the shaders' `sampler1D` needs.
4. **One copy of the one level.** `MakeBufferImageCopy` ([Lesson 48](lesson:48#step-11), Step 11) gives the region
   from the image's description: level 0, layer 0, one layer, the whole level from the buffer's start. The bytes go
   into a staging buffer with `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19), and `ImmediateSubmit`
   ([Lesson 15](lesson:15#step-16), Step 16) records the image to `TRANSFER_DST_OPTIMAL`, the copy, then
   `SHADER_READ_ONLY_OPTIMAL`, and waits for it: the staging buffer may go when it returns.
5. **The sampler.** Linear between texels, the nearest level (there is one), clamped to the edge
   ([Lesson 26](lesson:26#step-24), Step 24).

@plan
1. `Spotlight.cpp`, in the unnamed namespace: the constant `kBeamSize`, `256u`; `Smooth` and `Beam`, copied from the
   README.
2. `Spotlight.hpp`: the function `MakeBeam`; the members `beam_`, an optional `Resources::Image`, and `sampler_`, an
   optional `Resources::Sampler`. `Setup`: a step `"beam"` after `"device"`, returning `MakeBeam()`.
3. `MakeBeam`: a vector of `kBeamSize` bytes, byte i `Beam()` of i plus `0.5f`, over `kBeamSize`, times `255.f`,
   rounded with `std::lround()`.
4. An `ImageBuilder` in a variable: `SetType()` of `VK_IMAGE_TYPE_1D`, `SetExtent()` of `kBeamSize` and `1u`,
   `SetFormat()` of `VK_FORMAT_R8_UNORM`, `AddUsage()` of `VK_IMAGE_USAGE_SAMPLED_BIT` and
   `VK_IMAGE_USAGE_TRANSFER_DST_BIT`, a debug name. The region: `MakeBufferImageCopy()` of its `Desc()`, `0u`, `0u`,
   `1u`. `Build()` it into `beam_`; on failure return it.
5. `HostBuffer()` of the bytes, `VK_BUFFER_USAGE_TRANSFER_SRC_BIT`; on failure return its error.
6. `ImmediateSubmit()` with `SetupPool()`: the image from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`, `vkCmdCopyBufferToImage()` of the one region, then to
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`; on failure return its error. Log the line.
7. Return `SamplerBuilder` with `Filter::Linear`, `MipmapMode::Nearest`, `AddressMode::ClampToEdge`, built into
   `sampler_`.

@rules
== The image
`VK_IMAGE_TYPE_1D`, 256 by 1, and its view 1D | the shaders read it as a `sampler1D`. Measured, the beam made a 2D image of 256 by 1 (run a17), and a 1D image given a 2D view (run a18): each stops at stage 4: "the image view's viewType must match the Dim operand of the OpTypeImage" (`VUID-vkCmdDispatch-viewType-07752` and `VUID-vkCmdDraw-viewType-07752`), and for the 2D view of a 1D image also "viewType must be compatible with the type of image" (`VUID-VkImageViewCreateInfo-subResourceRange-01021`).
texel i is `Beam((i + 0.5) / 256)` | a coordinate from 0 to 1 spans the image's 256 texels, and texel i's centre is at (i + 0.5) / 256; the README's beam is given so that every GPU draws the same pool. Checked only by reading it: no run here put the texels elsewhere.
== The copy and the sampler
one region, `MakeBufferImageCopy` of the description, level 0, layer 0, one layer | Lesson 48, Step 7: the usual copy is the whole level, from a buffer packed tight; a 1D image's level is one row.
the image in `SHADER_READ_ONLY_OPTIMAL` after the copy | the set names that layout (Step 10), and the copy writes in `TRANSFER_DST_OPTIMAL`. Checked only by reading it.
linear, clamped to the edge | between texels the curve is blended; past u = 1 the last texel, 0. The builder's own address mode is repeat (`Resources/Sampler.hpp`, `SamplerDesc`), which would bring the bright axis back at u = 1. Checked only by reading it: no run here left the sampler at repeat.

@checks Still stage 3: `rates.comp` is Step 10's.

@hint
`Resources::MakeBufferImageCopy` is in `Resources/ImageView.hpp`, `HostBuffer` in `Resources/Buffer.hpp`,
`ImmediateSubmit` in `Commands/Command.hpp`. Keep the `ImageBuilder` in a variable: the region needs its `Desc()`
before `Build`. `std::span<const uint8_t>` of the vector is what `HostBuffer` takes.

@pseudo
Smooth, Beam: as the README gives them; kBeamSize = 256
MakeBeam:
    texels[i] = lround(Beam((i + 0.5) / kBeamSize) * 255), i below 256
    builder = ImageBuilder: type 1D, 256 x 1, R8_UNORM,
              SAMPLED | TRANSFER_DST, "beam"
    region = MakeBufferImageCopy(builder.Desc(), 0, 0, 1)
    beam_ = builder.Build(...)                 on failure: return it
    staging = HostBuffer(..., texels, TRANSFER_SRC)
    ImmediateSubmit(SetupPool(), cb:
        TransitionImage(beam: UNDEFINED -> TRANSFER_DST)
        vkCmdCopyBufferToImage(staging, beam, TRANSFER_DST, region)
        TransitionImage(beam: TRANSFER_DST -> SHADER_READ_ONLY))
    log "beam: a 1D image of 256 texels"
    sampler_ = SamplerBuilder: Linear, mipmap Nearest, ClampToEdge

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the beam is first made at Step 10.

## Step 10 · The rate image, and the decision {think}

@job
`Shaders/rates.comp`, new, and `Spotlight.hpp` and `Spotlight.cpp` again. The rate image: `R8_UINT`, one texel for
each 8 by 8 tile of the target, a storage image. The decision, `rates.comp`: one invocation a tile, which works out how
much of the lamp's light reaches the tile and writes Vulkan's code for its rate. Three more steps of `Setup` make the
rate image, the set and the pipeline; each frame dispatches the decision before the night's clear. Inputs: the beam
(Step 9) and the lamp, pushed; result: every tile's code in the rate image. Nothing reads it yet: the street is Step
11's.

@idea
1. **One invocation a tile.** A group of 8 by 8 invocations decides 8 by 8 tiles, and the dispatch is the tiles over 8,
   rounded up: the rounding [Lesson 55](lesson:55#step-9)'s `DispatchFor` (Step 9) does. A target whose tiles are not a
   multiple of 8 leaves invocations past the image's edge, so each first asks `imageSize` and returns past it.
2. **The tile's brightest point.** The beam never rises as u grows, so the most light any pixel of the tile gets is at
   the tile's point nearest the lamp's foot: the foot clamped to the tile's square. A tile the pool only touches is
   decided by that corner, and stays at full rate where its pixels are lit (Step 5's figure).
3. **Three rates.** The beam at that point, read from the 1D image at u, is the light: at least 0.30, 1 by 1; at least
   0.04, 2 by 1; less, 2 by 2. Each as Step 1's code, `(log2(width) << 2) | log2(height)`: 0, 4 and 5.
4. **A storage image of `R8_UINT`.** `imageStore` writes the code into the texel's first component. The shader names
   the format, `r8ui`, and the image must have it. `ImageBuilder` of the tiles' size, usage storage.
5. **The set, the pipeline, the push constant.** Set 0: binding 0 the rate image, a storage image; binding 1 the beam
   and its sampler; both for the compute and fragment stages, since the street reads them too, the beam from Step 11 on and the rate
   image from Step 12 on
   ([Lesson 31](lesson:31#step-11), Step 11, for the writes). `ComputePipelineBuilder` ([Lesson 55](lesson:55#step-13),
   Step 13) with the set's [[layout]] and a push constant range of the 16-byte `Lamp`.
6. **Every frame, from nothing.** The rate image goes from `UNDEFINED` to `GENERAL`, where a storage image is written:
   what it held is dropped, and every tile is written again.

@figure street

@plan
1. `Shaders/rates.comp`: GLSL version 450; local size 8 by 8; the rate image at set 0, binding 0, `r8ui`,
   `writeonly`, a `uimage2D`; the beam at binding 1, a `sampler1D`; a `push_constant` block `Lamp` of `foot` (a
   `vec2`), `height`, `radius`.
2. `main`: the tile, the global invocation's x and y; if it is past `imageSize()` either way, return.
3. The nearest point: `clamp()` of the foot between the tile's corner, the tile times 8, and that plus 8; the light,
   `textureLod()` of the beam at the distance from it to the foot over the radius, level `0.0`, its red.
4. The code: `5u` (2 by 2); `0u` if the light is at least `0.30`; else `4u` if at least `0.04`. `imageStore()` of it,
   as a `uvec4`, at the tile.
5. `Spotlight.hpp`: the struct `Lamp`, public, of `x`, `y`, `height`, `radius`; the functions `MakeRateImage`,
   `MakeSet`, `MakePipelines`; the members `tiles_`, `rateImage_`, `setLayout_`, `sets_`, `set_`, `decide_`.
6. `Spotlight.cpp`: the constants `kTile` and `kGroup`, both `8u`, `kLampHeight`, `260.f`, `kLampRadius`, `210.f`; the
   function `RateBarrier`, one `VkImageMemoryBarrier2` of a source and a destination stage, access and layout, recorded
   with `vkCmdPipelineBarrier2()`.
7. The device: `ComputeOperations()` too, and `Require()` of `shaderStorageImageExtendedFormats`. `Setup`: steps for
   the rate image, the set and the pipelines.
8. `MakeRateImage`: `tiles_`, the target's width and height over `kTile`, rounded up; log them; an `ImageBuilder` of
   that size, `VK_FORMAT_R8_UINT`, `VK_IMAGE_USAGE_STORAGE_BIT`, built into `rateImage_`.
9. `MakeSet`: a set [[layout]] of binding 0, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, and binding 1,
   `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`, each for the compute and the fragment stage; an allocator of one set and
   one of each; the set; `DescriptorWriter` writes the rate image's view at 0, no sampler, `VK_IMAGE_LAYOUT_GENERAL`,
   and the beam's view with `sampler_` at 1, `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
10. `MakePipelines`: `ComputePipelineBuilder` of `rates.comp` by `ShaderPath()`, the set's [[layout]], a push constant
    range for the compute stage of the size of `Lamp`; into `decide_`.
11. `ExecuteIteration`, after `begin`: a `Lamp` of the two options, `kLampHeight` and `kLampRadius`; the rate image from
    `VK_PIPELINE_STAGE_2_NONE`, no access, `VK_IMAGE_LAYOUT_UNDEFINED`, to `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`,
    `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`, `VK_IMAGE_LAYOUT_GENERAL`; bind `decide_`, the set, push the lamp;
    `vkCmdDispatch()` of the tiles over `kGroup`, rounded up, across and down, and 1. Then the clear, as before.

@rules
== The rate image
`VK_FORMAT_R8_UINT`, usage storage, the shader's `r8ui` | "the numeric type of the view's format and the Sampled Type operand of the OpTypeImage must match" (the words of validation layer 1.4.357, which the run used). Measured, the rate image made `R8_UNORM`: stage 4 stops on `VUID-vkCmdDispatch-format-07753` and `VUID-vkCmdDraw-format-07753` (run a09).
the device asks for `shaderStorageImageExtendedFormats` | a GPU that has it promises storage-image support for `R8_UINT` (the specification's list of extended formats), so the framework chooses only such a GPU. "Enabling or disabling the feature via vkCreateDevice has no practical effect", the specification says, and the course's GPU has storage on `R8_UINT` either way: measured, left out, all nine checks pass (run a12). Checked only by reading it.
`ceil(width / 8)` by `ceil(height / 8)` texels | "x' = floor(x / region_x)": every pixel's tile must be a texel of the image.
== The decision
one invocation a tile, local size 8 by 8, the dispatch rounded up, and every invocation past `imageSize` returning | stage 3's "The decision asks the rate image's size" looks for `OpImageQuerySize`. Measured, no guard: stage 3 stops (run a10). At 512 by 512 the 64 tiles are 8 groups exactly and no invocation is past the edge, so what an unguarded store would do is checked only by reading it.
the light at the tile's point nearest the lamp | "A tile the light only touches is decided by its brightest point". Measured, the light at the tile's centre: tile (58, 33) goes to 2 by 1, and that check fails (run a03).
0.30 and 0.04, and the codes 0, 4 and 5 | Step 1's encoding. Measured, the sizes written as they are, `(2 << 2) | 2` and `(2 << 2) | 1`: 4 by 4 in the dark and 4 by 2 at the edge, and "At the edge of the light" fails (run a01); 2 by 1 written as 1 by 2, `(0 << 2) | 1`: the same check fails (run a06).
one `imageStore` of every tile's code | stage 3's "The rates are written into the rate image with imageStore" looks for `OpImageWrite`, and nothing else writes the rate image. Measured, the code worked out and never stored: stage 3 stops (run a11).
== Each frame
the rate image from `UNDEFINED` to `GENERAL` before the dispatch | a storage image is written in `GENERAL`, and its old contents are not needed: every tile is written again. The framework waits for each frame's fence before the next, which is what orders this frame's writes after the last frame's reads. Checked only by reading it.
the push block `vec2 foot`, `float height`, `float radius`, 16 bytes, the C++ `Lamp` in the same order | the shader finds the foot at byte 0, the height at 8 and the radius at 12, where `Lamp`'s floats lie. Checked only by reading it: no run here changed the order.

@checks The shader passes stage 3 and the app runs; the picture is still the night's clear, so every check of the street fails but one: the dark stone's, which only asks that 64 pixels be one colour.

@hint
`imageSize(rates)` is an `ivec2`; `any(greaterThanEqual(tile, imageSize(rates)))` is "past it either way". The
nearest point of a square to a point is `clamp(point, corner, corner + 8.0)`. In GLSL, `uint` constants are written
`5u`, and `(1u << 2) | 1u` is 5. `ComputePipelineBuilder` is in `Pipelines/GraphicsPipelineBuilder.hpp`.

@pseudo
rates.comp: local size 8 x 8
    rates: set 0, binding 0, r8ui, writeonly uimage2D
    beam: set 0, binding 1, sampler1D; push block Lamp
    main:
        tile = ivec2(gl_GlobalInvocationID.xy)
        if tile is past imageSize(rates): return
        lo = tile * 8; nearest = clamp(lamp.foot, lo, lo + 8)
        light = textureLod(beam, distance(nearest, lamp.foot)
                           / lamp.radius, 0).r
        code = 5 (2 x 2); light >= 0.30: 0 (1 x 1)
                          else light >= 0.04: 4 (2 x 1)
        imageStore(rates, tile, uvec4(code))

MakeRateImage: tiles_ = ceil(W / 8) x ceil(H / 8)
    rateImage_ = ImageBuilder: tiles_, R8_UINT, STORAGE
MakeSet: bindings 0 STORAGE_IMAGE, 1 COMBINED_IMAGE_SAMPLER,
         each COMPUTE | FRAGMENT; write rates (GENERAL), beam (READ_ONLY)
MakePipelines: decide_ = ComputePipelineBuilder: rates.comp, the set,
               push range COMPUTE, sizeof(Lamp)
ExecuteIteration: lamp = {lampX_, lampY_, 260, 210}
    RateBarrier(rates: NONE, UNDEFINED -> COMPUTE, STORAGE_WRITE, GENERAL)
    bind decide_, the set; push lamp
    vkCmdDispatch(ceil(tiles_.width / 8), ceil(tiles_.height / 8), 1)
    then the night's clear, as before

@mine

@seen Every stage runs now. The rates are decided, but nothing reads them: the picture is still the night's clear, rgb(8, 8, 13), and only the dark stone's check passes, its 64 pixels one colour because every pixel is.

## Step 11 · The street, at full rate {think}

@job
`Shaders/street.vert` and `Shaders/street.frag`, new, and `Spotlight.hpp` and `Spotlight.cpp` again: the street. The
pipelines step makes a second pipeline, and each frame draws the street over the whole target in place of the night's
clear. `street.frag` works everything out at one point, `ShadingPoint()`, which for now returns the pixel's own centre:
the stones, their grain, and the lamp's light on them (Blinn-Phong, Lesson 09) with a little moonlight. Inputs: the
beam and the lamp; result: the street, every pixel shaded on its own. The rates are decided and not used yet: Step 12
uses them.

@idea
1. **One triangle over the target.** Three corners, (-1, -1), (-1, 3) and (3, -1), made from `gl_VertexIndex`, cover
   every pixel: one fragment a pixel, no vertex buffer, and nothing interpolated.
2. **Everything from one point.** The shader takes its point from `gl_FragCoord`, the only position the specification
   pins down at every rate (Step 5): the stones, their grain, the light. `ShadingPoint()` gives it; at full rate it is
   the pixel's centre.
3. **The stones.** Rows of cells 32 pixels high, every other row shifted by half a cell; within 14 pixels of a cell's
   centre a domed stone, outside it the mortar. A dome of height `6 (1 - r² / 14²)` slopes by `-2 x 6 x local / 14²`
   across and down, so its normal is `(2 x 6 x local / 14², 1)`, made unit length: on the slopes it is longer than 1
   ([Lesson 09](lesson:9#step-4), Step 4: only unit vectors give cosines). Each stone's shade comes from the README's
   integer hash of its cell, the same on every GPU.
4. **Blinn-Phong.** `L` to the lamp, `V` straight up (the camera looks down), `H = normalize(L + V)`, all unit length;
   `(moon + max(N . L, 0) x light) x albedo + pow(max(N . H, 0), 32) x light x 0.5` ([Lesson 09](lesson:9#step-7),
   Step 7): the highlight is the light itself, added, not tinted by the stone. The light is the lamp's colour times the
   beam at u, read from Step 9's 1D image from 0 to 1.
5. **The grain.** The albedo times `1 + 0.3 Grain(p)`: at a pixel's centre +1 or -1 each way; so at full rate the
   stones have a fine chequer. Step 12 is where it tells the rate.
6. **The pipeline and the draw.** `GraphicsPipelineBuilder` ([Lesson 21](lesson:21#step-14), Steps 14 to 24) with the
   two shaders, the target's format, the set's [[layout]] and a push constant range of `Lamp` for the fragment stage.
   Each frame: the target to `COLOR_ATTACHMENT_OPTIMAL`, a rendering not loaded (the triangle covers it) and stored,
   the draw of 3 vertices, then the target to `FinalLayout()`.

@plan
1. `Shaders/street.vert`: version 450; the three corners in a constant array; the corner of `gl_VertexIndex` as the
   position.
2. `Shaders/street.frag`: version 450; the colour out at location 0; the beam at set 0, binding 1, a `sampler1D`; the
   push block `Lamp`, as `rates.comp`'s. `ShadingPoint()` returning `gl_FragCoord` and its x and y.
3. `Grain()` of a point, as the README gives it; `Hash()` of a cell, copied from the README; the constants `kCell`,
   `32.0`, `kStone`, `14.0`, `kDome`, `6.0`.
4. `main`: the point; its row, `floor()` of y over the cell; the point shifted half a cell across on odd rows; the
   cell, `floor()` of that over the cell; `local`, the point less the cell's centre.
5. Mortar first: albedo (0.20, 0.19, 0.18), normal (0, 0, 1). If `local` is within `kStone`: the stone's albedo,
   (0.56, 0.52, 0.47) times `0.75` plus `0.5` times the hash; the normal, `normalize()` of the slope and 1.
6. The albedo times `1.0` plus `0.3` times the grain. `L`, `normalize()` of the lamp, at its height, less the point;
   `V` (0, 0, 1); `H`, `normalize()` of their sum; u, the distance to the foot over the radius; the light,
   (1.0, 0.86, 0.62) times `textureLod()` of the beam at u; the moon, (0.16, 0.18, 0.26). The colour as the idea writes
   it; alpha 1.
7. `Spotlight.hpp`: the member `street_`. `MakePipelines`: after the decision's pipeline, a `GraphicsPipelineBuilder`
   with both shaders, `AddColorAttachment()` of `TargetFormat()`, the set's [[layout]], a push constant range for the
   fragment stage of the size of `Lamp`; built into `street_`.
8. `ExecuteIteration`, in place of the clear: the target from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`; `vkCmdBeginRendering()` on its view, `VK_ATTACHMENT_LOAD_OP_DONT_CARE`,
   `VK_ATTACHMENT_STORE_OP_STORE`; bind `street_`, the viewport and scissor, the set; push the lamp;
   `vkCmdDraw()` of 3; `vkCmdEndRendering()`; the target to `FinalLayout()`.

@rules
== The light (Lesson 09)
the stone's normal made unit length with `normalize` | "The stone's normal is unit length". Measured, left as it is made: (2 x 6 x local / 14², 1) is up to 1.32 long at a stone's rim; at pixel (385, 357) it is 1.19 long, its N . H to the 32nd is 17 where it should be 0.06 (`renders/normal_length.py`, `renders/normal_length.out`), and the pixel turns white; six checks fail (run a13).
the highlight from the halfway vector, `H = normalize(L + V)` | "The highlight is Blinn's". Measured, Phong's [[reflected]] vector in its place: five checks fail (run a14), "The highlight is Blinn's" among them, whose pixel (166, 300) is at the edge of a glint; the check's own "why" gives the reason, a smaller glint.
the highlight added after the stone's colour, not multiplied by its albedo | "The highlight is the lamp's colour". Measured, multiplied by the albedo: pixel (257, 239), in a glint, is 121, 100, 75 where it should be 192, 163, 122, and five checks fail (run a15).
== The beam (Lesson 48)
the beam read at u, from 0 to 1 | a 1D image is read at a coordinate from 0 to 1 across its texels. Measured, read at u x 256: every point past the first texel's width is clamped to the last texel, 0, and the pool goes dark: seven checks fail (run a16).
== One point
every colour from `ShadingPoint()`, which comes from `gl_FragCoord`, and no input interpolated | Step 5: the specification puts `gl_FragCoord` at the fragment's centre, and an input's interpolation position is the implementation's to choose within the fragment area. So the emulation (Step 12) and the GPU's path (Step 13) shade the same point.
the README's hash, in integer arithmetic | a hash made of `sin` and `fract` gives other numbers on another GPU, and the stones other shades: the checks read exact colours.

@checks

@hint
The point shifted on odd rows: `vec2(p.x + mod(row, 2.0) * kCell * 0.5, p.y)`. `dot(local, local) < kStone * kStone`
is "within the stone". `vec3(lamp.foot, lamp.height) - vec3(p, 0.0)` is the way to the lamp from the street.
`GraphicsPipelineBuilder::AddShader` takes the stage from the file's extension.

@pseudo
street.frag: beam (binding 1), push block Lamp
ShadingPoint(): return gl_FragCoord.xy          (Step 12 changes it)
Grain(p) = 0.5 * (sin(pi * mod(p.x, 2)) + sin(pi * mod(p.y, 2)))
main:
    p = ShadingPoint(); row = floor(p.y / 32)
    q = (p.x + mod(row, 2) * 16, p.y); cell = floor(q / 32)
    local = q - (cell + 0.5) * 32
    albedo = (0.20, 0.19, 0.18); N = (0, 0, 1)
    if dot(local, local) < 14 * 14:
        albedo = (0.56, 0.52, 0.47) * (0.75 + 0.5 * Hash(cell))
        N = normalize(2 * 6 * local / 14^2, 1)
    albedo *= 1 + 0.3 * Grain(p)
    L = normalize((foot, height) - (p, 0)); V = (0, 0, 1)
    H = normalize(L + V); u = distance(p, foot) / radius
    light = (1.0, 0.86, 0.62) * textureLod(beam, u, 0).r
    colour = (moon + max(dot(N, L), 0) * light) * albedo
             + pow(max(dot(N, H), 0), 32) * light * 0.5

MakePipelines: ... street_ = GraphicsPipelineBuilder: street.vert,
    street.frag, colour TargetFormat(), the set, push FRAGMENT Lamp
ExecuteIteration: ... the decision, then
    TransitionImage(target: UNDEFINED -> COLOR_ATTACHMENT)
    vkCmdBeginRendering(target, DONT_CARE, STORE); bind street_;
    viewport, scissor, set, push lamp; vkCmdDraw(3); end rendering
    TransitionImage(target -> FinalLayout())

@mine

@seen The street, lit, and every pixel shaded on its own: six checks pass. The three that need coarse rates fail: pixel (472, 181) is 71, 64, 60, the grain at its own centre, where 2 by 1 would make it 61, 55, 52; pixel (142, 6) in the dark is 35, 36, 47; and the dark stone's pixels scatter by 0.0273.

## Step 12 · The rates, emulated {think}

@job
`Shaders/street.frag` and `Spotlight.cpp` again: the street shaded at the rates `rates.comp` decided, the way a GPU
without the extension must do it. `ShadingPoint()` now reads its tile's code from the rate image and returns the
centre of the fragment area the pixel falls in; each frame, a barrier makes the street's reads wait for the decision's
writes. Result: the picture the checks expect, on any GPU.

@idea
1. **Which tile.** The specification gives a pixel the texel `floor(x / 8)`, `floor(y / 8)`: `ivec2(gl_FragCoord.xy) / 8`
   in the shader (Step 5).
2. **Which size.** `imageLoad` reads the code; the width is `2^((code >> 2) & 3)` and the height `2^(code & 3)`, the
   specification's decoding (Step 1).
3. **Which area, and its centre.** Areas laid from the target's corner: the pixel's area starts at
   `floor(p / size) x size`, and its centre is half a size on. Every pixel of an area computes the same point, so
   every one gets the same colour, as one invocation would give them all. The grain then shows the rate: Step 5's
   figure.
4. **The reads wait for the writes.** The decision writes the rate image in the compute stage and the street reads it
   in the fragment stage: a barrier from the compute shader's storage writes to the fragment shader's storage reads,
   in `GENERAL` both sides ([Lesson 68](lesson:68#step-1), Steps 1 and 2: what is made available, and who waits).

@plan
1. `street.frag`: the rate image at set 0, binding 0, `r8ui`, `readonly`, a `uimage2D`.
2. `ShadingPoint()`: the code, `imageLoad()` of the rate image at the pixel's position over 8, its red; the size, a
   `vec2` of `1u` shifted left by the code's bits 2 and 3, and by its bits 0 and 1; return `floor()` of the position
   over the size, plus `0.5`, times the size.
3. `Spotlight.cpp`, `ExecuteIteration`, after the dispatch: `RateBarrier()` from
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`, `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`, `VK_IMAGE_LAYOUT_GENERAL` to
   `VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT`, `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`, `VK_IMAGE_LAYOUT_GENERAL`.

@rules
the tile `ivec2(gl_FragCoord.xy) / 8`, the width from bits 2 and 3, the height from bits 0 and 1 | Step 1's decoding, `size_w = 2^((texel/4)&3)`, `size_h = 2^(texel&3)`. Measured, the width and the height swapped: the 2 by 1 tiles shade as 1 by 2, and "At the edge of the light" fails (run a07).
the area's centre, `(floor(p / size) + 0.5) x size` | `gl_FragCoord` is the fragment's centre on the GPU's path. Measured, the area's corner instead: at full rate every pixel is shaded at its corner, where the grain is 0, and seven checks fail (run a05). Measured, the code read and the pixel's own centre used: the dark keeps its grain, three checks fail (run a04).
a barrier from the compute shader's storage writes to the fragment shader's storage reads | Measured, left out: stage 4 stops, "vkCmdDraw(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_FRAGMENT_BIT reads VkImageView ..., which was previously written by vkCmdDispatch" (run a08).

@checks

@hint
`1u << ((code >> 2) & 3u)` is the width as a `uint`; `float()` of it for the `vec2`. `floor(gl_FragCoord.xy / size)`
is which area, counted from the corner.

@pseudo
street.frag: rates: set 0, binding 0, r8ui, readonly uimage2D
ShadingPoint():
    code = imageLoad(rates, ivec2(gl_FragCoord.xy) / 8).r
    size = (1 << ((code >> 2) & 3), 1 << (code & 3))
    return (floor(gl_FragCoord.xy / size) + 0.5) * size

ExecuteIteration: ... vkCmdDispatch(...)
    RateBarrier(rates: COMPUTE, STORAGE_WRITE, GENERAL
                -> FRAGMENT_SHADER, STORAGE_READ, GENERAL)
    ... the street, as before

@mine

@seen All five stages, all nine checks: the street at the rates the decision chose, emulated. Look at the pool's edge: the fine grain turns to rows of stripes, then to nothing in the dark.

## Step 13 · The rates, applied by the GPU {think}

@job
`Spotlight.hpp`, `Spotlight.cpp` and `Shaders/street.frag` again: the GPU's path. An option `--vrs`, `auto` or
`emulate`; the device asks for `VK_KHR_fragment_shading_rate` and `attachmentFragmentShadingRate` without requiring
them; a step `"rates"` decides who applies the rates, and logs it. With the GPU's rates, the rate image is also a
shading rate attachment, the street's pipeline takes its rates from it, `street.frag` is compiled with `DEVICE_RATES`
defined, and each frame hands the rate image to the rasterizer. On a GPU without them, nothing changes. **This step's
GPU path was not run here**: the course's GPU has no such extension.

@idea
1. **Asked for, not required.** `OptionalExtension` and `Optional` ([Lesson 06](lesson:6#step-16), Step 16) let the
   framework choose a GPU without them; `Features().IsExtensionEnabled()` and `IsEnabled()`
   ([Lesson 10](lesson:10#step-37), Step 37) say, after the device is made, what it has.
2. **8 by 8, or not at all.** The device's smallest and largest rate image texels,
   `VkPhysicalDeviceFragmentShadingRatePropertiesKHR`, read through `vkGetPhysicalDeviceProperties2`: if 8 by 8 is
   outside them, the GPU cannot take this rate image, and the app emulates. Your GPU's are both 8 by 8.
3. **One shader, two builds.** On the GPU's path the rasterizer makes one fragment for each area and puts
   `gl_FragCoord` at its centre (Step 5): `ShadingPoint()` returns `gl_FragCoord.xy`. Compiled with `DEVICE_RATES`
   defined, `street.frag` is that; without, it is Step 12's emulation. `AddShader` takes a file, a stage and defines.
4. **The pipeline.** Made with `VK_PIPELINE_CREATE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR`, and a
   `VkPipelineFragmentShadingRateStateCreateInfoKHR` chained to it: its own rate 1 by 1, combiners KEEP then REPLACE,
   so the attachment's rate is the one used (Step 5).
5. **The rate image, handed over.** Usage `FRAGMENT_SHADING_RATE_ATTACHMENT` as well as storage. After the dispatch, a
   barrier to the stage `FRAGMENT_SHADING_RATE_ATTACHMENT`, the access `FRAGMENT_SHADING_RATE_ATTACHMENT_READ`, the
   layout `FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR`; the rendering names it in a
   `VkRenderingFragmentShadingRateAttachmentInfoKHR` with texels of 8 by 8.

@figure paths

@plan
1. `Spotlight.hpp`: the enum `Rates`, public, `Auto` and `Emulate`; the function `ChooseRates`; the members `rates_`,
   `Rates::Auto`, `deviceRates_`, `false`, and `shadingRate_`, a `VkPipelineFragmentShadingRateStateCreateInfoKHR`.
2. The constructor: `AddChoiceOption()` of `Rates`, `"vrs"`, a line of help, the table `"auto"` and `"emulate"`,
   `rates_`, default `"auto"`.
3. The device: `OptionalExtension()` of `VK_KHR_FRAGMENT_SHADING_RATE_EXTENSION_NAME` and `Optional()` of
   `attachmentFragmentShadingRate`. `Setup`: a step `"rates"` after `"device"`, returning `ChooseRates()`.
4. `ChooseRates`: with `Rates::Auto`, if the extension and the feature are enabled, read the properties through
   `vkGetPhysicalDeviceProperties2()` with the shading rate properties chained; `deviceRates_` when `kTile` lies between
   the smallest and the largest texel size, both ways. Log which, and why not.
5. `MakeRateImage`: `VK_IMAGE_USAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR` added to the usage with `deviceRates_`.
6. `MakePipelines`, with `deviceRates_`: `shadingRate_` with its type, `fragmentSize` 1 by 1, `combinerOps` KEEP and
   REPLACE; `AddShader()` of `street.frag` with `Shaders::ShaderStage::Fragment` and the define `DEVICE_RATES`, `"1"`;
   `AddFlags()` of the flag; `AddExtensionStruct()` of `shadingRate_`. Without it, `street.frag` as before.
7. `ExecuteIteration`: with `deviceRates_`, the barrier after the dispatch goes to
   `VK_PIPELINE_STAGE_2_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR`,
   `VK_ACCESS_2_FRAGMENT_SHADING_RATE_ATTACHMENT_READ_BIT_KHR`,
   `VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR`; and a
   `VkRenderingFragmentShadingRateAttachmentInfoKHR` of the rate image's view, that layout and `kTile` by `kTile`, in
   the rendering's `pNext`.
8. `street.frag`: with `DEVICE_RATES` defined, `ShadingPoint()` returns `gl_FragCoord` and its x and y; otherwise Step
   12's.

@rules
== Checked here
`--vrs`, `auto` or `emulate`, and the log line "rates: emulated in the fragment shader (...)" with its reason | the README's option, and what you see now. On the course's GPU, both choices run the emulation. Measured, both apps run with `--vrs emulate`: the line reads "rates: emulated in the fragment shader (--vrs emulate)", and every check passes (runs reference-a-emulate and reference-b-emulate in `renders/appvariants.out`).
== Checked only by reading it here, and by your GPU
the extension and the feature asked for as optional | on a GPU without them the app must still run, emulated: required, the framework would choose no GPU here at all. No run here made them required.
the pipeline made with `VK_PIPELINE_CREATE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR` | "the bound graphics pipeline must have been created with VK_PIPELINE_CREATE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR", when the rendering has a shading rate attachment (`VUID-vkCmdDraw-imageView-06183`).
combiners KEEP, then REPLACE; the pipeline's rate 1 by 1 | Step 5: the attachment's rate replaces the pipeline's. With KEEP both times, the pipeline's 1 by 1 would be kept, and the picture would be full rate everywhere: "In the dark" would fail on your GPU. REPLACE needs `attachmentFragmentShadingRate` (`VUID-VkGraphicsPipelineCreateInfo-pDynamicState-04502`).
the rate image with usage `VK_IMAGE_USAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR`, read in `FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR`, texels of 8 by 8 | `VUID-VkRenderingFragmentShadingRateAttachmentInfoKHR-imageView-06148`, `-06147`, and the texel size within the device's (`-06150`, `-06151`): the app checks it in `ChooseRates`. `R8_UINT` with that usage needs the feature (`VUID-VkImageViewCreateInfo-attachmentFragmentShadingRate-12386`, a rule of 1.4.357's registry, not of 1.3.275's): the usage is added only on the GPU's path.
the barrier to `FRAGMENT_SHADING_RATE_ATTACHMENT` and its read | the rasterizer reads the attachment at that stage, after the decision's writes. The stage is allowed only with the feature (`VUID-VkImageMemoryBarrier2-dstStageMask-07316`).
`street.frag` compiled with `DEVICE_RATES` | the GPU has shaded each area at its centre already: the emulation on top would shade it again at a centre worked out from the pixel. Both builds compile and pass `spirv-val` here (Step 19).

@checks Nothing new on this GPU: the emulation runs, and all nine checks pass as at Step 12.

@hint
`Features()` is the `DeviceFeatureSet` after the device is made. The properties: a
`VkPhysicalDeviceFragmentShadingRatePropertiesKHR` with its `sType`, as the `pNext` of a `VkPhysicalDeviceProperties2`.
`AddShader(path, Shaders::ShaderStage::Fragment, {{"DEVICE_RATES", "1"}})` is a build with one define. Keep
`shadingRate_` a member: `AddExtensionStruct` keeps only its address, and `Build` reads it later.

@pseudo
Rates { Auto, Emulate }; AddChoiceOption<Rates>("vrs", ..., rates_, "auto")
device: ... .OptionalExtension(FRAGMENT_SHADING_RATE)
            .Optional(attachmentFragmentShadingRate)
ChooseRates:
    if rates_ == Auto and the extension and the feature are enabled:
        limits = the shading rate properties, by Properties2
        deviceRates_ = min texel size <= 8 <= max, both ways
    log "rates: applied by the GPU ..." or "rates: emulated ... (why)"
MakeRateImage: usage STORAGE, | SHADING_RATE_ATTACHMENT if deviceRates_
MakePipelines: if deviceRates_:
    shadingRate_ = {1 x 1, KEEP, REPLACE}
    AddShader(street.frag, Fragment, DEVICE_RATES = 1)
    AddFlags(RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT)
    AddExtensionStruct(&shadingRate_)
ExecuteIteration: after the dispatch, if deviceRates_:
    RateBarrier(rates: COMPUTE, STORAGE_WRITE, GENERAL ->
        SHADING_RATE_ATTACHMENT, its READ, SHADING_RATE_OPTIMAL)
    rendering.pNext = {rates view, SHADING_RATE_OPTIMAL, 8 x 8}
street.frag: #ifdef DEVICE_RATES: ShadingPoint() = gl_FragCoord.xy

@mine

@seen The same picture, all nine checks: on the course's GPU the app takes the emulation, and its log, `Apps/102a/Output/RunApps/Spotlight.log`, says "rates: emulated in the fragment shader (VK_KHR_fragment_shading_rate not offered)". On your GPU it should say "rates: applied by the GPU".

## Step 14 · App B: the app, its device, and four samples a pixel {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Mandala.hpp` and `Mandala.cpp`. The class
`Apps::Mandala` makes a device that can draw, then the image it draws into: four samples a pixel, the target's size and
format. Each frame begins a rendering into it that clears its samples and, when the rendering ends, resolves them into
the target: nothing is drawn yet, so the frame is black. A GPU that cannot draw the target's format at four samples is
refused: `Setup` returns `NotSupported`, and the framework ends the run with code 1.

@idea
1. **The class, and one line of `main`.** As App A's (Step 8).
2. **Four samples, asked.** `ChooseSampleCount` ([Lesson 45](lesson:45#step-13), Step 13) gives the highest count, at
   most the one wanted, that every attachment's format can be drawn with. Anything but 4 is refused: the checks read
   edges blended from four samples.
3. **The samples' image.** `ImageBuilder` of the target's size and format, `SetSamples` of 4, usage colour attachment.
   Nothing reads it but the resolve.
4. **The resolve, at the rendering's end.** `MakeResolvingColorAttachment` ([Lesson 45](lesson:45#step-15), Step 15):
   the samples' image cleared, then averaged into the target's view, `VK_RESOLVE_MODE_AVERAGE_BIT`; the samples are not
   stored. Both images in `COLOR_ATTACHMENT_OPTIMAL` for the rendering; then the target to its `FinalLayout()`.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Mandala.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Mandala`.
2. `Mandala.hpp`: the class `Mandala`, final, in `Apps`, derived from `FRG::Framework::App`: a constructor, `Setup`,
   `ExecuteIteration`, the function `MakeSamples`; the members `samples_`, `VK_SAMPLE_COUNT_1_BIT` at first, and
   `colour_`, an optional `Resources::Image`.
3. `Mandala.cpp`: the constructor passes `"Mandala"` and a one-line brief. `Setup`: `RunSteps()` of `"device"`, as
   App A's, and `"samples"`, returning `MakeSamples()`.
4. `MakeSamples`: `Rasterizer::ChooseSampleCount()` of the physical device, the one format `TargetFormat()`, and
   `VK_SAMPLE_COUNT_4_BIT`, into `samples_`; on failure return it; if it is not `VK_SAMPLE_COUNT_4_BIT`, return
   `Failed()` with `ErrorCode::NotSupported`. Log "4 samples a pixel, resolved into the target".
5. Return an `ImageBuilder` of `TargetWidth()` by `TargetHeight()`, `TargetFormat()`, `SetSamples()` of `samples_`,
   `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT`, built into `colour_`.
6. `ExecuteIteration`: begin; the samples' image and the target from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`; the attachment, `MakeResolvingColorAttachment()` of the two views and a
   clear of 0; a `VkRenderingInfo` of the target's area, one layer, that attachment; `vkCmdBeginRendering()`,
   `vkCmdEndRendering()`; the target to `FinalLayout()`; end; `Submit()`.

@rules
four samples, chosen with `ChooseSampleCount`, and anything else refused | "A petal's edge is a blend of its samples". Measured, one sample a pixel, drawn straight into the target: the edge pixel (136, 62) is all ground, and that check fails (run b15).
the samples' image made with the samples the pipeline is made with (Step 16) | Measured, the image at one sample and the pipeline at four: stage 4 stops: the layer reports the resolve, "imageView must not have a sample count of VK_SAMPLE_COUNT_1_BIT" (`VUID-VkRenderingAttachmentInfo-imageView-06861`), and every draw, "each element of the VkRenderingInfo::pColorAttachments array with a imageView not equal to VK_NULL_HANDLE must have been created with a sample count equal to the value of rasterizationSamples for the bound graphics pipeline" (`VUID-vkCmdDraw-multisampledRenderToSingleSampled-07285`) (run b08). The pipeline left at one sample, the image at four: the layer reports the same rule at every draw, and stage 4 stops (run b07). In both runs the calls go on to the GPU: the framework's own messenger reports and counts, and the run fails at its end on the count, "The validation layer reported 5 error(s)" in run b08.
the resolve `VK_RESOLVE_MODE_AVERAGE_BIT` | the specification: "VK_RESOLVE_MODE_AVERAGE_BIT specifies that result of the resolve operation is the average of the sample values". Measured, sample 0 taken instead: stage 4 stops, "If imageView is not VK_NULL_HANDLE and has a non-integer color format, resolveMode must be VK_RESOLVE_MODE_NONE or VK_RESOLVE_MODE_CUSTOM_BIT_EXT or VK_RESOLVE_MODE_AVERAGE_BIT" (`VUID-VkRenderingAttachmentInfo-imageView-06129`; the target is `R8G8B8A8_UNORM`) (run b06).

@checks Stage 3 first looks for `Source/Shaders/petal.frag`, which Step 16 writes.

@hint
`ChooseSampleCount` takes a `std::span` of formats: a `std::array<VkFormat, 1>` of `TargetFormat()` is one.
`Rasterizer::MakeResolvingColorAttachment` is in `Rasterizer/Multisample.hpp`; its fourth argument, the resolve mode,
is `VK_RESOLVE_MODE_AVERAGE_BIT` by default.

@pseudo
main(argc, argv): return Run<Apps::Mandala>(argc, argv)
Setup: RunSteps("Setup", { "device": GraphicsOperations, CreateDevice,
                           "samples": MakeSamples() })
MakeSamples:
    samples_ = ChooseSampleCount(physical, {TargetFormat()}, 4)
    if samples_ != 4: return Failed(NotSupported, "... with 4 samples")
    log "4 samples a pixel, resolved into the target"
    colour_ = ImageBuilder: target's size and format, 4 samples,
              COLOR_ATTACHMENT
ExecuteIteration: begin
    TransitionImage(colour_, target: UNDEFINED -> COLOR_ATTACHMENT)
    colour = MakeResolvingColorAttachment(colour_ view, target view, 0)
    vkCmdBeginRendering({target's area, 1 layer, colour})
    vkCmdEndRendering; TransitionImage(target -> FinalLayout())
    end; Submit

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/petal.frag`, Step 16's.

## Step 15 · The rings: a rate image made on the CPU {quick}

@job
`Mandala.hpp` and `Mandala.cpp` again: the rate image, worked out once. A step `"rate image"` gives each 8 by 8 tile
of the target a code by how far its centre is from the target's centre (nearer than 100 pixels, 1 by 1; nearer than
180, 2 by 1; the rest, 2 by 2), logs how many tiles have each, copies the codes into an `R8_UINT` image through a
staging buffer, and makes the sampler the shader will read it through. A failure of any of them comes back as it was.

@idea
1. **Foveation, by tile.** A tile's rate is its centre's ring: three rings round the target's centre.
2. **The code, from the sizes.** `(log2(width) << 2) | log2(height)` (Step 1). Of a power of two, the logarithm is
   the count of zero bits below its one bit: `std::countr_zero` of 2 is 1, of 1 is 0. A small function
   `RateCode(width, height)` says it once.
3. **Uploaded once, as App A's beam.** One region from `MakeBufferImageCopy` ([Lesson 48](lesson:48#step-11), Step 11),
   a staging buffer from `HostBuffer`, `ImmediateSubmit`: `TRANSFER_DST_OPTIMAL`, the copy, then the layout its reader
   needs: `SHADER_READ_ONLY_OPTIMAL`, for a shader that samples it (Step 17).
4. **A sampler of nearest texels.** The shader reads with `texelFetch`, which filters nothing; a combined image
   sampler still needs a sampler.

@figure rings

@plan
1. `Mandala.cpp`, in an unnamed namespace: `kTile`, `8u`, `kFovea`, `100.f`, `kNear`, `180.f`; `RateCode()` of a
   width and a height: `std::countr_zero()` of the width, shifted left by 2, ORed with that of the height, as a byte.
2. `Mandala.hpp`: `MakeRateImage`; the members `tiles_`, `rateImage_`, `nearest_`. `Setup`: the step after the
   samples.
3. `MakeRateImage`: `tiles_` as App A's; the target's centre; for each tile, `std::hypot()` of its centre less the
   target's centre, the ring, and its code, row after row; a count of each ring. Log
   "rate image: 64 x 64 tiles, 484 at 1 x 1, 1092 at 2 x 1, 2520 at 2 x 2" from the counts.
4. An `ImageBuilder` of `tiles_`, `VK_FORMAT_R8_UINT`, `VK_IMAGE_USAGE_TRANSFER_DST_BIT` and
   `VK_IMAGE_USAGE_SAMPLED_BIT`; the region; built into `rateImage_`; `HostBuffer()` of the codes; `ImmediateSubmit()`:
   to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`, the copy, to `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
5. Return a `SamplerBuilder` of `Filter::Nearest`, `MipmapMode::Nearest`, `AddressMode::ClampToEdge`, into `nearest_`.

@rules
the code from the logarithms of the sizes, the width's in bits 2 and 3 | Step 1's encoding. Measured, the sizes written as they are, `(w << 2) | h`: 1 by 1 becomes 5, 2 by 2, and the middle loses its grain; four checks fail (run b01). The height's logarithm in bits 2 and 3: 2 by 1 becomes 1 by 2, two checks fail (run b04).
a tile's ring by its centre, 100 and 180 pixels | the README's rings, and the counts in its log line: 484, 1092 and 2520 (Step 17's What you see now; `renders/appvariants.out`, reference-b). Measured, every tile 1 by 1: the middle ring and the outside keep their grain, four checks fail (run b02).
the rate image in `SHADER_READ_ONLY_OPTIMAL` after the copy | the set names that layout for the emulation (Step 17). Checked only by reading it.

@checks Still stage 3.

@hint
`std::countr_zero` takes an unsigned number. `codes[ty * tiles_.width + tx]`: row after row, as the
copy reads a tightly packed buffer.

@pseudo
RateCode(w, h) = countr_zero(w) << 2 | countr_zero(h)
MakeRateImage:
    tiles_ = ceil(W / 8) x ceil(H / 8); centre = (W / 2, H / 2)
    for each tile (tx, ty):
        d = hypot((tx + 0.5) * 8 - cx, (ty + 0.5) * 8 - cy)
        code = d < 100 ? RateCode(1, 1) : d < 180 ? RateCode(2, 1)
                                                  : RateCode(2, 2)
    log "rate image: ... tiles, A at 1 x 1, B at 2 x 1, C at 2 x 2"
    rateImage_ = ImageBuilder: tiles_, R8_UINT, TRANSFER_DST | SAMPLED
    upload as the beam's: UNDEFINED -> TRANSFER_DST, copy,
                          -> SHADER_READ_ONLY
    nearest_ = SamplerBuilder: Nearest, Nearest, ClampToEdge

@mine

@seen Still stage 3. The app is not run until stage 3 passes, so its log line is first seen at Step 17.

## Step 16 · Four slices, one set, and the mandala at full rate {think}

@job
`Shaders/petal.vert` and `Shaders/petal.frag`, new, and `Mandala.hpp` and `Mandala.cpp` again: the mandala. One
uniform buffer holds four slices, the ground's and each ring's: a colour and a shape. One set holds one slice at a time;
each of the four draws binds it with its own slice's offset. The vertex shader makes the ground's triangle, or a ring's
petals, from the slice; the fragment shader colours them from one point, the pixel's centre for now. Result: the
mandala at full rate everywhere, at four samples a pixel. Stage 3 still stops: its check is of the emulation, Step 17's.

@idea
1. **Four draws, one buffer.** `struct Slice { vec4 colour; vec4 shape; }`, 32 bytes in std140, the same in C++
   (`glm::vec4` twice). The slices sit one stride apart: `DynamicStride` ([Lesson 32](lesson:32#step-10), Step 10)
   rounds the slice's size up to the device's `minUniformBufferOffsetAlignment`.
2. **One set, bound four times.** Binding 0 is a `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC`, written once with the
   buffer and a range of one slice. Each draw binds the set with one offset, its slice's: `BindDescriptorSet`
   ([Lesson 32](lesson:32#step-12), Step 12). Every offset is checked first, in `Setup`, with `ValidateDynamicOffsets`
   ([Lesson 32](lesson:32#step-11), Step 11).
3. **Petals from numbers.** A ring's petal is 12 slices along it, two triangles each, 72 vertices; the vertex shader
   makes each corner from `gl_VertexIndex` (which slice, which corner) and `gl_InstanceIndex` (which petal): a draw of
   72 vertices and one [[instance]] a petal. The ground (petals 0) is one triangle over the target.
4. **Colour from the point.** The fragment shader works out, from the point alone, the angle round the centre, which
   petal's middle line it is nearest, how far across the petal it is, and how far out: no input is interpolated (Step 5).
   The grain, as App A's.
5. **Four samples.** The pipeline's sample count is the image's (Step 14); the petals' edges are blended when the
   rendering resolves.

@plan
1. `Shaders/petal.vert`: version 450; the block `Slice` at set 0, binding 0, `colour` and `shape`; a `push_constant`
   block `Canvas` of `centre`, a `vec2`. If the slice's petals are 0: the corner of `gl_VertexIndex` of the three, and
   return.
2. Otherwise the slice of the petal, `gl_VertexIndex` over 6, and its corner, a constant array of six (along, side)
   pairs: (0, -1), (0, 1), (1, -1), (1, -1), (0, 1), (1, 1); t, the slice plus the corner's along, over 12; the sector,
   two pi over the petals; r, `mix()` of the inner and outer radius by t; the half width, 0.5 times the sector times
   0.92 times `sin()` of pi t; the angle, the turn plus the sector times `gl_InstanceIndex` plus the side times the half
   width; the point, the centre plus r times (sin a, -cos a); its position, the point over the centre less 1.
3. `Shaders/petal.frag`: version 450; the colour out; `Slice` and `Canvas` as the vertex shader's; `ShadingPoint()`
   returning `gl_FragCoord` and its x and y; `Grain()` as App A's.
4. `main`: d, the point less the centre; r, its length. The ground: its colour times 1.6 less r over 300. A petal:
   the angle `atan()` of d's x and minus its y, less the turn; the angle from the nearest middle line, `mod()` of it plus
   half a sector by the sector, less half a sector; t, clamped; the half width as the vertex shader's, at least one
   ten-thousandth; side, the angle's size over the half width, at most 1; the colour times 0.55 plus 0.45 times 1 less side
   squared, times 0.8 plus 0.2 t. Then times 1 plus 0.3 times the grain; alpha 1.
5. `Mandala.hpp`: the struct `Slice`, public, two `glm::vec4`; `MakeSlices`, `MakeSet`, `MakePipeline`; the members
   `slices_`, `stride_`, `setLayout_`, `sets_`, `set_`, `mandala_`.
6. `Mandala.cpp`: `kPetal`, `72u`, `kPi`; a `static_assert()` that `Slice` is 32 bytes; `kSlices`, the README's four.
   `Setup`: steps for the slices, the set and the pipeline.
7. `MakeSlices`: `stride_`, `DynamicStride()` of the slice's size and `minUniformBufferOffsetAlignment`; a vector of
   that times 4 bytes, slice k copied at k times the stride with `std::memcpy()`; log it; `HostBuffer()` of the bytes,
   `VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT`, into `slices_`.
8. `MakeSet`: a set [[layout]] of binding 0, `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC`, the vertex and fragment
   stages; for each slice, `ValidateDynamicOffsets()` of the [[layout]]'s `Bindings()`, the one offset and the device's
   limits, each problem a `Failed()` with `ErrorCode::InvalidArgument`; an allocator of one set and one such descriptor;
   the set; `WriteBuffer()` of binding 0, `slices_`, offset `0u`, the size of one `Slice`, that type.
9. `MakePipeline`: `GraphicsPipelineBuilder` with `petal.vert`, `petal.frag`, `CullMode::None`, the target's format,
   `SetSampleCount()` of `samples_`, the set's [[layout]], a push constant range for the vertex and fragment stages, the
   size of a `glm::vec2`; into `mandala_`.
10. `ExecuteIteration`, inside the rendering: bind `mandala_`, the viewport and scissor; push the centre; for each slice
    k, `BindDescriptorSet()` with the one offset k times the stride, then `vkCmdDraw()` of 3, or of `kPetal` and the
    petals as [[instances]].

@rules
== The slices (Lesson 32)
binding 0 a `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC` | only a dynamic buffer takes an offset at each bind. Measured, a plain `UNIFORM_BUFFER` with the offsets still given: `ValidateDynamicOffsets` stops `Setup`, "dynamic offsets: 1 given, 0 needed, one per dynamic descriptor (VUID-vkCmdBindDescriptorSets-dynamicOffsetCount-00359)", stage 4 (run b13).
the descriptor written with a range of one slice | each offset then shows the shader one slice, and the last offset's slice still ends inside the buffer. Measured, written with `VK_WHOLE_SIZE`: stage 4 stops, "if the range was set with VK_WHOLE_SIZE then pDynamicOffsets which corresponds to the descriptor binding must be 0" (`VUID-vkCmdBindDescriptorSets-pDescriptorSets-06715`) (run b12).
draw k bound with the offset k times the stride, in the order of the draws | "The inner ring is drawn with its own slice", and the two others. Measured, every offset 0: the ground four times, and all seven checks fail (run b10); the offsets reversed: every check fails (run b11).
the stride `DynamicStride` of 32 bytes and the device's alignment | "Each is a multiple of minUniformBufferOffsetAlignment for a dynamic uniform buffer" (`Descriptors/DescriptorCommands.hpp`, `ValidateDynamicOffsets`). Both the course's GPU and yours align to 16 bytes, so 32 is a stride already: measured, the slice's size as the stride, all seven pass (run b14). Checked only by reading it here.
== The petals
`Slice` 32 bytes, two `vec4`, in the order the shaders' block declares them | std140 lays two `vec4` at 0 and 16; the `static_assert` holds the C++ to the 32 bytes. The order of the two is checked only by reading it.
the pipeline's sample count the image's, 4 | "each element of the VkRenderingInfo::pColorAttachments array with a imageView not equal to VK_NULL_HANDLE must have been created with a sample count equal to the value of rasterizationSamples for the bound graphics pipeline" (`VUID-vkCmdDraw-multisampledRenderToSingleSampled-07285`). Measured, left at one sample: stage 4 stops (run b07).
no input interpolated: every colour from `ShadingPoint()` | Step 5.

@checks Stage 3 reads `petal.frag` before the app runs, and the emulation's `texelFetch` is not in it yet: its one check fails, and the app is not run.

@hint
`std::array<uint32_t, 1>` of `k * stride_` is one offset; `BindDescriptorSet` takes it as a span. `atan(d.x, -d.y)`
is the angle from straight up, clockwise, on a target whose y grows down. `mod(a + 0.5 * sector, sector) - 0.5 *
sector` is the angle from the nearest middle line.

@pseudo
petal.vert: Slice { colour, shape }, Canvas { centre }
    if shape.x == 0: the corner of gl_VertexIndex; return
    s = gl_VertexIndex / 6; corner = corners[gl_VertexIndex % 6]
    t = (s + corner.along) / 12; sector = 2 pi / shape.x
    r = mix(shape.y, shape.z, t)
    half = 0.5 * sector * 0.92 * sin(pi t)
    a = shape.w + sector * gl_InstanceIndex + corner.side * half
    p = centre + r * (sin a, -cos a); position = p / centre - 1
petal.frag: d = ShadingPoint() - centre; r = length(d)
    ground: c = colour * (1.6 - r / 300)
    petal: off = mod(atan(d.x, -d.y) - turn + sector / 2, sector)
                 - sector / 2
           t = clamp((r - inner) / (outer - inner), 0, 1)
           side = min(|off| / max(half width at t, 1e-4), 1)
           c = colour * (0.55 + 0.45 (1 - side^2)) * (0.8 + 0.2 t)
    out = c * (1 + 0.3 Grain(p))
MakeSlices: stride_ = DynamicStride(32, minUniformBufferOffsetAlignment)
    slices_ = HostBuffer(4 slices, stride_ apart, UNIFORM_BUFFER)
MakeSet: binding 0 UNIFORM_BUFFER_DYNAMIC; ValidateDynamicOffsets each
    write slices_, offset 0, range sizeof(Slice)
ExecuteIteration: ... push centre; for k: BindDescriptorSet(k * stride_)
    vkCmdDraw(3) or vkCmdDraw(72, petals)

@mine

@seen Stage 3 stops: `petal.frag` has no `OpImageFetch` yet, and `RunApps` checks the shader before it runs the app. The mandala is first drawn at Step 17.

## Step 17 · The rates, emulated {quick}

@job
`Shaders/petal.frag` and `Mandala.cpp` again: the emulation, as App A's, with the rate image read
through a sampler. The set gains binding 1, the rate image and its nearest sampler; `ShadingPoint()` reads its tile's
code with `texelFetch` and returns the centre of its fragment area. Result: the picture the checks expect.

@idea
1. **App A's emulation, read another way.** App A's rate image was a storage image and the street read it with
   `imageLoad`; this one was copied in once and is a sampled image, read with `texelFetch`, which takes integer texel
   coordinates and a level and filters nothing (`OpImageFetch`).
2. **The tile, the size, the centre.** As Step 12.
3. **Four samples, one colour each area.** Each pixel's fragment still covers its four samples, and each sample takes
   the colour of the area's centre: inside a petal all four agree, on an edge the resolve blends the petal's with the
   ground's.
4. **Binding 1.** A combined image sampler for the fragment stage: the rate image's view, the nearest sampler,
   `SHADER_READ_ONLY_OPTIMAL`, the layout Step 15 left it in. The allocator holds one more descriptor.

@plan
1. `petal.frag`: the rate image at set 0, binding 1, a `usampler2D`. `ShadingPoint()`: the code, `texelFetch()` of it
   at the pixel's position over 8, level 0, its red; the size and the centre, as App A's.
2. `MakeSet`: binding 1, `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`, the fragment stage; the allocator one such
   descriptor more; `WriteImage()` of binding 1, the rate image's view, `nearest_`,
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.

@rules
the code read with `texelFetch`, at the tile | stage 3's "The emulation reads its tile's rate with texelFetch" looks for `OpImageFetch`. Measured, read through the sampler with `texture()` at the tile's centre: stage 3 stops (run b05). Measured, read at the pixel, not its tile: most pixels read outside the 64 by 64 image, which holds no rate for them, and here the middle ring and the outside were shaded at full rate: four checks fail (run b03).
the width from bits 2 and 3, the height from bits 0 and 1, the area's centre | as Step 12.

@checks

@hint
`texelFetch(rates, ivec2(gl_FragCoord.xy) / 8, 0)` returns a `uvec4`; its `.r` is the code. The rest is Step 12's
`ShadingPoint()`.

@pseudo
petal.frag: rates: set 0, binding 1, usampler2D
ShadingPoint():
    code = texelFetch(rates, ivec2(gl_FragCoord.xy) / 8, 0).r
    size = (1 << ((code >> 2) & 3), 1 << (code & 3))
    return (floor(gl_FragCoord.xy / size) + 0.5) * size
MakeSet: + binding 1 COMBINED_IMAGE_SAMPLER, FRAGMENT; pool + 1
    write rates' view, nearest_, SHADER_READ_ONLY at 1

@mine

@seen All five stages, all seven checks: the mandala at its rings' rates, emulated. Its log, `Apps/102b/Output/RunApps/Mandala.log`, has "rate image: 64 x 64 tiles, 484 at 1 x 1, 1092 at 2 x 1, 2520 at 2 x 2" (the reference app's line is in `renders/appvariants.out`, under reference-b).

## Step 18 · The rates, applied by the GPU {quick}

@job
`Mandala.hpp`, `Mandala.cpp` and `Shaders/petal.frag` again: App B's path for a GPU that applies the rates, as App A's
Step 13. The option `--vrs`; the extension and the feature asked for as optional; a step `"rates"`, with its log line.
With the GPU's rates, the rate image gains the shading rate attachment usage and is left in that
layout, binding 1 is not written, the pipeline is made with the flag, the combiners and `petal.frag` compiled with
`DEVICE_RATES`, and the rendering names the rate image. **This step's GPU path was not run here.**

@idea
1. **App A's Step 13, again.** The same choice, the same pipeline and rendering, the same `DEVICE_RATES`.
2. **One reader, so one layout; but the sampled usage stays.** Here nothing writes the rate image after its copy, and
   only one thing reads it: the GPU, or the shader. So the copy leaves it in
   `FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR` or `SHADER_READ_ONLY_OPTIMAL`: no barrier in the frames. The usage
   is another matter. The rendering names the rate image by its view, and `Image::Create`
   ([Lesson 26](lesson:26#step-19), Step 19) makes a view only when the usage has one of six: sampled, storage, colour
   attachment, depth and stencil attachment, transient attachment, input attachment. The shading rate attachment usage
   is not among them, so an image with that usage and the copy's alone would have no view: `View()` would be null,
   the rendering would have no shading rate attachment, and the GPU would shade every pixel 1 by 1 without a word from
   the validation layer. So the usage keeps `SAMPLED` on both paths and adds the attachment usage on the GPU's. (App
   A's rate image has the storage usage, which is one of the six.)
3. **Four samples and coarse rates.** "Implementations must support at least the following shading rates": 2 by 2 and
   2 by 1 at four samples. Your GPU's `maxFragmentShadingRateRasterizationSamples` is 16 samples a pixel, "the maximum
   sample rate supported when a fragment covers multiple pixels": four samples a pixel is within it. And a 2 by 2 area
   at four samples a pixel covers 16 samples, within its `maxFragmentShadingRateCoverageSamples` of 32.
4. **No sample shading.** With it on, the rate "is set to {1,1} by the implementation" (Step 5): every pixel at full
   rate on the GPU's path, while the emulation, which does not know, would still shade coarsely.

@plan
1. `Mandala.hpp`: `Rates`, `ChooseRates`, `rates_`, `deviceRates_`, `shadingRate_`, as App A's. The constructor: the
   option `"vrs"`. The device: the extension and the feature, optional. `Setup`: the step `"rates"` after `"device"`.
2. `ChooseRates`: as App A's.
3. `MakeRateImage`: the reader's usage, `VK_IMAGE_USAGE_SAMPLED_BIT` always, and with it
   `VK_IMAGE_USAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR` with `deviceRates_`; the copy ends in `VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR`
   with `deviceRates_`, else `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
4. `MakeSet`: binding 1 written only without `deviceRates_`.
5. `MakePipeline`: with `deviceRates_`, as App A's: `shadingRate_`, `petal.frag` with `DEVICE_RATES`, the flag, the
   structure.
6. `ExecuteIteration`: with `deviceRates_`, the `VkRenderingFragmentShadingRateAttachmentInfoKHR` in the rendering's
   `pNext`.
7. `petal.frag`: with `DEVICE_RATES` defined, `ShadingPoint()` returns `gl_FragCoord` and its x and y.

@rules
== Checked here
the log line, and `--vrs` | as App A's: on the course's GPU both choices emulate (runs reference-b and reference-b-emulate in `renders/appvariants.out`).
== Checked only by reading it here, and by your GPU
App A's Step 13 rules: the flag, the combiners, the usage, the layout, texels of 8 by 8 | the same rules, the same VUIDs.
the copy into the rate image ending in `FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR` | `VUID-VkRenderingFragmentShadingRateAttachmentInfoKHR-imageView-06147`: the rendering reads it in that layout (or `GENERAL`), and nothing [[moves]] it in the frames.
the rate image's usage `SAMPLED` on both paths, with the attachment usage added on the GPU's | `Image::Create` makes a view only for a usage with one of its six, and `SAMPLED` is one ([Lesson 26](lesson:26#step-19), Step 19): without it `View()` is null and the rendering has no rate image. No rule of the specification is broken then, so the layer says nothing (`VUID-vkCmdDraw-imageView-06183`, the one rule of a draw about this attachment, applies only when its view is not null); "In the middle ring" and "Outside" would fail on your GPU. Not run here.
binding 1 not written on the GPU's path | the shader compiled with `DEVICE_RATES` has no binding 1, and the rate image is in no layout a sampler may read.
no sample shading | the specification's rule (Step 5). Measured, sample shading on with its feature, emulated: all seven checks pass (run b09), because the emulation does not know. On the GPU's path every area would be 1 by 1, and "In the middle ring" and "Outside" would fail: not run here.

@checks Nothing new on this GPU: the emulation runs, and all seven checks pass as at Step 17.

@hint
App A's Step 13 is the whole pattern. The ternary `deviceRates_ ? A : B` picks the usage and the layout in one line
each.

@pseudo
as App A's Step 13, and:
MakeRateImage: reader = deviceRates_ ? SHADING_RATE_ATTACHMENT : SAMPLED
               layout = deviceRates_ ? SHADING_RATE_OPTIMAL
                                     : SHADER_READ_ONLY
MakeSet: if not deviceRates_: write binding 1

@mine

@seen The same picture, all seven checks: the course's GPU takes the emulation, and the log says "rates: emulated in the fragment shader (VK_KHR_fragment_shading_rate not offered)".

# Run it

## Step 19 · Run it {quick}

```
REM Linux: ./RunApps.sh 102
RunApps.bat 102
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step), every time with the rates emulated:
the course's GPU has no `VK_KHR_fragment_shading_rate`. **The GPU's path of either app has not been run.** What was
checked of it here: both apps build with it (it is the same C++); `street.frag` and `petal.frag` compiled with
`DEVICE_RATES` defined, and every other shader, compile and pass `spirv-val`; and every rule of Steps 13 and 18 is
quoted from the specification (1.4.357) above:

@terminal renders/shaders.out

On your GPU, an RX 9070 XT, both apps should log "rates: applied by the GPU (VK_KHR_fragment_shading_rate), tiles of 8 x
8" and pass the same checks: its report lists the extension, `attachmentFragmentShadingRate`, rate image texels of 8 by
8 and fragments up to 2 by 2. Then run each with `--vrs emulate` and compare the two pictures: they should be the same,
pixel for pixel or within a level or two (where a GPU starts its fragment areas, and how it rounds, are its own). If a
check fails on the GPU's path and passes emulated, the GPU's path is what to look at: Step 13's rules.

No window was opened here: this machine has no display. Both finished apps ran on the window path with
`--headless_surface`, a surface, a swapchain and its images as the targets, presented each frame, and passed every
check of their `expected.spec`, with nothing from the validation layer (1.4.357, which `renders/window.out` names):

@terminal renders/window.out

Then play: `--lamp_x 120 --lamp_y 400` [[moves]] App A's lamp, and its pool of full rate [[moves]] with it.

@box At work
A renderer chooses its rates from whatever says detail will not be seen: little light, as App A's street, or motion,
or depth of field, or the edge of a lens, as App B's mandala, which is how headsets with eye tracking shade around
where the eye looks. The rate image is often written each frame by a compute pass like App A's, from the frame before
(Part 1's measure, the step between neighbours). And it keeps a fallback, as these apps do: a GPU without the extension
draws the same frame at full rate, or emulates the rate where the coarse look matters, as the apps here do to be
checked.
@end

# Where this shows up next

- [Lesson 103](lesson:103) is conservative rasterisation.
