lesson: 56
title: The dispatch model
emoji: 🧭
kind: Shader
time: about three hours: ten minutes of warm-up, thirty-five of reading with measurements, then thirteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 55, about ten minutes. A colleague's brighten pass leaves the edge of a picture as it was: before
you open a hint, work out how many groups of 8 a picture 100 pixels wide needs, and how many its code asks for.

@fixit 55a

# Before you start

@outcome
Your first two applications on your framework, each running a compute shader of yours, and the course's `RunApps`
checks both. App A paints a postcard of the Mandelbrot set, one invocation a pixel, and lays it on a table. App B plays
the Game of Life on a board whose edges join, one invocation a cell and one generation a frame, and at generation 64
checks the GPU's board against a run of its own on the CPU: the green frame is that check passing. Measured first, on
the course's GPU: what every built-in holds in a small dispatch, what a write past the edge of an image does, and what
each likely mistake in the two apps looks like to the checks.

**Time:** about three hours: ten minutes of warm-up, thirty-five of reading with measurements, then thirteen steps over
two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What an invocation knows {background}

Lesson 55, Step 2 drew the grid: the shader fixes the size of a group, `vkCmdDispatch` says how many groups. Each
invocation then reads where it is from built-in variables. A shader that writes them all into a buffer, one record per
invocation, dispatched as 3 by 2 groups of 4 by 2 (`renders/make.sh`: a plain Vulkan program, `renders/measure56.cpp`,
on lavapipe, with the validation layer, version 1.4.357):

@terminal renders/make.out 1-10

@figure grid

Six numbers, at three scales. `gl_WorkGroupID` is which group; `gl_LocalInvocationID` is where in its group, from 0 to
the group's size less one, the same in every group; `gl_GlobalInvocationID` is where in the whole grid, the group times
the group's size plus the local. `gl_LocalInvocationIndex` is the local place as one number, row after row,
`local.y × 4 + local.x` here. `gl_NumWorkGroups` is the dispatch's counts and `gl_WorkGroupSize` the shader's local
size, the same for every invocation. The validation layer reported nothing (line 10: the program's own messenger
counts every error the layer reports).

## Step 2 · One invocation a pixel, one invocation a cell {background}

Both apps of this lesson use the grid the same way: lay it over the thing being computed, so that an invocation's
global x and y are the place it works on.

- **App A, the postcard.** The card is an image of 481 by 321 pixels. One invocation a pixel: invocation (x, y) works
  out the colour of pixel (x, y), a point of the Mandelbrot set's plane in the top 297 rows, a place on the palette in
  the 24 rows of the strip below, and stores it.
- **App B, life on a torus.** The board is 121 by 121 cells. One invocation a cell: invocation (x, y) counts the live
  neighbours of cell (x, y) in this generation, stores the cell's age in the next, and paints the cell's colour.

Neither size is a multiple of the group's 8: on purpose. Every picture check of `Apps/56a/expected.spec` and
`Apps/56b/expected.spec` reads a pixel, or a region, that one of the mistakes of Step 5 changes; two in each app read
the last column and the last row, which only a count of groups rounded up reaches (Step 4).

## Step 3 · Writing without an attachment {background}

A compute shader has no colour attachment and returns nothing: it writes where it chooses, here with `imageStore`
into a {{storage image|storage-image|storage images|An image a shader reads and writes by its integer texel coordinates, with imageLoad and imageStore, rather than sampling it or drawing into it: made with VK_IMAGE_USAGE_STORAGE_BIT, bound as VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, in the GENERAL layout while the shader uses it.}}:
one store for each invocation, at its place. The shader declares the image with a line such as App A's:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D card;
```

`rgba8` is the format the shader sees the image in, Vulkan's `R8G8B8A8_UNORM`; `writeonly` says it is never read here.
On the C++ side the image needs `VK_IMAGE_USAGE_STORAGE_BIT`, a format the device allows as a storage image, a
descriptor of type `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, and, while the shader writes it, the layout
`VK_IMAGE_LAYOUT_GENERAL`. What the course's GPU allows, for the formats these apps meet (`renders/formats.sh`):

@terminal renders/formats.out 1-8

Why not store straight into the framework's target? Headless, the target is `R8G8B8A8_UNORM` with storage usage
(`Framework/App.hpp`, `CreateDevice`), so it could be. With `--window` it is a swapchain image, which your framework makes
`B8G8R8A8_UNORM`, with the colour attachment usage and the two transfer usages only ([Lesson 37](lesson:37#step-16),
Step 16), and a storage image's view must have storage usage (`VUID-VkWriteDescriptorSet-descriptorType-00339`). So each app writes an image of its own and puts it on the target
with `vkCmdBlitImage`, which converts between the two formats. A copy, `vkCmdCopyImage`, would not: it does no format
conversion, and red and blue would change places. No window can be opened here, as this machine has no display; the
framework's `--headless_surface` runs the same window path on a surface with no screen: a swapchain, its images as the
targets, each frame presented. Both finished apps on it, each capture checked against its `expected.spec`
(`renders/window.sh`, with the validation layer named in the first line):

@terminal renders/window.out 1-12

And why does App A's shader encode its colours with the sRGB curve itself (Lesson 46, Step 2)? An `_SRGB` image would
encode on the way in (Lesson 46, Step 5), but neither `_SRGB` format above may be a storage image on this GPU. So the
card is `UNORM`, it stores the numbers it is given, and the curve is the shader's.

## Step 4 · The edge, and a write past it {background}

481 is not a multiple of 8. 60 groups reach column 479, so a row of the card needs 61, and they cover 488 columns: in
the last group of every row, seven invocations have no pixel. The same on y: 321 rows need 41 groups. So 488 by 328
invocations run for 481 by 321 pixels, 5663 of them with nothing to write. App B's 121 cells a side need 16 groups of 8
each way: 128 by 128 invocations for 14641 cells, 1743 with no cell.

@figure edge

What does such a write do? For an image, Vulkan says: "If the coordinates are out of bounds, the write is discarded"
(the specification, Vulkan-Docs 1.4.357, chapter "Images", section "Image Writes"). So App A without its bounds check
draws the same picture, and every check passes:

@terminal renders/appvariants.out 74-83

For a buffer it is not so: Lesson 55, Step 3 measured 24 words written past the end of the problem. So the bounds
check stays in both shaders: an invocation whose x or y is not inside the image's size returns before it does anything.
The same shader writing a buffer would be wrong without it. And App B's invocations also read: one with no cell would
read its own place past the board's edge, and for a read Vulkan makes no such promise (the same chapter's "Image
Reads" sends a read out of bounds to "Shader Out-of-Bounds Memory Access": without a robustness feature turned on, an
app must not make one). No check can tell whether the bounds check is there; both READMEs say so.

## Step 5 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework, on lavapipe,
with the validation layer, version 1.4.357 (`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`,
written by `renders/make_variants.py`; what each run said is in `renders/appvariants.out`, less the Why and Hint
paragraphs under a failed check):

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 56 | the groups rounded down, 60 x 40 | stage 5, 7 of 9 | the last column, the last row |
| a02 | 56 | rounded down on y only, 61 x 40 | stage 5, 8 of 9 | the last row |
| a03 | 56 | the pixel from `gl_LocalInvocationID` | stage 5, 3 of 9 | the six of the strip |
| a04 | 56 | no bounds check | passes, 9 of 9 | none: Step 4 |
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
| b07 | 48 | both views of layer 0 | stage 5, 1 of 5 | the verdict, the generation, the still life, the last column (a race: Step 15) |
| b08 | 48 | `2D_ARRAY` views | stage 4 | validation errors: ten, the layer's limit for one message, at the first five dispatches |
| b03 | 53 | the CPU's board a plane, not a torus | stage 5, 4 of 5 | the verdict |
| b04 | 53 | the CPU one generation short | stage 5, 4 of 5 | the verdict |
| b05 | 37 | set 0 every frame | stage 5, 0 of 5 | all five |
| b06 | 37 | the slot of the frame after | stage 5, 0 of 5 | all five |
| b09 | 37 | no barrier between one frame's dispatch and the next | passes, 5 of 5 | none: Step 19 |

The lessons are those each mistake belongs to: this lesson's (56), and the older ones the apps use.

Every check of both apps fails for at least one mistake aimed at it, and each older lesson's mistakes are caught: by
a check of the picture, or at stage 4. Two kinds of mistake pass. A missing bounds check cannot be seen in an image
(Step 4). And a layout, a barrier, a buffer's usage or a view's type done wrong changes no pixel on this GPU: the
validation layer, which `RunApps` always runs with its synchronisation checks on, reported every such mistake measured
here (a09 to a13, b08) but one, the barrier between frames (b09): without it the run passed, the framework waiting for
each frame's fence before the next. Right only by luck: write it, and check it by reading.

