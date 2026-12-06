lesson: 107
title: Debugging work the CPU never issued
emoji: 🔍
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps, each run.

# Warm-up

One fixit from Lesson 106, about ten minutes. A colleague's range merge never copies the last record after a merged gap.
Before you open a hint, say where a range that holds record 3 must end once record 5 joins it.

@fixit 106a

# Before you start

@outcome
Two apps that find what went wrong in work the GPU gave itself, on your framework, and `RunApps` checks both. App A
culls a field of shapes and writes its own draw commands on the GPU, then inspects them where they are: a compute pass
checks every command against three rules and writes a small report, drawn under the field; the same check is first
proven on a test card of eight commands known to be wrong; and the commands are read back and put into words by
Lesson 93's check. Run with `--mistake count`, the generator writes one bad count, and the report must find it. App B
is a meadow of fireflies whose shader goes wrong at three pixels; the shader says so itself with `debugPrintfEXT`, and
the app marks the pixels it was told of. Measured first, on the course's GPU: the check over eight commands against
the same rules worked out on the CPU; the check with each of six mistakes; and the validation layer's debug printf
over the same commands, alone and with synchronization validation beside it.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps,
each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Commands no one on the CPU saw {background}

Lesson 93's culling pass wrote its draws on the GPU; the CPU recorded one indirect draw and never saw the commands.
When the picture is wrong, nothing on the CPU knows which command did it. A check of the commands where they are, in a
compute pass between the pass that writes them and the draw that reads them, can: three rules, worked out by one
invocation for each pixel of a small image, a column for each command and a row for its verdict and for each rule, and
the answer written where a person can read it.

- **The range** lies inside the [[instance]] list: `firstInstance + instanceCount` at most the list's size. An empty draw
  reads nothing, wherever it starts.
- **No overlap**: no slot of the list is drawn by two commands, any two of them. Two ranges that only touch, one ending
  where the next starts, share none; an empty draw draws no slot, so it shares none, wherever it starts.
- **The [[ids]]** in the range, read only inside the list, are below the object count.

@figure ranges

## Step 2 · Measured: the check, against the CPU {background}

