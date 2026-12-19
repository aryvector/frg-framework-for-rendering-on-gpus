lesson: 148
title: Temporal and spatial reuse
emoji: ♻️
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two apps, each run.

# Warm-up

One fixit from Lesson 147, about ten minutes. A colleague's nearest pixel puts two points left of the image onto it.
Before you open a hint, say what `int(-0.8f)` is in C++.

@fixit 147a

# Before you start

@outcome
The second half of ReSTIR: a pixel's reservoir **combined** with its **neighbours'** this frame and with **its own from
last frame**, each combine [Lesson 145](lesson:145#step-10)'s, so that one shadow ray stands for many pixels' and
frames' candidates. Measured first, with a program in plain Vulkan on Lesson 146's floor, box and 32 lights: off the
exact values, a pixel at a time, 0.168 with no reuse and 0.094 with both kinds, for the same one shadow ray a pixel a
frame; and three mistakes. Then two apps of yours on your framework, checked by `RunApps`. App A, the **carousel**: a
camera circles a floor under 1,024 coloured lights, and every pixel keeps its reservoir from frame to frame, found
again by Lesson 147's **reprojection**; three panels show no reuse, temporal reuse, and how much history each pixel
holds. App B, **sixteen neighbours**: from straight above, every pixel takes in 16 neighbours' reservoirs, chosen by
random numbers in one panel and by Lesson 144's scrambled **Sobol** set in the next, a neighbour on another [[surface]]
left out; a poster shows where the neighbours fall, and the share taken, counted a **subgroup** at a time.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A reservoir that lasts {background}

Lesson 146 chose each shadow ray's light from 8 or 32 candidates of its own (Lesson 146, Steps 1 to 4). Its
neighbours, a pixel away, were making nearly the same choice from candidates of their own; last frame, it made the same
choice from others. Lesson 145's combine lets a pixel use all of them: offer another reservoir's kept light as one
candidate standing for all it saw. The reservoirs have to outlive a dispatch for that, so they live in a storage
buffer. Part 1's shader, run by a program in plain Vulkan on Lesson 146's floor, box and 32 lights
(`renders/shaders/shader.comp`, `renders/measure148.cpp`), does it in two passes a frame:

@figure frame

Each frame is two passes, the push constants `{pass, frame}`, with a barrier after each dispatch: pass 1 reads what pass
0 wrote at the neighbours, and the next frame reads what pass 1 kept.

The buffer has three parts of 32,768 reservoirs. Part 0 holds this frame's candidates: pass 0 writes it, pass 1 reads
it, at the pixel and at its neighbours. Parts 1 and 2 hold results, and take turns: frame f's pass 1 writes part
1 + f % 2, and frame f's pass 0 reads last frame's result from the other, part 1 + (f + 1) % 2. In this shader the turns
are more than it needs: a pixel reads back only its own last result, in pass 0, and writes its new one in pass 1, after
a barrier, so one result part gives the same picture to the last pixel (measured in Step 4). Two parts are what a
renderer needs when one dispatch reads other pixels' last results while writing its own, as App A's single dispatch
does (Step 5), and what Lesson 145's `ReservoirPlan` counts by default (two buffers).

## Step 2 · Combining across pixels and frames {background}

@figure reuse

- **Temporal**, in pass 0: this frame's 8 fresh candidates combined with the same pixel's result from last frame. Its
  count is capped at 160, 20 frames' worth of 8 fresh candidates, so that old light cannot outweigh new for ever. In
  these 8 frames band C never reaches the cap (it gains 8 a frame: 64 at most). Band D, which also adds its
  neighbours' counts, does: up to 32 after frame 0, 160 after frame 1 and 672 after frame 2, so from frame 3 on its
  history is capped. Step 4 measures the cap left out.
- **Spatial**, in pass 1: combined with 3 random neighbours within 8 pixels in the pixel's own band, a neighbour whose
  [[surface]] is at another height rejected.
- **Re-weighed here**: a neighbour's light enters with weight `p_hat(here) x W x M`, its target evaluated at this pixel,
  as Lesson 145's test "Another pixel's reservoir is weighed by this pixel's target" demands, and the counts add.

Then one shadow ray, to the light the combined reservoir kept.

## Step 3 · Measured: four bands, and six seeds {background}

Part 1's shader, 8 frames of two passes; each band's mean and spread, and each band against Lesson 146's exact values,
worked out on the CPU; then six renders, the seeds shifted, each band's mean averaged (`renders/measure148.cpp`, run
by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-14

@image 148-given.png,148-nocount.png Left: as written, the last of 8 frames. Right: the combined count not summed. Bands A to D, left to right.

Off the exact values: 0.1679 with no reuse, 0.1248 spatial, 0.1057 temporal, 0.0938 both, 1.8 times closer than no reuse
with the same one shadow ray a pixel a frame. The single render's band D came out 0.2617, 1.2% above the exact 0.2586;
over six seeds every band averaged within 0.4%, and the means themselves spread by 0.0014 to 0.0027 from seed to seed,
so 0.4% is about one standard error: no bias shows. None should here. The combine used here, re-weighing a neighbour by
this pixel's target and weighing each reservoir by its count, is biased where a neighbour's target is zero for a light
this pixel's target is not: the neighbour can never offer that light. In this scene every light, at a height of 1.2 to
2.5, is above every [[surface]], at 0 or 0.55 and facing up, so every pixel's target is positive for every light. App B builds a scene where that is not so, and measures what it does (Step 6). These runs were made with validation layer
1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318); the layer reported nothing to the program's messenger,
which returns `VK_FALSE`.

## Step 4 · Measured: three mistakes, and four more changes {background}

@terminal renders/make.out 15-38

| The change | Bands B to D | What it shows |
|---|---|---|
| the combined count not summed | about 0.85 | each combine counts 1, not the other's M: W too large |
| the other's weight without p_hat here | 0.76 to 0.81 | the light weighed by the other pixel's W x M alone |
| no shadow ray | about 0.30 | every band, A too |
| neighbours on another [[surface]] not rejected | 0.2615, 0.2593, 0.2593 | no change worth a check |

The last row changes almost nothing, and not by chance: every [[surface]] in this scene faces up and sees the same 32
lights, so a neighbour on the box's top, its light re-weighed by this pixel's target, is right here anyway. Band B came
out 0.1210 off the exact values, against 0.1248 with rejection. Rejection guards against neighbours that face another
way or see other lights, which this scene does not have; App B's does.

Four more changes, each compared with the picture as written, pixel by pixel:

@terminal renders/make.out 39-73

| The change | Pixels different from as written | What it shows |
|---|---|---|
| one result part, read and written every frame | none in any band | the two parts are not needed by this shader (Step 1) |
| last frame's results read from the part this frame writes | C 7,537, D 7,778 | bands C and D 0.1322 and 0.0816: frame 1 read the fill |
| the history's count not capped | C none, D 6,700 | the cap never binds in C; in D, 0.0945 off, against 0.0938 |
| no barrier after any dispatch, synchronization validation on | none | the layer said nothing, with the barriers or without |

- **Last frame's results from the part being written**: in frame f that part last held frame f - 2's results, so the
  temporal combine reuses a history two frames old, and in frame 1 a part nothing has written yet. The program fills
  the whole buffer with the 32-bit word 31 before frame 0, so that part holds reservoirs of 31 candidates and a weight
  of almost nothing: combined in, they count 31 candidates that bring no light, and every frame after builds on them.
  Bands C and D came out 0.1322 and 0.0816.