The layer reports to FRG's own messenger, which lets each reported call go on, as the specification asks of an
application: the run goes to its end, captures its frame, and then fails, exit code 1, on its count of errors ("The
validation layer reported 1 error(s)", run a09). `RunApps` stops at stage 4 on that exit code, or on a hazard.

## Step 6 · Five stages {background}

`RunApps` checks an app in five stages, and stops at the first that fails, because "it does not work" is five
different problems:

@figure stages

Stages 4 and 5 are where Vulkan's mistakes show: a validation error, or a synchronisation hazard, fails stage 4 even
when the picture is right.

# Part 2 · Where the code goes

## Step 7 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/56a/Source/` (new) | `main.cpp`, `Postcard.hpp`, `Postcard.cpp`, `Shaders/postcard.comp` | 8 to 13 |
| `Apps/56b/Source/` (new) | `main.cpp`, `Life.hpp`, `Life.cpp`, `Shaders/life.comp` | 14 to 20 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, and `main.cpp` is the one line that runs it. Each app also uses three older
lessons, where it needs them:

- App A uses [Lesson 15](lesson:15) (`HostBuffer`: the [[view]] and the palette reach the shader in a buffer),
  [Lesson 46](lesson:46) (the palette decoded, mixed in light, encoded) and [Lesson 26](lesson:26) (each image in the
  layout its next user expects, and a barrier between two writes).
- App B uses [Lesson 48](lesson:48) (one image of two [[layers]], a view of each), [Lesson 53](lesson:53) (the GPU's
  result checked exactly against a reference written apart from it) and [Lesson 37](lesson:37) (the frame loop: one
  dispatch a frame, the ring's slot choosing what it reads).

`RunApps 56` runs both apps, App A and then App B, each through the five stages; `RunApps 56a` runs only App A. Run
`RunApps.bat 56a` (Linux: `./RunApps.sh 56a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a table {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Postcard.hpp` and `Postcard.cpp`. The class
`Apps::Postcard` makes the device in `Setup` and, each frame, clears the whole target to the table's colour, `2E3440`,
and leaves it in the layout the framework expects. Its input is the command line, which the framework reads; its
result, a captured frame: the table alone. A device that cannot be made, or a submission that fails, comes back from
`Setup` or `ExecuteIteration` as an error, and the framework ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and the
   frame loop; an app says only what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame.
2. **Setup as named steps.** `RunSteps` (Lesson 37, Step 11) runs a list of named steps in order, stops at the
   first failure and logs which step failed and why, once. The first step is `CreateDevice`, given a
   `DeviceFeatureSet` (Lesson 06, Step 16) that asks for a queue family that can also dispatch compute work: everything this app
   does later needs it.
3. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame: its contents are gone.
   To clear it, it goes to `TRANSFER_DST_OPTIMAL` first, a layout a clear may write in (`TransitionImage`, Lesson 26,
   Step 14, which works out the barrier's stages and accesses from the two layouts).
4. **The clear, then the layout the framework reads.** `vkCmdClearColorImage` writes the table's colour into every
   pixel. The framework captures the target after the frame (or, with a window, presents it) from `FinalLayout()`, so
   the frame's last command [[moves]] it there.
5. **One submission.** The frame's command buffer is begun, recorded, ended, and given to `Submit` once; the framework
   then waits for the frame's fence.
6. **What comes back: a `Result`.** `Setup` and `ExecuteIteration` return `FRG::Core::Result<void>`. A `Result<T>`
   holds one of two things. On success, a `T`. On failure, an `Error` ([Lesson 10](lesson:10#step-2), Step 2).
   `Setup` makes things but hands nothing back, so its `T` is `void`, C++'s word for "nothing". Success is
   `Core::Ok()`. A failure your own code finds is `Core::Failed()` of an error code and a sentence: it logs the error
   once and returns it ([Lesson 10](lesson:10#step-35), Step 35). Here each function returns what it calls: `RunSteps`
   and `Submit` give a `Result<void>` already. In the `.cpp`, after the `using` lines, `Result<void>` and `Ok()` are
   enough.
7. **No standard headers.** `Framework/App.hpp` includes `Common/Std.hpp`. It brings the standard library an app uses:
   `std::vector`, `std::optional`, `std::array` and the rest. An app includes only the framework's headers it needs, and
   `glm` where it uses it.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Postcard.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Postcard`.
2. `Postcard.hpp`: the class `Postcard`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Postcard.cpp`: the constructor passes the name `"Postcard"` and a one-line brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`, which makes a `DeviceFeatureSet`, calls its
   `ComputeOperations()`, and returns `CreateDevice` given that set, moved in: a feature set cannot be copied.
5. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
6. Move the target, the `Image()` of the frame's `Target()`, from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage`, colour aspect.
7. Clear it with `vkCmdClearColorImage` to `Colour::FromHex()` of `0x2E3440`, as a clear colour, over its one mip
   level and one layer.
8. Move it from `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` to the target's `FinalLayout()`; end the command buffer; return
   what the frame's `Submit` returns.

@rules
the class `Apps::Postcard`, derived from `FRG::Framework::App`, in `Source/Postcard.hpp` and `Source/Postcard.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
a device with `ComputeOperations()` | the shader is a compute shader: the set asks for a queue family that can also dispatch compute work (`Devices/DeviceFeatureSet.hpp`), and the framework chooses a GPU that has everything the set requires.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`), and the framework starts every frame with the target in `UNDEFINED`.
the clear colour `2E3440`, through `Colour::FromHex` | "The table around the card is cleared" reads 46, 52, 64 at (5, 5). `FromHex` takes the bytes as they are, with no sRGB decoding, and the target is `UNORM`, which stores the clear's numbers as they are. Measured: without the clear, the table is black on this GPU (`renders/appvariants.out`, run a14).
the target left in `FinalLayout()` | the framework reads the target from that layout after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`). Measured: left in `TRANSFER_DST_OPTIMAL`, stage 4 stops: the framework's own submission expects the target "to be in layout VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL" (run a12).
`Setup` and `ExecuteIteration` return `FRG::Core::Result<void>`: `Core::Ok()` for success, or a call's own `Result<void>` passed on | the framework reads what each returns. An `Error` ends the run with code 1 (`Framework/Run.hpp`). The framework does not log the `Error` itself: `RunSteps` logs a failed step, and `Failed` logs where it finds the failure. An `Error` from `Submit` reaches the log only as the layer's message. Measured, the target left in `TRANSFER_DST_OPTIMAL`: the layer's line, then "The validation layer reported 1 error(s)" and "Finished: FAILED, exit code 1" (run a12). `void`: a success here carries no value.
one `Submit` a frame | `Framework/App.hpp`, `Frame::Submit`: a second call is refused by `Submit` itself, `InvalidArgument` "Frame::Submit called twice in frame N: a frame submits once"; a frame with none is reported by `ExecuteIteration`'s caller, "ExecuteIteration must Submit exactly once; frame N submitted 0 times". Checked only by reading it: no run here submits twice or not at all.

@checks Stage 3 first looks for `Source/Shaders/postcard.comp`, which Step 10 writes: no check is read until then.

@hint
Two header comments give the shape: `Framework/App.hpp`'s, the class; `Framework/Steps.hpp`'s, `Setup` as `RunSteps`
with its steps as lambdas (`RunSteps` is declared there). `ExecuteIteration` takes `frame.CommandBuffer()`, begins it
with `vkBeginCommandBuffer`, records, ends it with `vkEndCommandBuffer` and hands it to `frame.Submit`.
`Resources::TransitionImage` is in `Resources/Image.hpp`; `Common::Colour` in `Common/Colour.hpp`; a
`VkImageSubresourceRange` of the colour aspect, mip 0, one level, layer 0, one layer, says "the whole image". The trap:
`DeviceFeatureSet` cannot be copied, so make it, call `ComputeOperations()` on it, then `std::move` it in.

@pseudo
main(argc, argv): return Run<Apps::Postcard>(argc, argv)

Postcard(): App("Postcard", "A Mandelbrot postcard, drawn by ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet; features.ComputeOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST,
                         FromHex(0x2E3440) as a clear colour, all of it)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · The card, and what the shader will read {think}

@job
`Postcard.hpp` and `Postcard.cpp` again: two more steps of `Setup`, and the app's four options. `"card"` makes the image
the shader will write: 481 by 321, `R8G8B8A8_UNORM`, usable as a storage image and as a blit's source. `"view"` fills a
`View`, the block the shader will read (the [[view]]'s centre, its scale, the most iterations, and the palette's five
stops as linear light), and puts it in a buffer with `HostBuffer`. Inputs: the options `--centre_x`, `--centre_y`,
`--zoom` and `--iterations`; results: the two objects, kept as members. A target smaller than the card is refused,
`InvalidArgument`; a failure to make either object comes back as it was.

@idea
1. **Options are members.** `AddOption` (`Framework/App.hpp`) in the constructor ties `--centre_x` and the rest to
   members, and the framework writes the parsed values into them before `Setup`: the member's starting value is the
   default.
2. **The card: an image of the app's own.** `ImageBuilder` (Lesson 26) with the size, `R8G8B8A8_UNORM` (what the
   shader's `rgba8` names), and two usages: storage, so the shader may store to it, and transfer source, so the blit may
   read it (Step 3 says why not the target). `MoveInto` (Lesson 10, Step 35) puts the built image into an `std::optional`
   member, or hands back the error untouched.
3. **One struct, laid out twice.** The shader will read a std430 block: a `vec2`, a `float`, a `uint`, then five
   `vec4`s. The C++ `View` is the same fields in the same order with the same sizes (`glm::vec2` is 8 bytes, the two
   scalars 4 each, so the stops start at byte 16, where std430 puts a `vec4`): 96 bytes, byte for byte the block.
4. **The palette, decoded on the CPU.** The stops are written as a designer writes colours: sRGB bytes. `FromHex`
   turns each into numbers from 0 to 1, still encoded; `SrgbToLinear` (`Common/Colour.hpp`, Lesson 46's curve) turns
   each channel into light. The shader will mix light (Lesson 46, Step 4: decode, mix, encode).
5. **`HostBuffer` copies, once.** `HostBuffer` (Lesson 15, Step 19) makes a host-visible buffer of exactly the data's size,
   with the usage given, and writes the data into it when it is made. So the `View` is filled first, then handed over:
   what changes in it afterwards never reaches the buffer.

@figure card

@plan
1. `Postcard.hpp`: the struct `View`, public, as the README gives it: `centre`, `scale`, `iterations`, `stops`; the
   members `centreX_` (-0.6), `centreY_` (0), `zoom_` (1), `iterations_` (200); `card_` and `view_`, an
   `std::optional` of `Resources::Image` and of `Resources::Buffer`; the functions `MakeCard` and `MakeView`.
2. The constructor: four `AddOption` calls, `"centre_x"`, `"centre_y"`, `"zoom"` and `"iterations"`, each with a line
   of help and its member.
3. `Setup`: two more steps after `"device"`: `"card"` and `"view"`, calling `MakeCard()` and `MakeView()`.
4. `MakeCard`: if `TargetWidth()` is below 481 or `TargetHeight()` below 321, return `Failed` with
   `ErrorCode::InvalidArgument` and a sentence saying so. Otherwise build the image with `ImageBuilder`: extent 481 by
   321, `VK_FORMAT_R8G8B8A8_UNORM`, usage `VK_IMAGE_USAGE_STORAGE_BIT` and `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, the name
   `"card"`; return its `MoveInto` of `card_`.
5. `MakeView`: a `View`, all zeros; its centre the two options; its scale 3.2 over `zoom_` times 480; its iterations
   the option. For each of the five hex stops: `Colour::FromHex()`, then `SrgbToLinear` of each of the three
   channels, and alpha 1, into `stops`.
6. Return `HostBuffer` of that one `View` (a span of one), with `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and the name
   `"view"`, moved into `view_`.

@rules
the card: 481 by 321, `VK_FORMAT_R8G8B8A8_UNORM` | the checks read the card's pixels at known places, with the card at (15, 95) (`expected.spec`'s first line); `rgba8` in the shader is this format.
the card's usage: storage and transfer source | the shader stores to it ("the imageView member of each element of pImageInfo must have been created with the VK_IMAGE_USAGE_STORAGE_BIT usage flag set", `VUID-VkWriteDescriptorSet-descriptorType-00339`), and the blit reads it ("srcImage must have been created with the VK_IMAGE_USAGE_TRANSFER_SRC_BIT usage flag set", `VUID-vkCmdBlitImage-srcImage-00219`); both quoted from Vulkan-Docs 1.4.357. Checked only by reading it: no run here leaves a usage out.
`View`'s fields in the order and sizes of the shader's block: `glm::vec2`, `float`, `uint32_t`, five `glm::vec4` | the shader reads the bytes by its own [[layout]], std430: the centre at 0, the scale at 8, the iterations at 12, the stops from 16 in steps of 16. A field moved, or a `glm::vec3` stop (12 bytes, where std430 puts a `vec3` array's elements 16 apart), puts every later number in the wrong place. Checked only by reading it: no run here moves a field.
each stop decoded with `SrgbToLinear`, channel by channel | the shader mixes and then encodes (Step 10): it needs light. Measured: the stops left encoded, the whole strip comes out too bright, and the six checks of the strip fail (run a05).
the scale: 3.2 / (zoom × 480) | at zoom 1 the picture's 481 columns span 3.2 units, from -2.2 to 1.0 with the default centre; the checks of the set (Step 13) read the points this places at their pixels.
`HostBuffer` called after the `View` is filled | it writes the data into the buffer when it makes it. Measured: called first, the shader reads zeros, the strip and the picture are black, and every check of the strip fails (run a08).
the buffer's usage: `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` | the shader reads it as a storage buffer (Step 11's set), and "the buffer member of each element of pBufferInfo must have been created with the VK_BUFFER_USAGE_STORAGE_BUFFER_BIT usage flag set" (`VUID-VkWriteDescriptorSet-descriptorType-00331`, Vulkan-Docs 1.4.357). Measured: with uniform usage, stage 4 stops on the layer's error at `vkUpdateDescriptorSets` (run a09).
a target smaller than the card refused, `InvalidArgument` | the blit (Step 12) would reach past the target's edge: refused at once, with a sentence, not as a validation error later. Checked only by reading it: every run here uses the default 512 by 512.

@checks Still stage 3: the shader is Step 10's.

@hint
`ImageBuilder` and `HostBuffer` are in `Resources/Image.hpp` and `Resources/Buffer.hpp`; `HostBuffer` has a form that
takes a `std::span` of any plain struct, so `std::span<const View>(&view, 1u)` is the one `View`. `Colour::FromHex`
and `SrgbToLinear` are in `Common/Colour.hpp`; `glm` in `glm/glm.hpp`. Keep the five hex stops in a
`constexpr std::array<uint32_t, 5>` in the `.cpp`'s unnamed namespace, with the card's size beside them.

@pseudo
constants: card 481 x 321
           palette = 0x0B1E3F, 0x1F6E8C, 0xF2E3B3, 0xF29D35, 0xB23A1E

Postcard(): AddOption("centre_x", ..., centreX_), and centre_y, zoom,
            iterations the same way

Setup: ... "device", then "card": MakeCard(), "view": MakeView()

MakeCard:
    if TargetWidth() < 481 or TargetHeight() < 321:
        return Failed(InvalidArgument, "the target must be at least ...")
    return ImageBuilder: extent 481 x 321, R8G8B8A8_UNORM,
           usage STORAGE | TRANSFER_SRC, name "card"
           .Build(Device(), Allocator()).MoveInto(card_)

MakeView:
    view = View{}; view.centre = (centreX_, centreY_)
    view.scale = 3.2 / (zoom_ * 480); view.iterations = iterations_
    for each stop i: c = Colour::FromHex(palette[i])
        view.stops[i] = (SrgbToLinear(c.r), (c.g), (c.b), 1)
    return HostBuffer(Device(), Allocator(), span of the one view,
                      STORAGE_BUFFER, "view").MoveInto(view_)

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the two new steps first run at
Step 10.

## Step 10 · The shader: the strip {think}

@job
`Source/Shaders/postcard.comp`, new: the compute shader, in a first form that paints the strip and leaves the picture
for Step 13. One invocation a pixel of the card: it finds its pixel, returns if the pixel is past the card's edge, works
out a colour as light, encodes it with the sRGB curve, and stores it. In the strip, the card's last 24 rows, the colour
is the palette at `t = x / 480`, mixed in light between the two stops around `t`; above the strip it is, for now, the
palette at 0. Its inputs: the card at set 0, binding 0, and the `View` at binding 1.

@idea
1. **The grid over the card.** The global invocation [[id]]'s x and y are the pixel (Step 2). The grid is 488 by 328 for a
   card of 481 by 321 (Step 4): an invocation whose x or y is not inside `imageSize` returns before it does anything.
2. **The palette, a ramp of four pieces.** `t` from 0 to 1, times 4, falls in one of four pieces: piece `i` runs from
   stop `i` to stop `i + 1`, and the fraction past `i` says how far along. `mix` of the two stops by that fraction is
   the colour, as light, because the stops are light (Step 9). At `t = 1` exactly, the piece must still be 3, not 4:
   there is no stop 5.
3. **Encode last.** The card stores numbers. To show the light just mixed, the number must be the sRGB curve of it
   (Lesson 46, Step 2): `12.92 l` up to 0.0031308, `1.055 l^(1/2.4) - 0.055` above. Once, just before the store.
4. **The strip is the check of the palette.** Its columns are known values of `t`: column 0 is stop 0, 120 is stop 1,
   240 stop 2, 360 stop 3, 480 stop 4, and 300 is halfway from stop 2 to stop 3. Mixed in light, or mixed as stored
   numbers, the strip agrees at the stops and differs between them. The figure is the green channel along the strip,
   both ways: from the finished app, and from the app with neither the CPU's decode nor the shader's encode (run a07):

@figure palette

@plan
1. GLSL version 450; local size 8 by 8; the card at set 0, binding 0, `rgba8`, `writeonly`, an `image2D`; at binding 1, a
   `readonly` std430 buffer block with `centre`, `scale`, `iterations` and `stops`, as Step 9's `View`.
2. A function `Palette` of `t`: clamp `t` to 0 to 1 and multiply by 4; the piece is that, as an `int`, but at most 3;
   return `mix()` of that stop's `.rgb` and the next one's by the fraction past the piece.
3. A function `Encode` of a colour in light: the curve's two parts for each channel, chosen with `lessThanEqual()` and
   `mix()`, or one channel at a time.
4. `main`: the pixel is the global invocation [[id]]'s x and y as an `ivec2`; the size is `imageSize()` of the card; if the
   pixel is outside it on x or on y, return.
5. If the pixel's row is one of the last 24 (at or past the size's y less 24), the colour is `Palette` of the column
   over the width less one, in floats; otherwise, until Step 13, `Palette` of 0.
6. `imageStore()` the encoded colour, alpha 1, at the pixel.

@rules
the file `Source/Shaders/postcard.comp` | the spec's `shader` line names it for stage 3, and the app loads it by that path (`ShaderPath`, Step 11).
the group: 8 by 8 | the app counts its groups for 8 by 8 (Step 11). 64 invocations is inside every device's minimums (Lesson 55, Step 5).
binding 0: `rgba8`, `writeonly`, `image2D`; binding 1: `readonly`, std430, in `View`'s order | the set of Step 11 has a storage image at 0 and a storage buffer at 1; `rgba8` is the card's format.
the pixel from `gl_GlobalInvocationID` | one invocation a pixel. Measured: from `gl_LocalInvocationID`, every group writes the same 8 by 8 pixels, the rest of the card stays black, and the six checks of the strip fail (run a03).
an invocation outside the card returns before it stores | Step 4: 5663 invocations have no pixel. For an image the store would have no effect, and no check can see it (run a04); the same shader writing a buffer would write past its end. Checked only by reading it.
the strip: the last 24 rows, `t` = column / (width - 1), in floats | the checks read columns 0, 120, 240, 300 and 480 of row 310 of the card as the stops and the half-way colour (`t` = 0, 1/4, 1/2, 5/8, 1). Over the width, 481, column 480 would be `t` = 0.998, not quite the last stop; in integers, every `t` but the last is 0.
the piece at most 3 | at `t` = 1, `t` × 4 is 4, and stop 5 does not exist: read past the block's end, the strip's last column would be whatever lies there. "The last column is covered" reads it: 178, 58, 30, stop 4. Checked only by reading it: no run here leaves the cap out.
`mix` while the stops are light, then `Encode` once | Lesson 46, Step 4. Measured: without the encode, the strip is too dark (run a06); with neither the CPU's decode nor the encode, every stop is right and the half-way colour at column 300 is 242, 192, 116 instead of 242, 196, 135 (run a07), and only "Between two stops the palette is mixed in light" fails.
the result stored with `imageStore` | stage 3's check, "The card is written as a storage image", looks for `OpImageWrite`, which `imageStore` compiles to. Measured: without the store, `RunApps` stops at stage 3 (run a16).

@checks The shader passes stage 3, and the app runs. Nothing dispatches the shader yet (Step 12), so the card is not on the target and every check but the table's reads the table.

@hint
`gl_GlobalInvocationID` is a `uvec3`: `ivec2(gl_GlobalInvocationID.xy)`. `imageSize(card)` is an `ivec2`. In GLSL,
`mix(a, b, t)` mixes, `clamp` clamps, `min(int(x), 3)` caps the piece, `pow(v, vec3(1.0 / 2.4))` raises each
channel, and `mix(x, y, b)` with a `bvec3` `b` takes, channel by channel, `y` where `b` is true. The trap is the
division: `float(p.x) / float(size.x - 1)`.

@pseudo
#version 450
layout: local size 8 x 8
binding 0: rgba8 writeonly image2D card
binding 1: readonly std430 buffer View { vec2 centre; float scale;
           uint iterations; vec4 stops[5]; } view

Palette(t): x = clamp(t, 0, 1) * 4; i = min(int(x), 3)
            return mix(view.stops[i].rgb, view.stops[i + 1].rgb, x - i)
Encode(l):  curve = 1.055 * pow(l, 1 / 2.4) - 0.055
            return l * 12.92 where l <= 0.0031308, else curve

main:
    p = ivec2(global id .xy); size = imageSize(card)
    if p.x >= size.x or p.y >= size.y: return
    if p.y >= size.y - 24: colour = Palette(float(p.x) / float(size.x - 1))
    else: colour = Palette(0.0)                      (until Step 13)
    imageStore(card, p, vec4(Encode(colour), 1.0))

@mine

@seen Four stages pass: the shader has its `imageStore`, and the app runs without a validation error. The picture is
still the table alone: `RunApps` compiled the shader at stage 3, but the app does not run it yet.

## Step 11 · The set and the pipeline {quick}

@job
Two more steps of `Setup`. `"set"` makes a descriptor set layout of a storage image at binding 0 and a storage buffer
at binding 1, a pool for one such set, the set, and writes the card's view and the `View` buffer into it. `"pipeline"`
counts the groups that cover the card, checks them against the device's limits, logs them, and builds the compute
pipeline from `Shaders/postcard.comp` with that set layout. Failures come back as they were; a dispatch past a limit is
`NotSupported`, with the limit's sentence.

@idea
1. **A set the shader can find.** `DescriptorSetLayoutBuilder` (Lesson 30) says what set 0 holds;
   `DescriptorAllocator` (Lesson 30) gives a set of that [[layout]]; `DescriptorWriter` (Lesson 31) puts the card's view,
   in `GENERAL`, at binding 0 and the buffer at binding 1. A storage image has no sampler: it is read and written by
   coordinates.
2. **The groups, rounded up, and checked first.** `DispatchFor` (Lesson 55, Step 9) rounds 481 by 321 up to 61 by 41
   groups of 8 by 8; `ValidateDispatch` (Lesson 55, Step 11) returns a sentence for each limit the dispatch passes.
   The driver would say nothing (Lesson 55, Step 6), so the app refuses first.
3. **The pipeline from a file.** `ComputePipelineBuilder` (Lesson 55) with `SetShader` of `ShaderPath()`, the path
   inside the app's `Source` folder, and the set layout. The shader is compiled while the app runs (Lesson 21,
   Step 10), so a change to it needs no rebuild.

@plan
1. `Postcard.hpp`: members `setLayout_` and `sets_` (an `std::optional` of `Descriptors::DescriptorSetLayout` and of
   `Descriptors::DescriptorAllocator`), `set_` (a `VkDescriptorSet`), `pipeline_` (an `std::optional` of
   `Pipelines::Pipeline`), `groups_` (a `Pipelines::DispatchSize`); the functions `MakeSet` and `MakePipeline`.
2. `Setup`: two more steps, `"set"` and `"pipeline"`.
3. `MakeSet`: build the set layout with two `AddBinding` calls, 0 `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE` and 1
   `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, both `VK_SHADER_STAGE_COMPUTE_BIT`, into `setLayout_`; on failure, return it.
4. Build the allocator, one set a pool, one storage image and one storage buffer a set, into `sets_`; then `Allocate`
   a set of the [[layout]] into `set_`; each failure returned.
5. `DescriptorWriter`: `WriteImage` at 0 with the card's `View()`, no sampler, `VK_IMAGE_LAYOUT_GENERAL`, storage
   image; `WriteBuffer` at 1 with the buffer's `Handle()`, offset 0, the size of `View`, storage buffer; `Update` the
   set.
6. `MakePipeline`: `groups_` is `DispatchFor` of 481, 321, 1 for 8, 8, 1. If `ValidateDispatch` of them against
   `QueryComputeLimits()` of the device's `PhysicalHandle()` returns any sentence, return `Failed` with
   `ErrorCode::NotSupported` and the first. Log the counts at Info.
7. Return `ComputePipelineBuilder` with `SetShader` of `ShaderPath()` of `"Shaders/postcard.comp"`,
   `AddDescriptorSetLayout` of the [[layout]], built, moved into `pipeline_`.

@rules
the set layout: binding 0 a storage image, binding 1 a storage buffer, both for the compute stage | it must say what the shader declares (Step 10).
the pool: room for one set of one storage image and one storage buffer | the app allocates one set; a pool without room fails the allocation (Lesson 30, Step 5).
binding 0: the card's view, no sampler, `VK_IMAGE_LAYOUT_GENERAL` | a storage image is used in `GENERAL` (Step 3); the layout written here must be the one the image is in when the dispatch runs (Step 12).
binding 1: the whole `View`, offset 0, its size | the shader's block is the struct's 96 bytes, from the start.
the groups from `DispatchFor`: 61 by 41 | Step 4. Measured: rounded down on both, 60 by 40, column 480 and row 320 stay black and "The last column is covered" and "The last row is covered" fail (run a01); on y alone, only the last row's check (run a02).
a sentence of `ValidateDispatch` is a failure, before anything is recorded | Lesson 55, Step 6: the driver says nothing about a dispatch past a limit.
the pipeline's layout built with the set layout | "the corresponding descriptor set in layout must match the shader stage" (`VUID-VkComputePipelineCreateInfo-layout-07988`, Vulkan-Docs 1.4.357): the shader names set 0.

@checks Nothing new: the pipeline exists, and Step 12 records the dispatch that uses it.

@hint
`DescriptorSetLayoutBuilder`, `DescriptorAllocatorBuilder` and `DescriptorWriter` are in
`Descriptors/DescriptorSetLayout.hpp`; `DispatchFor`, `ValidateDispatch` and `QueryComputeLimits` in
`Pipelines/Compute.hpp`; `ComputePipelineBuilder` in `Pipelines/GraphicsPipelineBuilder.hpp`. A `Result<void>` from
`MoveInto` can be tested in an `if` with an initialiser: make it, and if it failed, return it.

@pseudo
MakeSet:
    setLayout_ = DescriptorSetLayoutBuilder:
        AddBinding(0, STORAGE_IMAGE, COMPUTE), AddBinding(1, STORAGE_BUFFER,
        COMPUTE); Build(Device())               (each failure: return it)
    sets_ = DescriptorAllocatorBuilder: 1 set a pool,
        1 STORAGE_IMAGE and 1 STORAGE_BUFFER a set; Build(Device())
    set_ = sets_.Allocate(setLayout_)
    DescriptorWriter: WriteImage(0, card_.View(), no sampler, GENERAL,
        STORAGE_IMAGE), WriteBuffer(1, view_.Handle(), 0, sizeof(View),
        STORAGE_BUFFER); Update(Device(), set_)

MakePipeline:
    groups_ = DispatchFor({481, 321, 1}, {8, 8, 1})
    problems = ValidateDispatch(groups_, {8, 8, 1},
                   QueryComputeLimits(Device().PhysicalHandle()))
    if any: return Failed(NotSupported, the first)
    log "the card: <x> x <y> groups of 8 x 8"
    return ComputePipelineBuilder: SetShader(ShaderPath("Shaders/...")),
           AddDescriptorSetLayout(setLayout_); Build into pipeline_

@mine

@seen The same as Step 10: the pipeline is built, and nothing dispatches it yet. The app's log,
`Output/RunApps/Postcard.log`, now has the line `the card: 61 x 41 groups of 8 x 8`.

## Step 12 · A frame: the dispatch, and the card on the table {think}

@job
`ExecuteIteration`, all of it now. Before the target is touched, the card goes to `GENERAL`, the pipeline and the set
are bound, the shader is dispatched over the card, and the card goes to `TRANSFER_SRC_OPTIMAL`. After the clear of Step
8, a barrier makes the clear finish before the blit writes, and `vkCmdBlitImage` puts the card on the table at
`((width - 481) / 2, (height - 321) / 2)`, at its own size. Then, as before, the target goes to its final layout and
the frame is submitted.

@idea
1. **Every user of an image finds it in the layout it expects.** The shader stores to the card in `GENERAL`; the blit
   reads it in `TRANSFER_SRC_OPTIMAL` and writes the target in `TRANSFER_DST_OPTIMAL`; the framework reads the target
   in `FinalLayout()`. `TransitionImage` (Lesson 26, Step 14) records each move, and its barrier also makes the next
   user wait for the last: the move of the card out of `GENERAL` waits for the shader's stores.
2. **The card from `UNDEFINED`, each frame.** The shader writes every pixel of it each frame, so what it held is not
   needed: `UNDEFINED` says so, and is always allowed as the old layout.
3. **Two writes to the target need a barrier between them.** The clear and the blit both write the card's part of the
   target. No layout changes between them, so `TransitionImage` does not apply: `RecordMemoryBarrier` (Lesson 26,
   Step 25) says that the clear's writes (`VK_PIPELINE_STAGE_2_CLEAR_BIT`, `VK_ACCESS_2_TRANSFER_WRITE_BIT`)
   are done before the blit writes (`VK_PIPELINE_STAGE_2_BLIT_BIT`, the same access).
4. **The blit, the card at its own size.** A blit names a rectangle of the source and a rectangle of the destination;
   with equal sizes and `VK_FILTER_NEAREST` each pixel is copied once, its format converted where the two differ
   (Step 3).

@figure frame_a

@plan
1. After beginning the command buffer: move the card, its `Handle()`, from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_GENERAL` with `TransitionImage`.
2. `Bind()` the pipeline; `vkCmdBindDescriptorSets` at `VK_PIPELINE_BIND_POINT_COMPUTE`, with the pipeline's
   `Layout()`, first set 0, the one set; `vkCmdDispatch` with the three counts of `groups_`.
3. Move the card from `VK_IMAGE_LAYOUT_GENERAL` to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
4. Keep Step 8's lines for the target: its move to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`, and the clear.
5. After the clear: `RecordMemoryBarrier` from `VK_PIPELINE_STAGE_2_CLEAR_BIT` and `VK_ACCESS_2_TRANSFER_WRITE_BIT` to
   `VK_PIPELINE_STAGE_2_BLIT_BIT` and `VK_ACCESS_2_TRANSFER_WRITE_BIT`.
6. The card's corner on the target: `TargetWidth()` less 481, halved, and `TargetHeight()` less 321, halved, in whole
   numbers.
7. One `VkImageBlit`: the colour aspect, mip 0, layer 0, one layer, on both sides; the source from 0, 0, 0 to 481,
   321, 1; the destination from the corner to the corner plus 481 and 321, depth 0 to 1.
8. `vkCmdBlitImage` from the card in `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL` to the target in
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`, that one region, `VK_FILTER_NEAREST`. Then Step 8's last move and the
   submit, as they are.

@rules
the card in `GENERAL` before the dispatch | the shader stores to it in that layout, the one the set's descriptor names (Step 11). Measured: without the move, stage 4 stops: the submission "expects VkImage ... [card] ... to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (run a10).
the card to `TRANSFER_SRC_OPTIMAL` after the dispatch, before the blit | the blit names that layout for its source, and the move's barrier waits for the shader's stores. Measured: blitted while the card is still in `GENERAL`, stage 4 stops on the blit's layout and on a `READ_AFTER_WRITE` hazard: nothing made the blit wait for the shader (run a11).
the pipeline and the set bound at `VK_PIPELINE_BIND_POINT_COMPUTE`, set 0 | a dispatch reads what is bound at the compute bind point; set 0 is the set the shader names.
`vkCmdDispatch` with `groups_` | Step 11's counts: 61 by 41 by 1.
a barrier between the clear and the blit | both write the target, and nothing else orders them. Measured: without it, stage 4 stops on a `WRITE_AFTER_WRITE` hazard at `vkCmdBlitImage` (run a13).
the blit: the card's 481 by 321, to the same size at ((width - 481) / 2, (height - 321) / 2), `VK_FILTER_NEAREST` | the checks read the card at (15, 95) on the 512 by 512 target; equal sizes copy each pixel as it is.
one submission | Step 8.

@checks

@hint
`Sync::RecordMemoryBarrier` is in `Sync/Sync.hpp`. `VkImageBlit` has `srcSubresource`, `srcOffsets[2]`,
`dstSubresource` and `dstOffsets[2]`: the two offsets of each side are opposite corners, and the far corner's z is 1.
The order of the frame is the figure's, top to bottom.

@pseudo
after begin:
    TransitionImage(cb, card, colour, UNDEFINED -> GENERAL)
    pipeline_.Bind(cb)
    vkCmdBindDescriptorSets(cb, COMPUTE, pipeline_.Layout(), 0, 1 set: set_)
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z)
    TransitionImage(cb, card, colour, GENERAL -> TRANSFER_SRC)
    (Step 8: the target to TRANSFER_DST, the clear)
    RecordMemoryBarrier(cb, CLEAR, TRANSFER_WRITE, BLIT, TRANSFER_WRITE)
    x0 = (TargetWidth() - 481) / 2; y0 = (TargetHeight() - 321) / 2
    blit: colour, mip 0, layer 0, 1 layer, both sides
          src (0, 0, 0) to (481, 321, 1)
          dst (x0, y0, 0) to (x0 + 481, y0 + 321, 1)
    vkCmdBlitImage(cb, card, TRANSFER_SRC, target, TRANSFER_DST,
                   1 region: blit, NEAREST)
    (Step 8: the target to FinalLayout(), end, Submit)

@mine

@seen The card is on the table, the strip right at every check. The picture above it is still the palette at 0, so
the two checks of the set fail until Step 13.

## Step 13 · The set {think}

@job
`postcard.comp`: replace the stand-in above the strip. Each pixel of the top 297 rows is a point c of the plane; z
starts at 0 and becomes z² + c until it escapes (|z|² past 256²) or `iterations` steps are done. A point that never
escaped is black. Otherwise its colour is the palette at `t = 1 - exp(-s / 24)`, where `s = n + 1 - log2(log2(|z|))`
is the count of steps, n, made smooth.

@idea
1. **From pixel to point.** The picture's middle pixel is (240, 148): (481 - 1) / 2 and (297 - 1) / 2. A pixel's
   offset from it, times `scale`, is its offset in the plane from `centre`; y is negated, because the image's y grows
   down and the plane's grows up. Row 148 is then exactly the real axis.
2. **The iteration.** z = z² + c, with z = (x, y) as a `vec2`: (x² - y², 2xy) + c. A point whose |z| passes 2 never
   comes back; the loop waits until 256, so that the smoothing below has room.
3. **Inside is black.** A point still bounded after `iterations` steps counts as inside the set.
4. **A smooth count.** Counting steps alone gives bands, one colour a count. `n + 1 - log2(log2(|z|))` adds the
   fraction of a step by which z overshot, and the bands blend. `1 - exp(-s / 24)` spreads the counts over the
   palette: near 0 far out, near 1 at the set's edge.
5. **Two points the checks read.** (300, 148) of the card is -0.2 + 0i, inside the main cardioid: black. (45, 148) is
   -1.9 + 0i, on the needle: the real axis from -2 to the cardioid belongs to the set, one pixel thin here. Both are
   black only if every station above is right.

@plan
1. In `main`, in place of the stand-in: the picture's height is the card's less 24; the offset from the middle is the
   pixel less half of (width - 1, picture height - 1), in floats.
2. c is `centre` plus (the offset's x, minus its y) times `scale`.
3. z starts at 0, a counter n at 0; while n is below `iterations` and `dot()` of z with itself is at most 256 × 256:
   z becomes (x² - y², 2xy) + c, and n grows by one.
4. If n reached `iterations`: the colour is black. Otherwise s is n + 1 - `log2()` of `log2()` of `length()` of z, and
   the colour is `Palette` of 1 - `exp()` of -s / 24.

@rules
the picture's middle pixel, (240, 148), is `centre` | "Inside the set is black" and "The needle points left" read the points this places at (300, 148) and (45, 148) of the card. Measured: c from the pixel itself, not from its offset from the middle, both fail (run a17).
x not negated | measured: with x growing to the left, the needle's pixel is blue and "The needle points left" fails (run a15).
y negated | the plane's y grows up. The checks are on the real axis, where it makes no difference, so this is checked only by reading it: without it the picture is upside down, which shows when `--centre_y` is not 0.
escape at |z|² > 256², at most `iterations` steps | the README's rule. Any radius of 2 or more changes the smooth colours and no check, which read only black pixels and the strip; below 2, points of the set escape too: with a radius below 1.9, -1.9 + 0i escapes at its first step (|z|² = 3.61), and the needle's pixel is not black. The radius is the README's so that your picture is mine.
inside: black | black is 0 as light and as a stored number, so the encode leaves it 0: the checks read 0, 0, 0 with a tolerance of 0.
`t = 1 - exp(-s / 24)` | the README's colouring; no check reads it, the picture does.

@checks

@hint
`dot(z, z)` is |z|²; `length(z)` is |z|. Keep the counter a `uint`, as `view.iterations` is. Each step needs the old x
for the new y: compute the new `vec2` in one expression.

@pseudo
(in place of: colour = Palette(0.0))
pictureHeight = size.y - 24
fromMiddle = vec2(p) - 0.5 * vec2(size.x - 1, pictureHeight - 1)
c = view.centre + vec2(fromMiddle.x, -fromMiddle.y) * view.scale
z = (0, 0); n = 0
while n < view.iterations and dot(z, z) <= 256 * 256:
    z = (z.x * z.x - z.y * z.y, 2 * z.x * z.y) + c; n += 1
if n == view.iterations: colour = black
else: s = n + 1 - log2(log2(length(z)))
      colour = Palette(1 - exp(-s / 24))

@mine

@seen

## Step 14 · App B: the app, and a grey frame {quick}

@job
App B's three C++ files, in a first form that runs, as App A's did at Step 8: `main.cpp`, `Life.hpp`, `Life.cpp`, the
class `Apps::Life`. `Setup` makes the device; each frame clears the target to grey, `4C566A`, the colour of "not
checked yet", and leaves it in its final layout.

@idea
1. **The same shape as App A.** One line of `main`, a class derived from `App`, `Setup` as `RunSteps` with the device
   first, a frame that is one command buffer and one `Submit` (Step 8).
2. **The frame's colour will be the verdict.** The board will cover the middle of the target; what shows around it is
   the clear's colour: green or red once the app has checked its result (Step 20), grey until then.

@plan
1. `main.cpp` runs `Apps::Life`, as App A's runs `Apps::Postcard`.
2. `Life.hpp`: the class `Life`, final, in the namespace `Apps`, derived from `FRG::Framework::App`: a constructor, `Setup`,
   `ExecuteIteration`.
3. `Life.cpp`: the constructor passes `"Life"` and a brief; `Setup` is `RunSteps` with the one step `"device"`, as
   App A's.
4. `ExecuteIteration`: begin; the target to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` to
   `Colour::FromHex()` of `0x4C566A`; the target to `FinalLayout()`; end; `Submit`.

@rules
the class `Apps::Life` in `Life.hpp` and `Life.cpp` | the README's names; `RunApps` builds every `.cpp` of `Source/`.
grey, `4C566A`, before the check | "The GPU's generation 64 matches the CPU's, cell for cell" reads the frame; grey is neither of the verdict's colours, so a check that never ran never passes.
the target's layouts as App A's | Step 8's rules, for the same reasons.

@checks Stage 3 waits for `Source/Shaders/life.comp`, which Step 17 writes.

@hint
Step 8's files, with the names changed and only the clear's colour different.

@pseudo
main: return Run<Apps::Life>(argc, argv)
Life(): App("Life", "The Game of Life on a torus, checked ...")
Setup: RunSteps("Setup", { "device": as App A's })
ExecuteIteration(frame): begin; target UNDEFINED -> TRANSFER_DST
    clear it to FromHex(0x4C566A); target -> FinalLayout(); end; Submit

@mine

@seen Stopped at stage 3: the spec names `Shaders/life.comp`, which Step 17 writes.

## Step 15 · Two layers, and a view of each {think}

@job
A `Setup` step `"images"`: the state, one image of 121 by 121 `R32_UINT` texels and two array [[layers]], usable as a
storage image and as a copy's source and destination; a view of each layer, of type `VK_IMAGE_VIEW_TYPE_2D`; and the
picture, 121 by 121, `R8G8B8A8_UNORM`, storage and transfer source. A target smaller than the board's 484 pixels each
way is refused, `InvalidArgument`; a failure to make anything comes back as it was.

@idea
1. **Two generations at once.** Each cell's next state depends on its neighbours' present one, so the generation being
   read must not change while the next is written. Two copies: read one, write the other, and swap each frame.
2. **One image, two [[layers]].** The two copies are the same size and format, so they can be one image of two array
   [[layers]] (Lesson 26, Step 8; Lesson 48, Step 1). The image's own view, made with it, sees both [[layers]] as a 2D array;
   the shader wants a plain 2D image to read and another to write.
3. **A view of each layer.** `ImageView::Create` (Lesson 48, Step 12) makes a view of part of an image: its
   `ImageViewDesc` says the type, `VK_IMAGE_VIEW_TYPE_2D`, and the range: colour, mip 0, one level, layer k, one
   layer. It judges the view against how the image was made, from the image's `ImageDesc`, before Vulkan sees it
   (`ImageViewProblems`, Lesson 48, Step 10); so the builder's description is kept.
4. **The picture, one pixel a cell.** The shader paints each cell's colour into an `R8G8B8A8_UNORM` image of the
   board's size; the blit (Step 19) enlarges it four times onto the target.

@plan
1. `Life.hpp`: members `stateDesc_` (a `Resources::ImageDesc`), `state_` and `picture_` (an `std::optional` of
   `Resources::Image`), `layer_` (an `std::array` of two `std::optional` of `Resources::ImageView`); the function
   `MakeImages`.
2. `Setup`: a step `"images"` after `"device"`.
3. `MakeImages`: if the target is narrower or shorter than 121 × 4 pixels, return `Failed` with
   `ErrorCode::InvalidArgument`.
4. An `ImageBuilder` for the state: extent 121 by 121, `VK_FORMAT_R32_UINT`, `SetArrayLayers()` of 2, usage storage,
   transfer source and transfer destination, the name `"state"`. Keep its `Desc()` in `stateDesc_`; build it into
   `state_`, returning a failure.
5. For layer 0 and layer 1: an `ImageViewDesc` of type `VK_IMAGE_VIEW_TYPE_2D`, range colour, mip 0, one level, that
   layer, one layer, and a name; `ImageView::Create` with the device, the state's `Handle()`, `stateDesc_` and it, into
   `layer_` of that layer, returning a failure.
6. The picture: `ImageBuilder`, 121 by 121, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source, `"picture"`, into
   `picture_`.

@rules
the state: `R32_UINT`, 121 by 121, 2 [[layers]] | a cell's age is a whole number (Step 17); 121 cells a side is the README's board; `R32_UINT` may be a storage image here (Step 3).
the state's usage: storage, transfer source, transfer destination | the shader reads and writes it, Step 16 copies generation 0 into it, and Step 20's `ReadBack` copies out of it.
each view `VK_IMAGE_VIEW_TYPE_2D`, of one layer | the shader declares `uimage2D`: a 2D view. Measured: as `2D_ARRAY` views, the layer (1.4.357) reports each dispatch's two views, for the first five dispatches; at the tenth report it says it will not repeat the message (its limit of ten). FRG's messenger lets each dispatch go on, so the picture and the verdict are right, and stage 4 stops on the count of errors (run b08).
the two views of two different [[layers]], 0 and 1 | each frame reads one and writes the other. Measured: both of layer 0, each dispatch reads cells that other invocations of it are overwriting, and the board is not Life: the frame is red, 6631 cells differ, and four of the five checks fail (run b07). It is a race: three more runs (`renders/race.sh`) gave 6435, 6439 and 6447 cells, and failed all five checks.
`stateDesc_` kept from the builder | `ImageView::Create` judges the view against the image's description (Lesson 48, Step 12).
the picture: 121 by 121, `R8G8B8A8_UNORM`, storage and transfer source | the shader's `rgba8` binding; the blit reads it.

@checks Still stage 3.

@hint
`ImageView` and `ImageViewDesc` are in `Resources/ImageView.hpp`. `ImageBuilder` is not built in one expression this
time: make it, call its setters, take `Desc()`, then `Build`. An `ImageViewDesc`'s `range` is a
`VkImageSubresourceRange`: aspect, first level, level count, first layer, layer count.

@pseudo
MakeImages:
    if TargetWidth() < 121 * 4 or TargetHeight() < 121 * 4:
        return Failed(InvalidArgument, "the target must be at least ...")
    state = ImageBuilder: extent 121 x 121, R32_UINT, 2 array layers,
            usage STORAGE | TRANSFER_SRC | TRANSFER_DST, name "state"
    stateDesc_ = state.Desc(); state.Build(...) into state_
    for layer in 0, 1:
        view = ImageViewDesc: type 2D, range (colour, mip 0, 1 level,
               layer, 1 layer), name "state layer <layer>"
        ImageView::Create(Device(), state_.Handle(), stateDesc_, view)
            into layer_[layer]
    picture_ = ImageBuilder: 121 x 121, R8G8B8A8_UNORM,
               STORAGE | TRANSFER_SRC, name "picture"; Build

@mine

@seen Still stage 3.

## Step 16 · Generation 0, and the CPU's own run {think}

@job
A `Setup` step `"seed"`, three options, and `Life::Step`, the rule on the CPU: one generation from another, on the
torus. `"seed"` makes generation 0 from a fixed seed, runs `Step` `--generations` times to get the reference, and
copies generation 0 into layer 0 of the state, leaving both [[layers]] in `GENERAL`. An odd `--generations` is refused,
`InvalidArgument`.

@idea
1. **The same inputs every run.** `Common::CpuRandom` (PCG32, `Common/CpuRandom.hpp`) gives the same numbers for the
   same seed on every machine and compiler: Lesson 53, Step 2 says why that matters for a check, and why not
   `std::uniform_real_distribution`. Row after row, a cell is alive when `Below(100)` is less than the density.
2. **A reference written apart from the code under test.** `Step` is the rule again, in C++, a loop over the cells
   with its own way to wrap (adding the size, so that an unsigned number never goes below 0). It is not the shader, so
   a mistake in one is unlikely to be the same mistake in the other (Lesson 53, Step 2).
3. **Generation 0 into layer 0.** `HostBuffer` (Lesson 15, Step 19) holds the 14641 ages; `MakeBufferImageCopy` (Lesson 48,
   Step 11) describes a copy of one mip level of some [[layers]], here level 0 of layer 0; `ImmediateSubmit` (Lesson 15,
   Step 16) records the [[moves]] and the copy and waits for them. The upload buffer may go when the function returns: the
   wait is over by then.
4. **Even generations.** Generation k will be in layer k % 2 (Step 19), and the check reads layer 0 (Step 20): the
   generation checked must be even, and the app says so at once.

@plan
1. `Life.hpp`: the public static function `Step`; members `generations_` (64), `seed_` (56), `density_` (30), and two
   `std::vector` of `uint32_t`, `start_` and `expected_`; the function `MakeSeed`.
2. The constructor: `AddOption` for `"generations"`, `"seed"` and `"density"`.
3. `Step`: a new board of zeros; for each cell, count the 8 neighbours alive in the old board, each at the row and the
   column plus -1, 0 or +1, wrapped by the size; an alive cell with 2 or 3 becomes one older, else 0; a dead cell with
   exactly 3 becomes 1, else stays 0.
4. `Setup`: a step `"seed"` after `"images"`. `MakeSeed`: if `generations_` is odd, return `Failed` with
   `ErrorCode::InvalidArgument`, saying why.
5. A `CpuRandom` of `seed_`; `start_` of 121 × 121 cells, each 1 when `Below()` of 100 is less than `density_`,
   else 0. `expected_` starts as `start_` and is replaced by `Step` of itself, `generations_` times.
6. A `HostBuffer` of `start_` with `VK_BUFFER_USAGE_TRANSFER_SRC_BIT`; a copy from `MakeBufferImageCopy` of
   `stateDesc_`, level 0, layer 0, one layer.
7. Return `ImmediateSubmit` with the device and `SetupPool()`, recording: the state from `VK_IMAGE_LAYOUT_UNDEFINED`
   to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdCopyBufferToImage`; then to `VK_IMAGE_LAYOUT_GENERAL`.

@rules
generation 0: `CpuRandom(seed)`, cells row after row, alive when `Below(100) < density` | the README's rule: the checks read cells of generation 64 that only this generation 0 leads to.
the CPU's rule on a torus: a neighbour past an edge is the cell at the other edge | the same rule as the shader's (Step 17). Measured: a reference that counts no neighbour past an edge disagrees with a right GPU: the frame is red, 2430 cells differ, and every check of the board passes (run b03): a wrong reference fails a right result, which is why it must be written as carefully as the code it checks.
the reference run exactly `--generations` times | Step 20 compares generation 64 with generation 64. Measured: one fewer, the frame is red, 2104 cells differ (run b04).
an odd `--generations` refused | Step 20 reads layer 0, where only the even generations are. Checked only by reading it: every run kept here uses 64.
the copy into layer 0, level 0, one layer | frame 0 reads layer 0 (Step 19). `TransitionImage` [[moves]] every layer, so both [[layers]] end in `GENERAL`.
the upload and its [[moves]] in one `ImmediateSubmit` | it waits for the copy, so the `HostBuffer` may be destroyed when the function returns.

@checks Still stage 3.

@hint
`CpuRandom` is in `Common/CpuRandom.hpp`; `MakeBufferImageCopy` in `Resources/ImageView.hpp`; `ImmediateSubmit` in
`Commands/Command.hpp`, taking a function of the command buffer: a lambda capturing by reference. For the wrap in
unsigned numbers, let the offsets run from `size - 1` to `size + 1` and take `% size` of the sum.

@pseudo
Step(now, size): next = zeros
    for y, x: n = live cells among the 8 at ((y + dy) % size,
                 (x + dx) % size), dy and dx from size-1 to size+1,
                 not both size
              age = now[y][x]
              next[y][x] = age > 0 ? (n == 2 or n == 3 ? age + 1 : 0)
                                   : (n == 3 ? 1 : 0)
MakeSeed:
    if generations_ is odd: return Failed(InvalidArgument, "... even ...")
    random = CpuRandom(seed_)
    start_ = 121 * 121 cells: random.Below(100) < density_ ? 1 : 0
    expected_ = start_; repeat generations_ times: expected_ = Step(...)
    upload = HostBuffer(start_, TRANSFER_SRC)
    copy = MakeBufferImageCopy(stateDesc_, level 0, layer 0, 1 layer)
    return ImmediateSubmit(Device(), SetupPool(), record:
        state UNDEFINED -> TRANSFER_DST; vkCmdCopyBufferToImage(upload,
        state, TRANSFER_DST, copy); state TRANSFER_DST -> GENERAL)

@mine

@seen Still stage 3.

## Step 17 · The shader: one generation {think}

@job
`Source/Shaders/life.comp`, new. One invocation a cell: if the cell is past the board's edge it returns; otherwise it
counts the cell's live neighbours in generation k, on the torus, works out the cell's age in generation k + 1, stores
it, and paints the cell's colour in generation k into the picture. Inputs: generation k at binding 0, generation k + 1
at binding 1, the picture at binding 2, all of set 0.

@idea
1. **A cell reads nine texels and writes two.** Its own age and its eight neighbours' from `now`, with `imageLoad`; its
   next age into `next` and its colour into `picture`, with `imageStore`. Nothing it writes is read by another
   invocation of this dispatch: that is what the two [[layers]] are for.
2. **The torus.** The neighbour of x at dx is (x + dx + 121) % 121. Adding the size first keeps the number positive:
   GLSL leaves `%` of a negative number undefined.
3. **The rule, with ages.** Alive with 2 or 3 neighbours: one generation older. Alive otherwise: 0. Dead with exactly
   3: born, age 1. Dead otherwise: 0. Keeping ages instead of only "alive" lets the picture show how long each cell has
   lived.
4. **The colour of generation k, not k + 1.** The frame that computes k + 1 shows k: frame 0 shows generation 0, and
   frame 64 shows generation 64, the one checked.

@figure torus

@plan
1. GLSL version 450; local size 8 by 8; binding 0 `r32ui`, `readonly`, `uimage2D`, `now`; binding 1 `r32ui`, `writeonly`,
   `uimage2D`, `next`; binding 2 `rgba8`, `writeonly`, `image2D`, `picture`.
2. A function `Colour` of an age: the README's six colours as bytes over 255, for dead, 1, 2, below 8, below 32, and
   the rest.
3. `main`: the cell is the global invocation [[id]]'s x and y; the size is `imageSize()` of `now`; outside it, return.
4. For dy and dx from -1 to 1, but not both 0: the neighbour is the cell plus (dx, dy) plus the size, modulo the size;
   if `imageLoad()` of `now` there is above 0, count it.
5. The cell's own age from `now`; its next age by the rule.
6. `imageStore()` the next age into `next`, as a `uvec4`, and the colour of the cell's own age, alpha 1, into
   `picture`.

@rules
the file `Source/Shaders/life.comp`, local size 8 by 8 | the spec's `shader` line, and the app's group count (Step 18).
set 0: `now`, `r32ui`, read, at 0; `next`, `r32ui`, written, at 1; `picture`, `rgba8`, written, at 2 | the sets of Step 18 hold the two [[layers]]' views and the picture's view in that order; `r32ui` is the state's format.
an invocation outside the board returns first | Step 4: 1743 invocations have no cell; such an invocation would also read neighbours that are not on the board. Checked only by reading it.
the neighbour wrapped: (cell + offset + size) % size | the board is a torus. Measured: counting no neighbour past an edge, the frame is red, 2430 cells differ, and three of the four checks of the board fail (run b02).
the rule with ages: 2 or 3 survive, one older; exactly 3 is born at 1 | Step 16's reference applies the same rule, and Step 20 compares the two.
the picture painted with the cell's age in `now`, generation k | frame k shows generation k, so the last frame shows the checked generation.
the README's six colours, as stored bytes | the checks read three of them: purple (106, 76, 147), a cell 32 generations old or more; red (215, 38, 61), 8 to 31; orange (240, 138, 75), 3 to 7.
the results stored with `imageStore` | stage 3's check, "The next generation is written as a storage image", looks for `OpImageWrite`. Measured: without the two stores, `RunApps` stops at stage 3 (run b10).

@checks The shader passes stage 3 and the app runs its 65 frames, but nothing dispatches the shader yet: the board is not on the target, the frame is grey, and no image check passes.

@hint
`imageLoad(now, q).r` is a `uint`; `imageStore(next, p, uvec4(age, 0u, 0u, 0u))`. `ivec2` arithmetic is per component:
`(p + ivec2(dx, dy) + size) % size` wraps x and y at once.

@pseudo
#version 450
local size 8 x 8
binding 0: r32ui readonly uimage2D now
binding 1: r32ui writeonly uimage2D next
binding 2: rgba8 writeonly image2D picture

Colour(age): 0: (14, 23, 38); 1: (255, 241, 168); 2: (255, 200, 87);
             below 8: (240, 138, 75); below 32: (215, 38, 61);
             else (106, 76, 147); each over 255

main:
    p = ivec2(global id .xy); size = imageSize(now)
    if p is outside size: return
    n = 0
    for dy, dx in -1 .. 1, not both 0:
        q = (p + (dx, dy) + size) % size
        if imageLoad(now, q).r > 0: n += 1
    age = imageLoad(now, p).r
    older = age > 0 ? (n == 2 or n == 3 ? age + 1 : 0) : (n == 3 ? 1 : 0)
    imageStore(next, p, uvec4(older, 0, 0, 0))
    imageStore(picture, p, vec4(Colour(age), 1))

@mine

@seen Four stages pass, the app running its 65 frames; the picture is the grey frame alone, and no image check passes.

## Step 18 · Two sets, and the pipeline {quick}

@job
`Setup` steps `"sets"` and `"pipeline"`: a set layout of three storage images, a pool for two such sets, and the two
sets, set 0 reading layer 0 and writing layer 1, set 1 the other way round, both painting the picture; then the groups
for 121 by 121, checked and logged, and the pipeline from `Shaders/life.comp`.

@idea
1. **Two sets, one a direction.** A set is fixed once written; swapping which layer is read means binding the other
   set, not writing one again between frames. So both are written once, in `Setup`.
2. **The same tools as App A's.** `DescriptorSetLayoutBuilder` and `DescriptorAllocatorBuilder` (Lesson 30),
   `DescriptorWriter` (Lesson 31), `DispatchFor` and `ValidateDispatch` (Lesson 55), `ComputePipelineBuilder`: 16 by 16
   groups for the board.

@plan
1. `Life.hpp`: members `setLayout_`, `sets_`, `set_` (an `std::array` of two `VkDescriptorSet`), `pipeline_`,
   `groups_`; the functions `MakeSets` and `MakePipeline`.
2. `Setup`: steps `"sets"` and `"pipeline"`.
3. `MakeSets`: a set layout of three bindings, 0, 1 and 2, each `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE` for
   `VK_SHADER_STAGE_COMPUTE_BIT`; an allocator of 2 sets a pool and 3 storage images a set.
4. For s of 0 and 1: allocate `set_` of s; write binding 0 the view of layer s, binding 1 the view of the other layer,
   binding 2 the picture's `View()`, each with no sampler, `VK_IMAGE_LAYOUT_GENERAL`, storage image; `Update`.
5. `MakePipeline`: as App A's, for 121 by 121, with `"Shaders/life.comp"`.

@rules
set s reads layer s and writes layer 1 - s | Step 19 uses set k % 2 in frame k, and generation k is in layer k % 2.
the pool: 2 sets, 3 storage images each | two sets of this [[layout]] are allocated.
each binding in `VK_IMAGE_LAYOUT_GENERAL` | the state's [[layers]] are in `GENERAL` since Step 16; the picture is [[moved]] there each frame (Step 19).
the groups: `DispatchFor` of 121 by 121 for 8 by 8, 16 by 16 | Step 4. Measured: rounded down, 15 by 15, column and row 120 are never computed or painted (black, on this GPU), 2467 cells differ, and four of the five checks fail (run b01).

@checks

@hint
App A's `MakeSet` and `MakePipeline` again, with three image bindings and a loop over the two sets. `layer_[s]` is an
`std::optional<ImageView>`: `->Handle()`.

@pseudo
MakeSets:
    setLayout_ = 3 bindings: 0, 1, 2, all STORAGE_IMAGE, COMPUTE
    sets_ = allocator: 2 sets a pool, 3 STORAGE_IMAGE a set
    for s in 0, 1:
        set_[s] = sets_.Allocate(setLayout_)
        DescriptorWriter: WriteImage(0, layer_[s], GENERAL),
            WriteImage(1, layer_[1 - s], GENERAL),
            WriteImage(2, picture_.View(), GENERAL), all STORAGE_IMAGE,
            no sampler; Update(Device(), set_[s])
MakePipeline: as App A's: DispatchFor({121, 121, 1}, {8, 8, 1}),
    ValidateDispatch, log "the board: ...", "Shaders/life.comp"

@mine

@seen As at Step 17. The app's log, `Output/RunApps/Life.log`, now has the line
`the board: 16 x 16 groups of 8 x 8`.

## Step 19 · One generation a frame {think}

@job
`ExecuteIteration`, all but the check. Frame k binds the set `FrameRing(2).SlotFor(k)` names and dispatches once:
generation k from layer k % 2 into the other layer, and painted. A barrier makes this frame's stores visible to the next
frame's loads. The picture goes to `TRANSFER_SRC_OPTIMAL`; after the clear, a barrier, and `vkCmdBlitImage` enlarges it
four times onto the target at `((width - 484) / 2, (height - 484) / 2)`.

@idea
1. **The frame loop is the generation loop.** The framework calls `ExecuteIteration` once a frame (Lesson 37,
   Step 19), and each call is one dispatch: `--frames 65` shows generations 0 to 64.
2. **The slot says which set.** `FrameRing::SlotFor` (Lesson 37, Step 8) is the one place where frame k becomes a
   slot, k modulo the slot count: with 2 slots, the set that reads the layer the last frame wrote.
3. **What one frame writes, the next reads.** The framework waits for each frame's fence, which orders the CPU after
   the GPU; for one dispatch's stores to be visible to a later dispatch's loads, Vulkan asks for a dependency between
   the two on the GPU. A memory barrier after the dispatch, from the compute shader's storage writes to the compute
   shader's storage reads, covers every command after it in submission order, the next frame's dispatch among them.
4. **The picture onto the target, enlarged.** As App A's card (Step 12), with the destination four times the size of
   the source: with `VK_FILTER_NEAREST`, each cell becomes a block of 4 by 4 pixels of one colour.

@figure pingpong

@plan
1. `Life.hpp`: a member `ring_`, a `Presentation::FrameRing` of 2.
2. After beginning: the slot is `SlotFor()` of the frame's `Index()`. The picture from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_GENERAL`.
3. `Bind()` the pipeline; bind `set_` of the slot at the compute bind point; `vkCmdDispatch` with `groups_`.
4. `RecordMemoryBarrier` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`.
5. The picture from `VK_IMAGE_LAYOUT_GENERAL` to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
6. Step 14's target lines; after the clear, App A's barrier from the clear to the blit; the blit from the picture's 121
   by 121 to 484 by 484 at the board's corner, `VK_FILTER_NEAREST`; then Step 14's last lines.

@rules
the set of frame k: `SlotFor(k)` of a ring of 2 | generation k is in layer k % 2. Measured: set 0 every frame, every frame reads generation 0 again, frame 64 shows it (a mean brightness of 0.3298), and all five checks fail (run b05). With `SlotFor` of the index plus one, frame 0 reads layer 1, which holds nothing yet (zeros, on this GPU): every cell is dead from the start, and all five checks fail again (run b06).
one dispatch a frame | frame k shows generation k, so frame 64 shows, and the check reads, generation 64.
the barrier after the dispatch, compute storage writes to compute storage reads | the next frame reads what this one wrote. Measured: without it, all five stages pass (run b09): synchronisation validation reports nothing, with the framework waiting for each frame's fence before the next. Checked only by reading it.
the picture in `GENERAL` for the dispatch, then `TRANSFER_SRC_OPTIMAL` for the blit | as App A's card (Step 12).
the blit: 121 by 121 to 484 by 484 at ((width - 484) / 2, (height - 484) / 2), `VK_FILTER_NEAREST` | the checks read the cell in column c, row r at (14 + 4c + 1, 14 + 4r + 1) of the 512 by 512 target.

@checks

@hint
`Presentation::FrameRing` is in `Presentation/FrameRing.hpp`: your Lesson 37 code. The blit is App A's, with the far
corner of the destination at the near corner plus 484.

@pseudo
after begin:
    slot = ring_.SlotFor(frame.Index())
    TransitionImage(cb, picture, colour, UNDEFINED -> GENERAL)
    pipeline_.Bind(cb); bind set_[slot] at COMPUTE, set 0
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z)
    RecordMemoryBarrier(cb, COMPUTE_SHADER, SHADER_STORAGE_WRITE,
                            COMPUTE_SHADER, SHADER_STORAGE_READ)
    TransitionImage(cb, picture, colour, GENERAL -> TRANSFER_SRC)
    (Step 14: target to TRANSFER_DST, the clear)
    RecordMemoryBarrier(cb, CLEAR, TRANSFER_WRITE, BLIT, TRANSFER_WRITE)
    side = 121 * 4; x0 = (TargetWidth() - side) / 2; y0 the same
    blit src (0, 0, 0)-(121, 121, 1) to dst (x0, y0, 0)-(x0 + side,
         y0 + side, 1); vkCmdBlitImage(..., NEAREST)
    (Step 14: target to FinalLayout(), end, Submit)

@mine

@seen Generation 64 is on the target, and the four checks of the board pass. The frame is still grey: nothing has
compared the GPU's board with the CPU's yet.

## Step 20 · The check {think}

@job
At the start of frame `--generations`, before anything is recorded, the app reads layer 0 of the state back,
compares every cell with the CPU's `expected_`, logs the counts, and keeps the verdict: a match or a mismatch. From then
on the frame's clear colour is the verdict's: `2E9E5B` for a match, `D62828` for a mismatch, grey before. A read-back
that fails comes back as an error, and the frame with it.

@idea
1. **When the result is there.** Generation 64 is written by frame 63. At the start of frame 64 the framework has
   already waited for frame 63's fence, so the GPU is done with it: the check runs then, on the CPU, before frame 64
   records anything.
2. **Reading it back.** `ReadBack` (Lesson 26, Step 26) copies an image's mip 0, layer 0 into a
   host-visible buffer, in one submission that it waits for, and returns the bytes; it [[moves]] the image to
   `TRANSFER_SRC_OPTIMAL` and back to the layout it is given, `GENERAL`. 64 is even, so generation 64 is in layer 0.
3. **Exact, because it is a count.** An age is a whole number: the GPU's is the CPU's, or it is wrong, with no
   tolerance (Lesson 53, Step 1). The app counts the cells that differ; the verdict is a match only at 0.
4. **The result made visible.** A check reads pixels, so the verdict becomes a colour: the frame around the board. The
   log line says the numbers behind it.

@figure check

@plan
1. `Life.hpp`: a scoped enum `Verdict` of `NotChecked`, `Match`, `Mismatch`; a member `verdict_`, `NotChecked`; the
   function `Check`.
2. `Check`: `ReadBack` with the device, the allocator, `SetupPool()`, the state's `Handle()`, `VK_IMAGE_LAYOUT_GENERAL`,
   121 by 121, 4 bytes a texel, into a vector of bytes, returning a failure.
3. Copy the bytes into 14641 `uint32_t` with `std::memcpy`; count the cells whose age differs from `expected_`, and the
   cells alive on each side.
4. `verdict_` is `Match` when none differs, else `Mismatch`; log the generation, the two counts alive and the count
   that differ; return success.
5. `ExecuteIteration`, first: if the frame's `Index()` equals `generations_`, call `Check`, and return its failure.
6. The clear's colour: `0x2E9E5B` for `Match`, `0xD62828` for `Mismatch`, else `0x4C566A`.

@rules
the check at the start of frame `--generations`, before recording | that frame reads generation 64, written by the frame before, whose fence the framework has waited for.
`ReadBack` of the state in `GENERAL`, 4 bytes a texel | the state's layout between frames, and `R32_UINT`'s size; `ReadBack` leaves the image in the layout it is given.
every cell compared, exactly | Lesson 53, Step 1: a count is exact. Measured: a reference without the torus, or one generation short, turns the frame red (runs b03, b04), as do the mistakes on the GPU's side (runs b01, b02, b05, b06, b07).
green `2E9E5B` for no difference, red `D62828` for any, grey before | "The GPU's generation 64 matches the CPU's, cell for cell" reads 46, 158, 91 at (2, 2).
the counts logged: alive on the GPU, alive on the CPU, cells that differ | not checked: it is the line to read when the frame is red.

@checks

@hint
`ReadBack` is in `Resources/Image.hpp` and returns a `Result` of `std::vector<std::byte>`: `MoveInto` a vector. Two
`?:` choose the colour.

@pseudo
Check:
    bytes = ReadBack(Device(), Allocator(), SetupPool(), state_.Handle(),
                     GENERAL, {121, 121}, 4)          (failure: return it)
    gpu = the bytes as 121 * 121 uint32_t (memcpy)
    differ = cells where gpu != expected_; alive on each side
    verdict_ = differ == 0 ? Match : Mismatch
    log "generation <g>: <a> cells alive on the GPU, <b> on the CPU,
         <d> cells differ"
ExecuteIteration, first: if frame.Index() == generations_: Check()
    clear colour = Match: 0x2E9E5B, Mismatch: 0xD62828, else 0x4C566A

@mine

@seen

# Run it

## Step 21 · Run it {quick}

```
REM Linux: ./RunApps.sh 56
RunApps.bat 56
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or on
a hardware GPU, and no window was opened: this machine has no display, and Step 3's `--headless_surface` run is as close
to `--window` as it comes here.

Then play: App A's README suggests a [[view]] of the valley between the cardioid and the bulb on its left
(`--centre_x -0.75 --centre_y 0.1 --zoom 12`), and App B takes another `--seed`, `--density` or `--generations`, with
`--frames` one more than the generations to see the verdict.

@box At work
A test app for a driver is often App B's shape: a computation whose right answer can be worked out another way, run on
the GPU, read back and compared exactly, with the verdict made visible. When a driver gets something wrong, a board that
is not Life, or a postcard with a missing column, says where.
@end

# Where this shows up next

- [Lesson 57](lesson:57) is workgroups and shared memory: what invocations of one group can share, and the barrier
  between them.
