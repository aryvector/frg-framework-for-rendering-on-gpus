lesson: 112
title: Verifying GPU-driven results
emoji: ✅
kind: Shader
time: about three hours: ten minutes of warm-up, thirty of reading with measurements, then ten steps over two apps, each run.

# Warm-up

One fixit from Lesson 111, about ten minutes. A colleague's rank puts every object one slot late. Before you open a hint,
say whether an object is one of the objects that come before it.

@fixit 111a

# Before you start

@outcome
Two apps that check what the GPU decided for itself, on your framework, and `RunApps` checks both. App A is a harbour
at night: a compute shader culls 200 boats to a lighthouse's beam, and a frame later the CPU reads the survivors back,
counts each boat in the list, and compares the counts with a reference of its own, worked out in `double`, with the
band where the GPU's `float` arithmetic may go either way; a map from above shows every boat in the colour of its
verdict, three faults planted on purpose among them. App B is a starry sky in a telescope: the GPU writes one draw
command for each kind of star, and a pipeline statistics query around the one indirect call counts what the draws
did, which the app audits against what the CPU says they should do; a second pass with one number wrong on purpose
must be caught. Measured first, on the course's GPU: a check that counts each object in a list, against the same check
on the CPU, with the list read in both directions, and with each of three mistakes.

**Time:** about three hours: ten minutes of warm-up, thirty of reading with measurements, then ten steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · The right objects, each once {background}

Lesson 107 checked that the commands a culling pass wrote are well formed: ranges inside the list, no slot shared,
every [[id]] an object. A list can pass all of that and still be wrong: an object that should be drawn is not in it, an
object that should be culled is, or one object is in it twice. Each is a culling bug, and each leaves a frame that looks
almost right.

The check needs a reference: for each object, whether it is visible, worked out a way you trust: Lesson 85's culling
test, worked on the CPU, as Lesson 93's measurement did. Then one invocation for each object counts its appearances in the GPU's list and compares the count with the
reference's flag. Lesson 93's `ValidateGeneratedDraws` does the same on the CPU (Step 9, its `times`). The check can
run on the GPU, where the list is, and read nothing back but a pixel for each object, as Steps 2 and 3 measure; or the
list can be read back and checked on the CPU, a frame later, as App A does.

- **Missing**: visible, counted 0. On screen, a hole.
- **Drawn though culled**: not visible, counted 1. The pixels may be right; the work is wasted, and the culling test
  and the reference disagree.
- **Drawn twice or more**: counted more than 1. Right until blending doubles it; the cost is doubled in any case.

@figure counts

A count does not depend on where in the list an object is. Lesson 93, Step 2: the order in which invocations take their
slots is not defined, so the same objects can come in another order on another GPU, or in another run.

## Step 2 · Measured: the check, against the CPU {background}