- **No barriers**: on this GPU the picture came out the same to the last pixel, and the layer, 1.4.357, with
  synchronization validation on, did not report the missing barriers. That run did not set the layer's
  `syncval_shader_accesses_heuristic`, and without it layer 1.4.357 does not count what a shader reads and
  writes through its descriptors ([Lesson 68](lesson:68#step-4) measured it, Step 4 there). Your framework sets it: in
  App B's run with a barrier left out between two of its passes the layer reports hazards, the framework counts them,
  and the run ends with code 1 at stage 4 (Step 6, run b13). The barriers are required either way: Vulkan does not promise that a dispatch sees the one before's writes
  without them, and another GPU may overlap the two.

## Step 5 · Two apps: the carousel, and sixteen neighbours {background}

Steps 1 to 4 measured both kinds of reuse on one still floor, with a program in plain Vulkan. Now two apps of yours, on
your framework, take each kind where it gets hard: temporal reuse with a camera that [[moves]], spatial reuse in a
scene where neighbours do not see the same lights.

**App A, the carousel.** A grey floor and four white balls under 1,024 coloured point lights, hung on a sunflower
spiral, each light's colour the hue of its direction, as [Lesson 146](lesson:146#step-10)'s App A hung them (Step 10
there). The camera circles the middle of the floor, 3 degrees a frame for 6 frames, then stands still; the 16th frame is
captured. Each pixel traces with ray queries from a compute shader, and each panel spends **one shadow ray a pixel a
frame** on the light a reservoir kept: 8 fresh candidates, drawn with [Lesson 139](lesson:139#step-10)'s `PixelRng` (Step 10 there), new in
every pixel and every frame. Three panels of the same [[view]], 768 by 256: on the left the fresh reservoir alone; in
the middle the same combined with **what the same [[surface]] kept last frame**; on the right the combined count `M`, how
much history the pixel holds, dark blue for none, through magenta, to gold.

The camera turns, so the same [[surface]] is not at the same pixel as last frame. [Lesson 147](lesson:147#step-11)'s
reprojection finds it (Steps 11 to 13 there): last frame's [[view]]-projection matrix puts the point at last frame's
pixel; a point last frame could not see there, off screen or behind a ball, gets no history. The reservoirs live in
two parts, as Lesson 145's `ReservoirPlan` counts them: frame f writes one and reads the other, in one dispatch.

@figure carousel

**App B, sixteen neighbours.** A grey floor and three low blocks under 64 coloured lamps, seen from straight above,
1024 by 256. Most lamps hang lower than the blocks' tops: they light the floor, and never a top. Pass 0 makes every
pixel a reservoir of 8 fresh candidates and stores it, with the height of what the pixel sees. Pass 1, after a barrier,
combines each pixel's own reservoir with **16 neighbours'**, within 16 pixels, each neighbour's lamp re-weighed by its
target here, and a neighbour on another [[surface]] left out. The neighbours are chosen two ways: two random numbers each,
and the first 16 points of [Lesson 144](lesson:144#step-10)'s scrambled Sobol set (Step 10 there), each pixel
scrambling with seeds of its own. Four panels: no reuse, the random neighbours, the Sobol neighbours, and a poster:
where one pixel's neighbours fall, both ways, and the Sobol neighbours of 16 pixels at once; and two bars, the share of
the neighbours taken, each pixel's count summed a subgroup at a time and added by one invocation of the subgroup, as
[Lesson 62](lesson:62#step-19)'s App B counted (Step 19 there).

@figure neighbours

@image 148-reference-a.png,148-reference-b.png The two finished apps, as `RunApps` captures them: App A, 768 by 256, after 16 frames, and App B, 1024 by 256, after 2.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every run
is in `renders/appvariants.out`, with every region check's value, passing or not). Each app has seven picture checks;
App A's are read in its middle and right panels and in the left panel's grain, App B's in its second panel, beside its
middle block, and on the poster.

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 148 | no temporal reuse: last frame's reservoir never combined | stage 5, 2 of 7 | the middle panel's grain 0.1209, the left's; no history anywhere, 0.2118 |
| a02 | 148 | the left panel shaded with the combined reservoir too | stage 5, 6 of 7 | the left panel's grain 0.0717 |
| a03 | 148 | the combine counts 1 for the other reservoir, not its count | stage 5, 1 of 7 | the middle floor 0.6357 |
| a04 | 148 | the other reservoir weighed by its `W` and count alone, without its target here | stage 5, 4 of 7 | the middle floor 0.6382 |
| a05 | 148 | the history's count not capped | passes, 7 of 7 | every check's value the reference's |
| a06 | 148 | last frame's reservoirs read from the part this frame writes | stage 5, 5 of 7 | the edge that came into [[view]] 0.3579, the floor 0.4105 |
| a07 | 147 | no reprojection: last frame's reservoir at this pixel | stage 5, 5 of 7 | the floor 0.4654; the floor a ball uncovered 0.6261 |
| a08 | 147 | last frame's [[view]]-projection matrix not kept: this frame's sent | stage 5, 5 of 7 | the edge that came into [[view]] and the uncovered floor 0.6261 |
| a09 | 147 | last frame's clip position not divided by w | stage 5, 2 of 7 | nearly every pixel off screen: no history in any region checked, 0.2118 |
| a10 | 147 | no depth test | stage 5, 6 of 7 | the floor a ball uncovered 0.6261 |
| a11 | 147 | no off-screen test | stage 5, 6 of 7 | the edge that came into [[view]] 0.6261 |
| a12 | 147 | the depth test against the point's depth in this frame's [[view]] | stage 5, 6 of 7 | the floor 0.4654 |
| a13 | 139 | the frame left out of the seed | stage 5, 6 of 7 | the near floor's grain in the middle panel 0.1094 |
| a14 | 139 | one stream for every pixel: the pixel left out of the seed | stage 5, 5 of 7 | the left panel's grain 0.0093; the middle floor 0.2047 |
| a15 | 148 | no barrier at the start of the frame | passes, 7 of 7 | every check's value the reference's |
| b01 | 148 | no spatial reuse: the neighbours counted but never combined | stage 5, 5 of 7 | the second panel's grain 0.1518; beside the block 0.1869 |
| b02 | 148 | the combine counts 1 for the other reservoir, not its count | stage 5, 4 of 7 | the second panel 0.5903 |
| b03 | 148 | a neighbour weighed by its `W` and count alone, without its target here | stage 5, 5 of 7 | the second panel 0.5056, its grain 0.2824 |
| b04 | 148 | neighbours on another [[surface]] not left out | stage 5, 4 of 7 | beside the block 0.1612; the bars 0.5625 and 0.6243 |
| b05 | 148 | the pixel itself not left out of its neighbours | passes, 7 of 7 | every check's value the reference's |
| b06 | 148 | the pixel's own reservoir not combined in | passes, 7 of 7 | the second panel's grain 0.0888, 0.0870 as written |
| b07 | 144 | the Sobol set's second dimension the same as its first | stage 5, 6 of 7 | the top right cell 0.2230 |
| b08 | 144 | the Sobol points not scrambled: every pixel the same 16 neighbours | stage 5, 5 of 7 | the 16 pixels' dots 0.0898; the Sobol bar 0.5643 |
| b09 | 144 | the scramble without its two bit reversals | stage 5, 6 of 7 | the top right cell 0.3053 |
| b10 | 62 | every invocation adds its subgroup's sum | stage 5, 5 of 7 | both bars full, 0.5830 and 0.6484 |
| b11 | 62 | one invocation a subgroup adds its own count, not the subgroup's sum | stage 5, 5 of 7 | the bars 0.2445 and 0.2520 |
| b12 | 62 | the counters not filled with 0 at the start of each frame | stage 5, 5 of 7 | both bars full, 0.5830 and 0.6484 |
| b13 | 148 | no barrier between the fresh reservoirs and their reuse | stage 4 | `WRITE_AFTER_WRITE` hazards on the picture, the heights and the reservoirs |
| b14 | 62 | no barrier between the counts and the poster | stage 4 | the same three hazards |

Every topic's checks fail for its own mistakes: Lesson 148's for a01 to a04, a06, b01 to b04 and b13; Lesson 147's for
a07 to a12; Lesson 139's for a13 and a14; Lesson 144's for b07 to b09; Lesson 62's for b10 to b12 and b14. Four pass,
each said where its rule is (Steps 12 and 17):

- **a05**, the cap left out: 16 frames of 8 candidates bring a pixel's count to 128 at most, under the cap of 160.
- **a15**, no barrier at the start of the frame: the framework waits on every frame's fence, lavapipe runs work in
  order, and the layer, 1.4.357 with the framework's settings, said nothing.
- **b05** and **b06**, the pixel itself a neighbour, or its own reservoir left out: with 16 neighbours a pixel nearly
  always has others on its own [[surface]]; the second panel's grain [[moved]] from 0.0870 to 0.0888 at most.

**a06 is a race.** Its dispatch reads the part it is writing, at other pixels: whether a pixel reads a neighbour's
result of this frame or of two frames ago depends on which invocation ran first. Its values were the same in the two
runs made here (the first while choosing the checks), but nothing promises that.

**The rule for the floor beside a block** (b04) is Step 3's bias, made to show. In App B's scene a block's top sees
only the lamps above 0.5, and the floor beside it is lit mostly by lower ones. Its reservoir, offered to the floor,
counts its candidates in, but none of them could have been a low lamp: the floor's `W` divides by a count that is too
large, and the floor next to every block comes out darker. The height test leaves those neighbours out; the bars show
it too, since a neighbour left out is not counted as taken.

Step 3 said that a check of a noisy picture is a range. Both apps take a `--seed`. Each finished app, built once
against the reference framework and run as `RunApps` runs it with the seeds 1 to 10, each region check read as
`RunApps` reads it (`renders/seeds.sh`; every run is in `renders/seeds.out`, each value with its check's range):

@terminal renders/seeds.out 1-2

@terminal renders/seeds.out 11-12

Over the 10 seeds both apps passed every check, 7 of 7, each region inside its range. App A: the middle panel's near
floor's grain from 0.0645 to 0.0713 (at most 0.10), and 0.0670 to 0.0723 (at most 0.09); the left panel's from 0.1129 to
0.1198 (at least 0.10); the middle floor from 0.2333 to 0.2356 (0.21 to 0.29). Its three history checks came out the
same for every seed, 0.4701, 0.5143 and 0.6261: a count depends on where the camera was, not on the random numbers.
App B: the second panel's grain from 0.0858 to 0.0943 (at most 0.12), its floor from 0.2002 to 0.2055 (0.16 to 0.26);
the floor beside the block from 0.2091 to 0.2530 (0.195 to 0.30), the widest, since there the reuse makes neighbouring
pixels alike and a few lamps' choices [[move]] the whole region; the 16 pixels' dots from 0.1345 to 0.1398 (0.12 to
0.155); the top right cell and both bars the same for every seed, 0.2695, 0.5351 and 0.5923: one neighbour in every
square for any scramble, and bars the same length to the pixel every time.

# Part 2 · Where the code goes

## Step 7 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/148a/Source/` (new) | `main.cpp`, `Carousel.hpp`, `Carousel.cpp`, `Shaders/carousel.comp` | 8 to 13 |
| `Apps/148b/Source/` (new) | `main.cpp`, `Neighbours.hpp`, `Neighbours.cpp`, `Shaders/neighbours.comp` | 14 to 19 |

Given: each app's `README.md` (the whole assignment: what it draws, its scene and camera, its numbers, its options, its
checks) and `expected.spec` (the checks). Each README gives its shader's first lines: the set, the camera's uniform
block (App A) or the push constants (App B), and the 16-byte reservoir, Lesson 145's `GpuReservoir` written as a GLSL
struct, are the contract between the shader and its app. Each README also gives the order in which every random number
is drawn, since the checks were measured with those numbers.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Both trace with ray queries from a compute shader, as
[Lesson 146](lesson:146)'s apps did, and both port Lesson 145's reservoir to GLSL, with `CombineReservoirs` now. Each
app also uses older lessons, where it needs them:

- App A uses [Lesson 147](lesson:147) (reprojection: last frame's pixel of a point through last frame's
  [[view]]-projection matrix, the off-screen test, and the depth test, 1% of last frame's depth) and
  [Lesson 139](lesson:139) (`PixelRng`: a stream of its own for every pixel and every frame, which temporal reuse needs:
  a history must be made of other candidates than this frame's).
- App B uses [Lesson 144](lesson:144) (the Sobol set's first two dimensions, Owen-scrambled with each pixel's own
  seeds, so that every pixel's 16 neighbours are spread evenly and no two pixels' alike) and [Lesson 62](lesson:62)
  (the device asked for its subgroup operations, a sum over the subgroup in one operation, and one atomic a subgroup).

`RunApps 148` runs both apps, App A and then App B, each through the five stages; `RunApps 148a` runs only App A. Run
`RunApps.bat 148a` (Linux: `./RunApps.sh 148a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, its options, and a device that can trace {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Carousel.hpp` and `Carousel.cpp`. The class
`Apps::Carousel` declares four options of its own, `--step` (how far round the camera [[moves]] each frame, in degrees,
3), `--turns` (the frames it turns for, 6), `--candidates` (fresh candidate lights a pixel a frame, 8) and `--seed`
(mixed into every pixel's random numbers, 148); makes a device that can build acceleration structures and ask ray
queries from compute shaders; and each frame clears the whole target to one dark grey and leaves it in the layout the
framework expects. A GPU without one of the three extensions or the three features is not chosen, and a device that
cannot be made comes back from `Setup` as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **Four options, declared in the constructor.** `AddOption` names an option and the variable it is read into; the
   framework parses the command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17),
   Step 17). The step and the turns decide where the camera is in every frame, so how far every point [[moves]] on the
   picture; the candidates how many fresh lights a pixel weighs each frame; the seed which random numbers are drawn.
   `step_` is a `float`: degrees need not be whole.
3. **Three extensions, three features**, as [Lesson 146](lesson:146#step-9)'s App A (Step 9 there):
   `VK_KHR_acceleration_structure`, `VK_KHR_ray_query`, and `VK_KHR_deferred_host_operations`, which the first
   requires; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`. `RunSteps`
   ([Lesson 37](lesson:37#step-11), Step 11) runs the step and logs it if it fails.
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame: `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`, `vkCmdClearColorImage` fills it with
   a dark grey, a stand-in until Step 10 draws, and it goes on to its `FinalLayout()`. One command buffer, begun,
   recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Carousel.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Carousel`.
2. `Carousel.hpp`: the class `Carousel`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, a `float` member `step_` of `3.0f`, and three
   `uint32_t` members: `turns_` of `6u`, `candidates_` of `8u` and `seed_` of `148u`.
3. `Carousel.cpp`: the constructor passes the name `"Carousel"` and a one-line brief to
   `App`, then calls `AddOption()` four times: `"step"`, `"turns"`, `"candidates"` and `"seed"`, each into its member,
   each with a line of help.
4. `Setup`: return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`;
   `RequireExtension()` of `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`,
   `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME` and `VK_KHR_RAY_QUERY_EXTENSION_NAME`; `Require()` of
   `accelerationStructure`, `rayQuery` and `bufferDeviceAddress`, each of its own features struct; return
   `CreateDevice()` given that set, [[moved]] in.
5. `ExecuteIteration`: begin the frame's command buffer for one submission; move the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage()`; clear it with
   `vkCmdClearColorImage()` to `0.1f` in red, green and blue and `1.f` in alpha; move it on to its `FinalLayout()`;
   end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::Carousel`, derived from `FRG::Framework::App`, in `Source/Carousel.hpp` and `Source/Carousel.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the options `step` 3, `turns` 6, `candidates` 8 and `seed` 148 | the checks run with the defaults, and their ranges were measured with them; seeds 1 to 10 passed too (Step 6).
the three extensions and the three features | the app builds structures and its shader asks queries. Lesson 126 measured a device without `rayQuery`: the layer reports the shader's module and stage 4 stops (Lesson 126, Step 6, run a19).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame.

@checks The spec names no shader, so stage 3 has nothing to look for, and the grey frame is checked. Two checks pass by accident: grey has no grain at all.

@hint
Lesson 146's App A started the same way, with other options. `AddOption` takes the option's name without its dashes,
a line of help and the variable; it reads a `float` as it reads a `uint32_t`. The trap: a `DeviceFeatureSet` cannot be
copied, so make it, call its setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Carousel>(argc, argv)

Carousel(): App("Carousel", "A camera circling a floor under ...")
    AddOption("step", "How far round the camera moves ...", step_)     3.0
    AddOption("turns", "Frames the camera turns for; ...", turns_)       6
    AddOption("candidates", "Fresh candidate lights ...", candidates_)   8
    AddOption("seed", "Mixed into every pixel's ...", seed_)           148

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet; ComputeOperations()
              three RequireExtension, three Require
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    TransitionImage(target, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(target, (0.1, 0.1, 0.1, 1), the whole image)
    TransitionImage(target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen Every stage runs, and the grey frame is checked: 2 of 7. The grey is 0.1020 everywhere.

## Step 9 · The scene, and a thousand lights {quick}

@job
`Carousel.cpp` again, and the header: two steps more in `Setup`, `"scene"` and `"buffers"`. The scene: a floor and
four balls in one top-level acceleration structure, the floor custom index 0 and the balls 1 to 4, at the README's
centres and radii. The lights: 1,024 `Carousel::Light`s, 32 bytes each, made by the README's formula, in a host buffer
the shader will read as a storage buffer. A build that fails, or a mesh that `ValidateTriangles` refuses, ends `Setup`
with its error. Nothing is drawn yet: the target stays grey.

@idea
1. **The same scene as Lesson 146's App A**, made the same way ([Lesson 146](lesson:146#step-10), Step 10): two
   bottom levels, `Common::MakePlane(12, 1)` and `Common::MakeSphere(1, 48, 24)`, their vertices and indices in host
   buffers with the build-input and device-address usages; `DescribeTriangles` makes each mesh a geometry and
   `BuildBottomLevel` a structure. Five [[instances]], each a transform, a custom index and a bottom level's address, made
   by `MakeInstance`; `BuildTopLevel` makes the scene.
2. **The custom index says what a ray met.** The shader reads it back with the hit: 0 is the floor, `i` is ball `i`,
   whose centre the shader keeps beside it to find the normal. The lights are points: they are not in the scene, so a
   shadow ray that reaches one meets nothing.
3. **The lights are data, not geometry.** A sunflower spiral, each light turned from the last by the golden angle, so
   the 1,024 cover the disc of radius 3 evenly; each light's colour the hue of its angle, so the floor becomes a wheel of
   colour. Its brightness is the mean of its intensity's red, green and blue: the shader's target will weigh lights by
   it, and the checks read the picture by the same mean (Step 11 says why that matters).
4. **32 bytes a light.** In a std430 buffer a `vec3` starts on 16 bytes: position and brightness fill the first 16,
   intensity and a padding float the second. `static_assert` keeps the C++ struct at 32.

@plan
1. `Carousel.hpp`: `kLights`, `1024u`; the struct `Light`, final: `float` `position` of 3, `brightness`, `intensity`
   of 3, `padding`; the declarations of `BuildScene()` and `MakeBuffers()`; members: three optional
   `AccelerationStructure`s, `floor_`, `ball_` and `scene_`, and an optional `Buffer`, `lights_`.
2. `Carousel.cpp`: in an unnamed namespace, the `static_assert` that a `Light` is 32 bytes; `kBalls`, the README's four
   centres and radii as `glm::vec4`; `MakeLight()`, given i, the README's formula.
3. `Setup`: after `"device"`, the steps `"scene"`, which returns `BuildScene()`, and `"buffers"`, which returns
   `MakeBuffers()`.
4. `BuildScene()`: a lambda that makes one bottom level from a mesh, a name and the optional to fill: the vertices and
   the indices in host buffers, their device addresses, a `TriangleMeshDesc`; return the first problem of
   `ValidateTriangles()` as `InvalidArgument`; `DescribeTriangles()`, then `BuildBottomLevel()` with the setup pool and
   the functions, moved into the optional. Call it for the plane and the sphere; return any failure.
5. The [[instances]]: the floor with the identity transform and custom index 0; each ball the sphere scaled by its radius
   and translated to its centre, custom index 1 to 4. A refused instance is `InvalidArgument`. Return
   `BuildTopLevel()` of them, moved into `scene_`.
6. `MakeBuffers()`: the 1,024 lights from `MakeLight()`; a `HostBuffer()` of them with
   `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, named `"lights"`, moved into `lights_`; return success.

@rules
the floor custom index 0, ball i custom index i, at the README's centres and radii | the shader tells what a ray met by the custom index, and finds a ball's normal from its centre: a ball at another place is drawn with the wrong normal.
the lights by the README's formula, intensity 0.035 times the colour, brightness the mean of red, green and blue | every check's range was measured with these lights; the brightness is the target's, and Step 11's rule says why it is the mean.
a `Light` of 32 bytes | std430 starts a `vec3` on 16 bytes, so the shader reads 32 bytes a light: a struct of another size shifts every light after the first.

@checks Still the grey frame: the same two, by accident.

@hint
Lesson 146's App A built the same scene: the lambda that makes a bottom level can be copied as it is. Keep the
`HostBuffer`s of the vertices and indices alive until the build is done: `BuildBottomLevel` waits for its build, so the
lambda's own locals are enough.

@pseudo
Light: position[3], brightness, intensity[3], padding      32 bytes
kBalls = the README's 4 x (centre, radius)
MakeLight(i): the README's spiral, hue, intensity 0.035 x colour,
    brightness = (r + g + b) / 3

BuildScene:
    bottom(mesh, name, out): host buffers of vertices and indices,
        their addresses, desc; problems -> InvalidArgument
        BuildBottomLevel(DescribeTriangles(desc)) -> out
    bottom(MakePlane(12, 1), "floor"); bottom(MakeSphere(1, 48, 24), "ball")
    instances: floor (identity, 0); ball i (translate x scale, i)
    return BuildTopLevel(instances) -> scene_

MakeBuffers: lights = MakeLight(0 .. 1023)
    lights_ = HostBuffer(lights, STORAGE_BUFFER, "lights"); return Ok()

@mine

@seen Still grey, 2 of 7: the scene and the lights are made, and nothing reads them yet. They are used from Step 10 on.

## Step 10 · The picture, the camera, the pipeline, and what each ray meets {think}

@job
App A draws at last. `MakeBuffers` adds the picture, an `R8G8B8A8_UNORM` image of the target's size with storage and
transfer-source usage, and the camera's uniform buffer of one `Carousel::Camera`; a new step `"pipeline"` makes the set
layout of bindings 0 to 3, one set, the groups and the compute pipeline of `Shaders/carousel.comp`. Each frame writes
the camera's matrices, dispatches, and blits the picture onto the target. `carousel.comp`, new, traces one camera ray a
pixel of the [[view]] and draws what it met flat, in each of the three panels. A target whose width is not three times
its height, or `--candidates 0`, ends `Setup` with `InvalidArgument`.

@idea
1. **Three panels, one [[view]].** The picture is 768 by 256, three squares side by side, and every pixel of the
   left square is one invocation: it writes its own pixel in all three panels, `size` and `2 size` to the right.
   `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) of the height by the height in groups of 8 by 8 gives 32 by
   32 groups, which `ValidateDispatch` checks against the device's limits.
2. **The window's target has no storage usage.** With `--window` the target is a swapchain's image, not made for
   `imageStore` (the offscreen target is, but the app runs with both), so the shader writes an image of the app's own,
   and `vkCmdBlitImage` copies it onto the target, pixel for pixel ([Lesson 37](lesson:37#step-16), Step 16).
3. **The camera, as Lesson 147's apps sent it.** Each frame the app works out the eye on its circle, `4.6` from the
   middle and `3.2` up, `min(f, turns) x step` degrees round; `Common::Perspective` times `Common::LookAt` gives the
   [[view]]-projection matrix, and its inverse turns a pixel back into a ray. A uniform buffer, written and flushed at the
   start of the frame: one frame in flight, so last frame's work is done by then
   ([Lesson 147](lesson:147#step-9), Step 9 there). The block holds 224 bytes: three matrices, the eye, and four
   `uint`s that Steps 11 to 13 fill.
4. **The ray through a pixel's centre** is Lesson 147's: `ndc` from the pixel, the far point through the inverse
   matrix, divided by its w, the direction from the eye. `Trace` runs one ray query to its end and returns the custom
   index of what it met, or -1, and how far.

@plan
1. `Carousel.hpp`: the struct `Camera`, final: three `glm::mat4`, `viewProjection`, `inverseViewProjection` and
   `previousViewProjection`; a `glm::vec4` `eye`; four `uint32_t`, `frame`, `seed`, `candidates` and `hasHistory`.
   `MakePipeline()`; members: the optional `Image` `picture_`; `camera_` beside `lights_`; the set layout, the
   descriptor allocator, the set, the pipeline and the groups.
2. `Carousel.cpp`: `kGroup`, `8u`; the `static_assert` that a `Camera` is 224 bytes; `kRadius` `4.6f`, `kHeight`
   `3.2f`, `kFovY` `60.0f`, `kNear` `0.1f`, `kFar` `100.0f`.
3. `MakeBuffers()`, first: the width three times the height, and `candidates_` not 0, else `InvalidArgument`; the
   picture with `ImageBuilder()`. After the lights: a `HostBuffer()` of one zeroed `Camera` with
   `VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT`, named `"camera"`, into `camera_`.
4. `MakePipeline()`: the set layout, compute stage: 0 a uniform buffer, 1 a storage image, 2 an acceleration
   structure, 3 a storage buffer; the allocator, one set of one of each; allocate the set; write the camera (0, its
   size), the picture's view in `VK_IMAGE_LAYOUT_GENERAL` (1), the scene (2), the lights (3).
5. The groups: `DispatchFor()` of the height by the height in groups of `kGroup` by `kGroup`; the device's limits from
   `QueryComputeLimits()`; the first problem of `ValidateDispatch()` is `NotSupported`; log the groups, the candidates, the step and the turns. Return the
   `ComputePipelineBuilder()` of `ShaderPath()` of `"Shaders/carousel.comp"` with the set layout, built into `shade_`.
6. `ExecuteIteration`, before the command buffer: the angle, `radians()` of the smaller of the frame's index and
   `turns_`, times `step_`; the eye; `Perspective()`, its angle in radians, times `LookAt()` towards the origin; a `Camera` with the matrix,
   its `inverse()` and the eye; `Write()` it and `Flush()`, each failure returned.
7. In place of the clear: the picture from `UNDEFINED` to `GENERAL`; bind the pipeline and the set; dispatch the
   groups; the picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; one
   `VkImageBlit` of the whole picture; the target to its `FinalLayout()`.
8. `carousel.comp`: the README's first lines up to the lights' buffer; `kSky`, the albedos and `kBalls`; `Trace()`;
   the struct `Surface` with `p`, `n` and `albedo`; `Put()`, a colour clamped into the picture.
9. `main`: the pixel; `size` the picture's height; an invocation outside the [[view]] returns. The camera's ray, as
   in idea 4; nothing met is the sky in the left and middle panels and black on the right. Else the point, the normal
   (+y for the floor, from the ball's centre for a ball) and the albedo, and for now the albedo in all three panels.

@rules
the picture `R8G8B8A8_UNORM`, storage and transfer source, blitted onto the target | with `--window` the target, a swapchain image, has no storage usage (Lesson 37, Step 16), and the blit reads the picture as a transfer source: without the usage, "srcImage must have been created with the VK_IMAGE_USAGE_TRANSFER_SRC_BIT usage flag set" (`VUID-vkCmdBlitImage-srcImage-00219`, registry 1.4.357).
the set's bindings 0 to 3 as the README's shader declares them, the picture in `GENERAL` | the shader's declarations are the contract; a storage image is read and written in `GENERAL`.
the camera written and flushed before the frame's command buffer is submitted | the shader reads it during the dispatch; one frame in flight, so last frame's dispatch has finished with it.
the eye at `min(f, turns) x step` degrees, looking at the origin, `Perspective` of 60 degrees, aspect 1, near 0.1 and far 100 | every check reads where things are on the picture: they were measured with this camera.
the ray through the pixel's centre, `(pixel + 0.5) / size x 2 - 1` | Lesson 147's: without the half, every ray goes through a corner, half a pixel off.

@checks Four, all by accident: a flat picture has no grain, and the flat floor's 0.5020 falls inside the two ranges of the history panel.

@hint
Lesson 147's App A wrote the same camera block and the same ray; Lesson 146's App A the same `Trace` and the same blit.
The trap is the dispatch's size: the [[view]] is the height by the height, not the target, which is three times wider.

@pseudo
MakeBuffers: width != 3 x height or candidates 0 -> InvalidArgument
    picture_ = ImageBuilder(width x height, R8G8B8A8, STORAGE | SRC)
    ... the lights ...; camera_ = HostBuffer(one Camera{}, UNIFORM)
MakePipeline: layout 0 UBO, 1 image, 2 scene, 3 lights; one set
    groups_ = DispatchFor((h, h, 1), (8, 8, 1))
    ValidateDispatch(groups_, local, QueryComputeLimits(physical))
    shade_ = ComputePipelineBuilder("Shaders/carousel.comp", layout)
ExecuteIteration:
    angle = radians(min(index, turns) * step)
    eye = (4.6 sin, 3.2, 4.6 cos)
    vp = Perspective(radians(60), 1, 0.1, 100) * LookAt(eye, origin)
    camera = {vp, inverse(vp), eye}; Write; Flush
    picture UNDEFINED -> GENERAL; bind; dispatch groups_
    picture -> TRANSFER_SRC; target -> TRANSFER_DST; blit
    target -> FinalLayout()
carousel.comp main: pixel; size = height; outside -> return
    ndc = (pixel + 0.5) / size * 2 - 1; far = inverse * (ndc, 1, 1)
    d = normalize(far.xyz / far.w - eye); hit = Trace(eye, d, 100, t)
    none: Put sky, sky, black; return
    p, n, albedo; Put albedo in the three panels

@mine

@seen The three panels show the same [[view]], flat: the grey floor, 0.5020, its far edge against the dark sky at the top, and the four balls lighter. 4 of 7, all by accident.

## Step 11 · A fresh reservoir a frame, and one shadow ray {think}

@job
`carousel.comp`: light. Each pixel draws 8 fresh candidate lights with its own stream of random numbers, Lesson 139's
`PixelRng` in GLSL, offers them to a reservoir, Lesson 145's `UpdateReservoir` and `FinalizeReservoir` in GLSL, and
spends one shadow ray on the light it kept, weighed by `W`: in the left and the middle panels alike, for now; the right
panel is the "no history" blue. `ExecuteIteration` fills the camera block's `frame`, `seed` and `candidates`.

@idea
1. **A stream for every pixel, new every frame.** `PixelRng(x, y, size, frame + 65536 x seed)`
   ([Lesson 139](lesson:139#step-10), Step 10): the pixel's index hashed with the frame's, so no two pixels share a
   stream, and no frame repeats the last. Temporal reuse is about to combine this frame's candidates with last frame's:
   if they were the same candidates, the history would add nothing new (Step 6, run a13).
2. **Resampled importance sampling, as Lesson 146's App A** ([Lesson 146](lesson:146#step-13), Step 13): each
   candidate drawn uniformly, chance 1 / 1024, offered with the weight `target x 1024`, its target over its chance; the
   reservoir keeps one in proportion to its weight; `W = sum / (count x target kept)`.
3. **The target is the brightness the checks read.** The target is `brightness x cos(theta) / d^2`, and the brightness
   is the mean of the light's red, green and blue: the same mean the checks take of every pixel. So `contribution x W`
   has nearly the same mean of red, green and blue whichever light was kept, and the grain the checks read is the
   reservoir's, not the lights' colours. (With luminance, as Lesson 146's App A weighed, a red light kept is brighter
   to the checks than a green one of the same luminance: grain the reuse cannot remove.)
4. **One shadow ray**, from `OffsetRayOrigin(p, n)` ([Lesson 129](lesson:129#step-8), Step 8), towards the kept light,
   stopping just short of it. Seen: its contribution times `W`; hidden, or `W` 0: black.

@plan
1. `ExecuteIteration`: the camera's `frame` is the frame's index, `seed` is `seed_`, `candidates` is `candidates_`.
2. `carousel.comp`: `kPi` and `kLights`, `1024u`; `kNoHistory`, a dark blue of `0.05f`, `0.1f` and `0.4f`; `PcgHash()`, `NextUint()`,
   `NextFloat()` and `PixelRng()`, Lesson 139's in GLSL; `OffsetRayOrigin()`, Lesson 129's.
3. The struct `Reservoir`: `uint` `kept`, `float` `targetPdf`, `weightSum`, `uint` `count`, `float`
   `contributionWeight`; `UpdateReservoir()` and `FinalizeReservoir()`, Lesson 145's (the sum and the count first, then
   kept when u times the sum is below the weight; `W` 0 when the count is 0 or the target kept is 0 or below).
4. `Surface` gains `origin`; `Unshadowed()`, `Target()`, `Visible()` as Lesson 146's App A; `Shade()`, given a
   [[surface]] and a reservoir: the kept light's `Unshadowed()` times `W` when `W` is above 0 and `Visible()`, else
   black.
5. `main`, after the [[surface]]: its `origin`; `rng`, `PixelRng()` of the pixel, `size`, and the frame plus 65536
   times the seed; a reservoir of zeros; `candidates` times: k, the smaller of 1023 and the floor of `NextFloat()`
   times 1024; its target; `UpdateReservoir()` with the target times 1024, the target and the next `NextFloat()`. Then
   `FinalizeReservoir()`.
6. For now: `Shade()` of the fresh reservoir in the left and the middle panels; `kNoHistory` on the right.

@rules
`PixelRng(x, y, size, frame + 65536 x seed)`, the candidate's number then its keep test's number | the checks' ranges were measured with these numbers; and the frame in the seed: without it every frame draws the same candidates, and the history of Step 12 adds nothing new to them. Measured: "Every frame draws new candidates" fails, the near floor's grain in the middle panel 0.1094 (run a13). One stream for every pixel, the pixel left out: no grain at all, and "Without reuse the left panel stays grainy" fails, 0.0093 (run a14).
each candidate weighed by `target x 1024`, the target `brightness x max(cos(theta), 0) / d^2` | Lesson 146's RIS (Lesson 146, Step 13): its target over its chance.
the brightness the mean of red, green and blue | idea 3: the grain the checks read is then the reservoir's.
one shadow ray a panel, for the kept light, from `OffsetRayOrigin(p, n)`, tmax `|d| x (1 - 1e-4)` | Lesson 146's App A's shadow ray; one ray, so that the panels compare reuse and nothing else.

@checks

@hint
Everything here but the camera's three new numbers is Lesson 146's App A, Steps 12 and 13, in one pixel and one
sample. GLSL keeps `sample` as a word of its own: call the kept light `kept`.

@pseudo
PcgHash, NextUint, NextFloat, PixelRng: Lesson 139's
OffsetRayOrigin: Lesson 129's; UpdateReservoir, FinalizeReservoir: 145's
Unshadowed, Target, Visible: Lesson 146's App A
Shade(s, r): W > 0 and Visible(s, r.kept)
    ? Unshadowed(s, r.kept) * W : 0
main, after the surface: s.origin = OffsetRayOrigin(p, n)
    rng = PixelRng(x, y, size, frame + 65536 * seed)
    fresh = zeros
    repeat candidates: k = min(uint(NextFloat(rng) * 1024), 1023)
        t = Target(s, k); UpdateReservoir(fresh, k, t * 1024, t,
                                          NextFloat(rng))
    FinalizeReservoir(fresh)
    Put(left, Shade(s, fresh)); Put(middle, Shade(s, fresh))
    Put(right, kNoHistory)

@mine

@seen The floor is lit by the 1,024 lights, a wheel of colour with the balls' soft shadows, one shadow ray a pixel; the left and middle panels are the same, grainy, the near floor's grain 0.1209; the right panel is all the "no history" blue. 2 of 7: the left panel's grain and the floor's brightness, 0.2299. The middle panel's grain waits for Step 12.

## Step 12 · Two parts of reservoirs, and last frame's at the same pixel {think}

@job
Temporal reuse, the lesson's topic, first without reprojection. `MakeBuffers` adds the reservoirs, two parts of one
16-byte reservoir a pixel of the [[view]], as Lesson 145's `PlanReservoirBuffers` counts them, and the depths, two parts
of one `float` a pixel; both device-local storage buffers, at bindings 4 and 5. Each frame starts with a barrier.
`carousel.comp` combines the fresh reservoir with last frame's reservoir **at the same pixel**, its count cut to 20
frames' candidates, stores the result and the point's depth in this frame's part, and draws the three panels: no
reuse, temporal reuse, and the count on the history ramp. Step 13 finds last frame's pixel properly.

@idea
1. **Two parts, taking turns.** Frame f writes part `f % 2` and reads part `(f + 1) % 2`, which frame f - 1 wrote. One
   dispatch reads other pixels' last results (Step 13 reads wherever the point was) while it writes its own: with one
   part, a pixel could read a neighbour's result of this frame, or of last frame, by chance of who ran first (Step 6, run a06
   measured the like: last frame's read from the part being written). `PlanReservoirBuffers` of the [[view]] ([Lesson 145](lesson:145#step-11), Step 11) gives the two parts'
   bytes; the depths follow the same plan, 4 bytes a pixel.
2. **The combine, Lesson 145's** ([Lesson 145](lesson:145#step-10), Step 10): another reservoir's kept light offered
   as one candidate with the weight `target here x W x M`, then the counts added. The fresh reservoir goes in first, the
   same way, so everything the result stands for came in by one rule; then last frame's. `target here` is the light's
   target at this point: for the same point last frame and this, the same number, but Step 13 will bring points from
   other pixels.
3. **The cap.** A history that has stood for many frames would outweigh this frame's 8 fresh candidates for ever: its
   count is cut to 20 frames' worth, `20 x candidates`, before the combine. In 16 frames of 8 the count reaches 128 at
   most, under 160: here the cap never binds (Step 6, run a05).
4. **A barrier at the start of the frame.** Last frame's dispatch wrote the part this frame reads and read the part
   it writes. The framework waited on last frame's fence, but a fence makes work visible to the host, not to the next
   frame's commands: `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25), from the compute shader's
   storage writes to its storage reads and writes.
5. **What is stored.** The combined reservoir, Lesson 145's 16 bytes (light, sum, count, `W`; the target kept is
   worked out again when it is needed), and the point's depth in this frame's [[view]], the w of its clip position, for
   Step 13's test. The sky stores an empty reservoir and a depth of 0, which no [[surface]] matches.

@figure carousel

@plan
1. `Carousel.hpp`: `reservoirs_` and `depths_` beside `lights_` and `camera_`. `Carousel.cpp`: include
   `PathTracing/Reservoir.hpp` and `Sync/Sync.hpp`.
2. `MakeBuffers()`, after the camera: `PlanReservoirBuffers()` of the [[view]], the height by the height; a
   `BufferBuilder()` of the plan's `totalBytes`, storage usage, `MemoryUsage::DeviceLocal`, named `"reservoirs"`; then
   the depths, the plan's `buffers` times the pixels times 4 bytes, the same way, named `"depths"`; log the parts, the
   pixels and the bytes.
3. `MakePipeline()`: bindings 4 and 5, storage buffers; the allocator's storage buffers 3; write the two buffers whole.
4. `ExecuteIteration`, first thing in the command buffer: `RecordMemoryBarrier()` from
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`, `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the same stage,
   `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`.
5. `carousel.comp`: the README's struct `StoredReservoir` and the two buffers; `kCapFrames`, `20u`; `kHalfHistory` and
   `kFullHistory`; `CombineReservoirs()`: the count before; `UpdateReservoir()` with the other's light, the target here
   times its `W` times its count, the target here and u; the count, the count before plus the other's.
6. `main`: the pixels, the index, the part this frame writes and the part last frame wrote. The sky also stores an
   empty reservoir and a depth of 0 in this frame's part.
7. After the fresh reservoir: `merged`, zeros; combine the fresh one in, with its own target, and the next
   `NextFloat()`; then u, the next `NextFloat()`; for now, from frame 1 on, last frame's reservoir at this pixel, its
   count the smaller of itself and `kCapFrames` times the candidates, combined in with its light's `Target()` here and
   u. `FinalizeReservoir()`.
8. Store `merged` in this frame's part, and the w of the [[view]]-projection matrix times the point. The panels: the fresh
   reservoir left, `merged` in the middle; on the right, the count over `kCapFrames` times the candidates, clamped to 0
   to 1, on the ramp, `kNoHistory` to `kHalfHistory` for the first half, `kHalfHistory` to `kFullHistory` for the
   second.

@rules
two parts of reservoirs and of depths; frame f writes part `f % 2` and reads part `(f + 1) % 2` | one dispatch reads other pixels' results of last frame while it writes this frame's (Step 13). Measured, last frame's read from the part being written: bands of history lost, a race between invocations; "What came into [[view]] has no history yet" and "The floor finds its history" fail (run a06).
the combine's weight `target here x W x M`, then the counts added | Lesson 145's `CombineReservoirs`. Measured without the target here: the middle panel 0.6382 where 0.2351 is right; without the counts added, 0.6357 (runs a04, a03); "Reuse keeps the floor's brightness" fails.
the fresh reservoir combined first, then last frame's, each with its own u, the second drawn whether or not it is used | the README's order of numbers: the checks were measured with it.
the history's count cut to `20 x candidates` | so that old light cannot outweigh new for ever. In 16 frames of 8 it never binds: left out, every check passed and the picture came out the same (run a05). Checked only by reading it.
a barrier from the compute shader's storage writes to its storage reads and writes, first in every frame | last frame's dispatch wrote what this frame reads. Left out, every check passed and the layer, 1.4.357 with the framework's settings, said nothing (run a15): the framework waits on every frame's fence, and lavapipe runs work in order. Checked only by reading it; Vulkan promises nothing without it.
the sky's reservoir empty and its depth 0 | a pixel of the sky stores no light and no [[surface]] for next frame's test to find.

@checks

@hint
`CombineReservoirs` is Lesson 145's engine function, four lines in GLSL. The trap: `UpdateReservoir` adds 1 to the
count, and the combine must leave the count at the two counts added: save the count before you call it.

@pseudo
MakeBuffers: plan = PlanReservoirBuffers((h, h))
    reservoirs_ = BufferBuilder(plan.totalBytes, STORAGE, DeviceLocal)
    depths_ = BufferBuilder(plan.buffers * h * h * 4, ...)
MakePipeline: + bindings 4, 5; storage buffers 3; write 4 and 5
ExecuteIteration: RecordMemoryBarrier(COMPUTE, STORAGE_WRITE ->
                                      COMPUTE, STORAGE_READ | WRITE)
CombineReservoirs(inout into, other, targetHere, u):
    before = into.count
    UpdateReservoir(into, other.light,
                    targetHere * other.W * other.count, targetHere, u)
    into.count = before + other.count
main: current = (frame % 2) * size * size; previous = the other
    sky: store empty and depth 0 at current + index
    merged = zeros; CombineReservoirs(merged, fresh, fresh's target,
                                      NextFloat(rng))
    u = NextFloat(rng)
    if frame > 0: h = previous part at index
        h.count = min(h.count, 20 * candidates)
        CombineReservoirs(merged, h, Target(s, h.light), u)
    FinalizeReservoir(merged); store merged, (vp * p).w at current
    Put fresh, merged; ramp of min(count / (20 * candidates), 1)

@mine

@seen The middle panel is smoother than the left, the near floor's grain 0.0757 against 0.1209, and the right panel shows every pixel with the same history, a count of 128 of the cap's 160, 0.6261: even the edge that came into [[view]] and the floor a ball uncovered, which reused the wrong points' reservoirs. 5 of 7: those two fail until Step 13.

## Step 13 · Reprojection: the same surface, not the same pixel {think}

@job
`carousel.comp` and the app: last frame's reservoir is taken from where last frame saw this point, found through last
frame's [[view]]-projection matrix, and only when last frame could see it there: on screen, from frame 1 on, and with the
depth stored there within 1% of the point's depth in last frame's [[view]]. The app keeps each frame's matrix for the
next, and fills `previousViewProjection` and `hasHistory`.

@idea
1. **Last frame's pixel of this point** ([Lesson 147](lesson:147#step-11), Step 11 there): last frame's clip position,
   `previousViewProjection x (p, 1)`; divided by its w; the viewport transform, `x 0.5 + 0.5` and times the size; the
   floor of that is the pixel last frame saw the point in. (Lesson 147's motion vector is the same pixel reached in two
   [[moves]], the motion and back again: `floor(pixel + 0.5 + motion)` is this.)
2. **Off screen** ([Lesson 147](lesson:147#step-12), Step 12 there): on frame 0 there is no last frame, and a pixel
   outside 0 to `size` was outside last frame's picture: no history. The test comes before anything is read: the
   index of a pixel off screen is somewhere else in the buffer, or outside it.
3. **Did last frame see this point there?** ([Lesson 147](lesson:147#step-13), Step 13 there) The depth last frame
   stored at that pixel, against the point's depth in last frame's [[view]], `clip.w`: within 1% of it, last frame saw
   this [[surface]]; further, it saw something else, a ball in front, and the floor behind it has just been uncovered.
   No history then: the pixel starts again, from its 8 fresh candidates.
4. **The app keeps the matrix.** Last frame's [[view]]-projection matrix is not in this frame's anywhere: the app keeps it
   after each frame and sends it with the next; on frame 0, this frame's own. `hasHistory` is 0 on frame 0.

@plan
1. `Carousel.hpp`: a `glm::mat4` member, `previousViewProjection_`, of the identity.
2. `ExecuteIteration`: `previousViewProjection` is `viewProjection` on frame 0 and `previousViewProjection_` after;
   `hasHistory` 0 on frame 0 and 1 after; after the command buffer ends, keep `viewProjection` in
   `previousViewProjection_`.
3. `carousel.comp`, in place of Step 12's same pixel: `last`, `previousViewProjection` times the point; `from`, the
   floor of its x and y over its w, times 0.5, plus 0.5, times `size`, as an `ivec2`; u, the next `NextFloat()`.
4. If `hasHistory` is not 0 and `from` is inside 0 to `size` both ways: `at`, last frame's part plus `from`'s index; if
   the depth at `at` is within 0.01 times `last.w` of `last.w`: last frame's reservoir at `at`, its count capped, and
   combined in as in Step 12.

@rules
`floor((clip.xy / clip.w x 0.5 + 0.5) x size)` of last frame's clip position | Lesson 147's pixel of last frame (Lesson 147, Steps 11 and 12). Measured with no reprojection, the same pixel: the floor where the camera turned fastest lost its history, 0.4654 where 0.6261 is right, and the floor a ball uncovered took one, 0.6261 (run a07); without the divide by w nearly every pixel landed off screen, and the few near the middle that did not failed the depth test: no history in any region checked, 0.2118 (run a09; `renders/a09_nodiv.py` works out the last frame's geometry, in `renders/a09_nodiv.out`: 2,346 of 50,875 pixels on screen, none passing).
last frame's [[view]]-projection matrix, kept by the app | measured with this frame's sent in its place: every pixel reprojected onto itself, and the edge that came into [[view]] and the floor a ball uncovered both kept a history, 0.6261 (run a08).
no history on frame 0, nor where last frame's pixel is outside the [[view]], tested before anything is read | measured without the off-screen test: the edge that came into [[view]] read reservoirs of other rows, 0.6261 where 0.4701 is right (run a11).
the depth test against the point's depth in last frame's [[view]], `clip.w`, within 1% | measured with no depth test: the floor a ball uncovered took the ball's history, 0.6261 where 0.5143 is right (run a10); against the point's depth in this frame's [[view]]: the floor where the camera turned fastest lost its history, 0.4654 (run a12).

@checks

@hint
Lesson 147's App A had all three tests, Steps 11 to 13 there, in two passes; here they are one: the clip position, the
pixel, the off-screen test, the depth test. The trap: the depth to compare with is the w of last frame's clip
position, not this frame's.

@pseudo
ExecuteIteration:
    camera.previousViewProjection = index 0 ? vp : previous_
    camera.hasHistory = index 0 ? 0 : 1
    ... after vkEndCommandBuffer: previous_ = vp
main, in place of the same pixel:
    last = previousViewProjection * (p, 1)
    from = ivec2(floor((last.xy / last.w * 0.5 + 0.5) * size))
    u = NextFloat(rng)
    if hasHistory and from is inside 0 .. size:
        at = previous + from.y * size + from.x
        if |depths[at] - last.w| <= 0.01 * last.w:
            h = reservoirs[at]; cap h.count
            CombineReservoirs(merged, h, Target(s, h.light), u)

@mine

@seen All five stages pass, 7 of 7: App A is done. The right panel shows where the history broke while the camera turned: a stepped strip at the edges that came into [[view]], 0.4701, and crescents beside the balls, 0.5143, against 0.6261 on the floor that kept its history.

## Step 14 · App B: the app, its options, a device, and its subgroups {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Neighbours.hpp` and `Neighbours.cpp`. The class
`Apps::Neighbours` declares two options, `--candidates` (fresh candidate lamps a pixel, 8) and `--seed` (148); makes a
device that can trace, as App A's; then asks the device what its subgroups can do, and ends `Setup` with
`NotSupported` if their operations do not reach the compute stage or lack basic and arithmetic. Each frame clears the
target to a dark grey, for now.

@idea
1. **App A's start**, with two options in place of four: the class, `main`, the device with three extensions and three
   features (Step 8).
2. **A device's subgroups are a property, not a feature.** Nothing can be switched on: the device can, or cannot, sum
   over a subgroup in a compute shader. [Lesson 62](lesson:62#step-10)'s App A asked (Step 10 there):
   `VkPhysicalDeviceSubgroupProperties` chained behind `VkPhysicalDeviceProperties2` with `LinkExtensionStructs`
   ([Lesson 06](lesson:6#step-14), Step 14), one call of `vkGetPhysicalDeviceProperties2`, then its `supportedStages` and
   `supportedOperations`, the second read as `SubgroupOps::FromMask`.
3. **What App B needs**: `subgroupAdd`, an arithmetic operation, and `subgroupElect`, a basic one (Step 19). Asked in
   `Setup`, before anything is built, a device without them stops the run with a message that says why, where the
   shader would otherwise fail to build or run.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Neighbours.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Neighbours`.
2. `Neighbours.hpp`: the class `Neighbours`, final, in `Apps`, derived from `FRG::Framework::App`: a constructor, the
   two overrides, `AskSubgroups()`, and two `uint32_t` members, `candidates_` of `8u` and `seed_` of `148u`.
3. `Neighbours.cpp`: the constructor with the name `"Neighbours"` and a brief, and
   `AddOption()` for `"candidates"` and `"seed"`.
4. `Setup`: `RunSteps()` of `"device"`, as App A's, and `"subgroups"`, which returns `AskSubgroups()`.
5. `AskSubgroups()`: a `VkPhysicalDeviceSubgroupProperties` and a `VkPhysicalDeviceProperties2`, each with its
   `sType`; the second's `pNext` is `LinkExtensionStructs()` of the first; `vkGetPhysicalDeviceProperties2()` of the
   device's physical handle. If `supportedStages` lacks `VK_SHADER_STAGE_COMPUTE_BIT`, return `NotSupported`; if
   `SubgroupOps::FromMask()` of `supportedOperations` does not contain `SubgroupOp::Basic` and
   `SubgroupOp::Arithmetic`, return `NotSupported`. Log the subgroup size; return success.
6. `ExecuteIteration`: App A's grey clear (Step 8).

@rules
the class `Apps::Neighbours` in `Source/Neighbours.hpp` and `Source/Neighbours.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/`, and the README asks for these names.
the options `candidates` 8 and `seed` 148 | the checks run with the defaults; seeds 1 to 10 passed too (Step 6).
`NotSupported` when the compute stage lacks subgroup operations, or they lack basic and arithmetic | the shader calls `subgroupAdd` and `subgroupElect` (Step 19). This GPU has them; checked only by reading it.

@checks Stage 3 has nothing to look for, as in App A; the grey frame passes one check by accident, "Sixteen neighbours leave less grain": grey has no grain.

@hint
Lesson 62's App A asked for two structures of properties and three operations; App B needs one structure and two
operations. `SubgroupOps` are flags: two `SubgroupOp`s joined with `|`.

@pseudo
main(argc, argv): return Run<Apps::Neighbours>(argc, argv)
Neighbours(): App("Neighbours", "..."); AddOption candidates 8, seed 148
Setup: RunSteps("Setup", { "device": as App A's,
                           "subgroups": AskSubgroups() })
AskSubgroups:
    subgroups = VkPhysicalDeviceSubgroupProperties{sType}
    properties = VkPhysicalDeviceProperties2{sType}
    properties.pNext = LinkExtensionStructs({&subgroups})
    vkGetPhysicalDeviceProperties2(physical, &properties)
    no COMPUTE in supportedStages -> NotSupported
    FromMask(supportedOperations) lacks Basic | Arithmetic
        -> NotSupported
    log subgroupSize; return Ok()
ExecuteIteration: App A's grey clear

@mine

@seen Every stage runs, and the grey frame is checked: 1 of 7.

## Step 15 · The floor, three blocks, 64 lamps, and the buffers {quick}

@job
`Neighbours.cpp` and the header: `Setup`'s steps `"scene"` and `"buffers"`. The scene: a 4 by 4 floor and three
blocks, the unit cube scaled to each block's width, 0.5 high and depth, standing on the floor, custom indices 0 to 3.
The buffers: the picture, four times as wide as high; 64 lamps by the README's formula in a host buffer; and, one a
pixel of the [[view]], the reservoirs, 16 bytes each, and the heights, 4 bytes each, device-local storage buffers. A
target that is not four times as wide as high, or `--candidates 0`, ends `Setup` with `InvalidArgument`. The target is
still grey.

@idea
1. **The scene, as App A's**, the same lambda for a bottom level: `MakePlane(4, 1)` and `MakeCube(1)`; each block the
   cube scaled by its width, height and depth and [[moved]] up by half its height, so it stands on the floor.
2. **Lamps lower than the tops.** A lamp's height runs from 0.15 to 0.65, and a block's top is at 0.5: most lamps light
   the floor beside a block and never its top. A lamp that would stand inside a block is lifted 0.6, over it. This is
   the scene Step 4's did not have: neighbours that do not see the same lamps (Step 17).
3. **One reservoir and one height a pixel.** Pass 0 will store both; pass 1 will read them at the pixel and at 16
   neighbours. One part each: this app has no last frame. `sizeof` of Lesson 145's `PathTracing::GpuReservoir`
   ([Lesson 145](lesson:145#step-11), Step 11) is the reservoir's 16 bytes, the shader's struct's.

@plan
1. `Neighbours.hpp`: `kLamps`, `64u`; the struct `Lamp`, App A's `Light` under another name; `BuildScene()` and
   `MakeBuffers()`; members: `floor_`, `block_` and `scene_`; `picture_`; `lamps_`, `reservoirs_` and `heights_`.
2. `Neighbours.cpp`: the `static_assert` of 32 bytes; `kBlocks`, the README's three blocks as `glm::vec4`s (centre x,
   centre z, width, depth); `kBlockHeight`, `0.5f`; `Fraction()`; `MakeLamp()`, given i, the README's formula.
3. `Setup`: the steps `"scene"` and `"buffers"` after `"subgroups"`.
4. `BuildScene()`: App A's, with the plane of 4 and the cube; each block's transform the translation to its centre at
   half its height times the scale of its width, height and depth; custom indices 1 to 3.
5. `MakeBuffers()`: the width four times the height and `candidates_` not 0, else `InvalidArgument`; the picture, as
   App A's; the lamps' host buffer; a lambda that builds a device-local storage buffer of a size, with extra usage and
   a name; the reservoirs, the pixels times `sizeof()` of `GpuReservoir`, and the heights, the pixels times 4; log the
   lamps and the reservoirs.

@rules
the blocks at the README's places, 0.5 high; the lamps by the README's formula | the checks read where the blocks are, and the floor beside them, darker without the height test (Step 17), is darker because of these lamps.
one 16-byte reservoir and one `float` a pixel of the [[view]] | the shader's `StoredReservoir` is Lesson 145's `GpuReservoir`, 16 bytes, std430: a buffer of another stride reads the wrong reservoirs.

@checks Still the grey frame: the same one, by accident.

@hint
Copy App A's `BuildScene` and change its meshes and [[instances]]. `MakeCube(1)` is centred on the origin: a block that
stands on the floor is [[moved]] up by half its height.

@pseudo
kBlocks = 3 x (centre x, centre z, width, depth); kBlockHeight = 0.5
MakeLamp(i): x, z on the 8 x 8 grid, nudged; height 0.15 + 0.5 fract(..)
    + 0.6 when over a block; hue; intensity 0.15 x colour
BuildScene: App A's lambda; MakePlane(4, 1), MakeCube(1)
    floor (identity, 0); block i: translate((x, 0.25, z))
                                  * scale((width, 0.5, depth)), i + 1
MakeBuffers: width != 4 x height or candidates 0 -> InvalidArgument
    picture_; lamps_ = HostBuffer(MakeLamp(0 .. 63), STORAGE)
    storage(bytes, extra, name, out): BufferBuilder, DeviceLocal
    reservoirs_ = storage(h * h * sizeof(GpuReservoir), ...)
    heights_ = storage(h * h * 4, ...); log

@mine

@seen Still grey, 1 of 7: the scene, the lamps and the buffers are made, and nothing reads them yet. The log says `64 lamps; 65536 reservoirs of 16 bytes`.

## Step 16 · Three passes, and a fresh reservoir a pixel {think}

@job
App B draws. `MakePipeline` makes the set layout of bindings 0 to 4, the set, the groups and one compute pipeline of
`Shaders/neighbours.comp` with 16 bytes of push constants. Each frame: a barrier, the picture to `GENERAL`, then three
dispatches, passes 0, 1 and 2, each with its push constants, a barrier before passes 1 and 2; the blit. The shader's
pass 0 makes each pixel a reservoir of 8 fresh candidate lamps and stores it, with the height of what the pixel sees;
pass 1 reads them back and shades each with one shadow ray, for now the same in the first three panels; pass 2 paints
the poster's panel its background.

@idea
1. **One pipeline, three passes.** A push constant says which pass runs; each is a function of its own in the shader.
   Pass 1 reads what pass 0 wrote at other pixels, so it cannot be the same dispatch: a dispatch has no order between
   its groups. A barrier between them makes pass 0's writes visible to pass 1's reads.
2. **The barriers, and the layer's way of judging them.** Before passes 1 and 2: from the compute shader's storage
   writes to its storage reads and writes. Every pass writes the picture, and the layer, 1.4.357 with the framework's
   settings, judges a shader's accesses by the instructions it contains: one shader that can store to the reservoirs,
   the heights and the picture is a store to each in every dispatch, whichever pass runs. Measured, with either barrier
   left out the layer reported `WRITE_AFTER_WRITE` hazards on the picture, the heights and the reservoirs, and stage 4
   stopped (Step 6, runs b13 and b14). At the start of the frame, a barrier too: last frame's passes read what this
   frame's write again.
3. **Straight down.** Every pixel sees its point from above, so a ray from height 10 straight down finds it, and every
   [[surface]] faces up. Its height, `10 - t`, is all pass 1 needs of the neighbours: the floor is at 0, a top at 0.5.
4. **The fresh reservoir, as App A's**, with the lamps: 8 candidates, chance 1 / 64, each offered with `target x 64`;
   its own stream, `PixelRng(x, y, size, 2 frame + 65536 seed)`. Pass 1 will draw from the stream with `2 frame + 1`:
   the two passes never draw the same numbers.
5. **Shading reads back.** The stored reservoir has no target kept: pass 1 works it out again from the lamp, as Lesson
   145's GPU form says ([Lesson 145](lesson:145#step-11), Step 11), and spends one shadow ray.

@figure neighbours

@plan
1. `Neighbours.hpp`: the struct `Push`, final: four `uint32_t`, `pass`, `frame`, `seed` and `candidates`;
   `MakePipeline()`; the set layout, the allocator, the set, the pipeline and the groups.
2. `Neighbours.cpp`: `kGroup` and the `static_assert` of 16 bytes; `Setup`'s step `"pipeline"`.
3. `MakePipeline()`: the set layout, compute stage: 0 a storage image, 1 an acceleration structure, 2 to 4 storage
   buffers; one set of them; write the picture in `GENERAL`, the scene, the lamps, the reservoirs and the heights; the
   groups of the [[view]], checked as App A's (Step 10); a log line; the pipeline of `"Shaders/neighbours.comp"` with a push-constant range
   of `sizeof()` of `Push` for the compute stage.
4. `ExecuteIteration`, in place of the clear: `RecordMemoryBarrier()` from the compute shader's storage writes to its
   storage reads and writes; the picture to `GENERAL`; bind the pipeline and the set; for pass 0 to 2: from pass 1 on,
   the same barrier; push a `Push` of the pass, the frame's index, the seed and the candidates; dispatch. Then App A's
   transition, blit and transition.
5. `neighbours.comp`: the README's first lines but the subgroup extensions and the counts; the constants
   `kPi`, `kLamps`, `kHalfFloor`, `kAlbedo`, `kBackground`; Lesson 139's generator with `ToUnitFloat()` of its own;
   `OffsetRayOrigin()`; the reservoir's struct, `UpdateReservoir()` and `FinalizeReservoir()`; `PointAt()`, given a
   pixel, a height and the size; `Unshadowed()` and `Target()` with the normal +y; `Visible()`; `Shade()`; `Put()`.
6. `FreshReservoir()`: one ray query straight down from height 10, to 20; the height, 10 less the distance met, or 0 if it
   met nothing; the point; the candidates, as App A's with 64 lamps and its own stream; store the reservoir and the height
   at the pixel's index.
7. `Reuse()`: the pixel's height and point, its stored reservoir; a `Reservoir` of it, its target worked out again;
   for now its `Shade()` in the first three panels. `Poster()`: for now `kBackground` in the fourth.
8. `main`: the pixel; `size`; outside the [[view]] returns; pass 0, 1 or 2 calls `FreshReservoir()`, `Reuse()` or
   `Poster()`.

@rules
pass 0, a barrier, pass 1, a barrier, pass 2, each its own dispatch | pass 1 reads pass 0's reservoirs and heights at other pixels; pass 2 reads pass 1's counts (Step 19); every pass writes the picture. Measured, with the barrier before pass 1 left out, or the one before pass 2: `WRITE_AFTER_WRITE` hazards, and stage 4 stops (runs b13 and b14).
a barrier at the start of every frame | last frame's passes read the reservoirs, heights and counts this frame writes again; the framework's fence makes nothing visible to this frame's commands. Checked only by reading it: the framework waits on each frame's fence and lavapipe runs work in order.
pass 0's stream `PixelRng(x, y, size, 2 frame + 65536 seed)`, pass 1's with `2 frame + 1` | the README's numbers, with which the checks were measured; and the two passes never draw the same numbers.
each candidate weighed by `target x 64`, the target `brightness x max(cos(theta), 0) / d^2`, the normal +y | App A's RIS, with 64 lamps.

@checks

@hint
The shader is App A's in three functions. `push.pass` chooses one; `main` stays three lines. The point of a pixel is
`PointAt` of its height: pass 1 never traces down again.

@pseudo
MakePipeline: layout 0 image, 1 scene, 2 lamps, 3 reservoirs, 4 heights
    one set; groups of (h, h); shade_ with push range sizeof(Push)
ExecuteIteration: barrier; picture -> GENERAL; bind
    for pass in 0, 1, 2: if pass > 0: barrier
        push {pass, index, seed_, candidates_}; dispatch groups_
    picture -> SRC; target -> DST; blit; target -> FinalLayout()
FreshReservoir(pixel, size): query from PointAt(pixel, 10) down, 20
    height = hit ? 10 - t : 0; p = PointAt(pixel, height)
    rng = PixelRng(x, y, size, 2 * frame + 65536 * seed)
    r = zeros; 8 candidates of 64 lamps, t * 64; Finalize
    reservoirs[index] = r; heights[index] = height
Reuse(pixel, size): height, p, own = stored
    alone = own with Target(p, own.light) as its target
    Put(first, second, third panels, Shade(p, alone))
Poster(at, size): Put(fourth panel, kBackground)

@mine

@seen The first three panels show the floor and the three blocks from above, lit by the lamps through each pixel's own reservoir, one shadow ray a pixel, the same three times, grainy, 0.1518; the poster is its background. 1 of 7: the floor's brightness, 0.1819, inside its range; the grain waits for Step 17.

## Step 17 · Sixteen random neighbours, on the same surface {think}

@job
Spatial reuse, the lesson's topic. In pass 1, each pixel draws 16 random offsets of -16 to 15 pixels each way, and
combines its own reservoir and every neighbour's it takes into a new reservoir, each lamp weighed by its target at
this pixel's point, then spends one shadow ray on the lamp it kept: the second panel. A neighbour is taken only if it is
inside the [[view]], is not the pixel itself, and its height is within 0.05 of the pixel's.

@idea
1. **The neighbours' candidates are already paid for.** Pass 0 drew 8 candidates for every pixel; a neighbour's
   reservoir stands for its 8, so 16 neighbours and the pixel's own stand for up to 136, for 17 combines and no ray
   more. Neighbours are near, so their points see nearly the lamps this point sees: their choices are good choices here.
2. **Re-weighed here.** A neighbour's lamp is a sample of the neighbour's distribution; only this point's target says
   what it is worth here. `CombineReservoirs` ([Lesson 145](lesson:145#step-10), Step 10) offers it with
   `target here x W x M` and adds its count. The pixel's own reservoir goes in first, the same way.
3. **The same [[surface]].** A block's top sees only the lamps above 0.5. Its reservoir, offered to the floor beside the
   block, brings a lamp the floor can use, but its count stands for candidates that could never have been the low lamps
   the floor needs most: the floor next to a block comes out darker. The height test, the neighbour's height within
   0.05 of this one's, keeps each pixel to neighbours that saw the lamps it sees (Step 6, run b04).
4. **Their own numbers.** The offsets come first from pass 1's stream, two numbers each, `floor(u x 32) - 16`; then one
   number for each combine, in the README's order, drawn whether or not the neighbour is taken.

@plan
1. `neighbours.comp`: `kNeighbours`, `16u`; `kSameSurface`, `0.05`; `CombineReservoirs()`, as App A's.
2. `ReuseStream()`, given a pixel and the size: `PixelRng()` with `2u` times the frame plus `1u` plus 65536 times the
   seed. `Offset()`, given a point of the unit square: the floor of it times 32, less 16, as an `ivec2`.
   `RandomOffset()`, given the stream `inout`: the x number, then the y number, then `Offset()` of them.
3. `Accept()`, given the pixel, the neighbour, the height and the size: false outside 0 to `size` either way or at the
   pixel itself; else whether the neighbour's stored height is within `kSameSurface` of the height.
4. `Reuse()`, after the stored reservoir: the stream; 16 `RandomOffset()`s into an array; `byRandom`, zeros; combine
   the own reservoir in with its target here and the next number; for each of the 16: the neighbour, the next number,
   and if `Accept()`, its stored reservoir combined in with its lamp's `Target()` here. `FinalizeReservoir()`.
5. The second panel: `Shade()` of `byRandom`.

@rules
each neighbour's lamp weighed by its target at this pixel's point, then the counts added | Lesson 145's combine. Measured without the target here: the second panel 0.5056 where 0.2039 is right; without the counts added, 0.5903 (runs b03, b02); "A neighbour's lamp is weighed by its target here" fails.
a neighbour on another [[surface]] not taken: its height more than 0.05 from the pixel's | measured with every neighbour taken: the floor beside the middle block 0.1612 where 0.2319 is right, and "The floor beside a block is not darkened" fails (run b04).
the pixel's own reservoir combined first, and the pixel itself never a neighbour | its own candidates count once, by one rule. Measured with it left out, or offered again as a neighbour: every check passed (runs b06, b05): with 16 neighbours a pixel nearly always has others to combine. Checked only by reading it.
the offsets `floor(u x 32) - 16` from pass 1's stream, two numbers each, then one number a combine | the README's order; the checks were measured with it.

@checks

@hint
`Accept` is three tests, the cheap ones first. A neighbour outside the [[view]] must be refused before its height is
read: its index is another row's, or outside the buffer.

@pseudo
ReuseStream(px, size) = PixelRng(x, y, size, 2 * frame + 1 + 65536 * seed)
Offset(u) = ivec2(floor(u * 32)) - 16
RandomOffset(inout rng): x = NextFloat(rng)
    return Offset((x, NextFloat(rng)))
Accept(p, q, height, size): q outside or q == p -> false
    return |heights[q] - height| <= 0.05
Reuse, after own: rng = ReuseStream(pixel, size)
    random[k] = RandomOffset(rng) for k below 16
    byRandom = zeros
    CombineReservoirs(byRandom, own, Target(p, own.light), NextFloat(rng))
    for k below 16: q = pixel + random[k]; u = NextFloat(rng)
        if Accept(pixel, q, height, size):
            other = reservoirs[q]
            CombineReservoirs(byRandom, other, Target(p, other.light), u)
    FinalizeReservoir(byRandom); second panel: Shade(p, byRandom)

@mine

@seen The second panel is smoother, the grain 0.0868 (each step's values are in `renders/steps.out`), pools of colour round the lamps; the floor beside the middle block 0.2482. 3 of 7; the poster is still empty.

## Step 18 · Sixteen Sobol neighbours, and where they fall {think}

@job
The third panel: the same reuse with the neighbours taken from the first 16 points of Lesson 144's Sobol set, each
dimension Owen-scrambled with seeds of the pixel's own. And the poster's first three cells: the random neighbours of
the pixel (128, 128) and its Sobol neighbours, each on a 4 by 4 grid of squares coloured by how many fell in each, and
the Sobol neighbours of 16 pixels at once.

@idea
1. **Random points clump.** 16 random offsets in a 32 by 32 window leave some of its 4 by 4 squares empty and put two
   or three in others ([Lesson 144](lesson:144#step-1), Step 1). The first 16 Sobol points put exactly one in every
   square: every part of the window around the pixel gets a neighbour.
2. **Each pixel its own points.** Unscrambled, every pixel would take the same 16 offsets: the same pattern of reuse
   across the whole picture, an error that does not average away ([Lesson 144](lesson:144#step-4), Step 4). Owen's
   scramble, `OwenScramble` ([Lesson 144](lesson:144#step-10), Step 10), gives each pixel its own points and keeps them
   one to a square. The seeds: `PcgHash` of pass 1's stream's start, and `PcgHash` of that.
3. **The same rule for the window.** A point of the unit square becomes an offset as the random ones did,
   `floor(u x 32) - 16`; each dimension's 32 bits become a float by `ToUnitFloat`, the top 24 bits, as Lesson 139's.
   With 32 a power of two, `floor(u x 32)` is the fraction's top 5 bits: the Sobol set's squares are the window's
   squares exactly.
4. **The poster draws what pass 1 used.** Pass 2 makes the same offsets for the pixel (128, 128) as pass 1 did, from
   the same stream and the same seeds, and colours each square of a cell by its count: none dark red, one green, two
   or more amber, with a white dot at each neighbour.

@figure pattern

@plan
1. `neighbours.comp`: `kNone`, `kOne`, `kMany`, `kDot`; `SobolDimension0()`, `SobolDimension1()` and
   `OwenScramble()`, Lesson 144's in GLSL (`bitfieldReverse()` reverses the bits); `SobolOffset()`, given k and the
   two seeds: `Offset()` of the two scrambled dimensions, each through `ToUnitFloat()`.
2. `Reuse()`: after the random offsets, `seedX`, `PcgHash()` of `ReuseStream()` of the pixel, and `seedY`, `PcgHash()`
   of `seedX`; `bySobol` beside `byRandom`, the own reservoir combined into it after `byRandom`'s, with the next
   number; after the random neighbours' loop, the same loop over the 16 `SobolOffset()`s into `bySobol`;
   `FinalizeReservoir()` of it; the third panel its `Shade()`.
3. `PatternCell()`, given the pixel of a cell and 16 offsets: the slot, the pixel over 4; the square, the slot over 8;
   how many offsets plus 16 fall in the square; a dot when an offset plus 16 is the slot and the pixel is in the slot's
   inner 2 by 2; the colour.
4. `Poster()`: `example`, the pixel (`size` over 2, `size` over 2); the top left cell, the example's random offsets from
   its stream; the top right, its Sobol offsets; the bottom left, a dot where any of the 16 pixels' Sobol offsets, the
   pixels at 32 plus 64 times i and j, each from 0 to 3, is the slot; the rest the background.

@rules
the first 16 points of Lesson 144's set, `SobolDimension0` and `SobolDimension1`, each scrambled | 16 points of a Sobol set put one in each of 16 squares. Measured with the second dimension the first's: the points on a diagonal, the top right cell 0.2230 where every square holding one gives 0.2695, and "Sobol neighbours fill every square once" fails (run b07).
the scramble reversed in, permuted, reversed out | Lesson 144's Owen scramble: whether a bit flips depends only on the bits above it, so points that shared a square still do. Measured without the two reversals: the top right cell 0.3053, two in some squares (run b09).
each pixel's own seeds, `PcgHash` of its stream's start and `PcgHash` of that | measured unscrambled: every pixel's 16 neighbours the same, the 16 pixels' dots in one cell only 16, 0.0898 where 0.1367 is right, and "Each pixel scrambles its own points" fails (run b08).
the poster's offsets from the same stream and seeds as pass 1's, for the pixel (128, 128) | it draws what pass 1 used: every check of the cells reads them.

@checks

@hint
Lesson 144's GLSL is in its renders' shader (`SobolDimension0` is one `bitfieldReverse`). The Sobol neighbours' loop is
the random neighbours' with `SobolOffset(k, seedX, seedY)` for `random[k]`, and its own reservoir and count.

@pseudo
SobolOffset(k, sx, sy) = Offset((ToUnitFloat(OwenScramble(Dim0(k), sx)),
                                 ToUnitFloat(OwenScramble(Dim1(k), sy))))
Reuse: seedX = PcgHash(ReuseStream(pixel, size)); seedY = PcgHash(seedX)
    bySobol = zeros; combine own in after byRandom's own
    for k below 16: q = pixel + SobolOffset(k, seedX, seedY)
        u = NextFloat(rng); if Accept: combine reservoirs[q] in
    FinalizeReservoir(bySobol); third panel: Shade(p, bySobol)
PatternCell(at, offsets): slot = at / 4; square = slot / 8
    n = how many offsets + 16 fall in square
    dot if some offset + 16 == slot and at % 4 is 1 or 2 each way
    return dot ? white : n == 0 ? kNone : n == 1 ? kOne : kMany
Poster: top left PatternCell(random of (128, 128)); top right
    PatternCell(Sobol of (128, 128)); bottom left the dots of the
    Sobol offsets of the 16 pixels (32 + 64 i, 32 + 64 j)

@mine

@seen The third panel is about as smooth as the second, 0.0891 against 0.0870 in the same place; the poster shows the pixel's random neighbours, squares of none, one and two or more, and its Sobol neighbours, one in every square, green, 0.2695; and the 16 pixels' Sobol dots, 0.1367. 5 of 7: the two bars are not drawn yet.

## Step 19 · The share taken, counted a subgroup at a time {think}

@job
The poster's last cell: two bars, the share of the neighbours offered that were taken, random above and Sobol below.
Pass 1 counts each pixel's taken neighbours; `subgroupAdd` sums each count over the subgroup, and one invocation of the
subgroup, `subgroupElect`, adds the two sums to a buffer of two counters with `atomicAdd`. The app makes the counters'
buffer, binding 5, and fills it with 0 at the start of every frame, with a barrier after the fill; pass 2 reads the
counters and draws the bars.

@idea
1. **A sum over the whole picture.** 65,536 pixels each take up to 16 neighbours of each kind; the bar needs their
   total. An `atomicAdd` from every invocation would be 65,536 adds to one word; a subgroup's sum first, in one
   operation, then one add from one invocation, is 8,192 on this GPU, whose subgroups are 8 wide (the app logs `subgroups: 8 lanes`)
   ([Lesson 62](lesson:62#step-3), Steps 3 and 19 there).
2. **One invocation adds.** `subgroupAdd` gives every invocation the subgroup's sum; if every one added it, the total
   would be 8 times too large (Step 6, run b10). `subgroupElect` is true in exactly one.
3. **The counters start from 0 every frame.** Device memory keeps what the last frame left: `vkCmdFillBuffer` writes
   0 into both, and a barrier from the transfer's write to the compute shader's reads and writes orders the fill before
   pass 1's adds. The checks run 2 frames for this: without the fill, the second frame's bars hold both frames' counts.
   The frame's first barrier now also waits for last frame's pass 2, which read the counters, before the fill.
4. **The bars.** Pass 2 reads the counters after a barrier (Step 16): the share is the count over `16 x size x size`,
   each bar 112 pixels for a share of 1.

@plan
1. `Neighbours.hpp`: `counts_` beside the other buffers. `MakeBuffers()`: the counts, 2 `uint32_t`s, with the extra
   usage `VK_BUFFER_USAGE_TRANSFER_DST_BIT`, named `"counts"`.
2. `MakePipeline()`: binding 5, a storage buffer; the allocator's storage buffers 4; write the counts.
3. `ExecuteIteration`, in place of the first barrier: `RecordMemoryBarrier()` from the compute shader's storage writes
   to the transfer stage's writes and the compute shader's storage reads and writes; `vkCmdFillBuffer()` of the counts,
   offset 0, `VK_WHOLE_SIZE`, 0; `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT`'s
   `VK_ACCESS_2_TRANSFER_WRITE_BIT` to the compute shader's storage reads and writes.
4. `neighbours.comp`: the extensions `GL_KHR_shader_subgroup_basic` and `GL_KHR_shader_subgroup_arithmetic`; the
   counts' buffer; `kRandomBar` and `kSobolBar`.
5. `Reuse()`: `takenRandom` and `takenSobol`, 0, each one more for each neighbour taken, in its loop. At the end: each
   summed with `subgroupAdd()`; if `subgroupElect()`, `atomicAdd()` of the two sums to the two counters.
6. `Poster()`, the last cell: the neighbours offered, `size` times `size` times 16; the two shares; for bar b, the 24
   rows from 160 plus 40 times b, x from 136 to 247: the bar's colour where x less 136 is below the share times 112, else a
   grey of 0.2.

@rules
a subgroup's sum, then one `atomicAdd` from one invocation of the subgroup | measured with every invocation adding the sum: the bars full, 0.5830 where 0.5351 is right; with the elected invocation adding only its own count: 0.2445; "Each subgroup's count is added once" fails (runs b10, b11).
the counters filled with 0 at the start of every frame, a barrier from the transfer's write to the compute shader before pass 1 | measured without the fill: the second frame's bars full, 0.5830 (run b12). The barrier: pass 1's adds read and write what the fill wrote.
the share over `16 x size x size`, the neighbours offered | measured with neighbours on another [[surface]] taken: the Sobol bar 0.6243 where 0.5923 is right, and "Neighbours on another [[surface]] are not taken" fails (run b04): this bar counts the height test's work.

@checks

@hint
Lesson 62's App B counted the same way: one sum, one lane, one atomic. Draw the bars only in their rows and columns;
the rest of the cell stays the background.

@pseudo
MakeBuffers: counts_ = storage(2 * 4, TRANSFER_DST, "counts")
MakePipeline: + binding 5; storage buffers 4; write 5
ExecuteIteration: barrier(COMPUTE write -> TRANSFER | COMPUTE,
                          TRANSFER_WRITE | STORAGE_READ | WRITE)
    vkCmdFillBuffer(counts_, 0, VK_WHOLE_SIZE, 0)
    barrier(ALL_TRANSFER, TRANSFER_WRITE -> COMPUTE, READ | WRITE)
Reuse: takenRandom, takenSobol = 0; ++ for each neighbour taken
    a = subgroupAdd(takenRandom); b = subgroupAdd(takenSobol)
    if subgroupElect(): atomicAdd(counts[0], a); atomicAdd(counts[1], b)
Poster, last cell: offered = size * size * 16
    share = counts / offered; bar b rows 160 + 40 b .. + 23,
    x 136 .. 247: x - 136 < share * 112 ? bar colour : grey 0.2

@mine

@seen All five stages pass, 7 of 7: App B is done, and with it both apps. The bars show the share of the neighbours taken, each count summed a subgroup at a time: both 98 of their 112 pixels long, a share above 0.866 and at most 0.875, random and Sobol alike.

# Run it

## Step 20 · Run it {quick}

```
REM Linux: ./RunApps.sh 148
RunApps.bat 148
```

**Done when** all five stages pass for both apps: App A 7 of 7, App B 7 of 7. `RunApps` was run here on Linux, with
the course's GPU, lavapipe, through the app simulation (`sim/final.txt`). No window has been opened here (the machine
has no display), and the apps have not been run on Windows or on a hardware GPU.

@box At work
ReSTIR's renderers do exactly this, with more care in the combine where it matters: the history reprojected with Lesson
147's tests, as App A's; neighbours rejected by depth and normal, as App B's height test does for [[surfaces]] that all
face up; neighbour patterns from a low-discrepancy set, as App B's Sobol set; and combines weighed so that they stay
unbiased where neighbours see other lights, which App B's height test only keeps away. Lesson 149 checks the
reservoirs themselves for the values that break it.
@end

# Where this shows up next

- [Lesson 149](lesson:149) is reservoir validation.