A test card: eight commands as a culling pass might leave them, a list of 20 in a buffer with room for 24, and 64
objects (`renders/card.txt`; App A's README gives the same numbers). The four slots after the list hold
0xFFFFFFFF, which names no object: what the buffer was filled with before the pass wrote its 20. The check in a compute
pass writing an 8 by 4 report, and the same rules worked out on the CPU (`renders/measure107.cpp`, run by
`renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-12

The report and the CPU agree on all 32 pixels. Five commands fail: 1 and 7 share slots 5 and 6, 2 and 4 share 18 and 19,
4 runs past the list, and 6 names object 70. Four commands are traps for a checker too eager: 0 ends at slot 4,
exactly where command 1 starts; 2 ends exactly at the list's end; 3 is empty, starting past it; and 5 is empty, starting
at slot 10, inside command 6's range.

The program was run again on 15 November with validation layer 1.4.357, on the course's GPU (lavapipe: llvmpipe, a
software GPU; Vulkan 1.4.318): these lines, and Step 3's, came out the same. Its messenger returns `VK_FALSE`: the
layer reports, and the call goes on.

## Step 3 · Measured: six mistakes {background}

The check changed one way at a time:

@terminal renders/make.out 13-42

@figure report

Each mistake is a few pixels: with `<` for `<=`, command 2's range is a false alarm; with an empty draw's range checked,
command 3 is; with each command compared only with its neighbours, both overlaps go unreported, since neither is between
neighbours; with the [[ids]] compared with the list's size, 20, four commands are flagged, three of them wrongly. With an
empty draw tested for overlap like any other, commands 5 and 6 are flagged: an empty range that starts inside another
passes "each starts before the other ends", and draws no slot. With the [[ids]] read to the range's end, command 4's are
flagged: its last two slots are past the list, in the room that holds 0xFFFFFFFF. A check of the checker against rules
worked out another way is what shows any of these: that is why App A carries the test card with it.

## Step 4 · Measured: debug printf {background}

A shader can also say what it sees in words. `debugPrintfEXT` is a GLSL function (the GLSL [[extension]]
`GL_EXT_debug_printf`). It compiles to an instruction from a set SPIR-V calls non-semantic: it changes nothing the
shader computes, and without the layer nothing reads it. The validation layer, when its **debug printf** is on, gives
the shader a buffer of the layer's own to store each call's values in ("the buffer per VkCommandBuffer to hold the
messages", in the words of the layer's manifest), reads it when the work has run, and hands each line to the
program's messengers ([Lesson 10](lesson:10#step-24), Step 24).

The same check, with a `debugPrintfEXT` for each failing command; debug printf asked for in the instance's chain with
`VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT`; a messenger that takes the information severity; then the same with
synchronization validation asked for beside it (validation layer 1.4.357, on the same GPU, heard by the program's own
messenger):

@terminal renders/make.out 43-74

Five messages, one a failing command, each of two lines: the layer's own, which says at which submission the shader
ran, and the shader's. The report says at a glance which commands fail and how; printf says the values the shader had,
which is what to look at once the report has said where.

Three things matter to App B; the layer said the first two as the instance was made.

- **The severity.** "DebugPrintf [[logs]] to the Information message severity": a messenger that asks only for warnings
  and errors never hears a shader's line. Your framework's instance has such a messenger ([Lesson 37](lesson:37#step-14),
  Step 14, through `InstanceBuilder`, whose default is warnings and errors), so App B makes a second one.
- **What runs beside it.** The list is the layer's own, spelling and all. With debug printf on, its core checks still
  run; and asked for together, synchronization validation runs too. Printf is one more tool, not a mode that replaces
  the others.
- **When it is asked for.** As the instance is made, and never after. Your framework makes the instance inside
  `CreateDevice`, with its own chain, to which an app cannot add. But the layer also reads what to run from the
  environment, at that same moment.

Which variable, under which layer, and whether the framework's synchronization checks go on beside it: measured with
the two apps of this lesson, under the layer installed here, 1.4.357, and under the older 1.3.275
(`renders/layers.sh`; everything it printed is in `renders/layers.out`):

@terminal renders/layers.out

`VK_KHRONOS_VALIDATION_ENABLES`, set to `VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT`, turned debug printf on under
both layers: App B, which sets it for itself, heard its three lines under each. The newer layer's own variable,
`VK_LAYER_PRINTF_ENABLE`, worked under the newer one only: under 1.3.275 nothing was heard, and nothing said. And under
layer 1.4.357, with printf on by any of the three variables (its warning is in each run), the framework's
synchronization checks still reported a barrier left out of App A. Under 1.3.275 the hazard was reported too with the
first variable set, though that layer says nothing in that run to show printf was on. So App B sets the first (Step 15). The newer layer calls it deprecated, in a warning that names `VK_LAYER_ENABLES`:
to that layer the two names are one setting, and when both are set it reads `VK_LAYER_ENABLES`
([Lesson 109](lesson:109#step-6), Step 6 measures it).

The last two runs are App B with no layer to hear from. Where none is installed, the framework's line says
"validation off"; the app still makes its messenger, since the loader itself offers the messenger's extension
([Lesson 10](lesson:10#step-25), Step 25), and nothing ever calls it. With `--validation off` the framework asks for
no extension at all, and the app says that nothing will be heard.

The layer's buffer is small. Case 10 is the measurement of case 8 with a line for every pixel of the report, 32 of
them:

@terminal renders/make.out 75-78

Seventeen lines came, and then the layer's own: the rest did not fit in 1024 bytes. A shader that prints at every
pixel of a picture fills the buffer in its first few pixels (Step 18, run b03). Print where something is wrong, not
everywhere.

## Step 5 · Two apps: draws inspected, and fireflies {background}

Work the CPU never issued goes wrong in two places: in what the GPU wrote for itself to read (draw commands, a list
of [[instances]]), and in what a shader computed on the way to a pixel. The two apps take one each, and each uses the
tool that fits.

**App A, the draws inspected.** A field of 64 shapes on a grid, and a window over its middle. A compute pass, the
generator, keeps the shapes whose bounds touch the window ([Lesson 85](lesson:85#step-2), Step 2's test) and writes one
instanced draw command for each kind of shape, in three phases: count, prefix sum, place
([Lesson 93](lesson:93#step-1), Step 1). One `vkCmdDrawIndirect` draws whatever it wrote. The commands, the list's size
and the list itself sit in one buffer, the draws, laid out exactly as the test card of Step 2: so the check of Step 1
can run over either. It runs over both, every frame:

@figure frame_a

The test card is the checker's own test: its report is known (Step 2), and twelve of `RunApps`' checks read it, one
for each defect and each trap. The live report is the check doing its job, and `RunApps` gives it something to find:
it runs the app with `--mistake count`, which makes the generator write command 1 with one [[instance]] more than it
counted. No pentagon touches the window, so command 2 is empty, and command 1's range runs on into the next range that
is not: command 3's. One hexagon is drawn twice, once as a square. The live report must show the overlap on commands 1
and 3, and nothing on the empty command between them, which starts inside command 1's too-long range: the test card's
traps, met in a real frame.

A frame later the CPU reads the draws back, and Lesson 93's `ValidateGeneratedDraws`
([Lesson 93](lesson:93#step-9), Step 9) says what is wrong in words, which the app logs; a tile is lit for each
problem. The report is fast and on the GPU, every frame; the words come a frame late and cost a read-back. A renderer
keeps the first on in its debug builds, and turns to the second when the first has gone red.

@figure layout_a

**App B, fireflies.** A meadow at night: 48 fireflies, and every pixel lit by all of them in one fragment shader,
each adding its colour times its power over the squared distance to the pixel. The fireflies are in no descriptor
set: the shader is pushed their buffer's address and reads them through it ([Lesson 75](lesson:75#step-1), Step 1).
Where a firefly sits exactly on a pixel's centre the distance is 0, the division gives no finite number, and on the course's
GPU the pixel comes out black in the middle of the brightest light. The CPU does not know which pixels: it never
computed a distance. So the shader prints, only where the light it added is no number: the pixel, the firefly, and
what it divided by. The layer hands each line to the app's own messenger, and the next frame the app paints a marker
round every pixel it was told of:

@figure printf_path

The lines reach the app while the framework waits for the frame that printed them, so the markers of a frame are the
frame before's. `RunApps` runs two frames and reads the second. The app's last option, `--guard`, is the fix the lines
point to: with it the shader never divides by less than 0.25, prints nothing, and no marker is drawn.

Neither app was run in a window: this machine has no display. Both were run headless, as `RunApps` runs them.

# Part 2 · Where the code goes

## Step 6 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/107a/Source/` (new) | `main.cpp`, `Inspector.hpp`, `Inspector.cpp`, `Shaders/check.comp`, `Shaders/generate.comp`, `Shaders/shape.vert`, `Shaders/shape.frag` | 7 to 12 |
| `Apps/107b/Source/` (new) | `main.cpp`, `Fireflies.hpp`, `Fireflies.cpp`, `Shaders/meadow.vert`, `Shaders/meadow.frag` | 13 to 16 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, `Cleanup` gives back what the app made itself, and `main.cpp` is the
one line that runs it. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 93](lesson:93) (one instanced command a mesh, made on the GPU by count, prefix sum and place;
  and `ValidateGeneratedDraws`, which says what is wrong with such draws) and [Lesson 85](lesson:85) (an object kept
  when its bounds, a circle, touch the region).
- App B uses [Lesson 75](lesson:75) (a buffer read through its address, pushed to the shader as a number) and
  [Lesson 10](lesson:10) (a debug messenger: what it asks the layer for, its callback and user data, and its
  destruction before the instance goes).

`RunApps 107` runs both apps, App A and then App B, each through the five stages; `RunApps 107a` runs only App A. The
spec of App A has `RunApps` pass the app `--frames 2 --mistake count`, and App B `--frames 2`. Run `RunApps.bat 107a`
(Linux: `./RunApps.sh 107a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · App A: the app, its option, and a field at night {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Inspector.hpp` and `Inspector.cpp`. The class
`Apps::Inspector` declares the app's one option, `--mistake`, a choice of `none`, `count` and `late`; makes a device
that can dispatch, and can draw many commands from a buffer, each from its own place in an instance list; and each
frame clears the target to night, paints the window's water, and leaves the target in the layout the framework
expects. Its input is the command line, which the framework reads; its result, a captured frame of two colours. A
command line with a mistake the app does not know is refused with exit code 2; a GPU without the two features is not
chosen; a device that cannot be made comes back from `Setup` as an error, which the framework logs before it ends the
run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **The option comes first, because `RunApps` passes it.** The spec's `args` line is `--frames 2 --mistake count`,
   from the first run on. An option the app has not declared is refused before anything is made, with exit code 2
   ([Lesson 37](lesson:37#step-17), Step 17). So the constructor declares it now with `AddChoiceOption`, which the
   framework's header gives: a table of names and the value each stands for, a variable to write the choice into, and
   the default's name. Nothing reads the variable until Step 9.
3. **A device for this app.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and logs
   the first that fails. The first is `CreateDevice`, given a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16),
   Step 16). Three things are asked of it. `ComputeOperations()`: a queue family that can also dispatch, for the check
   and the generator (drawing is asked for by default). `multiDrawIndirect`, required: Step 11 draws five commands
   with one call. And `drawIndirectFirstInstance`, required: every command but the first starts somewhere other than
   slot 0 of the list ([Lesson 82](lesson:82#step-1), Step 1 has both features).
4. **Night is the clear; the water is a second one, inside the rendering.** The target is in `UNDEFINED` at the start
   of every frame. `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) takes it to
   `COLOR_ATTACHMENT_OPTIMAL`; a rendering begins on it whose one colour attachment is cleared to night and stored.
   Inside a rendering, `vkCmdClearAttachments` paints a rectangle of an attachment one colour, with no pipeline and no
   vertices: the window's water now, the tiles of Step 12 later. Its rectangle is in the target's pixels, and must lie
   inside the rendering's area.
5. **The layout the framework reads, and one submission.** After the rendering the target goes to its `FinalLayout()`;
   the frame's command buffer is begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Inspector.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Inspector`.
2. `Inspector.hpp`: the class `Inspector`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`; a public scoped enumeration `Mistake` with the
   values `None`, `Count` and `Late`, in that order, of underlying type `uint32_t`; a private member `mistake_` of it,
   starting at `None`.
3. `Inspector.cpp`: the constructor passes the name `"Inspector"` and a one-line brief to `App`, then calls
   `AddChoiceOption()` with the name `"mistake"`, a help line, a `ChoiceTable` of the three pairs `"none"`, `"count"`
   and `"late"` with their values, the member, and the default `"none"`.
4. Constants: night, `0x0B1622u`; water, `0x16324Fu`; the field's left edge on the target, `64`; the window's two
   corners in the field's pixels, `88.f` and `296.f`, the same on both axes.
5. `Setup`: return `RunSteps` named `"Setup"`, of one step, `"device"`: a `DeviceFeatureSet`, its `ComputeOperations()`, then
   `Require()` of the members `multiDrawIndirect` and `drawIndirectFirstInstance` of `VkPhysicalDeviceFeatures`;
   return `CreateDevice` given that set, moved in: a feature set cannot be copied.
6. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
7. Move the frame's target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` with
   `TransitionImage`, colour aspect.
8. Fill a `VkRenderingAttachmentInfo`: the target's view, that layout, load `VK_ATTACHMENT_LOAD_OP_CLEAR`, store
   `VK_ATTACHMENT_STORE_OP_STORE`, the clear value from `Common::Colour::FromHex()` of night, `AsClearValue()`. Fill a
   `VkRenderingInfo`: the target's `Area()`, one [[layer]], that one attachment. `vkCmdBeginRendering()`.
9. The water: a `VkClearAttachment` of the colour aspect, attachment 0, the water's clear value; a `VkClearRect` of
   one [[layer]] from [[layer]] 0, whose rectangle starts at the field's left edge plus the window's first corner across, the
   window's first corner down, and is as wide and as high as the window: 208 pixels. `vkCmdClearAttachments()` with
   the one attachment and the one rectangle.
10. `vkCmdEndRendering()`; move the target on to its `FinalLayout()`; end the command buffer; return what the frame's
    `Submit` returns.

@rules
the class `Apps::Inspector`, derived from `FRG::Framework::App`, in `Source/Inspector.hpp` and `Source/Inspector.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the option `mistake`, a choice of `none`, `count` and `late`, declared in the constructor | the spec's `args` pass `--mistake count` in every run. Measured without the option: "unknown option --mistake", exit code 2, and stage 4 stops (run a18). The values 0, 1 and 2 are what the generator is pushed (Step 9), so the enumeration's order matters.
`ComputeOperations()` | the check (Step 8) and the generator (Step 9) are dispatched on the framework's queue. Measured without it: all five stages still pass on the course's GPU, whose one queue family draws and dispatches (run a40). Checked only by reading it.
`multiDrawIndirect` required | Step 11's one call draws five commands. Measured without it: "drawCount (5) must be 0 or 1 if multiDrawIndirect feature is not enabled" (`VUID-vkCmdDrawIndirect-drawCount-02718`), and stage 4 stops (run a36).
`drawIndirectFirstInstance` required | "If this feature is not enabled, the firstInstance member of all VkDrawIndirectCommand and VkDrawIndexedIndirectCommand structures that are provided to the vkCmdDrawIndirect and vkCmdDrawIndexedIndirect commands must be 0" (the specification, `VkPhysicalDeviceFeatures`), and the generator's commands start at 8, 16 and 24. Measured without it: all five stages pass (run a37). The layer's core checks do not read commands the GPU wrote, and this GPU drew them. The layer's GPU-assisted validation, a tool that adds checks to the work the GPU itself runs ([Lesson 109](lesson:109#step-3), Step 3), does read them. Switched on by hand with `VK_LAYER_GPUAV_ENABLE=1` (`renders/gpuav.sh`; everything it printed is in `renders/gpuav.out`), layer 1.4.357 reported through the framework's messenger: "The firstInstance member of the VkDrawIndirectCommand structure at index 1 is 8" (`VUID-VkDrawIndirectCommand-firstInstance-00501`), and the same of commands 2, 3 and 4, in each of the two frames: 8 errors, and none in the same run of the app with the feature required. The framework counts them, though they come from a thread of the layer's own rather than the one whose call is being checked: the run counts the errors of every thread ([Lesson 37](lesson:37#step-21), Step 21). That run logs "The validation layer reported 8 error(s)", then ends with exit code 1, its summary saying "validation errors: 8"; the picture still passes, 23 of 23. `RunApps` does not switch this tool on.
the target cleared to `0B1622` by the rendering, stored; the window, 208 by 208 from (152, 88), cleared to `16324F` inside it | the checks of the culling read both: night at (136, 72) and (88, 168), rgb(11, 22, 34), and water under a triangle at (280, 136), rgb(22, 50, 79). `STORE`: the framework reads the target after the frame.
the window's rectangle inside the rendering's area | "The rectangular region specified by each element of pRects must be contained within the render area of the current render pass instance" (`VUID-vkCmdClearAttachments-pRects-00016`). The window is well inside a target of 512 by 512; a smaller `--width` was not run: checked only by reading it.
the target left in `FinalLayout()` | the framework reads the target from that layout after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`).
one `Submit` a frame | a second `Submit` is refused by `Submit` itself (`InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once") and submits nothing; none is reported by `ExecuteIteration`'s caller ("ExecuteIteration must Submit exactly once; frame N submitted 0 times") (`Framework/App.hpp`, `Frame::Submit`).

@checks Stage 3 first looks for `Source/Shaders/check.comp`, which Step 8 writes: no check is read until then.

@hint
The sample in `Framework/App.hpp`'s comment is the shape, and its `AddChoiceOption` says what each argument is. A
`ChoiceTable<Mistake>` is a vector of pairs: a name, and the value it stands for. `Require` takes a pointer to a
member, `&VkPhysicalDeviceFeatures::multiDrawIndirect`, and returns the set, so the calls chain after
`ComputeOperations()`. A `VkClearRect` is a `VkRect2D`, then the first [[layer]] and the number of [[layers]]. The trap:
`DeviceFeatureSet` cannot be copied, so make it, call its setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Inspector>(argc, argv)

enum class Mistake : uint32_t { None, Count, Late }

Inspector(): App("Inspector", "Draw commands made on the GPU, ...")
    AddChoiceOption("mistake", help,
        {{"none", None}, {"count", Count}, {"late", Late}},
        mistake_, "none")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.ComputeOperations()
                  .Require(multiDrawIndirect)
                  .Require(drawIndirectFirstInstance)
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> COLOR_ATTACHMENT)
    colour = VkRenderingAttachmentInfo: frame.Target().View(),
        COLOR_ATTACHMENT_OPTIMAL, CLEAR, STORE,
        Colour::FromHex(0x0B1622).AsClearValue()
    rendering = VkRenderingInfo: frame.Target().Area(), 1 layer,
        1 colour attachment, &colour
    vkCmdBeginRendering(cb, &rendering)
    paint = VkClearAttachment: colour aspect, attachment 0,
        Colour::FromHex(0x16324F).AsClearValue()
    window = VkClearRect: from (64 + 88, 88), 208 x 208, 1 layer
    vkCmdClearAttachments(cb, 1, &paint, 1, &window)
    vkCmdEndRendering(cb)
    TransitionImage(cb, target, COLOR_ATTACHMENT -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 8 writes.

## Step 8 · The check, proven on a test card {think}

@job
`Shaders/check.comp`, new, and in `Inspector.hpp` and `Inspector.cpp` everything that runs it once over the test card
and shows what it said. The shader has one invocation for each pixel of an 8 by 4 report: the pixel's column is a
command, its row the verdict (row 0) or one of Step 1's three rules (rows 1 to 3: the range, the overlap, the
[[ids]]). Each invocation works out its command's three rules and writes its pixel: the rule's colour where that rule
is broken, green where it holds, and in row 0 red where any of the three is broken. Its two inputs are the README's
two declarations, the contract with the app's set, so they are given: `layout(set = 0, binding = 0, rgba8) uniform
writeonly image2D report;` and `layout(std430, set = 0, binding = 1) readonly buffer Draws { uint commandCount; uint
listSize; uint objectCount; uint pad; uvec4 cmd[8]; uint instances[]; };`. Each `cmd` is vertexCount, instanceCount,
firstVertex and firstInstance, its `.x`, `.y`, `.z` and `.w`. The app makes the card's buffer from the README's
numbers, the report's image, a set of the two, and the pipeline; each frame it runs the check and shows the report
under the field, each pixel a tile of 24 by 24 from (40, 400). A buffer, image, set or pipeline that cannot be made
comes back from `Setup` as the error its maker returned.

@idea
1. **Half-open ranges make each rule one comparison.** A range of slots starts at `firstInstance` and ends at
   `firstInstance + instanceCount`, the slot after its last. With ends like that, a range is inside a list of
   `listSize` slots when its end is at most `listSize`, and two ranges share a slot when each starts before the other
   ends.
2. **The empty range is the trap.** It draws nothing, so it is inside any list and shares no slot; but the
   comparisons, asked anyway, can say otherwise (the figure's third row). Both rules ask first whether the command is
   empty, and the overlap asks it of the other command too.
3. **The [[ids]] rule reads the list, so it must stay inside it.** The range of a broken command may run on past the
   list (the fourth row); the slots there are room, or past the buffer. The loop stops at the nearer of the range's
   end and the list's.
4. **Every pixel of a column works out the same three rules**, so a column agrees with itself, and the verdict is red
   exactly when a row under it is not green.
5. **The card is data, typed once.** One structure in the header, `Draws`, is the shaders' block in C++: four
   `uint32_t`, eight `VkDrawIndirectCommand` (four `uint32_t` each, in the block's order), then the list. Its room is
   a template parameter: 24 for the card, 64 for the generator's buffer of Step 9. `HostBuffer`
   ([Lesson 15](lesson:15#step-19), Step 19) makes a host-visible buffer holding the card's 240 bytes.
6. **The report is an image the shader stores to and a blit reads.** `ImageBuilder` ([Lesson 26](lesson:26#step-19),
   Step 19) makes it, 8 by 4, `R8G8B8A8_UNORM`, with storage and transfer-source usage. The target cannot be the
   report: the report is 32 pixels, and it is shown magnified.
7. **A set, and a pipeline.** A set layout with a storage image at binding 0 and a storage buffer at binding 1, both
   for the compute stage ([Lesson 30](lesson:30#step-11), Step 11); an allocator of sets
   ([Lesson 30](lesson:30#step-18), Step 18), sized now for the three sets the app will have by Step 10; the set
   written with `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11); and `ComputePipelineBuilder`
   ([Lesson 55](lesson:55#step-13), Step 13) with the shader and the set layout.
8. **One run of the check is three parts.** The report goes from `UNDEFINED` to `GENERAL`, the layout a shader
   stores in (nothing of the last frame's report is kept: the shader writes every pixel); the set is bound and one
   group of 8 by 8 dispatched; the report goes to `TRANSFER_SRC_OPTIMAL`. The app has it as a function, since Step 10
   runs it a second time.
9. **Shown by a blit.** After the rendering the target goes to `TRANSFER_DST_OPTIMAL`, and `vkCmdBlitImage` copies the
   report's 8 by 4 pixels onto 192 by 96 of the target with `VK_FILTER_NEAREST`: each pixel becomes a tile of one
   colour. Then the target goes to its `FinalLayout()`.

@figure overlap

@plan
1. `check.comp`: version 450; a local size of 8 by 8; the two declarations of the job; four constant colours.
2. A function for the range rule, given the command's number: true when the command is empty; otherwise whether its
   first [[instance]] plus its [[instance]] count is at most `listSize`.
3. A function for the overlap rule: true when the command is empty; otherwise, for every other command below
   `commandCount` that is not empty, false if each of the two starts before the other ends; true if none does.
4. A function for the [[ids]] rule: for each slot from the command's first [[instance]] up to the smaller of its end
   and `listSize`, false if the number there is at least `objectCount`; true otherwise.
5. `main`: the pixel is the global invocation's x and y; outside 8 by 4, return. The command is the pixel's x. Work
   out the three rules. The colour is the fine one, unless the pixel's row is 0 and any rule is broken (the range's
   red), or its row is 1, 2 or 3 and that row's rule is broken (that rule's colour). One `imageStore()` of it.
6. `Inspector.hpp`: the structure template `Draws`, with a `uint32_t` parameter for the list's room, as the idea's
   station 5 has it; members for the card's buffer, the card's report, the check's set layout, the allocator of sets,
   the card's set and the check's pipeline; a step function `MakeCheck`, and two that record, `RecordCheck` (given a
   command buffer, a report's image and a set) and `RecordReport` (given a command buffer, the target's image, a
   report's image and the x it is shown from).
7. `Inspector.cpp`: a constant `Draws` of room 24 with the README's card: 8, 20, 64, 0; the eight commands; the 20
   numbers and four times `0xFFFFFFFFu`. A `static_assert` that it is 240 bytes.
8. `MakeCheck`: the card's buffer with `HostBuffer()`, storage-buffer usage, from the constant's bytes; the report
   with `ImageBuilder`, 8 by 4, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer-source usage; the set layout; the
   allocator, three sets a pool, two storage buffers and one storage image a set; the card's set allocated and
   written: the report's view with no sampler and `VK_IMAGE_LAYOUT_GENERAL` as a storage image, the whole card as a
   storage buffer; the pipeline from `Shaders/check.comp` and the layout. Add the step `"check"` to `Setup`.
9. `RecordCheck`: the three commands of the idea's station 8. `RecordReport`: one `vkCmdBlitImage()` from the
   report's whole 8 by 4 to the target's rectangle from (x, 400) to (x + 192, 496), nearest filter.
10. `ExecuteIteration`: before the rendering, bind the check's pipeline and record the check for the card. After the
    rendering, move the target to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` instead of its final layout; record the
    card's report at x 40; then move the target to its `FinalLayout()`.

@rules
== The shader's frame
the file `Shaders/check.comp`, version 450; the group 8 by 8 | stage 3 checks this file, and one group covers the report: the app dispatches one.
the two declarations of the job | the app's set. `std430` puts the four header words at bytes 0 to 15, each `uvec4` 16 bytes after the one before from byte 16, and `instances[]` from byte 144, as the card and the generator's buffer hold them.
the pixel: the global invocation [[id]]'s x and y; outside 8 by 4, return without writing; the command is the pixel's x | rows 4 to 7 of the group have no pixel. "If the coordinates are out of bounds, the write is discarded" (the specification, Vulkan-Docs 1.4.357, the "Images" chapter, "Image Writes"; [Lesson 56](lesson:56#step-4), Step 4), so no check can see the return: it saves the work. Checked only by reading it.
== The three rules
the range: an empty command, `instanceCount` 0, keeps it; any other keeps it when `firstInstance + instanceCount` is at most `listSize` | an empty draw reads nothing, wherever it starts (Step 1), and the end is the slot after the last, so an end equal to the list's size is inside. Measured with `<`: the card's command 2 and the live command 4, each ending exactly at its list's end, red: 21 of 23 (run a01). With an empty draw's range checked: the card's command 3 red, 22 of 23 (run a02). With the range never broken: the card's command 4 green, 22 of 23 (run a41).
the overlap: an empty command keeps it; any other breaks it when another command, not itself and not empty, shares a slot with it, each one's `firstInstance` below the other's end; every other command of the `commandCount`, not only the neighbours | an empty range that starts inside another passes "each starts before the other ends" and draws no slot (the figure), so both commands of a pair are tested for being empty. Below, not at most: a range's end is the slot after its last, so a range that starts there only touches it. Measured with `<=`: the card's command 0, which touches command 1, flagged, 22 of 23 (run a09). The command's own emptiness not tested: the card's command 5 and the live command 2, red verdicts, 21 of 23 (run a07). The other's not tested: the card's command 6 yellow, 22 of 23 (run a08). Neighbours only: both of the card's overlaps and the live one unreported, 18 of 23 (run a03).
the [[ids]]: for each slot from `firstInstance` up to the smaller of the range's end and `listSize`, broken when the number there is at least `objectCount` | a number names an object when it is below the object count, 64, not the list's size, 20. Measured against the list's size: the card's commands 0, 2 and 4 wrongly magenta (Step 3); the checks read 0 and 4, 21 of 23 (run a04). Only inside the list: the slots after it are room, 0xFFFFFFFF. Measured, read to the range's end: the card's command 4 magenta, 22 of 23 (run a06). With the rule never broken: the card's command 6, which names object 70, green, 22 of 23 (run a42). In a buffer with no room after the list the same read is past the buffer, and what it returns is undefined without the robustness features ([Lesson 78](lesson:78#step-2), Step 2).
== The pixel
the colours: fine (0, 0.8, 0, 1), range (0.9, 0, 0, 1), overlap (0.9, 0.8, 0, 1), [[ids]] (0.8, 0, 0.8, 1) | the README's colours: the checks expect rgb(0, 204, 0), rgb(230, 0, 0), rgb(230, 204, 0) and rgb(204, 0, 204), each within 3.
row 0: the range's red when any of the three rules is broken; row 1: the range's red when the range is broken; row 2: the overlap's yellow when the overlap is; row 3: the [[ids]]' magenta when they are; fine otherwise | the verdict is what a person reads first. Measured, a verdict never red: command 1 green in both reports, 21 of 23 (run a05).
one `imageStore` for every pixel of the report | the report starts every frame in `UNDEFINED`: a pixel not written shows whatever the image held. Measured, the verdict written only when a rule fails: the card's commands 3 and 5 and the live command 2, rgb(0, 0, 0), 20 of 23 (run a10). Stage 3's one check, "The report is written with imageStore", looks for `OpImageWrite`. Measured with no store: "OpImageWrite does not appear in the compiled shader", and stage 3 stops (run a11).
== The card, the set and the run
the card's bytes exactly the README's, 240 of them | twelve checks read the card's report, each pixel a consequence of these numbers (Step 2). The `static_assert` catches a list typed short.
the report: 8 by 4, `R8G8B8A8_UNORM`, storage and transfer-source usage | the shader's `rgba8` is this format; it is stored to (a storage image's view "must have been created with the VK_IMAGE_USAGE_STORAGE_BIT usage flag set", `VUID-VkWriteDescriptorSet-descriptorType-00339`) and blitted from.
set 0: binding 0 a storage image, binding 1 a storage buffer, both for the compute stage; written with the report's view, no sampler, `GENERAL`, and the whole card | the shader's two declarations. The whole buffer, the list's room included: the shader's array is as long as the range written.
the report in `GENERAL` for the dispatch, and `TRANSFER_SRC_OPTIMAL` for the blit; the target in `TRANSFER_DST_OPTIMAL` for the blit, then its `FinalLayout()` | each layout is the one its use names: the set was written with `GENERAL`, and `vkCmdBlitImage` is told both layouts. A layout that is not the image's is a validation error, and a validation error fails the run, so stage 4 stops ([Lesson 37](lesson:37#step-21), Step 21); no run of this lesson made that mistake: checked only by reading it.
the blit: the report's (0, 0) to (8, 4) onto the target's (40, 400) to (232, 496), `VK_FILTER_NEAREST` | a tile is 24 by 24, and each check reads a tile's middle. With a linear filter the tiles would run into each other; no check reads an edge: checked only by reading it.

@checks

@hint
`gl_GlobalInvocationID.xy` is a `uvec2`: compare it with `8u` and `4u`. A function for each rule, taking the command's
number and returning a `bool`, keeps `main` short; GLSL's `min` of two `uint`s gives the slot the [[ids]] loop stops at.
`imageStore` takes an `ivec2`. In the app, `std::as_bytes(std::span(&kCard, 1u))` is the card as bytes;
`ComputePipelineBuilder` is in `Pipelines/GraphicsPipelineBuilder.hpp`. A `VkImageBlit` has two corners for the source
and two for the destination; the corner after the last pixel has a z of 1. The trap in the shader is the empty
command: test its `instanceCount` for 0 in the range rule, and for both commands of a pair in the overlap rule.

@pseudo
check.comp:
the group: local size x 8, y 8; the two declarations of the job
fine (0, 0.8, 0, 1), range (0.9, 0, 0, 1),
    overlap (0.9, 0.8, 0, 1), ids (0.8, 0, 0.8, 1)

RangeOk(c):
    if cmd[c].y is 0: return true
    return cmd[c].w + cmd[c].y <= listSize

OverlapOk(c):
    if cmd[c].y is 0: return true
    for o from 0 while o < commandCount:
        if o is not c and cmd[o].y is not 0
           and cmd[c].w < cmd[o].w + cmd[o].y
           and cmd[o].w < cmd[c].w + cmd[c].y: return false
    return true

IdsOk(c):
    end = min(cmd[c].w + cmd[c].y, listSize)
    for i from cmd[c].w while i < end:
        if instances[i] >= objectCount: return false
    return true

main:
    p = the global invocation id's x and y
    if p.x >= 8 or p.y >= 4: return
    c = p.x; range, overlap, ids = RangeOk(c), OverlapOk(c), IdsOk(c)
    colour = fine
    if row 0 and not (range and overlap and ids): colour = range's red
    if row 1 and not range: colour = range's red
    if row 2 and not overlap: colour = overlap's yellow
    if row 3 and not ids: colour = ids' magenta
    imageStore(report, ivec2(p), colour)

Inspector.hpp:
template <uint32_t Room> struct Draws:
    uint32_t commandCount, listSize, objectCount, pad
    VkDrawIndirectCommand cmd[8]; uint32_t instances[Room]

Inspector.cpp:
kCard = Draws<24>{ 8, 20, 64, 0, the 8 commands, the 24 numbers }

MakeCheck:
    card_ = HostBuffer(the card's bytes, STORAGE_BUFFER, "card")
    cardReport_ = ImageBuilder: 8 x 4, R8G8B8A8_UNORM,
        STORAGE | TRANSFER_SRC, "card report"
    checkLayout_ = binding 0 STORAGE_IMAGE, 1 STORAGE_BUFFER, compute
    sets_ = allocator: 3 sets a pool, 2 storage buffers and
        1 storage image a set
    cardSet_ = sets_.Allocate(checkLayout_)
    write: 0 = cardReport_.View(), no sampler, GENERAL, storage image
           1 = card_, whole, storage buffer
    check_ = ComputePipelineBuilder: Shaders/check.comp, checkLayout_

RecordCheck(cb, report, set):
    TransitionImage(report, UNDEFINED -> GENERAL)
    bind set at the compute bind point, check_'s layout
    vkCmdDispatch(cb, 1, 1, 1)
    TransitionImage(report, GENERAL -> TRANSFER_SRC_OPTIMAL)

RecordReport(cb, target, report, x):
    blit: source (0, 0, 0) to (8, 4, 1), colour, level 0;
          destination (x, 400, 0) to (x + 192, 496, 1)
    vkCmdBlitImage(report, TRANSFER_SRC_OPTIMAL,
                   target, TRANSFER_DST_OPTIMAL, NEAREST)

ExecuteIteration, before the rendering:
    check_.Bind(cb); RecordCheck(cb, cardReport_, cardSet_)
after it, in place of the move to FinalLayout():
    TransitionImage(target, COLOR_ATTACHMENT -> TRANSFER_DST_OPTIMAL)
    RecordReport(cb, target, cardReport_, 40)
    TransitionImage(target, TRANSFER_DST_OPTIMAL -> FinalLayout())

@mine

@seen The card's report is under the field, and its twelve checks pass, with three that read night or water where nothing is drawn yet: the object past the window's corner, the one far outside, and the water under the triangle. The eight that fail wait for the generator, the live report, the shapes and the read-back.

## Step 9 · The objects, the draws, and the generator {think}

@job
`Shaders/generate.comp`, new, and in the app what it reads and writes. The app makes the 64 objects of the README's
grid, in a buffer the shader reads; the draws, a buffer of 400 bytes laid out as the card is, holding no command yet
and a list that names no object; a set of the two; and the generator's pipeline. Each frame it pushes the window's
corners and the mistake chosen, and dispatches one group of 64 invocations, one an object. The shader culls each
object against the window, and for the visible ones writes one instanced draw command for each of the five meshes,
the header, and the list. Told `count`, it writes command 1 with one [[instance]] more than it counted; told `late`,
it starts every range one count late. A buffer, set or pipeline that cannot be made comes back from `Setup` as its
maker's error. Nothing reads the draws yet: Step 10 checks them, Step 11 draws them.

@idea
1. **The objects, from the README's rule.** Object i is in column i % 8, row i / 8, its centre (24 + 48 column, 24 +
   48 row) in the field's pixels, its radius 21. Its mesh is 2 on the grid's outer ring, and otherwise one of 0, 1, 3
   and 4, by (column + 2 row) % 4. So no pentagon is ever near the window: the frame always has an empty command in
   the middle. Each is 16 bytes, as the shader's `std430` structure: a `vec2`, a `float`, a `uint`.
2. **The draws start as nothing.** The buffer is made holding 0 everywhere, and 0xFFFFFFFF in every slot of the list.
   The generator writes the five commands and the header every frame, and only the slots it places an object in: a
   slot it never writes still names no object, and the check's third rule can say so. Its usage is storage, for the
   shaders, and indirect, for Step 11's draw; it is host-visible, for Step 12's read-back.
3. **The test: bounds against the window's nearest point.** The nearest point of the window to a centre is the centre
   clamped between the window's corners; the object is visible when the distance between the two is at most its
   radius ([Lesson 85](lesson:85#step-2), Step 2, which measured it against two other tests). The objects in the columns and rows beside the window, 1
   and 6, have their centres 16 pixels outside it: kept, with a radius of 21. The four past its corners are 22.6 away: culled.
4. **Count.** Five counts, in memory the group shares, set to 0 by the first five invocations; after a `barrier()`
   every visible object adds 1 to its mesh's count with `atomicAdd`, since many invocations add to one count at once
   ([Lesson 93](lesson:93#step-2), Step 2's generator, which this one follows).
5. **Prefix sum, by one invocation.** After a second `barrier()`, invocation 0 walks the five meshes with a running
   total: mesh m's first [[instance]] is the total before its own count is added, an exclusive prefix sum
   ([Lesson 93](lesson:93#step-1), Step 1). It writes all five commands, the empty one too, so that command m is
   always mesh m; a cursor for each mesh, starting at the mesh's first [[instance]]; and the header: five commands, the
   total as the list's size, 64 objects.
6. **Place.** After a third `barrier()`, every visible object takes the next slot of its mesh's range from the
   mesh's cursor, with `atomicAdd`, and writes its own number there. Which object lands in which slot of a range
   Vulkan does not say ([Lesson 93](lesson:93#step-2), Step 2); which objects a range holds, it does.
7. **The two mistakes are in the prefix sum's invocation.** `count`: command 1's [[instance]] count is written one
   higher than counted; the cursors and the other commands are as they should be, so command 1's range takes one slot
   of the next range that has any. `late`: each first [[instance]], and each cursor with it, is the total after the
   mesh's own count is added: Lesson 93, Step 3's inclusive prefix sum.

@figure generate

@plan
1. `Inspector.hpp`: two structures, `Object` (a `glm::vec2` centre, a `float` radius, a `uint32_t` mesh) and `Region`
   (two `glm::vec2`, the window's corners, and a `uint32_t` mistake); members for the objects' buffer, the draws'
   buffer, the scene's set layout, its set, and the generator's pipeline; three step functions, `MakeObjects`,
   `MakeDraws` and `MakeGenerator`.
2. `Inspector.cpp`: constants for 64 objects and the radius 21; `static_assert`s that `Object` is 16 bytes, a `Draws`
   of room 64 is 400, and `Region` is 20; a function that returns object i by the idea's station 1.
3. `MakeObjects`: the 64 objects in an array; `HostBuffer()` of it, storage-buffer usage.
4. `MakeDraws`: a `Draws` of room 64, all 0, its list filled with `0xFFFFFFFFu`; `HostBuffer()` of its bytes with
   storage-buffer and indirect-buffer usage. A set layout: storage buffers at bindings 0 and 1, for the compute and
   the vertex stages (Step 11's vertex shader reads both). A set from Step 8's allocator, written: the objects at
   binding 0, the draws at binding 1, each whole.
5. `MakeGenerator`: `ComputePipelineBuilder` with `Shaders/generate.comp`, the scene's set layout, and a push-constant
   range for the compute stage of `Region`'s size. Add the three steps to `Setup`, after `"check"`.
6. `ExecuteIteration`, first of all the commands: a `Region` of the window's two corners and the mistake as a number;
   bind the generator and the scene's set at the compute bind point; push the region; dispatch one group.
7. `generate.comp`: version 450; a local size of 64; the structures `Object` and `Command` (four `uint`, a draw
   command's four in order); the objects at set 0, binding 0, read-only; the draws at binding 1, write-only, declared
   as the check declares them, but its eight commands of the type `Command`; the push block: two `vec2` and a `uint`. Constants: five
   meshes; their vertex counts 9, 12, 15, 18, 24 and first vertices 0, 9, 21, 36, 54. Two shared arrays of five
   `uint`: the counts and the cursors.
8. `main`: the invocation's local index is the object. If it is below 5, set that count to 0. `barrier()`.
9. Read the object; work out whether it is visible; if so, `atomicAdd()` 1 to its mesh's count. `barrier()`.
10. Invocation 0 only: a running total from 0; for each mesh, its first [[instance]] (the total, or with the `late`
    mistake the total plus the mesh's count), its count as written (the count, or for mesh 1 with the `count` mistake
    one more), the command written whole, the cursor set to the first [[instance]], the total raised by the count.
    Then the header's three numbers. `barrier()`.
11. If visible: the slot is what `atomicAdd()` of 1 to the mesh's cursor returns; write the object's number there.

@rules
== The buffers
an object: centre, radius, mesh, 16 bytes, by the README's rule | the shader's `std430` structure is 16 bytes: a `vec2`, a `float` and a `uint` pack with no gap. The checks of the culling read objects 25, 9 and 24, and those of the generation objects 28 and 20: each must be where the rule puts it.
the draws: 400 bytes, 0 but for the list's 64 slots of 0xFFFFFFFF; storage and indirect usage | the block's [[layout]], with room for every object. A slot never written must name no object: with the room left at 0, a range that ran on past its objects would read object 0, which is one. Measured without the indirect usage, with Step 11's draw: the buffer "was created with VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT but requires VK_BUFFER_USAGE_2_INDIRECT_BUFFER_BIT" (`VUID-vkCmdDrawIndirect-buffer-02709`), and stage 4 stops (run a38).
the scene's set: both buffers as storage buffers, for the compute and the vertex stages | the generator reads the objects and writes the draws; Step 11's vertex shader reads both.
== The shader
one group of 64, the local index the object | 64 objects, and the counts are the group's shared memory: every object must be in the one group that shares them.
visible: the distance from the centre to the centre clamped between the window's corners, at most the radius | Lesson 85's test. Measured, the centre alone: object 25 is not drawn, and a third problem is read back, 21 of 23 (run a20). The centre against the window grown by the radius: object 9 is drawn, and a third problem is read back, 21 of 23 (run a21). Every object kept: the pentagons are drawn, their command is not empty, 18 of 23 (run a22).
the counts set to 0, then `barrier()`; counted with `atomicAdd`, then `barrier()`; placed with `atomicAdd` after a third | what shared memory holds before it is written is not defined ([Lesson 57](lesson:57#step-5), Step 5), and at a `barrier()` no invocation of the group goes on until all of them have reached it ([Lesson 57](lesson:57#step-3), Step 3). All three are outside any `if`: every invocation of the group must reach the same one. Measured without the `barrier()` after counting: 19 of 23 (run a32). [Lesson 93](lesson:93#step-4), Step 4 measured the same on this GPU: the counts read before they were added to.
first [[instance]]: the counts of the meshes before, the first 0; the cursor starts there too | an exclusive prefix sum. Measured, the total with the mesh's own count: the live command 4's range red and more than two problems read back, 21 of 23 (run a30). Every first [[instance]] 0: 19 of 23 (run a31). Every cursor from 0: 20 of 23 (run a33).
all five commands written, an empty mesh's with a count of 0 | command m is mesh m, and the draw reads five. "Live: the empty command between them is not flagged" reads command 2: it must be there, and empty.
`commandCount` 5, `listSize` the sum of the counts, `objectCount` 64 | the check reads all three. Measured, the list's size never written: the live command 4's range red, and more than two problems read back, 21 of 23 (run a35).
`mistake` 1: command 1's count one more than counted, nothing else changed; 2: every first [[instance]] and cursor the total with the mesh's own count | the README's two mistakes. `RunApps` runs the first, and three checks expect what it does: two of the live report and one of the read-back (Steps 10 and 12). Measured, the option doing nothing: the live report all green and no tile lit, those three fail, 20 of 23 (run a16).
== The dispatch
the region pushed: the window's corners (88, 88) and (296, 296), then the mistake, 20 bytes | the shader's push block: two `vec2` at bytes 0 and 8, a `uint` at 16.
one group, recorded before the check | Step 10's check and Step 11's draw read, in the same frame, what this dispatch writes. Recorded after them, they would read the frame before's commands: with the same scene and the same mistake every frame no check can tell the two apart, and no run made that mistake: checked only by reading it.

@checks Nothing reads the draws yet, and the picture is Step 8's.

@hint
`gl_LocalInvocationIndex` is the invocation's number in its group, 0 to 63. GLSL's `clamp` takes a `vec2` and two
`vec2` corners; `distance` gives the length between two points. `atomicAdd(x, 1u)` returns what `x` held before it
added: that is the slot. A structure can be written whole: `cmd[m] = Command(a, b, c, d)`. In the app,
`std::fill(std::begin(none.instances), std::end(none.instances), 0xFFFFFFFFu)` fills the list. The trap: the shader
writes the draws, so its block is `writeonly`, and it cannot read the counts back from the commands; that is what the
shared arrays are for.

@pseudo
Inspector.cpp:
ObjectAt(i): column = i % 8, row = i / 8
    edge = column or row is 0 or 7
    return { (24 + 48 column, 24 + 48 row), 21,
             edge ? 2 : {0, 1, 3, 4}[(column + 2 row) % 4] }

MakeObjects: objects_ = HostBuffer(the 64 objects, STORAGE_BUFFER)
MakeDraws:
    none = Draws<64>{}; every none.instances[k] = 0xFFFFFFFF
    draws_ = HostBuffer(none's bytes, STORAGE_BUFFER | INDIRECT_BUFFER)
    sceneLayout_ = bindings 0 and 1 STORAGE_BUFFER, compute | vertex
    sceneSet_ = sets_.Allocate(sceneLayout_)
    write: 0 = objects_, whole; 1 = draws_, whole
MakeGenerator: generator_ = ComputePipelineBuilder:
    Shaders/generate.comp, sceneLayout_,
    push range: compute, 0, sizeof(Region)

ExecuteIteration, first:
    region = { (88, 88), (296, 296), uint32_t(mistake_) }
    generator_.Bind(cb); bind sceneSet_ at the compute bind point
    push region; vkCmdDispatch(cb, 1, 1, 1)

generate.comp:
local size x 64
shared uint counts[5], cursor[5]
main:
    i = gl_LocalInvocationIndex
    if i < 5: counts[i] = 0
    barrier()
    o = objects[i]
    visible = distance(o.centre, clamp(o.centre, lo, hi)) <= o.radius
    if visible: atomicAdd(counts[o.mesh], 1)
    barrier()
    if i is 0:
        run = 0
        for m from 0 while m < 5:
            first = mistake is late ? run + counts[m] : run
            count = mistake is count and m is 1 ? counts[m] + 1
                                                : counts[m]
            cmd[m] = Command(kVertexCount[m], count,
                             kFirstVertex[m], first)
            cursor[m] = first
            run += counts[m]
        commandCount = 5; listSize = run; objectCount = 64
    barrier()
    if visible: instances[atomicAdd(cursor[o.mesh], 1)] = i

@mine

@seen The picture is Step 8's: the generator runs every frame now, and nothing reads what it writes yet.

## Step 10 · The live report: the check over what the generator wrote {quick}

@job
In `Inspector.hpp` and `Inspector.cpp`: a second report and a second set, so that Step 8's check also runs over the
draws the generator has just written, and its report is shown beside the card's, from (280, 400). Between the
generator's dispatch and the check's stands a barrier. The result, with `--mistake count`: the bad count found, in the
same frame that made it. An image or a set that cannot be made comes back from `Setup` as its maker's error.

@idea
1. **The same shader, another set.** The check does not know whose commands it reads: its set says. A second set of
   the same set layout has a second report at binding 0 and the generator's draws at binding 1. The pipeline stays bound;
   only the set changes between the two dispatches.
2. **A write, then a read, of one buffer: a barrier between.** The generator's dispatch stores to the draws, and the
   check's dispatch loads from them. A barrier between the two makes two promises: the write finishes before the read
   starts, and what was written is visible to the read ([Lesson 68](lesson:68#step-1), Step 1). Here it is
   `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25), from the compute stage's storage writes to the
   compute stage's storage reads.
3. **What it must show.** With `--mistake count`, command 1 has 9 [[instances]] from slot 8: it ends at 17. Command 2
   is empty and starts at 16; command 3 has 8 from 16. So commands 1 and 3 share slot 16: their overlap tiles are
   yellow, their verdicts red. Command 2 starts inside command 1's range and draws nothing: green. Command 4 ends at
   32, the list's size: green. The card's traps, in a frame's own commands.

@plan
1. `Inspector.hpp`: members for the live report and its set; a step function `MakeLive`.
2. `MakeLive`: a second report as Step 8's, named for the live one; a second set of the check's set layout from the
   allocator, written with that report's view (no sampler, `VK_IMAGE_LAYOUT_GENERAL`, a storage image) and the whole
   draws buffer. Add the step `"live"` to `Setup`, after `"generator"`.
3. `ExecuteIteration`, after the generator's dispatch: `RecordMemoryBarrier()` from
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` with `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the same stage with
   `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`.
4. After the card's check: `RecordCheck` for the live report and the live set.
5. After the card's report is shown: `RecordReport` for the live report, at x 280.

@rules
the live set: the live report at binding 0, the generator's draws at binding 1, whole | the check must read this frame's commands. Measured with the card's buffer there: three of the live report's four checks fail, 20 of 23 (run a12).
a barrier between the generator's dispatch and the check's: compute, storage write, to compute, storage read | the check reads what the generator wrote. Measured without it: "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer 0x...[draws]", which the dispatch before wrote, at the check's `vkCmdDispatch`, and stage 4 stops (run a13; validation layer 1.4.357). The handle's number, written 0x... here and in the layer's other messages on this page, differs from run to run.
the live check recorded after the generator, in the same frame | the report is of the commands the draw of this frame will read. Recorded before it, the check would read the frame before's: with the same scene and the same mistake every frame no check can tell the two apart: checked only by reading it.
the live report shown from (280, 400) | the four checks of the live report read tiles (3, 2), (1, 0), (2, 0) and (4, 1) there.

@checks

@hint
`MakeLive` is the middle of `MakeCheck` again: one image, one set, two writes. `RecordMemoryBarrier` is in
`Sync/Sync.hpp`. The trap: the live set's binding 1 is the draws, not the card. With the card's buffer there, the live
report is a second copy of the card's, and it looks plausible.

@pseudo
MakeLive:
    liveReport_ = ImageBuilder: 8 x 4, R8G8B8A8_UNORM,
        STORAGE | TRANSFER_SRC, "live report"
    liveSet_ = sets_.Allocate(checkLayout_)
    write: 0 = liveReport_.View(), no sampler, GENERAL, storage image
           1 = draws_, whole, storage buffer

ExecuteIteration:
    ... the generator's dispatch
    RecordMemoryBarrier(cb, COMPUTE_SHADER, SHADER_STORAGE_WRITE,
                            COMPUTE_SHADER, SHADER_STORAGE_READ)
    check_.Bind(cb)
    RecordCheck(cb, cardReport_, cardSet_)
    RecordCheck(cb, liveReport_, liveSet_)
    ... the rendering
    RecordReport(cb, target, cardReport_, 40)
    RecordReport(cb, target, liveReport_, 280)

@mine

@seen The live report has found the bad count, in the frame that made it: commands 1 and 3, overlap yellow and verdict red, and the empty command 2 between them green. Nothing is drawn in the window yet.

## Step 11 · The shapes: five commands, one call {think}

@job
`Shaders/shape.vert` and `Shaders/shape.frag`, new, and in the app the pool of vertices, the shapes' pipeline and the
draw. The pool holds the five meshes one after another, each a fan of triangles on the unit circle in its mesh's
colour. One `vkCmdDrawIndirect` draws the generator's five commands, inside the rendering, in a viewport that is the
field. The vertex shader finds each [[instance]]'s object in the list, and puts the mesh, scaled by the object's
radius and turned a little more each frame, at the object's centre. The barrier after the generator now reaches the
draw's two reads as well. The result: every visible object drawn in its own shape, and with `--mistake count` one
hexagon drawn twice, once as a square. A buffer or pipeline that cannot be made comes back from `Setup`.

@idea
1. **One pool, five meshes.** Mesh m is a polygon of 3, 4, 5, 6 or 8 sides: for each side k, a triangle of the centre
   (0, 0), corner k and corner k + 1, with corner k at (sin a, -cos a), a = 2 pi k / sides. So the first corner is
   straight up, y being down. Three vertices a side: 9, 12, 15, 18 and 24, starting at 0, 9, 21, 36 and 54, the
   numbers the generator's commands carry. `Common::Vertex2DColour` is a position and a colour; the colour is the
   mesh's, so a shape's colour says which command drew it.
2. **A draw whose numbers the CPU never sees.** `vkCmdDrawIndirect` reads its commands from a buffer when it runs
   ([Lesson 82](lesson:82#step-1), Step 1): here from the draws, starting at byte 16, past the header; five of them,
   16 bytes apart. Each command says how many vertices from where in the pool (the shape), and how many [[instances]]
   from where in the list (the objects).
3. **The list turns an [[instance]] into an object.** `gl_InstanceIndex` counts from the command's first
   [[instance]]: it is the slot. The vertex shader reads the object's number there, then the object. A slot that
   names no object would have it read past the objects: what the check's third rule is for.
4. **The field has its own viewport.** The framework's `SetViewportAndScissor` covers the whole target. The field is
   the 384 by 384 pixels from (64, 0): the app sets that viewport and scissor itself, and the shader turns a point of
   the field in pixels into clip space, point / 192 - 1 on both axes.
5. **Two more readers behind the barrier.** The draw reads the draws twice: as commands, in the stage
   `DRAW_INDIRECT`, and as the list, in the vertex shader. The barrier after the generator must reach both, beside
   the check ([Lesson 93](lesson:93#step-4), Step 4 measured a barrier that reached only one).

@plan
1. `Inspector.cpp`: constants for 5 meshes, the field's side 384, the meshes' sides (3, 4, 5, 6 and 8) and the five
   colours of the README.
2. `MakePool`: for each mesh and each side, three `Common::Vertex2DColour` as the idea's station 1 has them, in the
   mesh's colour (`Common::Colour::FromHex()`, `AsVec3()`); `HostBuffer()` of them, vertex-buffer usage.
3. `MakeShapes`: `GraphicsPipelineBuilder` with the two shaders; one vertex binding of the vertex's stride and its
   attributes, from `Common::Vertex2DColour::Layout()`; no culling; the target's colour format; the scene's set
   layout; a push-constant range for the vertex stage of one `float`. Add the steps `"pool"` and `"shapes"` to `Setup`.
4. `shape.vert`: version 450; the objects and the draws at set 0, bindings 0 and 1, both read-only, as the other
   shaders declare them; a push block of one `float`, the turn; inputs at locations 0 (`vec2`) and 1 (`vec3`); the
   colour out at location 0.
5. Its `main`: the object's number is the list's entry at `gl_InstanceIndex`; read that object; the angle is the turn,
   negated when the object's number is odd; rotate the input position by it; the point of the field is the centre plus
   the radius times that; `gl_Position` is that point over 192, minus 1, on both axes, with z 0 and w 1. Pass the
   colour on.
6. `shape.frag`: writes the colour it is handed, alpha 1.
7. `ExecuteIteration`: the barrier of Step 10 now also has `VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT` and
   `VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT` among its destination stages, and `VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT`
   among its destination accesses.
8. Inside the rendering, after the water: `vkCmdSetViewport()` and `vkCmdSetScissor()` for the field, 384 by 384 from
   (64, 0), depth 0 to 1; bind the shapes' pipeline and the scene's set at the graphics bind point; push the turn,
   0.05 times the frame's index; bind the pool as the vertex buffer; `vkCmdDrawIndirect()` with the draws' buffer, the
   offset of `cmd` in `Draws`, 5 draws, a stride of one `VkDrawIndirectCommand`.

@rules
the pool: mesh m a fan of `{3, 4, 5, 6, 8}[m]` triangles, corner k at (sin a, -cos a), in the mesh's colour | the generator's commands carry these vertex counts and first vertices. "Generation: a hexagon is drawn as a hexagon" reads object 28's middle, rgb(79, 163, 255), the hexagons' colour; "a triangle is drawn as a triangle" reads the water under object 20's base.
the object from `instances[gl_InstanceIndex]` | the list is what says which object an [[instance]] is. Measured, the [[instance]]'s number taken as the object: objects 0 to 31 are drawn, the top half of the grid, 19 of 23 (run a39).
the point of the field: centre + radius × the turned position; clip position: point / 192 - 1 | the field's pixels, into its own viewport. The checks read objects at (88 + 48 column, 24 + 48 row) of the target.
the viewport and the scissor: 384 by 384 from (64, 0) | the field's place on the target (the README).
the turn: 0.05 × the frame's index, the other way for odd objects | the README's. Frame 1's turn is 0.05 radians, under 3 degrees: no check reads a pixel it [[moves]].
one `vkCmdDrawIndirect`: offset 16, 5 draws, stride 16 | the commands start after the 16-byte header, and each is 16 bytes. Measured with an offset of 0: the header is read as the first command and the last command is not read, 22 of 23 (run a43).
the barrier's destinations: the compute stage, `DRAW_INDIRECT` and the vertex shader; storage read and indirect-command read | three readers of what the generator wrote. Measured with the vertex shader's stage left out: "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_VERTEX_BIT reads VkBuffer 0x...[draws], which was previously written by vkCmdDispatch", at `vkCmdDrawIndirect`, and stage 4 stops (run a34).

@checks

@hint
`Common::Vertex2DColour::Layout()` gives the stride and each attribute's location, format and offset: loop over its
attributes, as the comment in `Common/Vertices.hpp` shows. `offsetof(Draws<64>, cmd)` is 16. A `VkViewport` is x, y,
width, height, then the two depths. In GLSL a rotation by a is (cos a × x - sin a × y, sin a × x + cos a × y). The
trap: `vkCmdDrawIndirect`'s offset is into the buffer, in bytes: with 0, the header is read as the first command.

@pseudo
MakePool:
    for m from 0 while m < 5, for k from 0 while k < sides[m]:
        corner(j) = (sin a, -cos a), a = 2 pi j / sides[m]
        add (0, 0), corner(k), corner(k + 1), each in colour[m]
    pool_ = HostBuffer(the vertices, VERTEX_BUFFER)
MakeShapes: shapes_ = GraphicsPipelineBuilder:
    Shaders/shape.vert, Shaders/shape.frag,
    binding 0 of Vertex2DColour's stride, its attributes,
    no culling, the target's format, sceneLayout_,
    push range: vertex, 0, sizeof(float)

shape.vert main:
    object = instances[gl_InstanceIndex]; o = objects[object]
    a = object is even ? turn : -turn
    turned = (cos a * x - sin a * y, sin a * x + cos a * y)
    field = o.centre + o.radius * turned
    gl_Position = (field / 192 - 1, 0, 1); pass the colour on

ExecuteIteration:
    the barrier: COMPUTE_SHADER, SHADER_STORAGE_WRITE ->
        COMPUTE_SHADER | DRAW_INDIRECT | VERTEX_SHADER,
        SHADER_STORAGE_READ | INDIRECT_COMMAND_READ
    in the rendering, after the water:
    viewport = (64, 0, 384, 384, 0, 1); scissor = (64, 0), 384 x 384
    shapes_.Bind(cb); bind sceneSet_ at the graphics bind point
    push turn = 0.05 * frame.Index()
    pool_.BindAsVertexBuffer(cb)
    vkCmdDrawIndirect(cb, draws_, offsetof(Draws<64>, cmd), 5,
                      sizeof(VkDrawIndirectCommand))

@mine

@seen The shapes are there: 32 objects, and one of them twice. On the course's GPU it is object 12, the hexagon above the window at (280, 72), with the corners of a square behind it: commands 1 and 3 both drew it. Which hexagon it is, the GPU decides (Step 9).

## Step 12 · The draws read back, and said in words {think}

@job
In `Inspector.hpp` and `Inspector.cpp`: at the start of every frame but the first, the app reads the draws as the
frame before left them, gives them to Lesson 93's `ValidateGeneratedDraws`, logs what it lists, and lights one tile
down the left edge for each problem. Its inputs are the buffer's bytes and what the CPU knows of the scene: which
objects are visible, each object's mesh, each mesh's place in the pool. Its result: the problems, as text, kept for the
frame's tiles and logged when they change. A buffer that cannot be read comes back as `Invalidate`'s error.

@idea
1. **When the CPU may read: a chain of three.** The generator writes the draws on the GPU. A fence says the work has
   run, not that its writes have reached the CPU ([Lesson 16](lesson:16#step-4), Step 4): first a barrier from the
   writes to the host, `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15), recorded after the
   generator's dispatch; then the fence, which the framework waits for after `ExecuteIteration` returns
   ([Lesson 37](lesson:37#step-19), Step 19); then, at the start of the next frame, `Invalidate`
   ([Lesson 16](lesson:16#step-13), Step 13) and the read, from `MappedData`: the buffer is host-visible, so its
   memory is mapped.
2. **The header says how much to read.** The first 400 bytes are a `Draws` of room 64. Its `commandCount` commands and
   its `listSize` numbers go into a `GeneratedDraws` ([Lesson 93](lesson:93#step-8), Step 8). Neither number is
   trusted past the buffer: at most 8 commands, at most 64 numbers.
3. **What the check is told.** `ValidateGeneratedDraws` ([Lesson 93](lesson:93#step-9), Step 9) needs the visible
   objects, worked out on the CPU by the same test as the shader's; each object's mesh; and each mesh's range of the
   pool, a `MeshRange`. It returns every way the draws are wrong for those inputs, each as a sentence: a range past
   the list, a slot in two ranges, an object in another mesh's range, a slot in no range, an object missing or twice.
4. **Said when it changes; shown every frame.** The same mistake gives the same list every frame: the app logs it only
   when it differs from the last one. Each frame it paints eight tiles with `vkCmdClearAttachments`, inside the
   rendering: the first as many as there are problems lit, the rest dark.
5. **A frame late, on purpose.** The tiles of frame 1 are frame 0's draws. The report of Step 10 is the same frame's.
   That is the difference between the two tools: one waits for the GPU and says more, the other does not wait.

@plan
1. `Inspector.hpp`: a member, the problems, a vector of strings; a function `ReadBack`.
2. `Inspector.cpp`: constants for a lit tile, `0xFFC94Au`, and a dark one, `0x1F2A38u`; a function that says whether
   an object is visible, by Step 9's test with `glm::clamp()` and `glm::distance()`; a function that returns mesh m's
   `MeshRange`: three vertices a side, starting after the meshes before it.
3. `ReadBack`: `Invalidate()` the draws, returning its error; copy 400 bytes from `MappedData()` into a `Draws` of
   room 64.
4. A `GeneratedDraws`: its commands, the first `commandCount` of the copy, at most 8; its [[instances]], the first
   `listSize`, at most 64.
5. For each of the 64 objects: its mesh into one vector; its number into another if it is visible. The five ranges
   into a third.
6. Call `ValidateGeneratedDraws()`. If what it returns differs from the member: log how many problems, in the
   words "the draws read back: N problems", then each, indented by two spaces. Keep it in the member.
7. `ExecuteIteration`, first of all: when the frame's index is above 0, `ReadBack`, returning its error. After the
   generator's barrier: `RecordHostReadBarrier()` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` with
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`.
8. In the rendering, after the water: for k from 0 to 7, a tile of 24 by 24 from (20, 72 + 32 k), lit when k is below
   the number of problems, dark otherwise, with `vkCmdClearAttachments()`.

@rules
read at the start of the frame after, never in the frame that writes | the CPU may read only what the GPU has finished: the framework has waited for the last frame's fence by then. The first frame has no frame before it.
a host-read barrier after the generator's writes: compute, storage write | "Signaling a fence and waiting on the host does not guarantee that the results of memory accesses will be visible to the host" (the specification's section on fences, as [Lesson 16](lesson:16#step-4), Step 4 quotes it). Measured without it: all five stages pass, 23 of 23 (run a17). No test can see this barrier missing ([Lesson 26](lesson:26#step-15), Step 15): checked only by reading it.
the commands: the header's `commandCount`, at most 8; the list: its `listSize`, at most 64 | what the generator says it wrote, and never past the buffer. Measured, the whole room read: a third tile lit, 22 of 23 (run a15).
the visible objects by the shader's own test, on the CPU | `ValidateGeneratedDraws` compares the list with them. Measured with the centre alone on the CPU, the bounds in the shader: a third tile lit, 22 of 23 (run a23).
the meshes' ranges: mesh m has 3 × sides vertices, after the meshes before | "command 2: 6 vertices from 8 are no mesh's" is what the check says of a command whose vertices are not a mesh's (the header, `DrawGeneration.hpp`).
tile k lit when there are more than k problems | "Read back: Lesson 93's check lists a second problem" reads tile 1, lit; "and no third" reads tile 2, dark: exactly two. Measured without the read-back: no tile lit, 22 of 23 (run a14).
the log: `the draws read back: N problems`, then each | the README's wording; no check reads the log: checked only by reading it.

@checks

@hint
`std::memcpy` from `draws_->MappedData()` into a local `Draws<64>`; `assign(first, last)` fills a vector from part of
an array; `std::min` keeps a count the GPU wrote from running past the array. Two vectors of strings compare with
`!=`. The trap: the list is the header's `listSize` long, not the buffer's room: the slots after it are 0xFFFFFFFF, and
`ValidateGeneratedDraws` would add two problems, each said once: those slots in no command's range, and 0xFFFFFFFF an
object in the list that is not visible (run a15: four problems, and a third tile lit).

@pseudo
Visible(o): nearest = clamp(o.centre, (88, 88), (296, 296))
            return distance(o.centre, nearest) <= o.radius
RangeOf(m): { the sum of 3 * sides[k] for k < m, 3 * sides[m] }

ReadBack:
    draws_.Invalidate(), returning its error
    left = Draws<64> copied from draws_.MappedData()
    draws.commands = left.cmd[0 .. min(left.commandCount, 8))
    draws.instances = left.instances[0 .. min(left.listSize, 64))
    for i from 0 while i < 64:
        o = ObjectAt(i); meshOfObject.push(o.mesh)
        if Visible(o): visible.push(i)
    meshes = RangeOf(0) .. RangeOf(4)
    problems = ValidateGeneratedDraws(draws, visible,
                                      meshOfObject, meshes)
    if problems != problems_:
        log "the draws read back: N problems", then each
    problems_ = problems

ExecuteIteration, first: if frame.Index() > 0: ReadBack()
after the generator's barrier:
    RecordHostReadBarrier(cb, COMPUTE_SHADER, SHADER_STORAGE_WRITE)
in the rendering, after the water:
    for k from 0 while k < 8:
        colour = k < problems_.size() ? 0xFFC94A : 0x1F2A38
        vkCmdClearAttachments: (20, 72 + 32 k), 24 x 24, colour

@mine

@seen Two tiles are lit. The log has the two problems in words (`renders/byhand.out`, the first run): "instance 16: object 12 is mesh 3's, in command 1's range" and "instance 16: in command 1's range and command 3's". The report said which commands; the words say which slot, and which object.

## Step 13 · App B: the app, a device for addresses, and the fireflies {think}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Fireflies.hpp` and `Fireflies.cpp`. The class
`Apps::Fireflies` declares the option `--seed`; makes a device on which a shader may read a buffer through its
address; makes the 48 fireflies with `Common::CpuRandom` from the seed, by the README's rule, in one buffer 15 bytes larger
than they are, at the buffer's first address that is a multiple of 16; and each frame clears the target to a night
colour. Its result is the buffer, the fireflies' address kept as a member, and a frame of one colour. A GPU without
the two features is not chosen; a buffer that cannot be made, an address that cannot be had, or a write that fails,
comes back from `Setup` as an error.

@idea
1. **The class, and one line of `main`**, as App A's ([Lesson 37](lesson:37#step-21), Step 21). `AddOption`
   ([Lesson 37](lesson:37#step-17), Step 17) declares `--seed` and writes it into a member before `Setup`; the member's
   value, 110, is the default.
2. **A device for addresses.** The `DeviceFeatureSet` requires `bufferDeviceAddress`, a member of
   `VkPhysicalDeviceVulkan12Features`, and `shaderInt64`: an address is a 64-bit number, and the shader holds it as
   one. With the first feature enabled, your framework makes its allocator give memory that may have an address
   ([Lesson 37](lesson:37#step-15), Step 15); [Lesson 75](lesson:75#step-8), Step 8 made the same device.
3. **The fireflies, the same on every machine.** `Common::CpuRandom` gives the same numbers for the same seed
   everywhere; `Below(n)` is a whole number under n. For each firefly, in this order: x, y, the colour's entry in the
   palette, the power's step. A place is 24 plus a quarter of `Below(1856)`: on a quarter-pixel grid, from 24 to
   487.75. A pixel is shaded at its centre, its whole numbers plus a half: so a place whose two fractions are both
   .5 is a pixel's centre, about one in sixteen, and nothing in this step knows which.
4. **32 bytes each, because of the `vec3`.** The shader will read `{ vec2 position; float power; float phase; vec3
   colour; }` in `std430`: a `vec3` starts on a multiple of 16 bytes
   ([Lesson 75](lesson:75#step-3), Step 3), and the specification says: "A structure has a base alignment equal to the largest base alignment of any
   of its members" (Vulkan-Docs 1.4.357, "Offset and Stride Assignment"), so in an array each firefly starts on a multiple
   of 16 too (measured in Step 18, run b20: with 28 bytes a firefly in the app, 0 of 7). So the colour is at
   byte 16 and each firefly takes 32: the app's structure
   ends with four bytes it never uses, and a `static_assert` says 32.
5. **The buffer, and the fireflies on a multiple of 16 in it.** `BufferBuilder` ([Lesson 15](lesson:15#step-10),
   Step 10) with storage and shader-device-address usage, host-visible; `DeviceAddress()`
   ([Lesson 15](lesson:15#step-18), Step 18) asks the device where it is. The shader will say its fireflies are
   aligned to 16 (`buffer_reference_align = 16`), and Vulkan does not promise that of the buffer's address
   ([Lesson 75](lesson:75#step-9), Step 9). So, as Lesson 75's pool does: the buffer is 15 bytes larger than the
   fireflies, and they go at its first address that is a multiple of 16, the buffer's address plus 15, divided by 16
   and times 16, in whole numbers. That is the address the member keeps and the shader is pushed; `Write`
   ([Lesson 15](lesson:15#step-15), Step 15) puts the fireflies at that address less the buffer's, an offset of 0
   to 15 bytes.
6. **A night to draw on.** The frame is App A's Step 7 without the water: the target to `COLOR_ATTACHMENT_OPTIMAL`, a
   rendering that clears it, the target to its `FinalLayout()`, one `Submit`.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Fireflies.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Fireflies`.
2. `Fireflies.hpp`: the class `Fireflies`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides; a public structure `Firefly`: a `glm::vec2` position, a `float` power, a
   `float` phase, a `glm::vec3` colour and a `float` that is unused; members for the seed (a `uint32_t`, `110u`), the
   buffer, and its address (a `VkDeviceAddress`); a step function `MakeFireflies`.
3. `Fireflies.cpp`: the constructor passes the name `"Fireflies"` and a brief to `App`, and calls `AddOption()` for
   `"seed"`. Constants: 48 fireflies; the night, `0x03050Bu`; the palette's four colours, as the README has them. A
   `static_assert` that `Firefly` is 32 bytes.
4. `Setup`: `RunSteps` of two steps. `"device"`: a `DeviceFeatureSet`, `Require()` of `bufferDeviceAddress` (of
   `VkPhysicalDeviceVulkan12Features`) and of `shaderInt64` (of `VkPhysicalDeviceFeatures`), then `CreateDevice`
   given the set, moved in. `"fireflies"`: `MakeFireflies`.
5. `MakeFireflies`: a `Common::CpuRandom` made from the seed; for each k from 0 to 47, in this order: x, 24 plus a
   quarter of `Below()` of 1856; y, the same; the palette's entry `Below()` of 4; the power, 30 plus 10 times
   `Below()` of 8. The firefly: that place, that power, the phase 0.37 times k, that colour, 0.
6. The buffer with `BufferBuilder`: the array's size plus 15; `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and
   `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`; `GpuMemory::MemoryUsage::HostVisible`; a name.
7. Its `DeviceAddress()` into a local, returning its error; the member: that address plus 15, divided by 16, times
   16. Return what `Write()` of the array's bytes returns, at the member less the buffer's address.
8. `ExecuteIteration`: as App A's Step 7, cleared to the night, with no rectangle painted.

@rules
the class `Apps::Fireflies`, derived from `FRG::Framework::App`, in `Source/Fireflies.hpp` and `Source/Fireflies.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
`bufferDeviceAddress` and `shaderInt64` required | the buffer's address is asked for and followed in the shader, and the shader's push block holds a `uint64_t`. Measured without `bufferDeviceAddress`: "The bufferDeviceAddress feature must be enabled" (`VUID-vkGetBufferDeviceAddress-bufferDeviceAddress-03324`) as the address is asked for, then "SPIR-V Capability PhysicalStorageBufferAddresses was declared" without its feature (`VUID-VkShaderModuleCreateInfo-pCode-08740`) at the shader's module, and stage 4 stops (run b22). Without `shaderInt64`, from Step 14 on: "SPIR-V Capability Int64 was declared, but one of the following requirements is required (VkPhysicalDeviceFeatures::shaderInt64)" (`VUID-VkShaderModuleCreateInfo-pCode-08740`), and stage 4 stops (run b23). In that run the layer's debug printf had switched the feature on for its own use ("Forcing shaderInt64 to VK_TRUE", `renders/log-b23-no-int64-feature.txt`), and still held the app's shader to what the app asked for.
the fireflies: `CpuRandom` from the seed; for each, x, y, colour, power, in that order; the phase 0.37 k | the README's rule: the checks read three markers and three lights, each where this rule puts a firefly of seed 110. One call out of order moves every firefly after it.
a `Firefly` of 32 bytes, the colour at byte 16 | the shader's `std430` structure. Measured with 28 bytes: every firefly after the first is out of step, 0 of 7 (run b20).
the buffer: storage and shader-device-address usage | asking for the address of a buffer made without the usage is invalid (`VUID-VkBufferDeviceAddressInfo-buffer-02601`); your `DeviceAddress` refuses first, `InvalidArgument`, and asks Vulkan nothing ([Lesson 15](lesson:15#step-18), Step 18). Measured without the usage: `Setup` fails at `fireflies`, "this buffer was made without VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, so it has no device address", exit code 1 (run b21).
the buffer 15 bytes larger than the fireflies; the fireflies at its first address that is a multiple of 16, and written there | the shader will declare `buffer_reference_align = 16`, and its load of a firefly is marked `Aligned 16`. The address must be as aligned as that operand says (`VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315`), and Vulkan promises the buffer's own address less (Lesson 75, Step 9). This GPU starts every such buffer on a multiple of 64. So here the fireflies are always 0 bytes in, and runs b28 (not rounded) and b29 (written at byte 0) both pass. Forced 4 and then 8 bytes past a multiple of 64, the fireflies land 16 bytes past it, and the app passes 7 of 7 both times (`renders/offset.out`: the app is told its buffer begins that much later). Written at byte 0, every firefly is read from the wrong bytes: 0 of 7. Not rounded, the fireflies are 4 past a multiple of 16, and the app still passes, 7 of 7: this GPU read them right there. The layer's GPU-assisted validation sees it: switched on, that run stops on 06315, "The OpLoad at buffer device address 0x...4 is not aligned to the instruction Aligned operand of 16", at `meadow.frag:27`, the line that reads a firefly (`renders/gpuav.out`). It says so ten times: the most the layer reports of one message, its `duplicate_message_limit`. With the fireflies rounded, it reports nothing. The course's reference version of this app ran on an AMD RX 9070 XT before the padding (Step 17).

@checks Stage 3 first looks for `Source/Shaders/meadow.frag`, which Step 14 writes: no check is read until then.

@hint
`Common::CpuRandom` is in `Common/CpuRandom.hpp`: `Common::CpuRandom random(seed_)`, then `random.Below(1856u)`.
`Require` takes a pointer to a member, `&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress`. `DeviceAddress()`
returns a `Result`: `MoveInto(first)` puts the value in a local and gives back the result to test; the member is the
rounded address.
`std::as_bytes(std::span(all))` is an array's bytes; `Write` takes the offset second. The trap: the order of the four `Below` calls. Each call moves the
generator on, so x, then y, then the colour, then the power, for one firefly before the next.

@pseudo
main(argc, argv): return Run<Apps::Fireflies>(argc, argv)

struct Firefly: vec2 position; float power; float phase;
                vec3 colour; float unused          // 32 bytes

Fireflies(): App("Fireflies", "A night meadow whose shader ...")
    AddOption("seed", help, seed_)

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.Require(bufferDeviceAddress)
                      .Require(shaderInt64)
              return CreateDevice(move(features)),
    "fireflies": MakeFireflies() })

MakeFireflies:
    random = CpuRandom(seed_)
    for k from 0 while k < 48:
        x = 24 + 0.25 * random.Below(1856)
        y = 24 + 0.25 * random.Below(1856)
        colour = palette[random.Below(4)]
        power = 30 + 10 * random.Below(8)
        all[k] = { (x, y), power, 0.37 * k, colour, 0 }
    fireflies_ = BufferBuilder: sizeof(all) + 15,
        STORAGE_BUFFER | SHADER_DEVICE_ADDRESS, HostVisible
    first = fireflies_.DeviceAddress(), returning its error
    address_ = (first + 15) / 16 * 16     the first multiple of 16 in it
    return fireflies_.Write(all's bytes, address_ - first)

ExecuteIteration(frame): App A's Step 7, cleared to 0x03050B,
    with no rectangle

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 14 writes.

## Step 14 · The meadow: every firefly's light, read by address {think}

@job
`Shaders/meadow.vert` and `Shaders/meadow.frag`, new, and in the app their pipeline and the draw. The vertex shader
covers the target with one triangle. The fragment shader is pushed the fireflies' address, the count and the frame's
index; makes the address a reference to the fireflies; and for its pixel adds up the night and every firefly's light,
colour times power times pulse over the squared distance, then writes light over one plus light. Its result is the
meadow. It is written as the README gives it, with no care for a distance of 0: on the course's GPU three pixels come
out black, and Step 15 finds out which, and why, from the shader itself. A pipeline that cannot be built comes back
from `Setup`.

@idea
1. **One triangle covers everything.** Three vertices at (0, 0), (2, 0) and (0, 2) of a unit square, made from
   `gl_VertexIndex` alone and stretched to clip space, cover the target with no vertex buffer; the part outside is
   clipped.
2. **An address is pushed, not bound.** No set, no descriptor: the push block holds the fireflies' address as a
   `uint64_t`. A block declared with `buffer_reference` is a type whose values are addresses; written like a
   constructor, `Fireflies(push.fireflies)` makes the number a reference, and `list.firefly[k]` reads through it
   ([Lesson 75](lesson:75#step-10), Step 10). Stage 3's check looks for that conversion.
3. **The light of one firefly.** d is the pixel's place, `gl_FragCoord.xy`, minus the firefly's; r2 is d . d, the
   squared distance in pixels. The firefly adds its colour times power times pulse over r2: bright close by, falling
   off fast. The pulse, 0.7 + 0.3 sin(phase + 0.35 time), makes each one breathe at its own moment.
4. **The picture has no ceiling until the end.** The sum can be far above 1 near a firefly. light / (1 + light) brings
   any light into 0 to 1: nearly light itself when it is small, nearly 1 when it is large.
5. **Where it goes wrong.** `gl_FragCoord.xy` is the pixel's centre. A firefly exactly there makes r2 0, and power /
   0 is not a finite number. What it is, the GPU decides. On the course's GPU the light added is infinite, the colour
   written is infinity over infinity, which is no number at all, and it is stored as 0: a black pixel in the heart of
   the light.

@figure hot

@plan
1. `meadow.vert`: version 450; a corner from `gl_VertexIndex`: its x is the index shifted left by 1, and 2; its y the
   index and 2; `gl_Position` is twice the corner minus 1, with z 0 and w 1.
2. `meadow.frag`: version 450, with the GLSL [[extensions]] `GL_EXT_buffer_reference` and
   `GL_EXT_shader_explicit_arithmetic_types_int64` required.
3. The structure `Firefly`: a `vec2` position, a `float` power, a `float` phase, a `vec3` colour. A block
   `Fireflies`, declared with `buffer_reference`, `std430`, a `buffer_reference_align` of 16 and `readonly`, holding
   one unsized array of `Firefly`.
4. The push block: a `uint64_t`, the address; a `uint`, the count; a `float`, the time. One output, a `vec4`.
5. `main`: a `Fireflies` made from the pushed address (not `const`: a reference cannot be). The light starts as the
   night, `mix()` of the README's two colours by the pixel's y over 512.
6. For each firefly below the count: read it; d, r2, the pulse and the light it adds, as the idea's station 3; add
   it.
7. Write light / (1 + light), alpha 1.
8. `Fireflies.hpp`: a structure `Push`: a `VkDeviceAddress`, a `uint32_t` count, a `float` time; a member for the
   pipeline; a step function `MakeMeadow`. A `static_assert` in the `.cpp` that `Push` is 16 bytes.
9. `MakeMeadow`: `GraphicsPipelineBuilder` with the two shaders, the target's colour format, no culling, and a
   push-constant range for the fragment stage of `Push`'s size. Add the step `"meadow"` to `Setup`.
10. `ExecuteIteration`, inside the rendering: the frame's `SetViewportAndScissor()`; a `Push` of the address, 48 and
    the frame's index as a `float`; bind the pipeline; `vkCmdPushConstants()` for the fragment stage;
    `vkCmdDraw()` of 3 vertices, 1 [[instance]].

@rules
the address pushed as a `uint64_t` and made a `Fireflies` reference in the fragment shader | stage 3's check, "The shader reads the fireflies through the buffer's address", looks for `OpConvertUToPtr` in `meadow.frag`. Measured with the push block holding a `Fireflies` reference itself: the shader is right, but has no conversion: "OpConvertUToPtr does not appear in the compiled shader", and stage 3 stops (run b26).
the shader's `Firefly`: position, power, phase, colour; `std430`, `buffer_reference_align = 16` | the bytes Step 13 wrote: 32 a firefly, the colour at 16.
the push block: the address at byte 0, the count at 8, the time at 12; a range for the fragment stage | the shader's block, and the stage that reads it. Measured with the range declared for the vertex stage: "shader [VK_SHADER_STAGE_FRAGMENT_BIT] is using push constants, but VkPipelineLayout 0x... doesn't set any" for it (`VUID-VkGraphicsPipelineCreateInfo-layout-07987`), and stage 4 stops (run b24). The address pushed one firefly on, the fireflies' plus 32: firefly 0's light is gone, and every line names a firefly one too low, 6 of 7 (run b27). With the count still 48, the forty-eighth read in that run is the 32 bytes after the fireflies' 1536. Only 15 spare bytes follow them, so part of that read is past the buffer: undefined, and nothing reported it here.
the count pushed: 48; the time: the frame's index | every firefly lights the pixel; "The last firefly is read too" needs the forty-eighth (Step 16). Measured with 47: the last firefly adds no light and prints no line, 6 of 7 (run b25). The picture is frame 1: the checks of a light expect each pulse at time 1.
the night, the light added, and light / (1 + light), as the README gives them | "The first firefly is where the address points" reads (485, 447), rgb(140, 162, 100); "The forty-second firefly keeps its colour" reads (97, 74), rgb(175, 146, 85); "A firefly beside a pixel's centre is not reported" reads (32, 79), rgb(59, 95, 99): each within 4.
r2 not guarded | the README's shader, as it is: Step 15 needs something to find, and Step 16's `--guard` is the fix. What a division by 0 gives is the GPU's own business: the black pixels were measured on the course's GPU only.

@checks

@hint
`(gl_VertexIndex << 1) & 2` and `gl_VertexIndex & 2` give (0, 0), (2, 0), (0, 2) for the indices 0, 1, 2. The
structure is declared before the block that holds an array of it. `gl_FragCoord.xy` is already the pixel's centre:
add no half. In the app, `Push` needs no padding: 8 + 4 + 4 bytes. The trap: `const Fireflies list = ...` does not
compile, "variables with reference type can't have qualifier 'const'".

@pseudo
meadow.vert main:
    corner = ((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2)
    gl_Position = (2 * corner - 1, 0, 1)

meadow.frag:
struct Firefly { vec2 position; float power; float phase;
                 vec3 colour; }
layout(buffer_reference, std430, buffer_reference_align = 16)
    readonly buffer Fireflies { Firefly firefly[]; }
push: uint64_t fireflies; uint count; float time
main:
    list = Fireflies(push.fireflies)
    light = mix((0.010, 0.020, 0.045), (0.020, 0.050, 0.040),
                gl_FragCoord.y / 512)
    for k from 0 while k < push.count:
        f = list.firefly[k]
        d = gl_FragCoord.xy - f.position; r2 = dot(d, d)
        pulse = 0.7 + 0.3 * sin(f.phase + 0.35 * push.time)
        light += f.colour * (f.power * pulse / r2)
    colour = (light / (1 + light), 1)

Fireflies.cpp:
MakeMeadow: meadow_ = GraphicsPipelineBuilder:
    Shaders/meadow.vert, Shaders/meadow.frag,
    the target's format, no culling,
    push range: fragment, 0, sizeof(Push)
ExecuteIteration, in the rendering:
    frame.SetViewportAndScissor(cb)
    push = { address_, 48, float(frame.Index()) }
    meadow_.Bind(cb); push it for the fragment stage
    vkCmdDraw(cb, 3, 1, 0, 0)

@mine

@seen Every stage runs. The meadow is there, and the four checks that read its light pass. The three hot pixels are black, and nothing marks them: the three checks of a marker fail, each reading the light where a marker's edge should be.

## Step 15 · The shader says where: printf, and a messenger to hear it {think}

@job
In `meadow.frag`: where the light a firefly adds is infinite or not a number, and only there, one line printed with
`debugPrintfEXT`: the pixel, the firefly, and the squared distance. In the app: the layer's debug printf switched on
before the instance exists; a messenger of the app's own that asks for the information severity, with a callback that
reads the pixel out of each of the shader's lines and keeps it in the app; `Cleanup`, which destroys the messenger;
and at the start of each frame, the lines of the frame before logged, and kept for Step 16's markers. Its input is
whatever the layer says; its result, the reports of the last frame in a member, and lines in the log. A messenger
that cannot be made comes back from `Setup`; with `--validation off` there is no layer, the app warns once and runs
on, hearing nothing.

@idea
1. **Print where it went wrong, and say enough to explain it.** `any(isinf(add)) || any(isnan(add))` is true exactly
   where the light added is not a finite number. There the shader prints with a format like C's:
   `"hot pixel (%d, %d): firefly %u, r2 = %f"`, the pixel's whole coordinates, the firefly's number, and what it
   divided by. The GLSL [[extension]] `GL_EXT_debug_printf` gives the function. Not everywhere: the layer's buffer holds
   1024 bytes for a command buffer (Step 4), and a pixel that is merely bright is not wrong.
2. **On before the instance.** The layer decides what it runs as the instance is made (Step 4), and your framework
   makes the instance inside `CreateDevice` ([Lesson 37](lesson:37#step-14), Step 14). The layer also reads what to
   run from the environment at that moment: the variable `VK_KHRONOS_VALIDATION_ENABLES`, set to
   `VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT`, which both layers of Step 4 read. So a step of `Setup` before
   `"device"` sets the variable, for this process: `setenv` on Linux, `_putenv_s` on Windows. The core checks and the
   synchronization checks the framework asked for run on beside it (Step 4 measured the second; run b24 of Step 18
   is a core check's error with printf on).
3. **The layer warns when printf is on**, in the framework's log every run. Layer 1.4.357 warns three times: that the
   variable is deprecated; as the instance is made, that printf's lines come at the information severity; and as the
   device is made, which features it switched on for itself, since its own buffer and its changes to your shader
   need them. They are warnings, not errors, and `RunApps` does not stop for them.
4. **A messenger of your own.** The framework's messenger asks for warnings and errors. A second one, made on the
   same instance with `vkCreateDebugUtilsMessengerEXT` ([Lesson 10](lesson:10#step-25), Step 25 made the first the
   same way), asks for the information severity and the validation type. The function is an extension's: it is looked
   up by name with `vkGetInstanceProcAddr`, and it is there only when the instance has `VK_EXT_debug_utils`, which
   `HasExtension` says.
5. **The callback is a plain function; the app comes in as user data.** The layer calls a function pointer, not a
   member of an object: a static member function with Vulkan's calling convention, given the app's `this` as the
   messenger's user data ([Lesson 10](lesson:10#step-9), Step 9: the pointer must stay valid as long as the
   messenger can call; the app does, since `Run` holds it until after `Cleanup`). It finds `hot pixel (` in the
   message, since the layer's own words come first; reads the four values with `sscanf`; keeps them; and returns
   `VK_FALSE`: a message is a report, not a veto ([Lesson 10](lesson:10#step-24), Step 24).
6. **A frame late.** The layer reads its buffer when the frame's work has run: the lines of frame 0 arrive while the
   framework waits for frame 0. At the start of frame 1 the app has them: it logs them if they differ from the last
   frame's, moves them into a second member for the frame's use, and starts a fresh list.
7. **The messenger goes before the instance does.** The framework destroys the instance after `Cleanup`
   ([Lesson 37](lesson:37#step-21), Step 21). `Cleanup` destroys the messenger, with
   `vkDestroyDebugUtilsMessengerEXT`, looked up the same way.

@figure printf_path

@plan
1. `meadow.frag`: the GLSL [[extension]] `GL_EXT_debug_printf`, enabled. In the loop, after the light added is worked
   out and before it is added: if any of its components is infinite or any is not a number, `debugPrintfEXT()` with
   the format of the idea's station 1, the pixel's x and y as `int`s of `gl_FragCoord`, k, and r2.
2. `Fireflies.hpp`: a structure `Report`: two `int`, x and y; a `uint32_t` firefly; a `float` r2; an equality operator,
   defaulted. A public static member function `Heard`, with the messenger callback's signature (`VKAPI_ATTR`,
   `VkBool32`, `VKAPI_CALL`; a severity, the types, the callback data, a pointer to `void`). The override `Cleanup`. Members:
   the messenger's handle, null; two vectors of `Report`, the ones heard and the ones marked. A step function
   `MakeMessenger`.
3. `Fireflies.cpp`: a function that sets an environment variable: `_putenv_s()` where `_WIN32` is defined, `setenv()`
   with overwrite elsewhere.
4. `Setup`: a first step, `"printf"`, before `"device"`: set `VK_KHRONOS_VALIDATION_ENABLES` to
   `VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT`, return `Ok()`. A step `"messenger"`, after `"device"`:
   `MakeMessenger`.
5. `Heard`: find the line's first words, "hot pixel (", in the data's message with `std::strstr()`; if it is there and the user data is not
   null, `std::sscanf()` the four values from there with the shader's format; when all four were read, add the report
   to the app's heard list, the app being the user data. Return `VK_FALSE`.
6. `MakeMessenger`: if the instance does not have `VK_EXT_debug_utils`, log a warning that nothing the shader prints
   will be heard, and return `Ok()`. Ask `vkGetInstanceProcAddr()` for `"vkCreateDebugUtilsMessengerEXT"`; null is
   `Failed()` with `ErrorCode::NotSupported`.
7. A `VkDebugUtilsMessengerCreateInfoEXT`: severity `VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT`, type
   `VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT`, the callback `Heard`, the user data `this`. Create it on the
   instance's handle into the member; a result other than `VK_SUCCESS` is an `Error` of
   `ErrorCode::VulkanCallFailed` naming the call, with the result.
8. `Cleanup`: if the messenger is not null, look up `"vkDestroyDebugUtilsMessengerEXT"`, call it, and set the member
   to null. Return `Ok()`.
9. `ExecuteIteration`, first of all: if the heard list differs from the marked one, log each heard report in the
   words "the shader printed: hot pixel (x, y): firefly k, r2 = v". Move the heard list into the marked one, and
   clear the heard list.

@rules
== The shader
one line, only where the light added is infinite or not a number | a line for what went wrong, not for what is bright. Measured, a line for every firefly at every pixel: 18 lines reached the app, of fireflies 0 to 5 at the pixels (1, 0), (2, 0) and (3, 0), and none of the three that matter: 4 of 7 (run b03; `renders/log-b03-print-every-pixel.txt`). A line wherever r2 is below 1: again 18 lines, of seven fireflies near a pixel's centre, firefly 27 among them and none of the three hot ones: 3 of 7 (run b04).
the format `hot pixel (%d, %d): firefly %u, r2 = %f` | the app's callback reads the line back with the same format; and r2, printed, is the explanation: 0.
== Switched on
`VK_KHRONOS_VALIDATION_ENABLES` set to `VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT` in a step before `"device"` | the layer reads it as the instance is made. Measured without the step: no line, no marker, 4 of 7 (run b01). Set after `"device"`: the same (run b02). With the newer layer's own variable, `VK_LAYER_PRINTF_ENABLE` set to `1`: 7 of 7 under layer 1.4.357 (run b08), and no line under 1.3.275 (Step 4). Only `setenv` was run here: the Windows branch, `_putenv_s`, was not.
== The messenger
severity `INFO`, type `VALIDATION` | "DebugPrintf [[logs]] to the Information message severity" (the layer, Step 4). Measured asking for warnings and errors only: no line heard, 4 of 7 (run b10). The general type alone: the same (run b11).
the callback a static member with Vulkan's calling convention; the app as user data | the layer calls a plain function pointer, and the callback must reach the app's list. Measured with null for the user data: no line kept, 4 of 7 (run b13).
the callback returns `VK_FALSE` | "The application should always return VK_FALSE. The VK_TRUE value is reserved for use in layer development." (the specification, `PFN_vkDebugUtilsMessengerCallbackEXT`; [Lesson 10](lesson:10#step-24), Step 24). Measured returning `VK_TRUE`: all five stages pass, 7 of 7 (run b14). This layer made nothing of it here: checked only by reading it.
only messages that hold `hot pixel (` are read, and only when all four values are | the messenger hears everything the layer says at that severity, and the layer's own words come before the shader's line (Step 4).
made only when the instance has `VK_EXT_debug_utils`; destroyed in `Cleanup` | with `--validation off` the framework's instance has no such extension, and there is no messenger to make: the app warns once and runs on (measured, exit code 0: `renders/layers.out`, the last run). Measured, never destroyed: "VkInstance 0x... has 1 leaked objects that have not been destroyed" (`VUID-vkDestroyInstance-instance-00629`), and stage 4 stops (run b12).
== The frame
the heard reports moved to the marked ones at the start of the frame, the heard list cleared | the lines of a frame arrive after its `Submit`, while the framework waits: at the start of the next frame the heard list is exactly the last frame's. Measured, the heard list cleared without being kept: the lines are logged and no marker is drawn, 4 of 7 (run b07).

@checks The reports are in the log; Step 16 draws them.

@hint
`isinf` and `isnan` take a vector and return a vector of `bool`; `any` is true when one of them is.
`int(gl_FragCoord.x)` is the pixel's column. In the app, the callback's type is
`PFN_vkDebugUtilsMessengerCallbackEXT`, and the two functions are fetched with
`reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(Instance().Handle(), "..."))`.
`std::sscanf` returns how many values it read: 4. `static_cast<Fireflies*>(user)` is the app. The trap: the step that
sets the variable must come before `"device"`. After it, the instance exists, and the layer has already decided.

@pseudo
meadow.frag, in the loop, before the light is added:
    if any(isinf(add)) or any(isnan(add)):
        debugPrintfEXT("hot pixel (%d, %d): firefly %u, r2 = %f",
                       int(gl_FragCoord.x), int(gl_FragCoord.y), k, r2)

struct Report: int x, y; uint32_t firefly; float r2; operator==

SetEnvironment(name, value):
    on Windows: _putenv_s(name, value)
    elsewhere:  setenv(name, value, 1)

Setup: "printf":    SetEnvironment("VK_KHRONOS_VALIDATION_ENABLES",
                        "VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT")
       "device":    as before
       "messenger": MakeMessenger()
       then "fireflies" and "meadow", as before

Heard(severity, types, data, user):
    line = strstr(data->pMessage, "hot pixel (")
    if line and user and sscanf(line, the shader's format,
            &r.x, &r.y, &r.firefly, &r.r2) is 4:
        the app (user).heard_.push(r)
    return VK_FALSE

MakeMessenger:
    if not Instance().HasExtension("VK_EXT_debug_utils"):
        warn; return Ok()
    create = vkGetInstanceProcAddr(instance,
                 "vkCreateDebugUtilsMessengerEXT"); null: Failed
    info = severity INFO, type VALIDATION, Heard, user data this
    create(instance, &info, null, &messenger_); not VK_SUCCESS:
        return Error(VulkanCallFailed, the call's name, the result)

Cleanup:
    if messenger_: look up "vkDestroyDebugUtilsMessengerEXT",
        call it; messenger_ = null
    return Ok()

ExecuteIteration, first:
    if heard_ != marked_: log each of heard_
    marked_ = move(heard_); heard_.clear()

@mine

@seen The picture is Step 14's. The log, `Apps/107b/Output/RunApps/Fireflies.log`, now has the shader's three lines (the same in `renders/byhand.out`): "the shader printed: hot pixel (155, 232): firefly 17, r2 = 0", then (331, 320) for firefly 42 and (231, 476) for firefly 47. Each divided by 0; and the layer's three warnings are above them.

## Step 16 · The markers, and the fix the lines point to {quick}

@job
In the app: a marker painted round every pixel the frame before reported, after the meadow, inside the rendering;
and the option `--guard`, which has the shader keep the squared distance from going below 0.25. In `meadow.frag`:
the push block's fourth member, and the guard. The result without `--guard`, which is how `RunApps` runs it: the
meadow, its three black pixels, and a magenta frame round each. With it: no black pixel, no line from the shader, no
marker.

@idea
1. **A marker is four rectangles.** `vkCmdClearAttachments`, as App A's tiles: a frame of 17 by 17 pixels, 2 thick,
   centred on the reported pixel, leaves the pixel and the light round it as the shader drew them. One call paints
   all four rectangles of a marker.
2. **A report is the layer's text, read back: it is checked before it is used.** A rectangle outside the rendering's
   area is invalid (Step 7's rule), and a pixel within 8 of the target's edge would give one. Such a marker is not
   drawn.
3. **What the lines said.** Three lines, each with `r2 = 0`: the shader divided by 0, at three pixels, each for one
   firefly. Nothing is wrong with the fireflies or the address: the shader must not divide by a distance of 0. The
   fix is a floor under r2, one `max`: 0.25, the squared distance of half a pixel. An option turns it on, so that
   both pictures can be made: `RunApps` checks the one with the markers, because finding the pixels is the
   assignment.
4. **The option reaches the shader as a fourth push constant.** A `uint` at byte 16: 1 with `--guard`, 0 without.
   `Push`, in C++, is now 24 bytes: its `VkDeviceAddress` aligns it to 8, so its 20 bytes are padded to 24. The shader
   reads bytes 0 to 19, and the range is `sizeof(Push)`.

@figure marker

@plan
1. `Fireflies.hpp`: `Push` gains a fourth member, a `uint32_t` guard; a member, a `bool`, false, for the option.
2. `Fireflies.cpp`: the marker's colour, `0xFF2BD6u`; the `static_assert` on `Push` becomes 24 bytes; the constructor
   also calls `AddOption()` for `"guard"`.
3. `meadow.frag`: a fourth member of the push block, a `uint`, the guard. r2 is d . d, or with the guard not 0 the
   larger of that and 0.25.
4. `ExecuteIteration`: the `Push` also holds 1 or 0 for the guard.
5. After the draw, inside the rendering: a `VkClearAttachment` of the colour aspect, attachment 0, the marker's
   colour. For each marked report whose pixel is at least 8 from every edge of the target: four `VkClearRect`, from
   (x - 8, y - 8) 17 by 2, from (x - 8, y + 7) 17 by 2, from (x - 8, y - 6) 2 by 13 and from (x + 7, y - 6) 2 by 13;
   one `vkCmdClearAttachments()` with the four.

@rules
a marker: the four rectangles of the README, rgb(255, 43, 214), painted after the draw | the three checks of a marker read the middle of its top edge, at (x, y - 8); "A marker is a frame around the pixel, not a patch over it" reads (151, 228), inside firefly 17's marker, and expects the meadow. Measured, a patch: the meadow inside the marker is gone, 6 of 7 (run b06).
the pixel read out of the line as x, then y | the shader printed them in that order. Measured swapped: the three markers are at (232, 155), (320, 331) and (476, 231), 4 of 7 (run b05).
a marker that would leave the target is not drawn | a rectangle outside the render area is invalid (`VUID-vkCmdClearAttachments-pRects-00016`). With seed 110 no hot pixel is within 8 of an edge: checked only by reading it.
`--guard`: the guard pushed as 1, and r2 never below 0.25 | the README's fix. `RunApps` does not run it; measured by hand (`renders/byhand.out`): no line from the shader, no marker, and the three checks of a marker fail, as they should for a meadow with nothing to mark.
the push block 24 bytes: the address, the count, the time, the guard | the shader's block, 20 bytes, padded to 24 in C++ (the `static_assert` in my code says 24, and compiles); the range's size is `Push`'s. No run pushed a shorter range: checked only by reading it.

@checks

@hint
`Common::Colour::FromHex(0xFF2BD6u).AsClearValue()` is the marker's colour as a clear value. A `std::array` of four
`VkClearRect` goes to `vkCmdClearAttachments` with its `size()` and `data()`. In GLSL, `max(dot(d, d), 0.25)`. The
trap: the sides. They start at y - 6 and are 13 high, between the top and the bottom rectangle, and 2 wide: a side
17 wide paints the whole patch.

@pseudo
meadow.frag:
push: ...; uint guard
r2 = push.guard is not 0 ? max(dot(d, d), 0.25) : dot(d, d)

Fireflies(): ...; AddOption("guard", help, guard_)

ExecuteIteration:
    push = { address_, 48, float(frame.Index()), guard_ ? 1 : 0 }
    ... the draw
    paint = VkClearAttachment: colour, 0, FromHex(0xFF2BD6)
    for r in marked_:
        if r.x < 8 or r.y < 8 or r.x + 8 >= width
                   or r.y + 8 >= height: continue
        sides = (r.x - 8, r.y - 8) 17 x 2, (r.x - 8, r.y + 7) 17 x 2,
                (r.x - 8, r.y - 6) 2 x 13, (r.x + 7, r.y - 6) 2 x 13
        vkCmdClearAttachments(cb, 1, &paint, 4, sides)

@mine

@seen Three markers, each round a black pixel in the heart of a firefly.

# Run it

## Step 17 · Run it {quick}

```
REM Linux: ./RunApps.sh 107
RunApps.bat 107
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU and validation
layer 1.4.357: the reference apps passed all five stages, App A 23 of 23 (15 November) and App B 7 of 7 (24 November,
with the fireflies at the buffer's first multiple of 16). This machine has not run them on Windows, in a window, or on
another GPU. On another machine three things may differ, and none is a mistake of
yours: which hexagon App A's bad count draws twice (Step 9: the order of a range is the GPU's); what a division by 0
gives in App B's shader, and so whether its three pixels are black, and whether the shader's test for a number that is
not finite sees them (Step 14); and the Windows branch that sets the environment variable, which was not run (Step
15).

The course's reference apps were run on Windows with an AMD Radeon RX 9070 XT on 23 November, and both passed all
five stages. That App B was the earlier version, which only checked that the buffer's address was a multiple of 16:
there, it was. The version here, with the fireflies at the buffer's first multiple of 16, has not run there. Here the
fireflies always land 0 bytes in. Forced 16 bytes in (Step 13), App B passed every check. So run both there again. Run
the course's reference apps as before, with `VerifyWindows.bat --references` and the folder of the maintainer
references: its test 22 is that run. Run your own apps with `RunApps.bat 107`.

Then run each app the ways `RunApps` does not, from the course's folder, and read the pictures and the logs
(`Apps/107a/Output/Inspector.log`, `Apps/107b/Output/Fireflies.log`):

```
Apps\107a\Build\app.exe --frames 2                     (Linux: Apps/107a/Build/app --frames 2)
Apps\107a\Build\app.exe --frames 2 --mistake late
Apps\107b\Build\app.exe --frames 2 --guard
```

What each gave here (`renders/byhand.sh`, which runs the reference apps; everything it printed is in
`renders/byhand.out`):

@terminal renders/byhand.out

App A with no mistake: every tile of the live report green and no tile lit, so the three checks that expect the
bad count found fail, as they should. With `late`, the generator's ranges each start one count late: the live report
shows command 4 running past the list, Lesson 93's check lists 11 problems, and not one pixel of the field differs
from the run with no mistake. Every draw read exactly the slots its objects were written to, eight slots further on
than they should be: the picture cannot say it, and the commands do. App B with `--guard`: no line, no marker, and the
three pixels as bright as their neighbours. With `--validation off`: nothing is heard, and the app says so once and
runs on.

@box At work
A GPU-driven renderer keeps a check like App A's in its debug builds, between the pass that writes the commands and
the draw that reads them, often writing its findings into a buffer the CPU reads a frame later. The report is read
every frame; printf is switched on when the report has said which command to look at, since a line for every
invocation of a large dispatch is more than anyone reads, and more than the layer's buffer holds.
@end

## Step 18 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`). When `RunApps` stops on your app, find what it says here.

| Run | Lesson | The change | Where `RunApps` stops | What shows it |
|---|---|---|---|---|
| a01 | 107 | the range's end compared with `<` | stage 5, 21 of 23 | the card's command 2 and the live command 4: range red |
| a02 | 107 | an empty draw's range checked | stage 5, 22 of 23 | the card's command 3: verdict red |
| a41 | 107 | the range never broken | stage 5, 22 of 23 | the card's command 4: range green |
| a03 | 107 | each command compared with its neighbours only | stage 5, 18 of 23 | no overlap reported, on the card or live |
| a07 | 107 | an empty command tested for overlap | stage 5, 21 of 23 | the card's command 5 and the live command 2: verdict red |
| a08 | 107 | the other command of a pair not tested for being empty | stage 5, 22 of 23 | the card's command 6: overlap yellow |
| a09 | 107 | a touch counted as an overlap: `<=` in the overlap test | stage 5, 22 of 23 | the card's command 0: overlap yellow |
| a04 | 107 | the [[ids]] compared with the list's size | stage 5, 21 of 23 | the card's commands 0 and 4: [[ids]] magenta |
| a06 | 107 | the [[ids]] read to the range's end, past the list | stage 5, 22 of 23 | the card's command 4: [[ids]] magenta |
| a42 | 107 | the [[ids]] never broken | stage 5, 22 of 23 | the card's command 6: [[ids]] green |
| a05 | 107 | the verdict never red | stage 5, 21 of 23 | command 1's verdict green, in both reports |
| a10 | 107 | the verdict written only when a rule fails | stage 5, 20 of 23 | three verdicts rgb(0, 0, 0): never written |
| a11 | 107 | the report never written | stage 3 | "OpImageWrite does not appear in the compiled shader" |
| a12 | 107 | the live report's set given the card's buffer | stage 5, 20 of 23 | the live report is a copy of the card's |
| a13 | 107 | the barrier after the generator not reaching the check's stage | stage 4 | a hazard at the check's dispatch |
| a16 | 107 | `--mistake count` does nothing | stage 5, 20 of 23 | the live report all green; no tile lit |
| a18 | 107 | the option `--mistake` never declared | stage 4, exit code 2 | "unknown option --mistake" |
| a14 | 107 | the draws never read back | stage 5, 22 of 23 | no tile lit |
| a15 | 107 | the list read back to the end of its room | stage 5, 22 of 23 | a third tile lit |
| a17 | 107 | no barrier from the generator's writes to the CPU's read | passes, 23 of 23 | none |
| a20 | 85 | the centre alone tested against the window | stage 5, 21 of 23 | object 25 not drawn; a third tile lit |
| a21 | 85 | the centre tested against the window grown by the radius | stage 5, 21 of 23 | object 9 drawn; a third tile lit |
| a22 | 85 | every object kept | stage 5, 18 of 23 | the pentagons drawn, and their command not empty |
| a23 | 85 | the CPU's visible objects from the centre alone, the shader's from the bounds | stage 5, 22 of 23 | a third tile lit |
| a30 | 93 | each range started after its own count too: an inclusive prefix sum | stage 5, 21 of 23 | the live command 4: range red; a third tile lit |
| a31 | 93 | every command written with a first [[instance]] of 0 | stage 5, 19 of 23 | the edge object, the hexagon and the triangle; a third tile lit |
| a33 | 93 | every mesh's objects placed from slot 0 | stage 5, 20 of 23 | the edge object and the hexagon; a third tile lit |
| a32 | 93 | no `barrier()` between counting and the prefix sum | stage 5, 19 of 23 | the edge object, the hexagon and the live overlap; a third tile lit |
| a35 | 93 | the header never given the list's size | stage 5, 21 of 23 | the live command 4: range red; a third tile lit |
| a39 | 93 | the [[instance]]'s number taken as the object, the list not read | stage 5, 19 of 23 | objects 0 to 31 drawn, the top half of the grid |
| a43 | 93 | the draw's commands read from the buffer's first byte, the header | stage 5, 22 of 23 | a shape over the water under object 20 |
| a34 | 93 | the barrier after the generator not reaching the vertex shader | stage 4 | a hazard at the draw |
| a36 | 93 | the device made without `multiDrawIndirect` | stage 4 | a validation error at the draw |
| a37 | 93 | the device made without `drawIndirectFirstInstance` | passes, 23 of 23 | none |
| a38 | 93 | the draws' buffer made without indirect-buffer usage | stage 4 | a validation error at the draw |
| a40 | 93 | the device not asked for a queue family that can dispatch | passes, 23 of 23 | none |
| b01 | 107 | the layer's debug printf never switched on | stage 5, 4 of 7 | no marker |
| b02 | 107 | switched on after the device, and its instance, are made | stage 5, 4 of 7 | no marker |
| b08 | 107 | the newer layer's variable set instead, `VK_LAYER_PRINTF_ENABLE` | passes, 7 of 7 | none, under layer 1.4.357 |
| b03 | 107 | a line printed for every firefly at every pixel | stage 5, 4 of 7 | no marker: 18 lines heard, none of a hot pixel |
| b04 | 107 | a line printed wherever the squared distance is below 1 | stage 5, 3 of 7 | a marker at firefly 27, none at the hot pixels |
| b05 | 107 | the pixel read out of the line with x and y swapped | stage 5, 4 of 7 | three markers, each in the wrong place |
| b06 | 107 | the marker a filled patch, not a frame | stage 5, 6 of 7 | the meadow inside the marker gone |
| b07 | 107 | the reports thrown away before they are kept for the frame | stage 5, 4 of 7 | no marker |
| b10 | 10 | the app's messenger asking for warnings and errors only | stage 5, 4 of 7 | no marker |
| b11 | 10 | the app's messenger asking for the general type, not validation | stage 5, 4 of 7 | no marker |
| b13 | 10 | the messenger made without the app as its user data | stage 5, 4 of 7 | no marker |
| b12 | 10 | the app's messenger never destroyed | stage 4 | "1 leaked objects" as the instance goes |
| b14 | 10 | the callback returning `VK_TRUE` | passes, 7 of 7 | none |
| b20 | 75 | the app's firefly 28 bytes, the shader's 32 | stage 5, 0 of 7 | every check of the picture |
| b21 | 75 | the buffer made without shader-device-address usage | stage 4 | `Setup` fails at `fireflies` |
| b22 | 75 | the device made without `bufferDeviceAddress` | stage 4 | validation errors as the address is asked for and at the shader's module |
| b23 | 75 | the device made without `shaderInt64` | stage 4 | a validation error at the shader's module |
| b24 | 75 | the push-constant range declared for the vertex stage | stage 4 | validation errors at the pipeline and the push |
| b25 | 75 | a count of 47 pushed | stage 5, 6 of 7 | firefly 47's marker |
| b26 | 75 | the push block holding the reference itself: no conversion | stage 3 | "OpConvertUToPtr does not appear in the compiled shader" |
| b27 | 75 | the address pushed one firefly on | stage 5, 6 of 7 | the first firefly's light |
| b28 | 75 | the fireflies at the buffer's own address, not rounded up to a multiple of 16 | passes, 7 of 7 | none |
| b29 | 75 | the fireflies written at the buffer's byte 0, the address the rounded one | passes, 7 of 7 | none |

The lessons are those each mistake belongs to: this lesson's (107), and the older ones the apps use. Every check of
both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are caught: by a check
of the picture, at stage 3, or at stage 4.

Seven changes pass, each for a reason said where the code is written. No barrier to the host (a17): no test can see
it missing, on any machine this course has used (Step 12). No `drawIndirectFirstInstance` (a37): the layer's core
checks do not read commands the GPU wrote, and this GPU drew them; its GPU-assisted validation, switched on by hand,
reported each one (Step 7). No `ComputeOperations()` (a40): this GPU's one queue
family draws and dispatches (Step 7). The newer layer's variable (b08): another name for the same switch under layer
1.4.357, which the older layer does not know (Step 4). A callback that returns `VK_TRUE` (b14): this layer made
nothing of it (Step 15). The fireflies not rounded up to a multiple of 16 (b28), or written at the buffer's byte 0
(b29): this GPU starts the buffer on a multiple of 64, so the rounding skips 0 bytes (Step 13). With the address forced
4 bytes off, b29 fails, 0 of 7 (`renders/offset.out`). b28 still passes the checks of `RunApps`: this GPU read the
fireflies right at 4 past a multiple of 16. The layer's GPU-assisted validation does see b28 there: it stops on
`VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315` (`renders/gpuav.out`). In the table, b28 runs at this GPU's own
addresses, where not rounding changes nothing, so no check could see it, and `RunApps` does not switch GPU-assisted
validation on: it stays "passes".

Two things the table cannot show, because they are the GPU's to decide: which hexagon the bad count draws twice
(object 12 here), and what a division by 0 gives (black here).

# Where this shows up next

- [Lesson 108](lesson:108) is device lost, device fault and debug labels: names and labels that the layer's messages
  then show, and the GPU's own account of a fault. Its warm-up, fixit 107a, returns to Step 8's overlap test.
- [Lesson 109](lesson:109) is the validation layer's other tools. It writes into your framework what App B did by
  hand: `RequestLayerTools`, which sets the layer's environment variable for a plan of tools, and `LayerListener`, a
  messenger that hands on each message's ID with its text.
- [Lesson 111](lesson:111) sorts and batches after culling.
- [Lesson 112](lesson:112) is verifying GPU-driven results: the list a culling pass wrote, checked against a
  reference you trust.