`frame.bin`, a test frame made for this lesson (every number in it is drawn in Step 1's figure): 32 objects, 22 of
them visible, and a list of 23 written in its own order, with one of each fault in it:
object 6 missing, object 0 drawn though culled, object 3 twice. The check in a compute pass writing a 32 by 1 report,
the same check worked out on the CPU, and the check again reading the list from its end (`renders/measure112.cpp`, run by
`renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-10

The report and the CPU agree on all 32 pixels: three flagged, each for its own fault. Read from its end, the list gives
the same report, as it must: the check counts, and a count has no order. Measured with validation layer 1.4.357 on
lavapipe (llvmpipe, a software GPU that runs shaders on the CPU; Vulkan 1.4.318), the course's GPU: `make.sh` sets that
layer up before it runs the program. The same holds for Step 3's lines.

## Step 3 · Measured: three mistakes {background}

The check changed one way at a time:

@terminal renders/make.out 11-20

@figure report

Compared position by position with the reference's list, the visible objects in index order, the check flags 22
objects: every visible one, since not one of them sits in the same slot in both lists. Two of the 22 have a fault;
20 were drawn exactly once, as they should be. Object 0, drawn though culled, is not flagged, since the reference's
list has no slot for it. A report that flags objects drawn correctly is soon ignored, and then the faults it does find are missed too.

@figure positions

Asked whether each object was drawn, not how many times, the check passes object 3, drawn twice. Asked only about
missing objects, it passes object 3 and object 0. Each mistake hides a fault or invents one, and only a check of the
checker shows it: against the same rules worked out another way, as here, or against itself with the list in another
order, as case 2 of Step 2 does, or with faults planted on purpose, as both apps do (Step 4). The validation layer
(1.4.357, its synchronization validation off) reported no VUID or UNASSIGNED message in any run, which is what the
program's messenger counts (the last line of the output above): every list here is a valid buffer of numbers.

## Step 4 · Two apps: a harbour checked, a telescope audited {background}

A GPU-driven frame can be wrong in two ways the picture hides. It can draw the wrong objects: one missing, one that
should have been culled, one twice. Or it can do the wrong amount of work: commands that read more vertices, or more
[[instances]], than the scene has. The two apps take one each, and each checks the GPU against the CPU.

**App A, a harbour checked.** A lighthouse's lamp is a camera, and its beam is the camera's view volume: Lesson 85's six
planes, each a row of the camera's matrix or a sum or difference of two ([Lesson 85](lesson:85#step-5), Step 5). A compute
shader culls 200 boats against them, each boat a sphere, and every boat it keeps takes a slot of a list from an atomic
count ([Lesson 85](lesson:85#step-3), Step 3). A frame later the CPU reads the list back and counts each boat in it, as
Step 1's check does. What it compares the counts with is the reference: the same planes and boats, the same test, in
`double`. Lesson 53 asks that a reference be not the code under test: written apart, in a different precision, so a
mistake in the shader is not repeated in the check ([Lesson 53](lesson:53#step-2), Step 2). This one is also given the
very `float` planes and boats the GPU was given, so the two can differ only in the arithmetic.

Here the reference meets Lesson 53's question of what counts as right. Which boats the GPU keeps is a count: exact. But
whether one boat is kept is decided by a `float` sum, and a boat whose sphere just touches a plane is decided by its
rounding. The shader sums four terms, the three products of the plane's normal with the centre and the plane's
distance, and compares the sum with minus the radius. The specification makes every multiply and add "correctly
rounded" (Lesson 53, Step 3 quotes its table). To the nearest `float` only if the shader declares a rounding mode, and
this one declares none (`renders/modes.out`: its only execution mode is its workgroup size), so the GPU may round each
result up or down: each is off by less than one ULP, the gap between a `float` and the next one, at most 2 u of its
result, with u = 2^-24 ([Lesson 53](lesson:53#step-4), Step 4). The specification also lets the GPU "rearrange
floating-point operations using any of the mathematical properties governing the expressions in precise arithmetic",
so the bound must hold in any order, and with the comparison turned into one more sum. So the bound counts the radius
as a fifth term: three products and four sums, at most 10 u times the sum of the terms' sizes, to first order (the
terms in u², far smaller, are left out), as Lesson 53, Step 4 works out a sum's bound. A margin inside that band may
come out either way, and either answer is right; outside it, only one is.

@figure band

The map shows every boat from above in the colour of its verdict, on the sea lit where the beam reaches it. `RunApps`
runs the app with `--faults planted`, which makes the culling shader leave out boat 6, keep boat 7 and keep boat 8 twice,
and the checks read the colours the check gives those three, and six more boats placed by hand: one well inside the
beam and five at its edges.

**App B, a telescope audited.** A starry sky seen through a telescope. A compute shader keeps the stars the [[view]] touches
and writes one instanced draw command for each of four kinds of star, in Lesson 93's three phases, count, prefix sum
and place ([Lesson 93](lesson:93#step-1), Step 1); one `vkCmdDrawIndirect` draws them. The CPU never sees those
commands. It can see what they did: a pipeline statistics query ([Lesson 81](lesson:81#step-3), Step 3) around the
call counts the vertices input assembly read, the triangles it made, and the times the vertex shader ran. The CPU's
own answer is Lesson 93's reference, `GenerateInstancedDraws`, for the stars it keeps: each command's vertices times
its [[instances]], a triangle every three. Vertices and triangles must equal it. The vertex shader is another kind of
answer: Vulkan says it "must be executed at least once for each vertex specified by a drawing command", and that "it is
implementation-dependent when and if results of vertex shading are reused, and thus how many times the vertex shader
will be executed", so the audit asks for at least as many runs as vertices, never exactly.

@figure audit

An audit that is always green proves nothing, so the app runs the generator a second time with one number wrong on
purpose, mesh 0's commands one triangle too long, draws that pass small in the panel's corner inside a second query,
and audits it against the same expected numbers. Its vertices and triangles lamps must be red. Its vertex shader lamp
stays green: more runs than vertices is still "at least", and a bound from below cannot see work added.

How far the statistics themselves can be trusted is the specification's to say, and it says little: "These values are
intended to measure relative statistics on one implementation. Various device architectures will count these values
differently", and "tile-based rendering devices may need to replay the scene multiple times, affecting some of the
counts". On the course's GPU, lavapipe (Step 2), each count was exactly what the commands ask for (the measured lines below, and Lesson
81, Step 3). An audit like App B's is a test of one GPU against itself: on another GPU, measure it first.

@image 112a-step-11.png,112b-step-16.png App A (left): the harbour from above, the beam lit; amber where the rounding may go either way, red, yellow and magenta the three faults found. App B (right): the sky through the telescope, and under it the two audits, the sky's all green, the planted pass's caught on its vertices and triangles, its small picture in the corner.

What the two finished apps logged, each run as `RunApps` runs it (`renders/appvariants.out`):

@terminal renders/appvariants.out 9-9

@terminal renders/appvariants.out 18-19

Boat 0 is the one either way, and the GPU left it out; the three planted faults are found by boat; and 113 boats to
keep, less boat 6, plus boat 7 and boat 8's second slot, is the 114 the GPU kept. In App B, 80 stars are in [[view]];
the sky's draws read exactly the 2820 vertices the CPU expects, and the planted pass 54 more, three for each of the 18
four-pointed stars in [[view]].

Neither app was run in a window: this machine has no display. Both were run headless, as `RunApps` runs them.

## Step 5 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`, all of it from one run of the script, on 22 November, with
validation layer 1.4.357). When `RunApps`
stops on your app, find what it says here.

| Run | Lesson | The change | Where `RunApps` stops | What shows it |
|---|---|---|---|---|
| a01 | 112 | the list compared slot by slot with the reference's, in boat order | stage 5, 6 of 9 | boat 9 red, boat 7 grey, boat 8 green |
| a02 | 112 | whether a boat is in the list, not how many times | stage 5, 8 of 9 | boat 8 green |
| a03 | 112 | only missing boats looked for | stage 5, 7 of 9 | boat 7 grey, boat 8 green |
| a14 | 112 | the list read back without `Invalidate` | passes, 9 of 9 | none |
| a15 | 112 | no barrier from the culling to the host | passes, 9 of 9 | none |
| a04 | 53 | the reference compared exactly: no band | stage 5, 8 of 9 | boat 0 red: called missing |
| a05 | 53 | a guessed tolerance, 0.05, for the band | stage 5, 8 of 9 | boat 6 amber: its fault let through |
| a06 | 85 | the centre alone tested, the radius left out | stage 5, 8 of 9 | boat 3 red |
| a07 | 85 | the near plane as OpenGL's, row 3 + row 2 | stage 5, 8 of 9 | boat 1 green |
| a08 | 85 | the top plane left out | stage 5, 8 of 9 | boat 2 green |
| a09 | 85 | the far plane left out | stage 5, 8 of 9 | boat 4 green |
| a13 | 85 | the planes not scaled to a normal of length 1 | stage 5, 6 of 9 | boats 3 and 6 grey, boat 4 green |
| a10 | 85 | the count never set back to 0 | stage 5, 6 of 9 | boats 3, 7 and 9 magenta: every boat in the list twice |
| a11 | 85 | the slot the boat's own number, no `atomicAdd` | stage 3 | "OpAtomicIAdd does not appear in the compiled shader" |
| a12 | 85 | no barrier from the fill to the culling | stage 4 | a `WRITE_AFTER_WRITE` hazard at the dispatch |
| b10 | 112 | the expected vertices without the [[instances]] | stage 5, 10 of 13 | the sky's vertices and triangles red, its bar past the end |
| b11 | 112 | the expected triangles as many as the vertices | stage 5, 12 of 13 | the sky's triangles red |
| b12 | 112 | the vertex shader judged exactly, not at least | stage 5, 12 of 13 | the planted pass's vertex shader red |
| b13 | 112 | the fault never planted | stage 5, 11 of 13 | the planted pass's vertices and triangles green |
| b01 | 81 | the queries never reset | stage 4 | "query not reset", `VUID-vkCmdBeginQuery-None-00807` |
| b02 | 81 | each query ended before its draw | stage 5, 8 of 13 | every count 0: the sky's lamps red, its bar missing |
| b03 | 81 | one query around both passes | stage 5, 7 of 13 | the sky's counts 5694 vertices: red, bar past the end; the planted pass no answer, grey |
| b04 | 81 | the device made without `pipelineStatisticsQuery` | stage 4 | "pipelineStatisticsQuery feature was not enabled", at the pool |
| b05 | 93 | every range one count late | passes, 13 of 13 | none |
| b06 | 93 | no prefix sum: every range from slot 0 | stage 5, 9 of 13 | the four stars in the middle: three not drawn, the sky there; one white |
| b07 | 93 | each star placed at its own number | stage 5, 8 of 13 | the four stars in the middle not drawn, the sky there; the star in the corner drawn |
| b08 | 93 | no `barrier()` between the count and the prefix sum | stage 5, 4 of 13 | every count 0 and no star drawn: a race |
| b09 | 93 | every star kept | stage 5, 9 of 13 | the sky's vertices and triangles red; the star in the corner drawn |
| b14 | 93 | the barrier after the generator not reaching the indirect read | stage 4 | a `READ_AFTER_WRITE` hazard at each `vkCmdDrawIndirect` |
| b15 | 93 | the draws buffers without indirect-buffer usage | stage 4 | `VUID-vkCmdDrawIndirect-buffer-02709` at each draw |
| b16 | 93 | no `barrier()` at all | stage 3 | "OpControlBarrier does not appear in the compiled shader" |
| b17 | 93 | plain adds for the counts and the slots | stage 3 | "OpAtomicIAdd does not appear in the compiled shader" |

The lessons are those each mistake belongs to: this lesson's (112), and the older ones the apps use.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught. Three pass, each said where its code is written. Without `Invalidate` (a14) and without the barrier to the host
(a15), App A still read the list right. This GPU's memory is coherent, which is why `Invalidate` changes nothing
here; why the missing barrier changes nothing was not measured: lavapipe runs the shaders on the CPU, and the layer
reported nothing. And
the ranges one count late (b05): each command reads the very slots its own stars were placed in, so the amounts are
the same and the audit cannot see it, and the four stars the checks read were drawn. That is the audit's limit, and
App A's kind of check is the answer to it: statistics count work, not which objects did it.

# Part 2 · Where the code goes

## Step 6 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/112a/Source/` (new) | `main.cpp`, `Harbour.hpp`, `Harbour.cpp`, `Shaders/cull.comp`, `Shaders/sea.vert`, `Shaders/sea.frag`, `Shaders/boat.vert`, `Shaders/boat.frag` | 7 to 11 |
| `Apps/112b/Source/` (new) | `main.cpp`, `Telescope.hpp`, `Telescope.cpp`, `Shaders/generate.comp`, `Shaders/sky.vert`, `Shaders/sky.frag`, `Shaders/star.vert`, `Shaders/star.frag` | 12 to 16 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, and `main.cpp` is the one line that runs it. Each app also uses two
older lessons, where it needs them:

- App A uses [Lesson 53](lesson:53) (an exact answer for a count; for a `float` sum, a bound worked out from the
  arithmetic, never a guessed tolerance; a reference that is not the code under test, in another precision) and
  [Lesson 85](lesson:85) (the six planes from the rows of the camera's matrix, a sphere wholly outside one of them
  culled, and a slot for each survivor from an atomic count set to 0 each frame).
- App B uses [Lesson 81](lesson:81) (a pool of pipeline statistics queries, reset, begun and ended around a draw, read
  without waiting, each value found by its bit) and [Lesson 93](lesson:93) (one instanced command a mesh, made on the
  GPU by count, prefix sum and place, and the CPU's reference, `GenerateInstancedDraws`).

`RunApps 112` runs both apps, App A and then App B, each through the five stages; `RunApps 112a` runs only App A. The
spec of App A has `RunApps` pass the app `--frames 3 --faults planted`, and App B `--frames 2`. Run `RunApps.bat 112a`
(Linux: `./RunApps.sh 112a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · App A: the app, its option, and the night sea {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Harbour.hpp` and `Harbour.cpp`. The class
`Apps::Harbour` declares the app's one option, `--faults`, a choice of `none` and `planted`; makes a device that can
draw and dispatch; and each frame clears the target to the night sea and leaves it in the layout the framework expects.
Its input is the command line, which the framework reads; its result, a captured frame of one colour. A command line
with a choice the app does not know is refused with exit code 2; a device that cannot be made comes back from `Setup`
as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **The option comes first, because `RunApps` passes it.** The spec's `args` line is `--frames 3 --faults planted`,
   from the first run on, and an option the app has not declared is refused before anything is made, with exit code 2
   ([Lesson 37](lesson:37#step-17), Step 17). So the constructor declares it now with `AddChoiceOption`, from the
   framework's header: a table of names and the value each stands for, a variable to write the choice into, and the
   default's name. Nothing reads the variable until Step 8, where it becomes the culling's faults flag: `none` is 0,
   `planted` 1.
3. **A device for this app.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and logs
   the first that fails. The first is `CreateDevice`, given a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16),
   Step 16) that asks for a queue family that can draw, `GraphicsOperations()`, and also dispatch,
   `ComputeOperations()`: the culling is a compute shader, recorded in the same frame as the map.
4. **The night sea is the clear of a rendering.** The target is in `UNDEFINED` at the start of every frame.
   `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) takes it to `COLOR_ATTACHMENT_OPTIMAL`; a rendering
   begins on it whose one colour attachment is cleared to `0A1628` and stored. Step 9 draws inside that rendering.
5. **The layout the framework reads, and one submission.** After the rendering the target goes to its `FinalLayout()`;
   the frame's command buffer is begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Harbour.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Harbour`.
2. `Harbour.hpp`: the class `Harbour`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`; a public scoped enumeration `Faults` with the
   values `None` and `Planted`, in that order, of underlying type `uint32_t`; a private member `faults_` of it,
   starting at `None`.
3. `Harbour.cpp`: the constructor passes the name `"Harbour"` and a one-line brief to `App`, then calls
   `AddChoiceOption()` with the name `"faults"`, a help line, a `ChoiceTable` of the two pairs `"none"` and `"planted"`
   with their values, the member, and the default `"none"`.
4. A constant for the night, `0x0A1628u`.
5. `Setup`: return `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, its `GraphicsOperations()` and its
   `ComputeOperations()`; return `CreateDevice` given that set, moved in: a feature set cannot be copied.
6. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
7. Move the frame's target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` with
   `TransitionImage`, colour aspect.
8. Fill a `VkRenderingAttachmentInfo`: the target's view, that layout, load `VK_ATTACHMENT_LOAD_OP_CLEAR`, store
   `VK_ATTACHMENT_STORE_OP_STORE`, the clear value from `Common::Colour::FromHex()` of the night, `AsClearValue()`.
   Fill a `VkRenderingInfo`: the target's `Area()`, one [[layer]], that one attachment. `vkCmdBeginRendering()`, then
   `vkCmdEndRendering()`.
9. Move the target on to its `FinalLayout()`; end the command buffer; return what the frame's `Submit` returns.

@rules
the class `Apps::Harbour`, derived from `FRG::Framework::App`, in `Source/Harbour.hpp` and `Source/Harbour.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the option `faults`, a choice of `none` and `planted`, declared in the constructor | the spec's `args` pass `--faults planted` in every run, and the framework refuses an option it was not told of, with exit code 2 ([Lesson 37](lesson:37#step-17), Step 17). The values 0 and 1 are what the culling is pushed (Step 8), so the enumeration's order matters.
the target cleared to `0A1628` by the rendering, and stored | the sea outside the beam is this clear until Step 9 draws over it; `STORE`: the framework reads the target after the frame.
the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` before the rendering, and to `FinalLayout()` after it | a rendering's colour attachment must be in an attachment layout, and the framework reads the target from `FinalLayout()` (`Framework/App.hpp`, `TargetImage::FinalLayout`); Lesson 56 measured the target left in another layout: stage 4 stops.
one `Submit` a frame | a second `Submit` is refused by `Submit` itself, with `InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once", and none is reported by `ExecuteIteration`'s caller (`Framework/App.hpp`, `Frame::Submit`).

@checks Stage 3 first looks for `Source/Shaders/cull.comp`, which Step 8 writes: no check is read until then.

@hint
The sample in `Framework/App.hpp`'s comment is the shape, and its `AddChoiceOption` says what each argument is. A
`ChoiceTable<Faults>` is a vector of pairs: a name, and the value it stands for. `GraphicsOperations()` returns the set,
so `ComputeOperations()` chains after it. The trap: `DeviceFeatureSet` cannot be copied, so make it, call its setters,
then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Harbour>(argc, argv)

enum class Faults : uint32_t { None, Planted }

Harbour(): App("Harbour", "Boats culled to a lighthouse's beam ...")
    AddChoiceOption("faults", help,
        {{"none", None}, {"planted", Planted}}, faults_, "none")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.GraphicsOperations().ComputeOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> COLOR_ATTACHMENT)
    colour = VkRenderingAttachmentInfo: frame.Target().View(),
        COLOR_ATTACHMENT_OPTIMAL, CLEAR, STORE,
        Colour::FromHex(0x0A1628).AsClearValue()
    rendering = VkRenderingInfo: frame.Target().Area(), 1 layer,
        1 colour attachment, &colour
    vkCmdBeginRendering(cb, &rendering); vkCmdEndRendering(cb)
    TransitionImage(cb, target, COLOR_ATTACHMENT -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 8 writes.

## Step 8 · The boats, the beam's planes, and the culling {think}

@job
`Harbour.hpp` and `Harbour.cpp` again, and the culling shader, `Shaders/cull.comp`. Two more steps of `Setup`.
`"scene"` works out the beam's six planes from the lamp's camera, places the 200 boats of the README, and makes two
buffers: the boats, and the list the culling writes, a count and 400 slots. `"culling"` makes the descriptor set the
shaders share and the compute pipeline. Each frame, before the map, the count is set to 0 and the culling runs, one
invocation a boat: a boat whose sphere is wholly outside any plane is left out, and every other one takes the next slot
and writes its number there. With `--faults planted` it gets three boats wrong on purpose. A failure of any part comes
back from `Setup` as its error.

@idea
1. **The beam is a camera.** The lamp at (0, 4, 34) looks north along -z, with `Common::Perspective` of a field of [[view]] of 50
   degrees (the function takes it in radians), aspect 1.6, near 1 and far 64, times `Common::LookAt`. Its view volume is six inequalities in clip coordinates, and
   each is a plane in the world: row 3 plus or minus row 0 or row 1, row 2 alone (Vulkan's depth starts at 0), and row
   3 minus row 2 ([Lesson 85](lesson:85#step-5), Step 5's table). Each plane divided by the length of its first three
   numbers makes its sum a distance, so a sphere's radius can be compared with it.
2. **The boats.** Ten placed by hand, each for one question (the README's table: at an edge of the beam, behind the
   lamp, far outside, in the middle), then 190 from
   `Common::CpuRandom` with seed 112. Boat 0's radius is not given: it is worked out, in `double`, as how far outside
   the left plane its centre is, so that its sphere touches that plane to within one rounding. Step 11 needs such a
   boat.
3. **Two buffers and one set.** The boats as a host-visible storage buffer, 16 bytes each, as the shader's struct
   (Lesson 15's `HostBuffer`, [Lesson 15](lesson:15#step-19), Step 19). The list: a count, three words of padding, and
   400 slots, made host-visible because the CPU reads it back in Step 10, and with transfer-destination usage because a
   fill sets its count to 0. One set layout of three storage buffers serves both the culling and the boats' vertex
   shader: binding 0 the boats, 1 the verdicts (Step 9 writes it), 2 the list.
4. **The test, in the shader.** For each plane, the sum `q.x * c.x + q.y * c.y + q.z * c.z + q.w` is how far the centre
   is inside; below minus the radius, no part of the sphere is: culled. Written as three products and their sum, the
   operations Step 11's bound counts. A boat inside every plane takes its slot from `atomicAdd` on the count, and writes
   its number there if the slot is below 400 ([Lesson 85](lesson:85#step-3), Step 3).
5. **The faults, on purpose.** Pushed with the planes, a flag: 1 makes the shader leave out boat 6, keep boat 7, and
   give boat 8 a second slot. The check of Step 10 must find all three.
6. **Each frame, the count from 0, and a read-back's first link.** The shader only adds to the count, so the frame
   starts with `vkCmdFillBuffer` of its four bytes to 0, then a barrier from the fill to the shader's read and write
   ([Lesson 26](lesson:26#step-25), Step 25's `RecordMemoryBarrier`, from `ALL_TRANSFER`, which covers a fill under
   either layer, Lesson 85, Step 4). After the dispatch, `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15),
   Step 15) from the shader's writes, so that the CPU may read the list once the frame's fence has been waited for.

@plan
1. `Harbour.hpp`: two public structs: `Boat`, a `glm::vec3` centre and a `float` radius; `Beam`, a `std::array` of six
   `glm::vec4` planes and a `uint32_t` faults. Two private functions, `MakeScene` and `MakeCulling`, each returning
   `Result<void>`. Members: the boats, a vector of `Boat`; the beam; optional `Buffer`s for the boats and the list; an
   optional `DescriptorSetLayout` and `DescriptorAllocator`; a `VkDescriptorSet`; an optional `Pipeline`, the culling.
2. `Harbour.cpp`: constants: the boats, `200u`; the list's slots, twice that; the lamp, (0, 4, 34). Static checks: a
   `Boat` is 16 bytes and a `Beam` 100.
3. A function that makes the boats from the six planes, in the README's order: the ten by hand, boat 0's radius minus
   the left plane's sum at its centre, each product taken in `double`, then a `Common::CpuRandom` of `112u` giving x,
   z and the radius of each further boat, in that order, with `Range()`.
4. A function `Plane()`: a row divided by `glm::length()` of its first three numbers.
5. `MakeScene`: the camera from `Common::Perspective()` with `glm::radians()` of 50, 1.6, 1 and 64, times
   `Common::LookAt()` from the lamp to the lamp plus (0, 0, -1); its rows from `glm::transpose()`; the six planes in the
   order left, right, top, bottom, near, far; the faults flag from the member; the boats. Then `HostBuffer()` of the
   boats, storage usage, `"boats"`; and of a vector of 4 plus 400 zeros, storage and transfer-destination usage,
   `"list"`.
6. `MakeCulling`: a `DescriptorSetLayoutBuilder` of three storage-buffer bindings, 0, 1 and 2, for the compute and the
   vertex stages; a `DescriptorAllocatorBuilder` of one set of three storage buffers; one set allocated; a
   `DescriptorWriter` of binding 0, the boats, and binding 2, the list, whole; then a `ComputePipelineBuilder` of
   `ShaderPath()` of `"Shaders/cull.comp"`, the set layout, and a push-constant range for the compute stage of the
   size of a `Beam`.
7. `Setup`: two more steps after `"device"`, `"scene"` and `"culling"`.
8. `cull.comp`: version 450; a local size of 64; the `Boat` struct; binding 0 the boats, `readonly`; binding 2 the
   list, `count`, three pads, `ids`; the push block `Beam`, six `vec4` and a `uint`. A function `Keep()` that takes a
   slot with `atomicAdd()` and writes the boat there if the slot is below 400. `main`: the boat from
   `gl_GlobalInvocationID`'s x, returning past boat 199; the six sums against minus the radius; then the faults; then
   `Keep()` for a boat kept.
9. `ExecuteIteration`, after beginning the command buffer: `vkCmdFillBuffer()` of the list's first four bytes with 0;
   `Sync::RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT`, `VK_ACCESS_2_TRANSFER_WRITE_BIT`, to
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`, storage read and write; bind the culling, its set, push the beam;
   `vkCmdDispatch()` of (200 + 63) / 64 = 4 groups; `Resources::RecordHostReadBarrier()` from the compute stage's storage
   writes.

@rules
== The planes
the six planes from the rows of the matrix: 3 + 0, 3 - 0, 3 + 1, 3 - 1, 2, 3 - 2, each divided by the length of its normal | Lesson 85, Step 5. Measured: OpenGL's near plane, row 3 + row 2, keeps boat 1, the moth nearer than the near plane (run a07); the top plane left out keeps boat 2, the kite (run a08); the far plane left out keeps boat 4 (run a09); and the planes not divided by their normals' lengths cull boat 3, whose sphere crosses the right plane, and boat 6, and keep boat 4 (run a13). Each fails the check of that boat.
boat 0's radius minus the left plane's sum at its centre, in `double` | its sphere then touches the left plane to within one rounding of a `float`, so its margin is inside Step 11's band, whatever this GPU's rounding: the model of the scene, worked out apart (`renders/model112a.py`), puts it at 0.0000 with a bound of 0.0000258.
== The culling
a boat culled when, for any plane, its sum is below minus its radius | the sphere is then wholly outside that plane. Measured: the centre alone tested, the radius left out, culls boat 3, whose centre is 0.94 outside the right plane and whose sphere crosses it (run a06).
a slot from `atomicAdd` on the count, the boat's number written there only if the slot is below 400 | many invocations keep boats at once; each needs a slot no other takes. Stage 3's check "Each survivor takes its slot from the count" looks for `OpAtomicIAdd`: the slot as the boat's own number fails it (run a11). The test against 400 keeps a count that runs on, a mistake of the next rule, inside the buffer.
the faults with the flag 1: boat 6 left out, boat 7 kept, boat 8 given a second slot | what the checks of Step 10 look for, at those three boats.
the count set to 0 by `vkCmdFillBuffer` each frame, before the dispatch | the shader only adds. Measured without the fill: the frame after the first, every slot of the first frame is followed by the same again, every boat kept is in the list twice, and boat 9 is magenta, not green (run a10).
a barrier from the fill (`ALL_TRANSFER`, transfer write) to the compute shader's storage read and write | the shader reads and writes what the fill wrote. Measured without it: stage 4 stops on a hazard at the dispatch, "WRITE_AFTER_WRITE hazard detected" (run a12).
`RecordHostReadBarrier` from the compute shader's storage writes | the CPU reads the list in Step 10, once the frame's fence has been waited for; the barrier makes the writes available to the host. Measured without it: all five stages pass (run a15) on lavapipe, which runs the shaders on the CPU; the layer reported nothing, and why the read still came out right was not measured. Checked only by reading it.

@checks Stage 3 now passes, and the app runs: the map is still the night sea, so every check of the picture fails.

@hint
Lesson 85's App A makes its planes the same way: `glm::transpose` of the matrix gives its rows as columns, so `rows[3]
+ rows[0]` is the left plane. `glm::length(glm::vec3(row))` is the length of a row's first three numbers. The push block
is the whole `Beam`, 100 bytes, both in C++ and in the shader. The trap: the shader must count with `atomicAdd`, never
with the boat's number: the numbers have gaps where boats were culled, and the count must say how many slots hold one.

@pseudo
Plane(row): return row / length(row.xyz)

MakeScene:
    camera = Perspective(radians(50), 1.6, 1, 64)
             * LookAt(lamp, lamp + (0, 0, -1))
    rows = transpose(camera)
    beam.planes = {Plane(r3 + r0), Plane(r3 - r0), Plane(r3 + r1),
                   Plane(r3 - r1), Plane(r2), Plane(r3 - r2)}
    beam.faults = faults_; boats_ = MakeBoats(beam.planes)
    HostBuffer(boats_, STORAGE, "boats") -> boatBuffer_
    HostBuffer(4 + 400 zeros, STORAGE | TRANSFER_DST, "list") -> list_

MakeCulling:
    layout_ = three storage buffers, 0 to 2, COMPUTE | VERTEX
    sets_ = one set of three storage buffers; set_ = Allocate(layout_)
    write binding 0: the boats; binding 2: the list
    cull_ = ComputePipelineBuilder: "Shaders/cull.comp", layout_,
            push constants COMPUTE, 0, sizeof(Beam)

cull.comp main:
    boat = global id x; if boat >= 200: return
    kept = true
    for each plane q:
        if q.x*c.x + q.y*c.y + q.z*c.z + q.w < -radius: kept = false
    if faults is 1: boat 6 not kept; boat 7 kept; boat 8: Keep(8)
    if kept: Keep(boat)      Keep: slot = atomicAdd(count, 1)
                                   if slot < 400: ids[slot] = boat

ExecuteIteration, after begin:
    vkCmdFillBuffer(cb, list, 0, 4, 0)
    RecordMemoryBarrier(ALL_TRANSFER, TRANSFER_WRITE ->
                        COMPUTE_SHADER, STORAGE_READ | STORAGE_WRITE)
    bind cull_, set_; push beam_; vkCmdDispatch(cb, (200 + 63) / 64, 1, 1)
    RecordHostReadBarrier(cb, COMPUTE_SHADER, STORAGE_WRITE)

@mine

@seen

## Step 9 · The map: the sea, the beam, and every boat {think}

@job
`Harbour.hpp` and `Harbour.cpp` again, and four shaders. One more step of `Setup`, `"map"`: the verdicts buffer, one
`uint` a boat, every one "unchecked" for now; the set's binding 1 written with it; and two graphics pipelines, the sea
and the boats. Each frame, inside the rendering of Step 7, the sea is drawn over the whole target, lit where the
ground is inside the beam, and every boat as a disc in the colour of its verdict. The shaders `sea.vert`, `sea.frag`,
`boat.vert` and `boat.frag` are new.

@idea
1. **The map is the world seen from above.** x and z from -40 to 40 fill the target, so a point (x, z) is at
   (x / 40, z / 40) in normalised device coordinates: north is up, because Vulkan's y runs down the screen and z runs
   south. 6.4 pixels a unit.
2. **The sea, from the planes.** One triangle over the whole target, its fragment shader given the same six planes as
   the culling, pushed. A ground point (x, 0, z) inside all six is lit, `1D3B5C`; outside, the night, `0A1628`; within
   0.8 of the lamp, the lamp. So the lit wedge on the map is exactly where the culling's test keeps a point of the sea:
   the beam's near edge is where the bottom plane leaves the sea, a few units ahead of the lamp.
3. **The boats, one draw.** 200 [[instances]] of six vertices, no vertex buffer: each [[instance]] a boat, read from
   binding 0, each vertex a corner of a square of half-size its radius (at least 0.5, so a small boat
   is still 3.2 pixels in radius, 6.4 across) round its (x, z). Instance k is boat 199 - k, so boat 0 is drawn last, on top. The fragment shader
   keeps the disc inside the square and paints it the colour of the boat's verdict, darker at the rim.
4. **The verdicts are the CPU's.** A host-visible buffer of 200 `uint`, made now with every boat "unchecked", 0, so
   the map draws before the check exists. Step 10 writes it; the boats' vertex shader reads each boat's.

@plan
1. `Harbour.hpp`: a public scoped enumeration `Verdict` of underlying type `uint32_t`: `Unchecked`, `Kept`, `Culled`,
   `Either`, `Missing`, `Extra`, `Twice`, in that order. A private `MakeMap` returning `Result<void>`; members: an
   optional `Buffer` for the verdicts and two optional `Pipeline`s, the sea and the boats.
2. `MakeMap`: `HostBuffer()` of 200 values of `Unchecked`, storage usage, `"verdicts"`; a `DescriptorWriter` of binding
   1, the verdicts, whole, to the set. The sea: a `GraphicsPipelineBuilder` of `sea.vert` and `sea.frag`, no culling,
   the target's format, a push-constant range for the fragment stage of the size of a `Beam`. The boats: one of
   `boat.vert` and `boat.frag`, no culling, the target's format, the set layout.
3. `Setup`: a step `"map"` after `"culling"`.
4. `sea.vert`: one triangle over the target from `gl_VertexIndex`, passing on the map's x and z, 40 times its
   coordinates. `sea.frag`: the six planes in the push block; lit when every plane's `dot()` with the ground point plus
   its distance is at least 0; the lamp within 0.8 of (0, 34).
5. `boat.vert`: the boats at binding 0 and the verdicts at binding 1, both `readonly`; boat 199 less
   `gl_InstanceIndex`; a corner from a table of six by `gl_VertexIndex`; out the corner and, `flat`, the verdict.
   `boat.frag`: a table of seven colours, the README's; discard past 1 from the middle; darker past 0.75.
6. `ExecuteIteration`, inside the rendering: `frame.SetViewportAndScissor()`; bind the sea, push the beam to the
   fragment stage, `vkCmdDraw()` of 3 vertices; bind the boats and the set, `vkCmdDraw()` of 6 vertices and 200
   [[instances]].

@rules
the map: x and z from -40 to 40 over the whole target, (x, z) at (x / 40, z / 40) | every check of the picture reads a boat at ((x + 40) × 6.4, (z + 40) × 6.4), as the spec's first line says.
each boat a disc of radius max(its radius, 0.5) units round its centre, in its verdict's colour, darker only past 0.75 of it | the checks read each boat's middle pixel, which must be the verdict's colour itself: `4ADE80` kept, `475569` culled, `F59E0B` either, `EF4444` missing, `FDE047` kept though culled, `D946EF` kept more than once, each within 2. The smallest, boat 1, is 0.3: drawn as 0.5, 3.2 pixels, its middle pixel is still inside the 0.75.
boat 0 drawn last | the checks read boat 0's middle; a boat of the seed drawn over it would hide it. Checked only by reading it. Worked out apart from the app (`renders/cover112.out`): of the other 199 boats, only boat 117's disc lies on a checked middle, boat 4's. Drawn before boat 4, it is hidden under it, and it has boat 4's verdict, cull, so in the other order the pixel would be the same grey.
the verdicts buffer at binding 1, `Unchecked` until the check writes it | the boats' shader reads binding 1 from the first frame; "Descriptors in each bound descriptor set ... must be valid if they are accessed" by the pipeline (`VUID-vkCmdDraw-None-08114`, Vulkan-Docs 1.4.357's words). Checked only by reading it: no run here draws with the binding unwritten.

@checks No check passes yet: every boat is unchecked, `64748B`, and the checks read the check's colours.

@hint
The sea's triangle is the one triangle over the whole target of [Lesson 63](lesson:63#step-16), Step 16, its corners
worked out from the index as Lesson 95, Step 9 does: from `gl_VertexIndex` 0, 1, 2, corners (0, 0), (2, 0),
(0, 2), times 2 less 1. A `flat` output carries an integer to the fragment shader unblended. The trap: draw the
boats after the sea, in the same rendering, or the sea paints over them.

@pseudo
MakeMap:
    verdicts_ = HostBuffer(200 x Unchecked, STORAGE, "verdicts")
    write binding 1 of set_: the verdicts
    sea_ = sea.vert, sea.frag, no culling, TargetFormat(),
           push constants FRAGMENT, 0, sizeof(Beam)
    boatsPipeline_ = boat.vert, boat.frag, no culling, TargetFormat(),
                     layout_

boat.vert:
    boat = 199 - gl_InstanceIndex; b = boats[boat]
    size = max(b.radius, 0.5)
    gl_Position = ((b.centre.xz + corner * size) / 40, 0, 1)
    vCorner = corner; vVerdict = verdicts[boat]
boat.frag: d = length(vCorner); if d > 1: discard
           c = colours[min(vVerdict, 6)]; d > 0.75 ? c * 0.55 : c

ExecuteIteration, inside the rendering:
    frame.SetViewportAndScissor(cb)
    bind sea_; push beam_ (FRAGMENT); vkCmdDraw(cb, 3, 1, 0, 0)
    bind boatsPipeline_, set_; vkCmdDraw(cb, 6, 200, 0, 0)

@mine

@seen

## Step 10 · The check: each boat counted in the list {think}

@job
`Harbour.hpp` and `Harbour.cpp` again: the check. At the start of each frame after the first, the list the frame before
left is read back; each boat's appearances in it are counted; the reference says, for each boat, keep or cull, from the
same planes and boats in `double`; and the two together give each boat its verdict, which is written to the verdicts
buffer and so drawn this frame. One line is logged when what it found changes: what the GPU kept, what the reference
says, and each fault by boat. A failure to read or write a buffer comes back from `ExecuteIteration` as its error.

@idea
1. **When the list may be read.** The framework waits for each frame's fence before the next frame begins (`Framework/
   App.hpp`, `Frame`), so at the start of frame N, frame N - 1's culling has finished and its writes reached the host
   (Step 8's barrier). `Invalidate` ([Lesson 16](lesson:16#step-13), Step 13) makes them visible to the CPU's reads
   where the memory is not coherent. Frame 0 has nothing to check: its boats stay unchecked.
2. **Counted, never compared by position.** The list is in the GPU's own order: "The relative execution order of
   invocations of the same shader type is undefined" ([Lesson 93](lesson:93#step-2), Step 2), so slot k holds whichever
   boat took it. For each boat, how many of the first `min(count, 400)` slots hold its number, Step 1's check on the
   CPU. A number that names no boat is counted apart.
3. **The reference, in `double`.** For each boat and plane, the sum of the three products, the distance and the radius,
   each product taken in `double` from the same `float` planes and boats the GPU was given. Below 0 on any plane: cull.
   Otherwise keep. Exact for now: Step 11 adds the band.
4. **The verdict, from the two.** More than one appearance is a fault whatever the reference says: kept more than once.
   Then: keep and 1 is kept, keep and 0 missing; cull and 0 is culled, cull and 1 kept though culled. Each fault is its
   own answer, and only a check that asks all of them finds all three planted faults (Step 3 measured each mistake).
5. **Drawn this frame.** The verdicts are written into the mapped buffer and flushed ([Lesson 16](lesson:16#step-13),
   Step 13) before the frame's commands are submitted, so this frame's boats show the check of the frame before's list.
   `RunApps` captures frame 2, which shows the check of frame 1.

@plan
1. `Harbour.hpp`: a public scoped enumeration `Should`: `Keep`, `Cull`, `Either`. A private `Check` returning
   `Result<void>`; a member string, what the check last said.
2. `Harbour.cpp`: a function `Reference()` of a boat and the six planes: for each plane, the margin, the sum in
   `double` of the three products, the distance and the radius; a margin below 0 returns `Cull`; after all six, `Keep`.
3. `Check`: `Invalidate()` the list, returning its error; the count, the list's first word; a vector of 200 zeros, the
   times; for each slot below the smaller of the count and 400, its boat from word 4 plus the slot: below 200, one more
   time for it, else one more stray.
4. For each boat: its `Reference()`, counted by kind; its verdict, in the order of the idea's station 4, `Either` too
   (Step 11 makes it); the verdict into a vector; each fault added to a string, by boat.
5. `Write()` the vector, as bytes, to the verdicts buffer, then `Flush()`, each returning its error.
6. The line: "the GPU kept", the count, the reference's three counts, the count past the list's slots and the strays
   if any, then the faults or "no faults"; logged at Info only when it differs from the member; kept in the member.
7. `ExecuteIteration`, first: for a frame whose `Index()` is above 0, `Check()`, returning its error.

@rules
each boat's appearances counted over the first `min(count, 400)` slots | the list's order is the GPU's. Measured: compared slot by slot with the reference's survivors in number order, boat 9, kept once as it should be, is red, boat 7 grey and boat 8 green (run a01).
more than one appearance is "kept more than once", before anything else is asked | measured: asked only whether a boat is in the list, boat 8, planted twice, is green (run a02).
keep and 0 is missing; cull and 1 is kept though culled | two faults, two questions. Measured: only missing boats looked for, boat 7, planted kept though culled, is grey, and boat 8 green (run a03).
the reference in `double`, from the same `float` planes and boats the GPU was given | Lesson 53, Step 2: a reference is not the code under test, and works in another precision. The same inputs are this lesson's own rule: the two can then differ only in the arithmetic. Both the reference and the culling use the planes of Step 8, so a mistake in the planes is not seen as a disagreement: the checks of the boats at the edges see it (Step 8's rules).
the list read after `Invalidate`, from the second frame on | Lesson 16. Measured without `Invalidate`: all five stages pass (run a14): the course's GPU's memory is coherent. Checked only by reading it.
the verdicts written and flushed before the frame's commands are submitted | the boats' shader reads them in this frame's draw; when command buffers are submitted, "it defines a memory dependency with prior host operations, and execution of command buffers submitted to the queue" (Vulkan-Docs 1.4.357, "Host Write Ordering Guarantees"), and `Flush` is what a memory that is not coherent needs first (Lesson 16). Checked only by reading it: no run was made without the `Flush`.
the line logged only when it changes | a frame is checked every frame; the same line three times says nothing new. Checked only by reading it: `RunApps` reads the picture, not the log.

@checks

@hint
`MappedData()` is a `void*`: cast it to `const uint32_t*`, and the slots start at word 4. `std::min` of the count and
400 keeps the loop inside the buffer when a count runs past it. A `std::span` of the verdicts vector, through
`std::as_bytes`, is what `Write` takes. The trap: compute the verdict for more than one appearance first, or a boat kept
twice that should be kept is called fine.

@pseudo
Reference(b, planes):
    for each plane q:
        margin = q.x*c.x + q.y*c.y + q.z*c.z + q.w + r, in double
        if margin < 0: return Cull
    return Keep

Check:
    Invalidate(list); words = MappedData() as uint32_t*
    count = words[0]; times = 200 zeros; strays = 0
    for slot below min(count, 400):
        boat = words[4 + slot]
        if boat < 200: times[boat] += 1 else strays += 1
    for each boat i:
        should = Reference(boat i)
        v = times[i] > 1        ? Twice
          : should is Either    ? Either
          : should is Keep      ? (times[i] == 1 ? Kept : Missing)
          :                       (times[i] == 0 ? Culled : Extra)
        verdicts[i] = v; a fault: add "; boat i missing" (or ...)
    Write(as_bytes(verdicts)) into verdicts_; Flush()
    said = "the GPU kept " + count + "; the reference: " + ...
    if said != said_: LogInfo said; said_ = said

ExecuteIteration, first: if frame.Index() > 0: Check()

@mine

@seen

## Step 11 · The band: where the rounding may decide {think}

@job
`Harbour.cpp` again: the reference gets its third answer. For each plane it works out, beside the margin, the bound on
how far the GPU's `float` sum can be from it; a margin inside that band on some plane, and no plane on which the boat
is certainly outside, is "either": the GPU may keep or cull that boat, and either is right.

@idea
1. **What the GPU computed.** The shader's sum has five terms: the three products, the distance and, compared or added
   in, the radius. Each multiply and add is correctly rounded, up or down as the GPU chooses, since the shader declares
   no rounding mode: off by less than one ULP, at most 2 u of its result, with u = 2^-24
   ([Lesson 53](lesson:53#step-4), Step 4). The products are off by 2 u of their own sizes, together at most 2 u of
   the sum of all the terms' sizes; each of the four sums by 2 u of a partial sum, which is never larger than that sum
   of sizes: 8 u more. The specification lets the operations be rearranged, so the bound must not depend on their
   order: at most 10 u times the sum of the terms' sizes, to first order (the terms in u², far smaller, are left
   out), as [Lesson 53](lesson:53#step-4), Step 4 bounds a sum. The reference's own rounding, in `double`, is 2^29
   times smaller and left out.
2. **Three answers.** Below minus the bound on any plane: the boat is outside that plane whatever the rounding, cull.
   Above the bound on every plane: keep. Otherwise the rounding decides, and both answers are right: either.
3. **Worked out, not guessed.** The band is a few hundred-thousandths of a unit for these boats
   (`renders/model112a.out`: 0.000007 to 0.00004 for the ten placed by hand). Boat 0 is in it by construction. Boat 6,
   which the planted fault leaves out, has its sphere 0.043 inside the left plane (its centre is 0.96 outside): a
   keep, and so missing.
   A tolerance chosen to make a check quiet, a twentieth of a unit, would call it either, and the fault would pass,
   as Lesson 53, Step 5's loose tolerances let bugs through.

@figure band

@plan
1. `Reference()`: a `constexpr` `double` u, 1 over 16777216; a flag, inside, starting true. For each plane: an array of the
   five terms in `double`, the three products, the distance and the radius; their sum, the margin, and the sum of their
   `std::fabs()`, the size; the bound, 10 times u times the size. A margin below minus the bound returns `Cull`; a margin
   at most the bound clears the flag. After the six planes: `Keep` if the flag is still set, else `Either`.

@rules
the bound 10 u times the sum of the five terms' sizes, u = 2^-24, worked out from the arithmetic | three products and four sums, each correctly rounded up or down, at most 2 u of its result, in any order (Step 4). With u in place of 2 u the bound would be 5 u, right only for a GPU that rounds to the nearest, which this shader is not promised. Worked out apart from the app (`renders/cover112.out`): with either bound the 200 boats come out 113 to keep, 86 to cull and 1 either, and the nearest of boats 1 to 199 is 9091 times u times its terms' sizes from a plane, so the wider band takes in no boat it should not. Measured: compared exactly, with no band, the reference keeps boat 0, this GPU's rounding culled it, and the check calls it missing, red (run a04), as Step 10's state does; with a guessed tolerance of 0.05, boat 6, planted missing, is amber, and the fault passes (run a05).
cull on any plane below minus the bound; keep only above the bound on every plane; else either | a boat certainly outside one plane is culled whatever the others say; a boat is kept for certain only if no plane is near enough to round it out.
a boat in the band and in the list more than once is still "kept more than once" | the band is about keeping or culling; two slots for one boat is wrong either way (Step 10's order of questions).

@checks

@hint
`std::fabs` of each term; the sizes add up as the margin does. The trap: return `Cull` as soon as one plane says so, but
do not return `Either` early: a later plane may still cull the boat for certain.

@pseudo
Reference(b, planes):
    u = 1 / 16777216; inside = true
    for each plane q:
        terms = {q.x*c.x, q.y*c.y, q.z*c.z, q.w, r}, in double
        margin = sum of terms; size = sum of |terms|
        bound = 10 * u * size
        if margin < -bound: return Cull
        if margin <= bound: inside = false
    return inside ? Keep : Either

@mine

@seen

## Step 12 · App B: the app, and a device that can count {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Telescope.hpp` and `Telescope.cpp`. The class
`Apps::Telescope` makes a device that can draw and dispatch, draw many commands from a buffer, each from its own place
in an instance list, and count what draws do with a statistics query; each frame it clears the target to night and
leaves it in the layout the framework expects. Its result, a captured frame of one colour. A GPU without the three
features is not chosen; a device that cannot be made comes back from `Setup` as an error.

@idea
1. **The class, and one line of `main`**, as App A's (Step 7). App B has no option of its own.
2. **Three features, each required.** `multiDrawIndirect`: Step 14's one call draws four commands.
   `drawIndirectFirstInstance`: every command but the first starts somewhere other than slot 0 of the list
   ([Lesson 82](lesson:82#step-1), Step 1 has both). `pipelineStatisticsQuery`: "If the pipelineStatisticsQuery
   feature is not enabled, queryType must not be VK_QUERY_TYPE_PIPELINE_STATISTICS" ([Lesson 81](lesson:81#step-4),
   Step 4). Required, each is a must: the framework chooses a GPU that has all three. And `ComputeOperations()`, for
   the generator.
3. **Night, and the layout the framework reads**: Step 7's rendering, cleared to `070B1A`, and the target left in
   `FinalLayout()`; one `Submit`.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Telescope.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Telescope`.
2. `Telescope.hpp`: the class `Telescope`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides.
3. `Telescope.cpp`: the constructor passes the name `"Telescope"` and a one-line brief to `App`. A constant for the
   night, `0x070B1Au`.
4. `Setup`: return `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, its `GraphicsOperations()` and
   `ComputeOperations()`, then `Require()` of the members `multiDrawIndirect`, `drawIndirectFirstInstance` and
   `pipelineStatisticsQuery` of `VkPhysicalDeviceFeatures`; return `CreateDevice` given that set, moved in.
5. `ExecuteIteration`: Step 7's frame, the clear value the night.

@rules
the class `Apps::Telescope`, derived from `FRG::Framework::App`, in `Source/Telescope.hpp` and `Source/Telescope.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
`pipelineStatisticsQuery` required | `VUID-VkQueryPoolCreateInfo-queryType-00791` (Lesson 81, Step 4). Measured without it: the layer (1.4.357) reports it at the pool's creation; the framework's messenger lets the call go on, and this GPU made the pool and counted all the same, but the error ends the run with exit code 1, so stage 4 fails (run b04).
`multiDrawIndirect` and `drawIndirectFirstInstance` required | four commands in one call, and firstInstance values above 0 (Step 14). Lesson 107 measured the first left out: stage 4 stops on `VUID-vkCmdDrawIndirect-drawCount-02718`; and the second: all stages pass, since the layer's core checks do not read commands the GPU wrote. Its GPU-assisted validation does: switched on by hand in Lesson 107 (`VK_LAYER_GPUAV_ENABLE=1`, which `RunApps` does not set), it reported `VUID-VkDrawIndirectCommand-firstInstance-00501` for each such command ([Lesson 107](lesson:107#step-7), Step 7). Not run again here: checked only by reading it.
the target cleared to `070B1A`, left in `FinalLayout()`, one `Submit` | as App A (Step 7): the sky outside the [[view]] is this clear until Step 14 draws over it.

@checks Stage 3 first looks for `Source/Shaders/generate.comp`, which Step 13 writes.

@hint
App A's Step 7 is the same frame. `Require` takes a pointer to a member, `&VkPhysicalDeviceFeatures::pipelineStatisticsQuery`,
and returns the set, so the calls chain.

@pseudo
main(argc, argv): return Run<Apps::Telescope>(argc, argv)

Telescope(): App("Telescope", "Stars drawn by commands made on the GPU ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.GraphicsOperations().ComputeOperations()
                  .Require(multiDrawIndirect)
                  .Require(drawIndirectFirstInstance)
                  .Require(pipelineStatisticsQuery)
              return CreateDevice(move(features)) })

ExecuteIteration(frame): Step 7's, cleared to 0x070B1A

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 13 writes.

## Step 13 · The stars and the generator {think}

@job
`Telescope.hpp` and `Telescope.cpp` again, and the generator, `Shaders/generate.comp`. Two more steps of `Setup`:
`"stars"` places the README's 192 stars and makes their buffer; `"generator"` makes two draws buffers, the sky's and
the planted pass's, two descriptor sets, one for each, and the compute pipeline. Each frame the generator runs twice:
it keeps the stars the [[view]] touches and writes four instanced commands and the instance list into the sky's buffer;
then, with one number wrong on purpose, into the planted pass's.

@idea
1. **The sky.** One star in each of the 16 by 12 cells of 32 pixels, from `Common::CpuRandom` with seed 112: a little
   off the cell's middle, a radius, one of four meshes. Five are set by hand: one of each mesh in the middle of the
   [[view]], and one outside it, in the corner. Each star is 16 bytes, a `vec2`, a `float` and a `uint`, as the shader's
   struct.
2. **The draws, as one block.** The list's size and three pads, then four `VkDrawIndirectCommand`s, then 192 slots of
   the instance list. One host-visible buffer of it with storage usage, because the generator writes it, and indirect
   usage, because `vkCmdDrawIndirect` reads its commands. Two such buffers, and two sets: binding 0 the stars, binding 1
   one of the draws buffers. The vertex shader of Step 14 reads the same two bindings.
3. **Three phases, one group** ([Lesson 93](lesson:93#step-1), Step 1). Invocation i is star i. The four counts in
   shared memory set to 0; a [[barrier]]; each kept star adds 1 to its mesh's count with `atomicAdd`; a [[barrier]]; one
   invocation walks the meshes in order, writes each command, its vertices, its count as `instanceCount`, its first
   vertex, and the sum of the counts before it as `firstInstance`, and sets each mesh's cursor there; a barrier; each
   kept star takes the next slot of its mesh's range from the cursor with `atomicAdd`, and writes its number. Every
   mesh gets a command, empty or not, so the draw's count is always 4.
4. **The [[view]]'s test.** A star is kept when the distance between its centre and the [[view]]'s is at most the [[view]]'s
   radius plus its own: its circle touches the [[view]]'s. The CPU uses the same test in Step 16.
5. **The fault, on purpose.** Pushed with the [[view]], `plant`: 1 makes mesh 0's commands 27 vertices long, not 24. The
   three extra are the first triangle of mesh 1, the next mesh in the pool: a plausible slip in a table of vertex
   counts, that draws a sliver more on every four-pointed star.

@plan
1. `Telescope.hpp`: public constants: the stars, `192u`; the meshes, `4u`. Three public structs: `Star`, a `glm::vec2`
   centre, a `float` radius, a `uint32_t` mesh; `Draws`, four `uint32_t` (the list's size and three pads), an array of
   four `VkDrawIndirectCommand` and an array of 192 `uint32_t`; `View`, a `glm::vec2` centre, a `float` radius and a
   `uint32_t` plant. Private `MakeStars` and `MakeGenerator`. Members: the stars, a vector; optional `Buffer`s for the
   stars and two for the draws; an optional set layout and allocator; two `VkDescriptorSet`s; an optional `Pipeline`,
   the generator.
2. `Telescope.cpp`: the [[view]], a `constexpr` `View` of (256, 192), 150 and 0. Static checks of the three structs' sizes,
   16, 848 and 16 bytes.
3. `MakeStars`: a `Common::CpuRandom` of `112u`; for each star i, its column and row, then x, y, the radius from
   `Range()` and the mesh from `Below()`, in that order; then the five set by hand; `HostBuffer()` of the stars, storage
   usage.
4. `MakeGenerator`: for each of the two draws buffers, `HostBuffer()` of one empty `Draws`, storage and indirect usage;
   a set layout of two storage-buffer bindings for the compute and vertex stages; an allocator of two sets of two
   storage buffers; each set allocated and written, binding 0 the stars, binding 1 its draws buffer; then a
   `ComputePipelineBuilder` of `"Shaders/generate.comp"`, the set layout, and a push-constant range for the compute stage
   of the size of a `View`.
5. `Setup`: two more steps, `"stars"` and `"generator"`.
6. `generate.comp`: a local size of 256; the structs; binding 0 the stars, `readonly`; binding 1 the draws,
   `writeonly`; the push block; tables of the four meshes' vertex counts, 24, 30, 36, 48, and first vertices, 0, 24,
   54, 90; two shared arrays of four, the counts and the cursors. `main`: the three phases of the idea, each after a
   `barrier()`.
7. `ExecuteIteration`, after beginning the command buffer: bind the generator; for each of the two passes, a copy of the
   [[view]] with `plant` the pass's number, its set, the push, `vkCmdDispatch()` of one group.

@rules
== The draws
the draws block: the list's size and three pads, four commands, 192 slots, 16 + 4 × 16 + 192 × 4 = 848 bytes, as the shaders declare it | std430 lays the shader's block out the same: four `uint`, then four structs of four `uint`, then the `uint` array; the static check says so on the C++ side.
storage and indirect usage | the generator writes the buffer as storage; `vkCmdDrawIndirect` reads it: "buffer must have been created with the VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT usage flag set" (`VUID-vkCmdDrawIndirect-buffer-02709`, layer 1.4.357's words). Measured without the indirect usage: stage 4 stops at the draws (run b15).
== The phases
a `barrier()` before each phase | each reads what the one before wrote; stage 3's check "The three phases are kept apart" looks for `OpControlBarrier`, and fails with no barrier at all (run b16). Measured with only the barrier between the count and the prefix sum left out: every command came out empty, nothing was drawn and the query counted 0 (run b08). Invocation 0 can then sum the counts before the stars have added to them. That is a race: what it gives depends on how the GPU runs the group.
the counts with `atomicAdd`, the slots with `atomicAdd` on the mesh's cursor | many stars count and place at once; stage 3's check "Each star counts and takes its slot with an atomic add" looks for `OpAtomicIAdd`, and fails with plain adds (run b17). Measured: each star placed at its own number, not the next slot of its range, leaves the four checked places empty, the sky showing there, and draws the star in the corner (run b07).
`firstInstance` the sum of the counts of the meshes before it, the cursor starting there | measured: every range from slot 0, the stars of meshes 1 to 3 in the middle are not drawn, and the four-pointed one comes out white (run b06). Every range one count late passed all five stages (run b05): each command still reads the slots its own stars were written to, the amounts are the same, so the audit cannot see it, and the four checked stars were drawn. Checked only by reading it here; Lesson 93's `ValidateGeneratedDraws` reads ranges, and Lesson 107's App A shows such a mistake.
a command for every mesh, `instanceCount` its count | the draw's count is 4 whatever the [[view]] keeps; an empty command draws nothing.
== The [[view]]
kept when the distance between the centres is at most 150 plus the star's radius | measured: every star kept, the star in the corner is drawn, and the sky's vertices and triangles lamps are red (run b09).
`plant` 1: mesh 0's commands 27 vertices long | what Step 16's planted audit must catch.

@checks Stage 3 now passes, and the app runs. The sky is still night, with nothing drawn: only "The star outside the [[view]] is not drawn" passes.

@hint
Lesson 107's App A generator is the same three phases over a window. `barrier()` must be reached by every invocation of
the group, so it stands outside every `if`. `Below(4u)` gives a mesh from 0 to 3. The trap: the counts are shared
memory, which starts with nothing defined in it: set them to 0 first, before the first barrier.

@pseudo
MakeStars:
    random = CpuRandom(112)
    for i in 0 to 191: column = i % 16, row = i / 16
        x = 16 + 32 column + random.Range(-4, 4)
        y = 16 + 32 row + random.Range(-4, 4)
        radius = random.Range(7, 12); mesh = random.Below(4)
    stars 87, 88, 103, 104: (240, 176), (272, 176), (240, 208), (272, 208),
        radius 12, meshes 0 to 3; star 0: (16, 16), 12, mesh 3
    HostBuffer(stars, STORAGE, "stars")

generate.comp main:
    i = local index; if i < 4: counts[i] = 0
    barrier()
    if i < 192: s = stars[i]; kept = |s.centre - view.centre|
                    <= view.radius + s.radius
                if kept: atomicAdd(counts[s.mesh], 1)
    barrier()
    if i == 0: run = 0
        for m in 0 to 3: v = kVertexCount[m] (+ 3 if plant and m == 0)
            commands[m] = (v, counts[m], kFirstVertex[m], run)
            cursor[m] = run; run += counts[m]
        listSize = run
    barrier()
    if kept: instances[atomicAdd(cursor[mesh], 1)] = i

ExecuteIteration, after begin:
    bind generator_
    for d in 0, 1: view = kView with plant d
        bind drawSets_[d]; push view; vkCmdDispatch(cb, 1, 1, 1)

@mine

@seen

## Step 14 · The sky and the stars, drawn from the commands {think}

@job
`Telescope.hpp` and `Telescope.cpp` again, and four shaders. One more step of `Setup`, `"pictures"`: the vertex pool
of the four kinds of star, and two graphics pipelines, the sky and the stars. Each frame, after the generator, a
barrier from its writes to the draws' two reads; then, inside the rendering, the sky in its viewport, the 384 rows above
the panel; the sky's stars with one `vkCmdDrawIndirect` of its four commands; and the planted pass's, the same way, in a
small viewport in the panel's corner.

@idea
1. **The pool.** One vertex buffer of `Common::Vertex2DColour`, the four stars one after another: a star of p points
   is a fan of 2p triangles about (0, 0), its corners alternately on the unit circle and at 0.45, the first straight up,
   each vertex its mesh's colour. 24, 30, 36 and 48 vertices, from 0, 24, 54 and 90: the generator's table.
2. **One call, four commands.** `vkCmdDrawIndirect` reads four `VkDrawIndirectCommand`s from the draws buffer, at the
   offset of the commands in the block, 16 bytes apart. Each draws its mesh's vertices from the pool, once for each
   [[instance]]; [[instance]] k of a command has `gl_InstanceIndex` its `firstInstance` plus k, so the vertex shader
   reads its star at `instances[gl_InstanceIndex]` ([Lesson 93](lesson:93#step-1), Step 1).
3. **Two readers of what the shader wrote.** The indirect read of the commands, at the `DRAW_INDIRECT` stage, and the
   vertex shader's read of the list: one barrier from the compute shader's writes to both.
4. **The sky.** One triangle over the sky's viewport; its fragment shader is pushed the [[view]], and draws the night, a
   little lighter toward the [[view]]'s middle, with a rim at its edge. The stars outside the [[view]] are not drawn at all.
5. **The planted pass, small.** Its draws are real draws, so that the second query of Step 15 counts what the first
   counts: the same pipeline, its own set, a viewport of 128 by 96 at (384, 400), the panel's corner. Its stars come out
   a sixteenth of the sky's area there, each four-pointed star with its sliver.

@plan
1. `Telescope.hpp`: a private `MakePictures`; members: an optional `Buffer`, the pool, and two optional `Pipeline`s, the
   sky and the stars.
2. `Telescope.cpp`: tables of the four meshes' points, 4, 5, 6 and 8, and colours, `0x93C5FDu`, `0xFDE68Au`,
   `0xFCA5A5u`, `0xF8FAFCu`.
3. `MakePictures`: the pool, for each mesh and each of its 2p corners k, three vertices, (0, 0), corner k and corner
   k + 1, corner k at angle π k / p and radius 1 for even k, 0.45 for odd, at (r `std::sin()`, minus r `std::cos()`);
   `HostBuffer()` of it, vertex usage. The sky: a `GraphicsPipelineBuilder` of `sky.vert` and `sky.frag`, no culling,
   the target's format, a fragment push range of the size of a `View`. The stars: `star.vert` and `star.frag`, the
   vertex binding and attributes from `Common::Vertex2DColour::Layout()`, no culling, the target's format, the set
   layout.
4. `Setup`: a step `"pictures"`.
5. The shaders: `sky.vert`, the full-screen triangle; `sky.frag`, the README's sky from `gl_FragCoord` and the [[view]];
   `star.vert`, the stars and the draws `readonly`, the star at the slot `gl_InstanceIndex` of `instances`, its centre plus its
   radius times the vertex, over (256, 192), less 1; `star.frag`, the colour.
6. `ExecuteIteration`: after the dispatches, `Sync::RecordMemoryBarrier()` from the compute shader's storage writes to
   `VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT` and the vertex shader, `VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT` and storage
   read. Inside the rendering: a viewport and scissor of 512 by 384 from (0, 0); the sky, its push, `vkCmdDraw()` of 3.
   Then the stars' pipeline and the pool; for each pass, from the second on in the inset's viewport and scissor, its
   set and `vkCmdDrawIndirect()` of its draws buffer at `offsetof()` the commands, 4 commands, stride 16.

@rules
`vkCmdDrawIndirect` of 4 commands, stride 16, at the commands' offset in the block | a stride of `sizeof(VkDrawIndirectCommand)` reads them one after another, as the generator wrote them (Lesson 82).
one barrier from the generator's writes to the indirect read and to the vertex shader's storage read | both read what the shader wrote. Measured with the barrier reaching the vertex shader only: stage 4 stops, "vkCmdDrawIndirect reads indirect VkBuffer ... which was previously written by vkCmdDispatch", a `READ_AFTER_WRITE` hazard, for both draws buffers (run b14).
the star at `instances[gl_InstanceIndex]`, at its centre plus its radius times the vertex | the checks read each of the four stars in the middle at its centre: (240, 176) `93C5FD`, (272, 176) `FDE68A`, (240, 208) `FCA5A5`, (272, 208) `F8FAFC`, each within 1.
the sky in a viewport of 512 by 384; the planted pass in 128 by 96 at (384, 400) | the panel's 128 rows stay the panel's (Step 16); the star outside the [[view]] stays night at (16, 16), rgb(7, 11, 26).

@checks

@hint
Lesson 107's App A draws its shapes the same way: the pool bound as a vertex buffer, `Common::Vertex2DColour::Layout()`
giving the binding's stride and the attributes. `offsetof(Draws, commands)` is where the commands start. The trap: the
viewport is dynamic state: set the inset's viewport and scissor before the second pass, after the first.

@pseudo
MakePictures:
    for m in 0 to 3: p = kPoints[m]
        corner(k) = (r sin(pi k / p), -r cos(pi k / p)),
                    r = 1 for even k, 0.45 for odd
        for k in 0 to 2p - 1: (0, 0), corner(k), corner(k + 1)
    HostBuffer(pool, VERTEX, "pool")
    sky_ = sky.vert, sky.frag, push FRAGMENT sizeof(View)
    starsPipeline_ = star.vert, star.frag, Vertex2DColour layout, layout_

ExecuteIteration, after the dispatches:
    RecordMemoryBarrier(COMPUTE_SHADER, STORAGE_WRITE ->
        DRAW_INDIRECT | VERTEX_SHADER, INDIRECT_COMMAND_READ | STORAGE_READ)
    ... inside the rendering:
    viewport, scissor = 512 x 384 from (0, 0)
    bind sky_; push kView; vkCmdDraw(cb, 3, 1, 0, 0)
    bind starsPipeline_; bind the pool
    for d in 0, 1:
        if d is 1: viewport, scissor = 128 x 96 from (384, 400)
        bind drawSets_[d]
        vkCmdDrawIndirect(cb, draws_[d], offsetof(Draws, commands), 4, 16)

@mine

@seen

## Step 15 · The queries: what the draws did {think}

@job
`Telescope.hpp` and `Telescope.cpp` again: one more step of `Setup`, `"queries"`, a pool of two pipeline statistics
queries of three statistics each; each frame the pool reset, and each pass's `vkCmdDrawIndirect` inside its own
query; and at the start of each frame after the first, the frame before's values read back, each found by its bit, and
logged when they change. A query whose answer is not yet there is no answer, never 0. A failure to read comes back from
`ExecuteIteration` as its error.

@idea
1. **The statistics.** Input assembly vertices (bit 0), input assembly primitives (bit 1) and vertex shader
   invocations (bit 2), asked for together ([Lesson 81](lesson:81#step-3), Step 3). A query writes one value for each
   statistic asked for, in the order of their bits, so each value is found with `Profiling::StatisticIndex`
   ([Lesson 81](lesson:81#step-7), Step 7), not by its place in the app's own list.
2. **The pool.** `Profiling::QueryPool::CreateStatistics` of 2 queries ([Lesson 81](lesson:81#step-8), Step 8): query
   0 the sky's pass, query 1 the planted pass's.
3. **Reset, then begin and end around exactly one call.** `Reset` before rendering, for every query, each frame: a
   query must be reset before it is begun. Inside the rendering, `Begin` just before the pass's `vkCmdDrawIndirect` and
   `End` just after: what is counted is what is between them.
4. **Read a frame later, without waiting.** `Read` ([Lesson 81](lesson:81#step-10), Step 10) asks for each query's
   values with its availability and does not wait: at the start of frame N, frame N - 1's queries have run, because the
   framework waited for its fence. At frame 0 nothing has run, and nothing is read.

@plan
1. `Telescope.hpp`: include `Profiling/Queries.hpp`; private `MakeQueries` and `ReadStatistics`; members: two optional
   vectors of `uint64_t`, what each query measured the frame before; a string, what was last logged; an optional
   `QueryPool`.
2. `Telescope.cpp`: the flags, the three bits together, and an array of the three bits in the panel's order: vertices,
   primitives, vertex shader.
3. `MakeQueries`: `Profiling::QueryPool::CreateStatistics()` of the device, `2u` and the flags, into the member.
4. `ReadStatistics`: `Read()`, returning its error; for each query, the member cleared; a query with no values is
   skipped; else, for each of the three bits, the value at `Profiling::StatisticIndex()` of the flags and the bit. The
   line: "the sky: ", then "; planted: ", each with its three numbers; logged when it changes, "no statistics yet" when
   empty.
5. `Setup`: a step `"queries"`.
6. `ExecuteIteration`: first, for a frame above 0, `ReadStatistics()`; after beginning the command buffer,
   the pool's `Reset()`; around each pass's `vkCmdDrawIndirect`, `Begin()` and `End()` of query d.

@rules
`Reset` each frame, before rendering, before any query is begun | a query begun must be unavailable ("All queries used by the command must be unavailable", `VUID-vkCmdBeginQuery-None-00807`). Measured without it: the layer reports "query not reset" for each of the two queries, the framework's messenger lets the calls go on, and the run ends with exit code 1, so stage 4 fails (run b01).
query d begun just before pass d's `vkCmdDrawIndirect`, ended just after | measured: each query ended before its draw, both count nothing and every lamp of Step 16 is red (run b02); one query around both passes counts both, and query 1, never begun, has no answer (run b03).
each value found with `StatisticIndex` of the flags and its bit | the values come in the order of their bits (Lesson 81, Step 3). Here the three asked for are bits 0, 1 and 2, the lowest, so their places in the app's list are the same: no mistake of the order can be made with these three, and none was run.
a query with no values is no answer | `Read` gives nothing for a query not available (Lesson 81, Step 10). At frame 0 nothing is read; `RunApps` captures frame 1, which reads frame 0's: available.

@checks No check of the picture reads the counts yet: the panel that shows them is Step 16's.

@hint
`Read()` returns, for each query, an optional vector of its values: test the optional before reading the vector.
`*Profiling::StatisticIndex(kStatistics, bit)` is safe here, because every bit asked for is in the flags. The trap:
`Reset` records a command that may not be recorded inside a rendering: put it before `vkCmdBeginRendering`.

@pseudo
MakeQueries: QueryPool::CreateStatistics(Device(), 2, kStatistics)

ReadStatistics:
    read = queries_->Read(); on failure return its error
    for q in 0, 1:
        measured_[q] = none
        if read[q] has no values: continue
        m = for each bit of kAudited:
                read[q][StatisticIndex(kStatistics, bit)]
        said += (q == 0 ? "the sky: " : "; planted: ") + m's three
        measured_[q] = m
    if said != said_: LogInfo said (or "no statistics yet")

ExecuteIteration:
    if frame.Index() > 0: ReadStatistics()
    ... after begin: queries_->Reset(cb)
    ... for each pass d: queries_->Begin(cb, d)
                         vkCmdDrawIndirect(...)
                         queries_->End(cb, d)

@mine

@seen The picture is Step 14's. What shows that this step works is in the app's log, `Apps/112b/Output/RunApps/Telescope.log`: the line "the sky: 2820 vertices, 940 triangles, 2820 vertex shader invocations; planted: 2874 vertices, 958 triangles, 2874 vertex shader invocations" (the finished app's, from `renders/appvariants.out`).

## Step 16 · The audit {think}

@job
`Telescope.hpp` and `Telescope.cpp` again: the audit. Once, in `"stars"`, the CPU works out what the sky's draws
should do, from Lesson 93's reference for the stars it keeps by the same test, and logs it. Each frame, inside the
rendering and before the draws, the panel: for each query, three rows, vertices, triangles and vertex shader, each a
lamp, green when the measured value is what the audit asks for, red when not, grey with no answer; and two bars, the
expected and the measured.

@idea
1. **What the draws should do.** The CPU keeps the stars by the generator's test, and gives the list to
   `GpuDriven::GenerateInstancedDraws` ([Lesson 93](lesson:93#step-8), Step 8) with each star's mesh, the four meshes'
   ranges in the pool and `EmptyMeshes::KeepSlot`: four commands, as the generator writes. The vertices are the sum of
   each command's `vertexCount` times its `instanceCount`; the triangles, a third of that, a triangle list; the vertex
   shader, at least as many runs as vertices (Step 4).
2. **Three kinds of right answer.** Vertices and triangles are counts: exactly equal, or wrong (Lesson 53, Step 1). The
   vertex shader is a bound from below: at least. Both queries are judged against the same expected numbers, since the
   planted pass should have drawn the same.
3. **The panel, with clears.** Inside the rendering, `vkCmdClearAttachments` paints a rectangle one colour, with no
   pipeline: the panel, then each lamp, the expected bar of 150 pixels, and the measured bar over it, 8 pixels high,
   150 times measured over expected long. Equal, the bright bar ends where the dim one does; one percent more, and it
   runs 2 pixels past.

@plan
1. `Telescope.hpp`: a private `RecordPanel` of a command buffer, `const`; a member array of three
   `uint64_t`, the expected values.
2. `Telescope.cpp`: include `GpuDriven/DrawGeneration.hpp`; the panel's colours, `0x0F172Au`, `0x475569u`,
   `0x4ADE80u`, `0xEF4444u`, `0x334155u`, `0x38BDF8u`. A function `RangeOf()` of a mesh, its `GpuDriven::MeshRange`:
   6p vertices after those of the meshes before it. A function `InView()`, the generator's test. A function `Rect()`
   making a `VkClearRect`.
3. `MakeStars`, after the stars: the visible stars and every star's mesh; the four ranges;
   `GpuDriven::GenerateInstancedDraws()` with `GpuDriven::EmptyMeshes::KeepSlot`; the vertices summed over its
   commands; the three expected values; one line logged.
4. `RecordPanel`: the panel cleared; for each query q and row k, at x 192 q and y 400 plus 36 k: the lamp's colour, the
   lamp, 20 by 24 at x plus 8; the expected bar, 150 by 24 at x plus 36; and, for a measured value above 0, the
   measured bar, 8 high at y plus 8, its length `std::lround()` of 150 times the share, at most 154.
5. `ExecuteIteration`: `RecordPanel()` right after `vkCmdBeginRendering()`.

@rules
== What the draws should do
the expected vertices: the sum over the reference's commands of `vertexCount × instanceCount` | 2820 here, as the sky's query counted. Measured: each command's vertices counted once, without the [[instances]], the sky's vertices lamp is red (run b10).
the expected triangles a third of the vertices | a triangle list. Measured: as many triangles as vertices, the sky's triangles lamp is red (run b11).
vertices and triangles equal; the vertex shader at least the vertices | "at least" is the specification's word for the vertex shader, no tighter; that vertices and triangles equal the commands' is what this GPU counted, not a promise of the specification: an audit of this GPU against itself (Step 4). Measured: the vertex shader judged exactly, the planted pass's vertex shader lamp is red (run b12).
both queries judged against the sky's expected numbers | the planted pass should have drawn the same. Measured: the fault never planted, both passes alike, the planted pass's vertices and triangles lamps are green (run b13): an audit never shown a fault proves nothing.
== The panel
the lamps 20 by 24 at (192 q + 8, 400 + 36 k), `4ADE80`, `EF4444`, `475569` | the checks read each lamp's middle, at (18 + 192 q, 412 + 36 k).
the expected bar 150 by 24 at (192 q + 36, 400 + 36 k), `334155`; the measured bar 8 high at y + 8, 150 × measured / expected, rounded, at most 154, `38BDF8` | the checks read the sky's vertices bar at (184, 412), its last pixels, and (187, 412), past its end: the panel, `0F172A`. Measured: one query around both passes runs the bar on past its end (run b03).
the panel before the draws, inside the rendering | the inset of the planted pass is drawn over the panel's corner; drawn after it, the panel would cover it.

@checks

@hint
`GenerateInstancedDraws` wants the visible stars as numbers, each star's mesh, and the meshes' ranges: build the first
two in one loop over the stars, and the four ranges from `RangeOf`. `std::lround` returns a `long`: compare it with
`154l`. The trap: compare the
vertex shader with at least, and the other two exactly, in one expression keyed on the row.

@pseudo
MakeStars, after the stars:
    visible, meshOfStar = for each star: its mesh; if InView: its number
    meshes = RangeOf(0) to RangeOf(3)
    reference = GenerateInstancedDraws(visible, meshOfStar, meshes,
                                       KeepSlot)
    vertices = sum over reference.commands of vertexCount * instanceCount
    expected_ = {vertices, vertices / 3, vertices}
    LogInfo visible.size() " stars in view; expected: " ...

RecordPanel(cb):
    clear (0, 384) 512 x 128 to the panel
    for q in 0, 1, k in 0 to 2: x = 192 q; y = 400 + 36 k
        lamp = no measurement ? grey
             : (k == 2 ? m >= e : m == e) ? green : red
        clear (x + 8, y) 20 x 24 to lamp
        clear (x + 36, y) 150 x 24 to the expected bar's colour
        if m > 0: clear (x + 36, y + 8),
                  min(lround(150 m / e), 154) x 8, to the measured

ExecuteIteration, after vkCmdBeginRendering: RecordPanel(cb)

@mine

@seen

# Run it

## Step 17 · Run it {quick}

```
REM Linux: ./RunApps.sh 112
RunApps.bat 112
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU and validation
layer 1.4.357: the reference apps passed all five stages, App A 9 of 9 and App B 13 of 13 (22 November). Neither was
run on Windows, in a window, or on another GPU. On another GPU two things may differ, and neither is a mistake of
yours: which way boat 0 goes, which the band allows either way (App A shows it amber whatever the GPU decided), and the
statistics themselves, which the specification lets "various device architectures" count differently (Step 4): an
audit like App B's is measured on the GPU it audits.

Then run App A without its faults, from the course's folder, and read the picture and the log
(`Apps/112a/Output/Harbour.log`):

```
Apps\112a\Build\app.exe --frames 3                     (Linux: Apps/112a/Build/app --frames 3)
```

What it gave here (`renders/byhand.sh`, which runs the reference app so; everything it printed is in
`renders/byhand.out`):

@terminal renders/byhand.out

Without the planted faults the GPU kept the 113 boats to keep, and left boat 0, the one either way, out: no faults.
Every boat on its map is then green, grey or amber.

@box At work
A GPU-driven renderer runs checks like these in its tests and debug builds: the culling's survivors against a
reference culled on the CPU from the same scene and camera, counted, never compared by position, with a band for the
objects the rounding may decide; and the statistics of a frame against what its commands should cost, often against a
baseline measured on the same GPU, since another GPU may count differently. The test scenes hold faults on purpose, as
both apps do, because a check that has only ever seen correct work has not shown that it can see a wrong one.
@end

# Where this shows up next

- [Lesson 113](lesson:113) is testing: from the spec to a test: tests written from the valid usage rules of one
  command, with the validation layer as a second reader. Its warm-up is a fixit of this lesson.
- [Lesson 114](lesson:114) is acceleration structure basics.
