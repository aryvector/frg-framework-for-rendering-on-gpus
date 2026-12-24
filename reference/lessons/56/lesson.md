lesson: 56
title: The dispatch model
emoji: 🧭
kind: Shader
shape: 4
time: about three hours: ten minutes of warm-up, thirty of reading with measurements, then thirteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 55, about ten minutes. A colleague's brighten pass leaves the edge of a picture as it was. Before
you open a hint, work out how many groups of 8 a picture 100 pixels wide needs, and how many its code asks for.

@fixit 55a

# Before you start

@outcome
Your first two applications on your framework, each running a compute shader of yours, both checked by the course's
`RunApps`. App A paints a postcard of the Mandelbrot set, one invocation a pixel, and lays it on a table. App B plays
the Game of Life on a board whose edges join, one invocation a cell and one generation a frame. It checks the GPU's
board against its own run on the CPU: the green frame is that check passing.

**Time:** about three hours. Ten minutes of warm-up, thirty of reading with measurements, then thirteen steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What an invocation knows {background}

A compute shader that paints a picture runs once for each pixel. Each run of it, an invocation, must find out which
pixel is its own. [Lesson 55](lesson:55#step-2), Step 2 drew the grid it lives in: the shader fixes the size of one
workgroup, and `vkCmdDispatch` says how many workgroups run. An invocation reads its place from built-ins, the
variables the GPU fills in for every run of a shader, as it filled `gl_FragCoord` in [Lesson 02](lesson:2#step-3).

A shader, dispatched as 3 by 2 groups of 4 by 2 invocations, writes its built-ins into a buffer, one record per
invocation (`renders/measure56.cpp`, a plain Vulkan program). `renders/make.py` builds it with cl and runs it on
lavapipe, the course's GPU, with the validation layer 1.4.357, both named in its first two lines. Seven of the 48
records:

@terminal renders/make.out 1-12

@figure grid

| Built-in | What it holds | For invocation (6, 3) |
|---|---|---|
| `gl_WorkGroupID` | which group | (1, 1) |
| `gl_LocalInvocationID` | the place in its group, 0 to the group's size less 1 | (2, 1) |
| `gl_GlobalInvocationID` | the place in the whole grid | (6, 3) |
| `gl_LocalInvocationIndex` | the place in its group as one number, row after row | 6 |
| `gl_NumWorkGroups` | the dispatch's counts, the same for every invocation | (3, 2) |
| `gl_WorkGroupSize` | the shader's local size, the same for every invocation | (4, 2) |

The program's own messenger counted every error the layer reported: none (line 12).

## Step 2 · One invocation a pixel, one invocation a cell {background}

Both apps lay the grid over the thing being computed, so that an invocation's global x and y are the place it works on.

- **App A, the postcard.** The card is an image of 481 by 321 pixels. Invocation (x, y) works out the colour of pixel
  (x, y) and stores it. Each pixel of the top 297 rows is a point of the Mandelbrot set's plane. The 24 rows below
  hold the palette (the README's split).
- **App B, life on a torus.** The board is 121 by 121 cells. Invocation (x, y) counts the live neighbours of cell
  (x, y), stores the cell's age in the next generation, and paints the cell's colour.

Neither size is a multiple of the group's 8, on purpose: two checks of each app read the last column and the last row,
which only a count of groups rounded up reaches (Step 4).

## Step 3 · Writing without an attachment {background}

A compute shader has no colour attachment and returns nothing. It writes where it chooses, here into a
{{storage image|storage-image|storage images|An image a shader reads and writes by its integer texel coordinates, with imageLoad and imageStore, rather than sampling it or drawing into it: made with VK_IMAGE_USAGE_STORAGE_BIT, bound as VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, in the GENERAL layout while the shader uses it.}}
with `imageStore`: one store per invocation, at its place. A shader declares such an image so:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D img;
```

`rgba8` is the format the shader sees, Vulkan's `R8G8B8A8_UNORM`; `writeonly` says the shader never reads it. On the
C++ side the image needs `VK_IMAGE_USAGE_STORAGE_BIT`, a format the device allows as a storage image, a descriptor of
type `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, and the layout `VK_IMAGE_LAYOUT_GENERAL` while the shader writes it. What
lavapipe allows, for the formats these apps meet (`renders/formats.out`, from the SDK's vulkaninfo):

@terminal renders/formats.out 1-8

The framework's target could take the stores only offscreen: there, as `RunApps` runs every check, it is
`R8G8B8A8_UNORM` with storage usage. With a window it is a swapchain image, `B8G8R8A8_UNORM`, made with the colour
attachment usage and the two transfer usages only ([Lesson 37](lesson:37#step-16), Step 16), and a storage image's view
must have storage usage (`VUID-VkWriteDescriptorSet-descriptorType-00339`). So each app writes an image of its own and
puts it on the target with `vkCmdBlitImage`. It copies one image to another on the GPU, and may change the size as it
goes ([Lesson 29](lesson:29#step-1), Step 1). Here it also converts between the two formats. Both finished apps, built
with GLFW and run with `--window` as `RunApps.bat 56a window` runs them, each in a window that opened here, each
capture checked against its `expected.spec`:

@terminal renders/window.out 1-12

Neither `_SRGB` format may be a storage image on this GPU, so App A's card is `UNORM`. It stores the numbers it is
given, and the shader applies the sRGB curve itself ([Lesson 46](lesson:46#step-2), Step 2).

## Step 4 · The edge, and a write past it {background}

481 is not a multiple of 8. By arithmetic, 60 groups reach column 479, so a row of the card needs 61, and they cover
488 columns. In the last group of every row, seven invocations have no pixel. 321 rows need 41 groups. So 488 by 328
invocations run for 481 by 321 pixels, 5663 of them with nothing to write. App B's 121 cells a side need 16 groups each
way: 128 by 128 invocations for 14641 cells, 1743 with no cell.

@figure edge

For an image, Vulkan says what such a write does: "If the coordinates are out of bounds, the write is discarded"
(the specification, Vulkan-Docs 1.4.357, chapter "Images", section "Image Writes"). App A with no bounds check passes
every check (run a04):

@terminal renders/appvariants.out 76-85

For a buffer it is not so: [Lesson 55](lesson:55#step-3), Step 3 measured 24 words written past the end of the problem.
App B's invocations also read. One with no cell would read past the board's edge. Vulkan does not allow that
without a robustness feature turned on (the specification's "Shader Out-of-Bounds Memory Access", where the same
chapter's "Image Reads" sends a read past the edge). So both shaders keep the bounds check, and no check can tell
whether it is there.

## Step 5 · Measured: what each mistake looks like {background}

Each finished app was changed one way at a time and run as `RunApps` runs it: 27 mistakes. Each `renders/variants/`
patch is one of them. `renders/appvariants.out` is what `RunApps` said to each, with the reference framework, on
lavapipe, with the validation layer 1.4.357. The steps that write the code name the mistakes that belong to them.

Every check of both apps fails for at least one mistake aimed at it. Two mistakes pass every check: a missing bounds
check (a04, Step 4) and a missing barrier between App B's frames (b09, Step 19). A layout, a barrier, a buffer's usage
or a view's type done wrong (a09 to a13, b08) stops at stage 4, so stage 5 never judges its picture: the validation
layer reports each.

The layer reports to FRG's messenger, which lets each reported call go on. The run goes to its end, captures its
frame, and then fails, exit code 1, on its count of errors ("The validation layer reported 1 error(s)"). `RunApps`
stops at stage 4 on that exit code, or on a hazard.

@details Deeper: all 27 runs
| Run | Its lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 56 | the groups rounded down, 60 x 40 | stage 5, 7 of 9 | the last column, the last row |
| a02 | 56 | rounded down on y only, 61 x 40 | stage 5, 8 of 9 | the last row |
| a03 | 56 | the pixel from `gl_LocalInvocationID` | stage 5, 3 of 9 | the six of the strip |
| a04 | 56 | no bounds check | passes, 9 of 9 | none |
| a15 | 56 | the plane's x growing to the left | stage 5, 8 of 9 | the needle |
| a16 | 56 | no `imageStore` | stage 3 | "The card is written as a storage image" |
| a17 | 56 | the point from the pixel, not from its offset from the middle | stage 5, 7 of 9 | inside the set, the needle |
| a05 | 46 | the stops not decoded | stage 5, 3 of 9 | the six of the strip |
| a06 | 46 | the colour not encoded | stage 5, 3 of 9 | the six of the strip |
| a07 | 46 | neither: the stops mixed as stored numbers | stage 5, 8 of 9 | between two stops |
| a08 | 15 | `HostBuffer` made before the `View` is filled | stage 5, 3 of 9 | the six of the strip |
| a09 | 15 | the buffer made with uniform usage | stage 4 | a validation error |
| a10 | 26 | the card never [[moved]] to `GENERAL` | stage 4 | a validation error |
| a11 | 26 | the card blitted from `GENERAL` | stage 4 | a validation error, a hazard |
| a12 | 26 | the target left in `TRANSFER_DST_OPTIMAL` | stage 4 | a validation error |
| a13 | 26 | no barrier between the clear and the blit | stage 4 | a hazard |
| a14 | 26 | no clear | stage 5, 8 of 9 | the table |
| b01 | 56 | the groups rounded down, 15 x 15 | stage 5, 1 of 5 | the verdict, the still life, the last column, the last row |
| b02 | 56 | the shader's board a plane, not a torus | stage 5, 1 of 5 | the verdict, the still life, the last column, the last row |
| b10 | 56 | no `imageStore` | stage 3 | "The next generation is written as a storage image" |
| b07 | 48 | both views of layer 0 | stage 5, 0 of 5 | {os|all five, here and in three more runs|all five here, and in two of three more runs; four in the third} (a race: Step 15) |
| b08 | 48 | `2D_ARRAY` views | stage 4 | validation errors |
| b03 | 53 | the CPU's board a plane, not a torus | stage 5, 4 of 5 | the verdict |
| b04 | 53 | the CPU one generation short | stage 5, 4 of 5 | the verdict |
| b05 | 37 | set 0 every frame | stage 5, 0 of 5 | all five |
| b06 | 37 | the slot of the frame after | stage 5, 0 of 5 | all five |
| b09 | 37 | no barrier between one frame's dispatch and the next | passes, 5 of 5 | none |

"Its lesson" is the lesson whose idea the mistake gets wrong: this one (56), or an older one the apps use.
@end

## Step 6 · Five stages {background}

`RunApps` checks an app in five stages and stops at the first that fails, because "it does not work" is five different
problems:

@figure stages

A validation error or a synchronisation hazard fails stage 4 even when the picture is right.

# Part 2 · Where the code goes

## Step 7 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/56a/Source/` (new) | `main.cpp`, `Postcard.hpp`, `Postcard.cpp`, `Shaders/postcard.comp` | 8 to 13 |
| `Apps/56b/Source/` (new) | `main.cpp`, `Life.hpp`, `Life.cpp`, `Shaders/life.comp` | 14 to 20 |

Given: each app's `README.md`, which is the whole assignment (what it draws, its numbers, its options, its checks),
and `expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37#step-13), Steps 13 to 21). The framework owns the command line, the log,
the device, the target and the frame loop. The app says what it makes, in `Setup`, called once, and what one frame
does, in `ExecuteIteration`, called once a frame. `main.cpp` is one line that runs it. Each app also uses older lessons:

- App A: [Lesson 15](lesson:15) (`HostBuffer`), [Lesson 46](lesson:46) (a palette decoded, mixed in light, encoded)
  and [Lesson 26](lesson:26) (layouts, and a barrier between two writes).
- App B: [Lesson 48](lesson:48) (one image of two [[layers]], a view of each), [Lesson 53](lesson:53) (the GPU's
  result checked exactly against a reference written apart from it) and [Lesson 37](lesson:37) (the frame loop).

`RunApps.bat 56` runs both apps, App A and then App B; `RunApps.bat 56a` runs only App A. Run `RunApps.bat 56a`
before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a table {think sim=8}

App A's first form runs and draws only the table: a device in `Setup`, and a frame that clears the target. `Colour`
is FRG's (`Common/Colour.hpp`): `FromHex` turns a hex colour into four floats, each byte over 255, and `AsClearColor`
hands them to a clear. The table's colour, as the code will give it:

```
Colour table = Colour::FromHex(0x2E3440);         // table: r 0.180, g 0.204, b 0.251, a 1: each byte over 255
VkClearColorValue clear = table.AsClearColor();   // clear.float32: 0.180, 0.204, 0.251, 1
```

The target is `UNORM`: it stores 0.180 as 0.180 × 255, rounded, 46. So every pixel of the table is 46, 52, 64, which
"The table around the card is cleared" reads at (5, 5).

**The contract.** `Setup` makes a device whose queue family can also dispatch compute work. Each frame clears the
whole target to `2E3440`, leaves it in `frame.Target().FinalLayout()`, and submits once.

The framework starts every frame with the target in `VK_IMAGE_LAYOUT_UNDEFINED`: what it held is gone. A clear may
write only in `TRANSFER_DST_OPTIMAL`, `GENERAL` or `SHARED_PRESENT_KHR`
(`VUID-vkCmdClearColorImage-imageLayout-01394`), so the target [[moves]] first. `TransitionImage`
([Lesson 26](lesson:26#step-14), Step 14) records that [[move]].

@byhand
Q: The frame's last [[move]] is left out: the target stays in `TRANSFER_DST_OPTIMAL`. Where does `RunApps` stop, and why?
A: Stage 4. Offscreen, `FinalLayout()` is `TRANSFER_SRC_OPTIMAL`, where the framework copies the target out after the frame; the layer 1.4.357 reports that the submission expects the target in that layout and finds it in `TRANSFER_DST_OPTIMAL` (run a12).
Q: No clear at all, once the card is on the table (Step 12). What colour is the table on this GPU, and which check fails?
A: Black: lavapipe gives a new image zeros. "The table around the card is cleared" fails; the other eight pass (run a14).
Q: `Setup` returns what `RunSteps` returns. The device cannot be made. What does the framework do?
A: It ends the run with exit code 1; `RunSteps` has already logged which step failed and why (`Framework/Run.hpp`). Checked only by reading: no run here fails to make a device.

**Also required.** The class `Apps::Postcard`, derived from `FRG::Framework::App`, in `Source/Postcard.hpp` and
`Source/Postcard.cpp`; `main.cpp` only runs it: `RunApps` builds every `.cpp` of `Source/`, and the README names them.
One `Submit` a frame: a second is refused, "Frame::Submit called twice in frame N: a frame submits once", and none is
reported, "ExecuteIteration must Submit exactly once; frame N submitted 0 times". Lesson 37's test "A frame submits
exactly once" (`frg/tests/Test37Framework.cpp`) runs both: the second `Submit` is refused, and a frame with none ends
the run with exit code 1 and the second message in the log. The first message's words are checked only by reading
(`Framework/App.hpp`).

**Write** `main.cpp`, `Postcard.hpp` and `Postcard.cpp`.

@details Need a reminder? Result&lt;void&gt;, Ok and RunSteps
`Setup` and `ExecuteIteration` return `FRG::Core::Result<void>`: a success that carries nothing, or an `Error`
([Lesson 10](lesson:10#step-2), Step 2). `Core::Ok()` is the success. `RunSteps("Setup", {{"device", lambda}, ...})`
runs named steps in order and stops at the first failure, logging it once ([Lesson 37](lesson:37#step-11), Step 11).
A `DeviceFeatureSet` cannot be copied: make it, ask it for `ComputeOperations()`, then hand it over with `std::move`.
@end

@nudge
Two header comments show the shape: `Framework/App.hpp`'s (the class) and `Framework/Steps.hpp`'s (`Setup` as
`RunSteps`). What do they say an app writes, and what does it leave to the framework?

@nudge
`frame.CommandBuffer()` is yours for this frame. Which layout is `frame.Target().Image()` in when you get it, and which
must it be in when you submit?

@mine

@seen The framework and the app build. Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · The card, and what the shader will read {think sim=9}

From the app, the shader will need an image to write, the card, and a block of numbers to read, the [[view]]. The
block holds where the picture is centred, how large a pixel is, how long a point may iterate, and the five stops of
the palette. Both are made once, in `Setup`. The shader lays its block out by std430, GLSL's rule for a storage
buffer's block. A `float` or a `uint` takes 4 bytes. A `vec2` takes 8 and starts on a multiple of 8, a `vec4` 16 and
starts on a multiple of 16. A `vec3` takes 12 but also starts on a multiple of 16, so in an array its elements are 16
bytes apart. The block is a struct of yours, `View`, public in `Postcard`, laid out as the shader's block is:

```
size_t bytes = sizeof(Postcard::View);                  // 96: the shader's block, byte for byte
size_t stops = offsetof(Postcard::View, stops);         // 16: where std430 puts the first vec4
float scale = 3.2f / (1.0f * 480.0f);                   // 0.00667: plane units a pixel at --zoom 1
Colour second = Colour::FromHex(0x1F6E8C);              // second.g: 0.431, as stored (110 over 255)
float light = SrgbToLinear(second.g);                   // 0.156: the amount of light that number stands for
```

`View` holds `glm::vec2 centre`, `float scale`, `uint32_t iterations` and `glm::vec4 stops[5]`: the README's fields,
the shader's std430 block (`vec2`, `float`, `uint`, `vec4[5]`) in the same order and sizes. The stops go in as light,
because the shader will mix them as light ([Lesson 46](lesson:46#step-4), Step 4).

**The contract.** `Setup`'s steps `"card"` and `"view"` make the card, 481 by 321, `R8G8B8A8_UNORM`, storage and
transfer source, and a storage buffer holding one filled `View`.

The four options, `--centre_x`, `--centre_y`, `--zoom` and `--iterations`, are members tied to the command line by
`AddOption` in the constructor (`Framework/App.hpp`). The framework writes the parsed values in before `Setup`, so a
member's starting value is its default. At `--zoom 2` the scale is 0.00333.

@byhand
Q: `HostBuffer` is called before the stops are written into the `View`. What does the shader read, and what does the strip look like?
A: Zeros: `HostBuffer` copies the data once, when it makes the buffer ([Lesson 15](lesson:15#step-19), Step 19). The strip and the picture are black, and every check of the strip fails (run a08).
Q: The stops go in as stored numbers, not decoded. Brighter or darker strip?
A: Brighter: numbers that already carry the curve are encoded a second time. The six checks of the strip fail (run a05).
Q: The stops declared `glm::vec3`, 12 bytes each. At which byte does stop 1 start in C++, and where does the shader read it?
A: C++ puts it at 28, 16 + 12; std430 puts a `vec3` array's elements 16 bytes apart, so the shader reads 32. Every later number is in the wrong place. Checked only by reading: no run here changes the type.
Q: The buffer is made with `VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT`. Where does `RunApps` stop?
A: Stage 4: the layer 1.4.357 reports "vkUpdateDescriptorSets(): pDescriptorWrites[1].pBufferInfo[0].buffer was created with VK_BUFFER_USAGE_2_UNIFORM_BUFFER_BIT, but descriptorType is VK_DESCRIPTOR_TYPE_STORAGE_BUFFER." (run a09). The message names no VUID; the registry's rule for it is `VUID-VkWriteDescriptorSet-descriptorType-00331`.

**Also required.** The card's usage: storage, so the shader may store to it (`...-00339`), and transfer source, so the
blit may read it (`VUID-vkCmdBlitImage-srcImage-00219`). A target smaller than 481 by 321 refused at once,
`InvalidArgument` with a sentence, not as a validation error at the blit. Both checked only by reading: every run here
keeps the usages and the default 512 by 512 target.

**Write** `View`, the four options, and the steps `"card"` and `"view"`.

@figure card

@nudge
`ImageBuilder` ([Lesson 26](lesson:26)) and `HostBuffer` both end in a `Result`. Which `Result` function puts the made
object into an `std::optional` member, or hands back the error?

@nudge
`HostBuffer` takes a `std::span` of bytes, or of any plain struct. How do you make a span of exactly one `View`?

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the two new steps first run at
Step 10.

## Step 10 · The shader: the strip {think sim=10}

`Source/Shaders/postcard.comp`, first form: one invocation a pixel, which paints the strip, the card's last 24 rows,
and for now the palette at 0 above it. The strip is the palette laid out from t = 0 at column 0 to t = 1 at column
480, mixed in light between the two stops around t. Column 300, worked through as the shader works it:

```
float t = 300.0f / 480.0f;                          // 0.625: column 300 of the strip
float along = t * 4.0f;                             // 2.5: piece 2, half-way from stop 2 to stop 3
float g2 = SrgbToLinear(227.0f / 255.0f);           // 0.768: stop 2's green (F2E3B3) as light
float g3 = SrgbToLinear(157.0f / 255.0f);           // 0.337: stop 3's green (F29D35) as light
float mixed = g2 + (g3 - g2) * 0.5f;                // 0.553: half-way, in light
float stored = LinearToSrgb(mixed) * 255.0f;        // 196: the green the card stores
```

The same for red and blue gives 242, 196, 135, which "Between two stops the palette is mixed in light" reads. The
shader writes the sRGB curve itself, what `LinearToSrgb` is on the CPU ([Lesson 46](lesson:46#step-2), Step 2), and
applies it once, just before the store.

**The contract.** An invocation past the card's edge returns. In the last 24 rows, pixel (x, y) stores the palette at
t = x / 480, mixed in light and encoded; above them, until Step 13, the palette at 0.

One more case, the last column: t = 1, so `along` is 4, and there is no stop 5. The piece is capped at 3 with a fraction
of 1: stop 4, `B23A1E`, 178, 58, 30, which "The last column is covered" reads.

@figure palette

@byhand
Q: Column 120: what are t, the piece and the fraction, and which colour is stored?
A: t = 0.25, `along` = 1: piece 1, fraction 0. Stop 1 exactly, `1F6E8C`: 31, 110, 140.
Q: t taken as the column over 481, the width. What is t at column 480? And over 480 in integers?
A: 0.998: not quite the last stop. In integers t is 0 for every column from 0 to 479, and 1 only at 480.
Q: Column 300 mixed as stored numbers, with neither the CPU's decode nor the shader's encode. Which green?
A: (227 + 157) / 2 = 192, where 196 is right. Every stop is still right; only "Between two stops the palette is mixed in light" fails (run a07).
Q: The pixel taken from `gl_LocalInvocationID`. What is drawn?
A: Every group names the same pixels, 0 to 7 each way, so nothing reaches the strip: the six pixels of the strip the checks read are black, and those six checks fail (run a03).

**Also required.** The file `Source/Shaders/postcard.comp`, local size 8 by 8: the spec's `shader` line names the
file, and the app counts its groups for 8 by 8 (Step 11). Set 0: binding 0 the card as in Step 3; binding 1 a
`readonly` std430 buffer in `View`'s order. The result stored with `imageStore`: stage 3 looks for `OpImageWrite`, which
`imageStore` compiles to, and stops without it (run a16).

**Write** `postcard.comp`.

@nudge
`gl_GlobalInvocationID` is a `uvec3`, and `imageSize(card)` an `ivec2`. Which type do you want the pixel in, to compare
the two?

@nudge
At t = 1 the piece would be 4. Which GLSL function keeps it at 3, and what is the fraction then?

@mine

@seen Four stages pass: the shader has its `imageStore`, and the app runs. The picture is still the table alone: nothing
dispatches the shader yet (Step 12).

## Step 11 · The set and the pipeline {quick sim=11}

Two more steps of `Setup`: a set that hands the shader its card and its `View`, and the pipeline with its group count.
The count, and its check against the device's `limits` (here lavapipe's, from [Lesson 55](lesson:55#step-5), Step 5):

```
DispatchSize groups = DispatchFor({481, 321, 1}, {8, 8, 1});                  // groups: 61 x 41 x 1
std::vector<std::string> problems = ValidateDispatch(groups, {8, 8, 1}, limits);  // empty: inside every limit
```

**The contract.** `"set"` writes one set: binding 0 the card's view in `GENERAL`, a storage image; binding 1 the whole
`View` buffer, a storage buffer. `"pipeline"`: 61 by 41 groups, and `Shaders/postcard.comp`'s pipeline.

Rounded down instead, 60 by 40, column 480 and row 320 stay black: "The last column is covered" and "The last row is
covered" fail (run a01). Rounded down on y alone, only the last row's check fails (run a02).

**Also required.** `"pipeline"` logs the count, refuses a dispatch past a limit with `NotSupported` and the limit's
sentence, and builds the pipeline with the set's layout.

**Write** the steps `"set"` and `"pipeline"`.

@details Need a reminder? An if with an initialiser
`if (auto made = Build(...).MoveInto(member); !made) return made;` makes `made`, tests it, and returns it when it
failed; `made` exists only inside the `if`. It is how a function stops at the first of several failures.
@end

@mine

@seen As at Step 10, 1 of 9 passing: the pipeline is built, and nothing dispatches it yet.

## Step 12 · A frame: the dispatch, and the card on the table {think sim=12}

`ExecuteIteration`, all of it now: the shader runs over the card, and a blit puts the card, at its own size, in the
middle of the table. Where the card lands on the 512 by 512 target:

```
int32_t x0 = (512 - 481) / 2;              // 15: the card's left edge on the target
int32_t y0 = (512 - 321) / 2;              // 95: its top edge
int32_t tx = x0 + 300, ty = y0 + 148;      // (315, 243): card pixel (300, 148), where a check reads it
```

@figure frame_a

Each user of an image finds it in the layout it expects: the shader stores to the card in `GENERAL`, the blit reads
it in `TRANSFER_SRC_OPTIMAL`, and the framework reads the target in `FinalLayout()`. Each `TransitionImage` also makes
the next user wait for the last, so the card's [[move]] out of `GENERAL` waits for the shader's stores. The clear and
the blit both write the target with no layout change between them, so that order needs a barrier of its own
([Lesson 26](lesson:26#step-25), Step 25).

**The contract.** Each frame one dispatch of 61 by 41 groups writes the card in `GENERAL`. After the clear and a
barrier, the card is blitted from `TRANSFER_SRC_OPTIMAL` onto the middle of the target, at its own size.

@byhand
Q: The card is never [[moved]] to `GENERAL`. Where does `RunApps` stop, and on what?
A: Stage 4: the layer 1.4.357 reports that the submission expects the card in `GENERAL` and finds it in `UNDEFINED` (run a10).
Q: The card is blitted while it is still in `GENERAL`. What does the layer report?
A: Two errors: the blit's source is not in the layout the blit names, and a hazard, "vkCmdBlitImage(): READ_AFTER_WRITE hazard detected. vkCmdBlitImage reads VkImage 0x90000000009[card], which was previously written by vkCmdDispatch.". Nothing made the blit wait for the shader (run a11).
Q: No barrier between the clear and the blit?
A: A hazard: "vkCmdBlitImage(): WRITE_AFTER_WRITE hazard detected. vkCmdBlitImage writes to VkImage 0x50000000005[Postcard target], which was previously written by vkCmdClearColorImage." (run a13).
Q: Why may the card's old layout be `UNDEFINED` every frame?
A: The shader writes every pixel of it each frame, so what it held is not needed, and `UNDEFINED` says so.

**Also required.** The pipeline and the set bound at `VK_PIPELINE_BIND_POINT_COMPUTE`, set 0: a dispatch reads what is
bound there, and the shader names set 0. The blit's corner on the target is ((width − 481) / 2, (height − 321) / 2),
and its filter `VK_FILTER_NEAREST`.

**Write** the frame.

@nudge
The figure is the frame, top to bottom. Which of its [[moves]] did Step 8 write already?

@nudge
`VkImageBlit` names two corners on each side. What are the source's two corners, and the destination's?

@mine

@seen The card is on the table, the strip right at every check. The picture above it is still the palette at 0, so the
two checks of the set fail until Step 13.

## Step 13 · The set {think sim=13}

`postcard.comp` again: the stand-in above the strip becomes the Mandelbrot set. Each pixel of the top 297 rows is a
point c of the plane. The picture's middle pixel, (240, 148), is at the [[view]]'s centre, and y grows up:
c = centre + (x − 240, 148 − y) × scale. The two pixels the checks read, at the default [[view]]:

```
float scale = 3.2f / 480.0f;                        // 0.00667 plane units a pixel
float inside = -0.6f + (300.0f - 240.0f) * scale;   // -0.2: card pixel (300, 148), in the main cardioid
float needle = -0.6f + (45.0f - 240.0f) * scale;    // -1.9: card pixel (45, 148), on the needle
```

Row 148 is the real axis, so both points have y = 0. Starting at 0, z becomes z² + c, (x² − y², 2xy) + c, until it
escapes, |z|² past 256², or `iterations` steps are done. Neither point escapes: both are black, and "Inside the set
is black" and "The needle points left" read 0, 0, 0 with no tolerance. A point that escapes after n steps is coloured
by the palette at t = 1 − exp(−s / 24), where s = n + 1 − log2(log2(|z|)) is the count made smooth.

**The contract.** Above the strip, a point that never escaped is black; any other is the palette at
1 − exp(−s / 24): the README's rule.

@byhand
Q: c taken from the pixel itself, not from its offset from the middle: -0.6 + 300 × scale. Which point is pixel 300, and is it black?
A: 1.4: outside the set, it escapes within a few steps and is coloured. Both checks of the set fail (run a17).
Q: x growing to the left: pixel 45 is -0.6 + 195 × scale. Which check fails?
A: 0.7 escapes, so the needle's pixel is coloured, 24, 87, 115: "The needle points left" fails (run a15).
Q: An escape radius below 1.9. What happens to -1.9 at its first step?
A: z becomes -1.9, and |z|² = 3.61 is past any radius below 1.9, squared: it escapes, and the needle is not black. 256 is the README's radius, so your picture is mine.
Q: y not negated. Which check sees it?
A: None: both checks are on the real axis, where y is 0. The picture is upside down when `--centre_y` is not 0. Checked only by reading.

**Write** the set in `postcard.comp`.

@details Deeper: why the smooth count
Counting steps alone gives bands, one colour a count. log2(log2(|z|)) measures how far past the escape radius z
overshot, as a fraction of a step, and the bands blend. 1 − exp(−s / 24) spreads the counts over the palette: near 0
far out, near 1 at the set's edge. No check reads it; the picture does.
@end

@nudge
`dot(z, z)` is |z|², and `length(z)` is |z|. Which of the two is cheaper in the loop's test?

@nudge
Each step needs the old x for the new y. What goes wrong if you write the new x first, on its own line?

@mine

@seen All five stages pass, nine checks of nine: App A is done.

## Step 14 · App B: the app, and a grey frame {quick sim=14}

App B's first form, App A's Step 8 again with other names: `main.cpp`, `Life.hpp`, `Life.cpp`, the class `Apps::Life`.
Its frame clears the target to grey, the colour of "not checked yet":

```
Colour grey = Colour::FromHex(0x4C566A);          // grey: 76, 86, 106 over 255
```

**The contract.** `Setup` makes the device with `ComputeOperations()`; each frame clears the target to `4C566A`, leaves
it in `FinalLayout()`, and submits once.

The board will cover the middle of the target. What shows around it is the clear: green or red once the app has
checked its result (Step 20), grey until then, which neither verdict's check accepts.

**Write** App B's three files.

@mine

@seen Stopped at stage 3: the spec names `Shaders/life.comp`, which Step 17 writes.

## Step 15 · Two layers, and a view of each {think sim=15}

Each cell's next state depends on its neighbours' present one, so the generation being read must not change while the
next is written. Two copies: read one, write the other, and swap each frame. The two are the same size and format, so
they are one image of two array [[layers]] ([Lesson 48](lesson:48#step-1), Step 1), the state. The shader wants a plain
2D image to read and another to write: a view of each [[layer]]. `ImageView::Create`
([Lesson 48](lesson:48#step-12), Step 12) judges a view against the image's description with `ImageViewProblems`
before Vulkan sees it. Here `state` is the description the app builds: 121 by 121, `R32_UINT`, 2 [[layers]]. The
shader sees `R32_UINT` as `r32ui`, one unsigned integer a texel, and declares such an image `uimage2D`, where an
`rgba8` image is an `image2D` (Step 3).

```
ImageViewDesc layer1;                                     // layer1: 2D, level 0, layer 0 (the defaults)
layer1.range.baseArrayLayer = 1u;                         // layer1: 2D, level 0, layer 1
std::vector<std::string> ok = ImageViewProblems(state, layer1, {});      // empty: a 2D view of one layer
ImageViewDesc both = layer1;
both.range = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 2u};                // both: 2D, layers 0 and 1
std::vector<std::string> two = ImageViewProblems(state, both, {});       // one problem: a 2D view sees one layer
```

The problem `two` holds, whole: "a 2D view sees one [[layer]], not 2 (VUID-VkImageViewCreateInfo-imageViewType-04973)".

**The contract.** `"images"` makes the state, 121 by 121 `R32_UINT`, 2 [[layers]], a 2D view of each [[layer]], and
the picture, 121 by 121 `R8G8B8A8_UNORM`. A target under 484 pixels either way, 121 × 4, is refused, `InvalidArgument`.

@byhand
Q: Both views made of layer 0. What happens to the board?
A: Each dispatch reads cells that other invocations of it are overwriting: a race, and the board is not Life. The frame is red, {os|6432|6467} cells differ, and all five checks fail (run b07). Three more runs gave {os|6540, 6644 and 6517 cells, and failed all five too|6643, 6685 and 6525 cells; the first two failed all five too, the third four} (`renders/race.out`): a race gives another board each time.
Q: Both views made `VK_IMAGE_VIEW_TYPE_2D_ARRAY` of one [[layer]]. `ImageViewProblems` finds nothing. Who does?
A: The layer 1.4.357, at each dispatch, for each view: "vkCmdDispatch(): the storage image descriptor [VkDescriptorSet 0x130000000013, Set 0, Binding 0, Index 0, variable "now"] VkImageViewType is VK_IMAGE_VIEW_TYPE_2D_ARRAY but the OpTypeImage has (Dim = 2D) and (Arrayed = 0)." (`VUID-vkCmdDispatch-viewType-07752`): the shader declares `uimage2D`. Its tenth report says it is the last, the layer's default limit for one message. FRG's messenger lets each dispatch go on: the log's check finds 0 cells differ, and stage 4 fails on the count of errors, 10 (run b08).
Q: Why keep the builder's description in a member?
A: `ImageView::Create` needs it to judge each view; the image alone does not say how it was made.

**Also required.** The state's usage: storage (the shader), transfer destination (Step 16's copy in) and transfer
source (Step 20's read-back). The picture: storage and transfer source, for the shader and the blit. Checked only by
reading: no run here leaves one out.

**Write** the step `"images"`.

@nudge
`ImageBuilder` is built in one expression in App A. Here you need its description too: what do you call before
`Build`?

@mine

@seen Still stage 3.

## Step 16 · Generation 0, and the CPU's own run {think sim=16}

The check of Step 20 needs a right answer worked out another way: `Life::Step`, the rule on the CPU, one generation
from another on the torus. It is not the shader, so a mistake in one is unlikely to be the same mistake in the other
([Lesson 53](lesson:53#step-2), Step 2). Write it as a public static function of `Life`,
`static std::vector<uint32_t> Step(const std::vector<uint32_t>& now, uint32_t size)`, so that it can be tried on a
small board. Cells hold ages, row after row: 0 is dead. On a 5 by 5 board, a row of three in the middle, then the same
row against the top edge:

```
std::vector<uint32_t> board(5 * 5, 0u);
board[2 * 5 + 1] = board[2 * 5 + 2] = board[2 * 5 + 3] = 1u;   // row 2, columns 1 to 3, each age 1
std::vector<uint32_t> next = Life::Step(board, 5);              // column 2, rows 1 to 3: ages 1, 2, 1
std::vector<uint32_t> top(5 * 5, 0u);
top[0 * 5 + 1] = top[0 * 5 + 2] = top[0 * 5 + 3] = 1u;          // row 0, columns 1 to 3
std::vector<uint32_t> wrapped = Life::Step(top, 5);             // column 2, rows 4, 0 and 1: row 4 is above row 0
```

The middle cell lived on with two neighbours, one older; the two ends died; two cells were born with exactly three.
On the torus the row above row 0 is row 4.

**The contract.** `Life::Step(now, size)` returns the next generation on a torus. `"seed"` makes generation 0, runs
`Step` `--generations` times for the reference, and copies generation 0 into layer 0 of the state.

Generation 0 comes from `Common::CpuRandom` (`Common/CpuRandom.hpp`) seeded with `--seed`: row after row, a cell is
alive when `Below(100)` is less than `--density`. A fixed seed gives the same inputs every run, which a check needs
(Lesson 53, Step 2).

@byhand
Q: The second trace with a `Step` that counts no neighbour past an edge. What is row 4, column 2 after one step?
A: 0, where it should be 1: the cell above row 0 is never counted. In the app the frame is red, 2430 cells differ, and every check of the board passes (run b03): a wrong reference fails a right result.
Q: The reference runs one generation short. What does the check say?
A: The frame is red: 2104 cells differ (run b04).
Q: The offsets run from -1 to +1 in unsigned numbers. How do you wrap without going below 0?
A: Add the size first: (0 + 121 − 1) % 121 = 120.
Q: Why must `--generations` be even?
A: Generation k is in layer k % 2 (Step 19), and the check reads layer 0 (Step 20). Checked only by reading: every run here uses 64.

**Also required.** The rule: an alive cell with 2 or 3 live neighbours is one older, else 0; a dead cell with exactly
3 is 1. Generation 0 from `--seed` and `--density`, as above; an odd `--generations` refused, `InvalidArgument`. The
copy into layer 0, level 0, one [[layer]] (`MakeBufferImageCopy`, [Lesson 48](lesson:48#step-11),
Step 11), with the [[moves]] around it, in one `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16). It waits, so
the upload buffer may go when the function returns. `TransitionImage` [[moves]] every [[layer]], so both end in
`GENERAL`.

**Write** `Life::Step`, the options `--generations`, `--seed` and `--density`, and the step `"seed"`.

@details Need a reminder? A lambda that captures by reference
`ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) { ... })` hands over a function written in place. `[&]` lets
its body use the surrounding function's variables by reference, `upload` and `copy` among them; it runs before
`ImmediateSubmit` returns, so they still exist.
@end

@nudge
A cell has eight neighbours. Which pairs of offsets (dx, dy) are they, and which pair must the loop leave out?

@nudge
`ImmediateSubmit` takes a function of the command buffer. Which three things does it record here?

@mine

@seen Still stage 3.

## Step 17 · The shader: one generation {think sim=17}

`Source/Shaders/life.comp`: one invocation a cell. It reads nine texels of `now`, its own age and its eight
neighbours', with `imageLoad`, and writes two: its next age into `next`, its colour into `picture`, with `imageStore`.
Nothing it writes is read by another invocation of the same dispatch: that is what the two [[layers]] are for. The torus
in integers:

```
int left = (0 + -1 + 121) % 121;       // 120: the neighbour left of column 0 is column 120
int right = (120 + 1 + 121) % 121;     // 0: the neighbour right of column 120 is column 0
```

Adding the size first keeps the number positive: GLSL leaves `%` of a negative number undefined (the GLSL
specification, its operators).

@figure torus

**The contract.** Past the board's edge an invocation returns. Otherwise it stores the cell's age in generation k + 1,
by Step 16's rule, into `next`, and the colour of its age in generation k, alpha 1, into `picture`.

Frame k shows generation k: frame 64 shows generation 64, the one checked. The README's six colours are by age. The
checks read three of them: purple (106, 76, 147) for 32 generations or more, red (215, 38, 61) for 8 to 31, orange
(240, 138, 75) for 3 to 7.

@byhand
Q: The shader counts no neighbour past an edge. What do the checks say?
A: The frame is red, 2430 cells differ, and three of the four checks of the board fail as well as the verdict (run b02).
Q: The two `imageStore` lines left out. Where does `RunApps` stop?
A: Stage 3: "The next generation is written as a storage image" finds no `OpImageWrite` (run b10).
Q: A cell of age 5 with 3 live neighbours. What is its next age, and which colour does this frame paint it?
A: 6, and orange: the frame paints generation k, age 5.

**Also required.** Local size 8 by 8. Set 0: binding 0 `now`, `r32ui`, read; binding 1 `next`, `r32ui`, written;
binding 2 `picture`, `rgba8`, written: the sets of Step 18 hold the two [[layers]]' views and the picture's in that
order.

**Write** `life.comp`.

@nudge
`ivec2` arithmetic works per component. Can one expression wrap x and y at once?

@nudge
`imageLoad` of an `r32ui` image gives a `uvec4`. Which component is the age?

@mine

@seen Four stages pass, the app running its 65 frames; the picture is the grey frame alone: nothing dispatches the
shader yet.

## Step 18 · Two sets, and the pipeline {quick sim=18}

A set is fixed once written, so swapping which [[layer]] is read means binding the other set: both are written once, in
`Setup`. The board's groups:

```
DispatchSize board = DispatchFor({121, 121, 1}, {8, 8, 1});   // board: 16 x 16 x 1
```

| Set | Binding 0, read | Binding 1, written | Binding 2 |
|---|---|---|---|
| 0 | layer 0 | layer 1 | the picture |
| 1 | layer 1 | layer 0 | the picture |

**The contract.** `"sets"` writes the two sets of the table, each binding a storage image in `GENERAL`, from a pool of
two sets of three storage images. `"pipeline"` is App A's: 16 by 16 groups, checked and logged, `Shaders/life.comp`.

Rounded down, 15 by 15, column and row 120 are never computed or painted: 2467 cells differ, and four of the five checks
fail (run b01).

**Write** the steps `"sets"` and `"pipeline"`.

@mine

@seen As at Step 17, 0 of 5 passing: the pipeline is built, and nothing dispatches it yet.

## Step 19 · One generation a frame {think sim=19}

The framework calls `ExecuteIteration` once a frame ([Lesson 37](lesson:37#step-19), Step 19), so the frame loop is the
generation loop: frame k dispatches once, from generation k into generation k + 1. `FrameRing::SlotFor`
([Lesson 37](lesson:37#step-8), Step 8) turns a frame into a slot, the frame modulo the slot count; with two slots it
names the set that reads the [[layer]] the last frame wrote:

```
FrameRing ring(2);
uint32_t first = ring.SlotFor(0);       // 0: frame 0 binds set 0, reads layer 0, generation 0
uint32_t second = ring.SlotFor(1);      // 1: frame 1 reads layer 1, which frame 0 wrote
uint32_t last = ring.SlotFor(64);       // 0: frame 64 reads generation 64, in layer 0
int32_t corner = (512 - 121 * 4) / 2;   // 14: the board, blitted four times its size, starts at (14, 14)
```

Cell (c, r) covers pixels 14 + 4c to 14 + 4c + 3: cell (120, 29) is under (495, 131), which "The last column of cells
is computed" reads.

**The contract.** Frame k binds set `SlotFor(k)` and dispatches once; a barrier makes its stores visible to the next
dispatch's loads; the picture is blitted onto the target at the corner, four times its size.

The framework waits for each frame's fence before the next, which orders the CPU after the GPU. For one dispatch's
stores to be visible to a later dispatch's loads, Vulkan asks for a dependency between the two on the GPU: a memory
barrier after the dispatch. It covers every command after it in submission order, the next frame's dispatch among
them.

@byhand
Q: Set 0 every frame. What does frame 64 show?
A: Generation 0: every frame reads layer 0, which keeps it. The board's mean brightness is 0.3298, and all five checks fail (run b05).
Q: `SlotFor(frame.Index() + 1)`. What does frame 0 read?
A: Layer 1, which holds nothing yet: zeros on this GPU, so every cell is dead from the start, and all five checks fail (run b06).
Q: The barrier after the dispatch left out. What does `RunApps` say?
A: All five stages pass (run b09): synchronisation validation reports nothing while the framework waits for each fence. Write it anyway: checked only by reading.
Q: Which stage and access must the barrier wait for, and which must it hold back?
A: It waits for `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` with `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`, the dispatch's stores, and holds back the same stage with `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`, the next dispatch's loads. Checked only by reading, as above.

**Also required.** Before the blit the picture goes to `TRANSFER_SRC_OPTIMAL`, and the clear and App A's barrier come
first; the blit takes 121 by 121 to 484 by 484, with `VK_FILTER_NEAREST`.

**Write** the frame.

@nudge
The picture is new each frame, as App A's card is. Which two [[moves]] does it make, and around what?

@nudge
App A's blit had equal sizes. Which of this blit's four corners change?

@mine

@seen Generation 64 is on the target, and the four checks of the board pass. The frame is still grey: nothing has
compared the GPU's board with the CPU's yet.

## Step 20 · The check {think sim=20}

At the start of frame 64 the app reads generation 64 back, compares it with the CPU's, cell for cell, and shows the
verdict as the frame's colour. Generation 64 was written by frame 63, and the framework has waited for frame 63's fence
before frame 64 starts, so the GPU is done with it. The verdict's colours:

```
Colour match = Colour::FromHex(0x2E9E5B);      // match: 46, 158, 91 over 255, green
Colour mismatch = Colour::FromHex(0xD62828);   // mismatch: 214, 40, 40 over 255, red
```

"The GPU's generation 64 matches the CPU's, cell for cell" reads 46, 158, 91 at (2, 2), outside the board.

**The contract.** When the frame's `Index()` is `--generations`, before anything is recorded, layer 0 of the state is
read back and compared with the reference. The clear is green for no difference, red for any, grey before the check.

An age is a whole number, so the GPU's is the CPU's, or it is wrong, with no tolerance
([Lesson 53](lesson:53#step-1), Step 1). The app counts the cells that differ, logs the counts and keeps the verdict.
The log line is the one to read when the frame is red:
`generation 64: 1521 cells alive on the GPU, 1521 on the CPU, 0 cells differ`.

@byhand
Q: Why does the check run at frame 64 and not after frame 64's dispatch?
A: Frame 64's dispatch writes generation 65. At its start, generation 64 is in layer 0 and finished.
Q: `ReadBack` ([Lesson 26](lesson:26#step-26), Step 26) copies mip 0, layer 0. Which layout do you give it, and why?
A: `GENERAL`: the state's layout between frames. `ReadBack` [[moves]] the image out and back to the layout it is given.
Q: A wrong GPU board and a wrong reference both turn the frame red. How do you tell them apart?
A: The log's counts, and the board's own checks: a wrong reference (runs b03, b04) leaves the board's four checks passing.

**Write** the check, and the verdict's colour in the frame.

@nudge
`ReadBack` returns bytes. How do you turn 14641 × 4 of them into ages to compare?

@mine

@seen All five stages pass, five checks of five: App B is done.

# Run it

## Step 21 · Run it {quick}

```
RunApps.bat 56
```

**Done when** both apps pass all five stages. Every What you see now on this page is from `RunApps` run here, on
Windows with lavapipe, with the course's reference framework in place of yours. No run here used a hardware GPU.

Then play. `RunApps.bat 56a window` and `RunApps.bat 56b window` show each app in a window. Each built app is
`Apps\56a\Build\app.exe` (and `56b`). Run it with options of your own, such as:

- App A's valley between the cardioid and the bulb on its left, `--centre_x -0.75 --centre_y 0.1 --zoom 12`;
- App B with another `--seed`, `--density` or `--generations`, and `--frames` one more than the generations to see the
  verdict.

@box At work
A test app for a driver often has App B's shape. A computation whose right answer can be worked out another way runs
on the GPU, is read back and compared exactly, with its verdict made visible. When a driver gets something wrong,
the frame turns red, and the log counts the cells that differ.
@end

# Where this shows up next

- [Lesson 57](lesson:57) is workgroups and shared memory: what invocations of one group can share, and the barrier
  between them.
