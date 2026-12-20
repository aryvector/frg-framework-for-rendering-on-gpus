lesson: 148
title: Temporal and spatial reuse
emoji: ♻️
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 147, about ten minutes. A colleague's nearest pixel puts two points left of the image onto it.
Before you open a hint, say what `int(-0.8f)` is in C++.

@fixit 147a

# Before you start

@outcome
The second half of ReSTIR: a pixel's reservoir **combined** with its **neighbours'** this frame and with **its own
from last frame**. Each combine is [Lesson 145](lesson:145#step-10)'s, so one shadow ray stands for the
candidates of many pixels and frames. Measured first with a program in plain Vulkan on Lesson 146's floor, box and 32
lights. Off the exact values, a pixel at a time: 0.168 with no reuse and 0.094 with both kinds, for the same one
shadow ray a pixel a frame. Then two apps of yours on your framework, checked by `RunApps`. App A, the **carousel**,
keeps every pixel's reservoir from frame to frame while its camera circles a floor under 1,024 lights. App B,
**sixteen neighbours**, has every pixel take in 16 neighbours' reservoirs, chosen at random and by a scrambled Sobol
set.

**Time:** about four hours. Ten minutes of warm-up, forty of reading with measurements, then twelve steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A reservoir that lasts {background}

**What it is for.** Lesson 146 chose each shadow ray's light from 8 or 32 candidates of the pixel's own (Lesson 146,
Steps 1 to 4), and threw them away after the frame. The pixel next to it was making nearly the same choice from
candidates of its own. Last frame, the same pixel made the same choice from others. **Reuse** lets a pixel choose from
all of them, for no shadow ray more.

**The tool is Lesson 145's combine** ([Lesson 145](lesson:145#step-10), Step 10). A reservoir is what is left of a
stream of candidates. It keeps one light, the sum of the weights offered, the count of candidates, and `W`,
the sum divided by the product of the count and the kept light's target. Lesson 145 writes the count `M` and the
target `p_hat`: `W` = sum / (`M` x `p_hat`). `CombineReservoirs(into, other, targetHere, u)` offers the other
reservoir's kept light as one candidate that stands for all the other saw: its weight is the light's target **here**,
times the other's `W`, times the other's count. Then the two counts are added. One combine, by numbers:

```
PathTracing::Reservoir mine{7u, 0.5f, 4.0f, 8u, 1.0f};     // light 7, target 0.5, sum 4, 8 candidates: W = 4 / (8 x 0.5) = 1
PathTracing::Reservoir other{3u, 0.f, 6.0f, 8u, 3.0f};     // another reservoir: light 3, 8 candidates, W 3
PathTracing::CombineReservoirs(mine, other, 0.25f, 0.9f);  // light 3's target here is 0.25: weight 0.25 x 3 x 8 = 6
PathTracing::FinalizeReservoir(mine);                      // sum 10, count 16; 0.9 x 10 is not below 6: light 7 stays, W 1.25
```

With `u` = 0.5 the test is 0.5 x 10 = 5, below 6: light 3 is kept, and `W` is 10 / (16 x 0.25) = 2.5.

**Where it sits.** To be combined later, a reservoir has to outlive its dispatch: it is stored in a storage buffer, 16
bytes a pixel, Lesson 145's `GpuReservoir` ([Lesson 145](lesson:145#step-11), Step 11). Part 1 measures both kinds of
reuse with a program in plain Vulkan on Lesson 146's floor, box and 32 lights, `renders/measure148.cpp` (its shader
holds Step 12's combine, so it is not in your copy). Each frame is two passes, the push constants `{pass, frame}`, with
a barrier after each dispatch: pass 1 reads what pass 0 wrote at the neighbours, and the next frame reads what pass 1
kept.

@figure frame

@details Deeper: the measuring program's three parts
Its buffer has three parts of 32,768 reservoirs. Part 0 holds this frame's candidates: pass 0 writes it, pass 1 reads
it, at the pixel and at its neighbours. Parts 1 and 2 hold results, and take turns. In frame f, pass 1 writes part
1 + f % 2, and pass 0 reads last frame's result from the other, part 1 + (f + 1) % 2. In this shader the turns are
more than it needs. A pixel reads back only its own last result, in pass 0, and writes its new one in pass 1, after a
barrier. So one result part gives the same picture to the last pixel (measured in Step 4). A renderer needs two parts
when one dispatch reads other pixels' last results while writing its own, as App A's single dispatch does (Step 5).
Lesson 145's `ReservoirPlan` counts them by default (two buffers).
@end

## Step 2 · Combining across pixels and frames {background}

@figure reuse

The measuring program's picture, 256 by 128, is four **bands** of 64 columns, A to D from left to right: A reuses
nothing, B reuses across pixels, C across frames, D both.

**Temporal reuse** combines this frame's fresh candidates with what the same pixel kept last frame. What a pixel has
kept over the frames is its **history**. In the measuring program it happens in pass 0: 8 fresh candidates, combined
with the pixel's result from last frame.

A history's count is **capped**: cut to 160, 20 frames' worth of 8 fresh candidates, before it is combined, so old
light cannot outweigh new for ever. In these 8 frames only band D reaches the cap, since it also adds its neighbours'
counts. By the figure's arithmetic, its result is up to 672 after frame 2, and from frame 3 on the history it reads is
cut to 160. Step 4 measures the cap left out.

**Spatial reuse** combines a pixel's reservoir with its neighbours' of the same frame. In the measuring program it
happens in pass 1: 3 random neighbours within 8 pixels in the pixel's own band, a neighbour whose [[surface]] is at
another height rejected.

Either way the other reservoir's light is **weighed again here**. It enters with the weight `p_hat(here) x W x M`, its
target evaluated at this pixel, as Lesson 145's test "Another pixel's reservoir is weighed by this pixel's target"
demands, and the counts add. Then one shadow ray, to the light the combined reservoir kept.

## Step 3 · Measured: four bands, and six seeds {background}

Part 1's shader, 8 frames of two passes. For each band, its mean brightness and its **spread**, the standard deviation
of its pixels' brightness, as a region check takes it; this page calls a region's spread its **grain**. Then each band
against Lesson 146's exact values, worked out on the CPU; then six renders, the seeds shifted, each band's mean averaged
(everything `renders/measure148.cpp` printed is in `renders/make.out`):

@terminal renders/make.out 1-14

@image 148-given.png,148-nocount.png Left: as written, the last of 8 frames. Right: the combined count not summed. Bands A to D, left to right.

Off the exact values: 0.1679 with no reuse, 0.1248 spatial, 0.1057 temporal, 0.0938 both, 1.8 times closer than no reuse
with the same one shadow ray a pixel a frame. The single render's band D came out 0.2617, 1.2% above the exact 0.2586.
Over six seeds every band's average came within 0.4% of it. One seed's band mean moves by 0.0014 to 0.0027 from seed to
seed (the six means' spread). So an average of six moves by about that over the square root of 6, 0.0006 to 0.0011
(arithmetic). Every band's average is within 0.0011 of 0.2586: no bias shows.

None should show here. The combine used here weighs a neighbour's light by this pixel's target and each reservoir by
its count. It is biased where a neighbour's target is zero for a light this pixel's target is not: the neighbour can
never offer that light. In this scene every light, at a height of 1.2 to 2.5, is above every [[surface]], at 0 or 0.55
and facing up, so every pixel's target is positive for every light. App B builds a scene where that is not so, and
measures what it does (Step 17).

These runs were made on the course's GPU, lavapipe, with the validation layer of the Vulkan SDK 1.4.357 (make.out does
not print the layer's version). The layer reported nothing to the program's messenger, which returns `VK_FALSE`
(`layer: nothing` under each run).

## Step 4 · Measured: three mistakes, and four more changes {background}

@terminal renders/make.out 15-38

| The change | Bands B to D | What it shows |
|---|---|---|
| the combined count not summed | about 0.85 | each combine counts 1, not the other's M: W too large |
| the other's weight without p_hat here | 0.76 to 0.81 | the light weighed by the other pixel's W x M alone |
| no shadow ray | about 0.30 | every band, A too |
| neighbours on another [[surface]] not rejected | 0.2615, 0.2593, 0.2593 | no change worth a check |

The last row changes almost nothing: every [[surface]] in this scene sees all 32 lights (Step 3), so a neighbour on the
box's top, its light weighed by this pixel's target, is right here anyway. Band B came out 0.1210 off the exact values,
against 0.1248 with rejection.

@details Deeper: four more changes, compared pixel by pixel
Each is compared with the picture as written:

@terminal renders/make.out 39-73

| The change | Pixels different from as written | What it shows |
|---|---|---|
| one result part, read and written every frame | none in any band | the two parts are not needed by this shader (Step 1) |
| last frame's results read from the part this frame writes | C 7,537, D 7,778 | bands C and D 0.1322 and 0.0816: frame 1 read the fill |
| the history's count not capped | C none, D 6,700 | in D, 0.0945 off, against 0.0938 |
| no barrier after any dispatch, synchronization validation on | none | the layer said nothing, with the barriers or without |

**Last frame's results from the part being written**: in frame f that part last held frame f - 2's results. So the
temporal combine reuses a history two frames old, and in frame 1 a part nothing has written yet. The program fills the
whole buffer with the 32-bit word 31 before frame 0. So that part holds reservoirs of 31 candidates and a weight of
almost nothing. Combined in, they count 31 candidates that bring no light, and every frame after builds on them.

**No barriers**: on this GPU the picture came out the same to the last pixel, and the layer, 1.4.357, with
synchronization validation on, did not report the missing barriers to the program's messenger. That run did not set the
layer's `syncval_shader_accesses_heuristic`, without which layer 1.4.357 does not count what a shader reads and writes
through its descriptors ([Lesson 68](lesson:68#step-3) measured it, Step 3 there). Your framework sets it: App B's run
b13 shows what the layer then reports (Step 16). The barriers are required either way: Vulkan does not promise that a
dispatch sees the one before's writes without them.
@end

## Step 5 · Two apps: the carousel, and sixteen neighbours {background}

Steps 1 to 4 measured both kinds of reuse on one still floor, with a program in plain Vulkan. Now two apps of yours, on
your framework, take each kind where it gets hard: temporal reuse with a camera that [[moves]], spatial reuse in a
scene where neighbours do not see the same lights.

**App A, the carousel.** A grey floor and four white balls under 1,024 coloured point lights, hung on a sunflower
spiral, each light's colour the hue of its direction, as [Lesson 146](lesson:146#step-10)'s App A hung them (Step 10
there). The camera circles the middle of the floor, 3 degrees a frame for 6 frames, then stands still; the 16th frame is
captured. Each pixel traces with ray queries from a compute shader. Each panel spends **one shadow ray a pixel a
frame** on the light a reservoir kept: 8 fresh candidates, drawn with [Lesson 139](lesson:139#step-10)'s `PixelRng`
(Step 10 there), new in every pixel and every frame. Three panels of the same [[view]], 768 by 256:

- on the left the fresh reservoir alone;
- in the middle the same combined with **what the same [[surface]] kept last frame**;
- on the right the combined count `M`, how much history the pixel holds, dark blue for none, through magenta, to gold.

The camera turns, so the same [[surface]] is not at the same pixel as last frame. [Lesson 147](lesson:147#step-11)'s
reprojection finds it (Steps 11 to 13 there): last frame's [[view]]-projection matrix puts the point at last frame's
pixel. A point last frame could not see there, off screen or behind a ball, gets no history. The reservoirs live in
two parts, as Lesson 145's `ReservoirPlan` counts them: frame f writes one and reads the other, in one dispatch.

@figure carousel

**App B, sixteen neighbours.** A grey floor and three low blocks under 64 coloured lamps, seen from straight above,
1024 by 256. Most lamps hang lower than the blocks' tops: they light the floor, and never a top. Pass 0 makes every
pixel a reservoir of 8 fresh candidates and stores it, with the height of what the pixel sees. Pass 1, after a barrier,
combines each pixel's own reservoir with **16 neighbours'**, within 16 pixels, each neighbour's lamp weighed by its
target here, and a neighbour on another [[surface]] left out. The neighbours are chosen two ways: two random numbers
each, and the first 16 points of [Lesson 144](lesson:144#step-10)'s scrambled Sobol set (Step 10 there), each pixel
scrambling with seeds of its own. Four panels: no reuse, the random neighbours, the Sobol neighbours, and a poster.
The poster shows where one pixel's neighbours fall, both ways, the Sobol neighbours of 16 pixels at once, and two
bars: the share of the neighbours taken. Each pixel's count is summed a subgroup at a time and added by one invocation
of the subgroup, as [Lesson 62](lesson:62#step-19)'s App B counted (Step 19 there).

@figure neighbours

@image 148-reference-a.png,148-reference-b.png The two finished apps, as `RunApps` captures them: App A, 768 by 256, after 16 frames, and App B, 1024 by 256, after 2.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]]
framework and the validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what
each run printed is in `renders/appvariants.out`, with every region check's value, passing or not. Each app has seven
checks of its picture. App A's are read in its middle and right panels and in the left panel's grain; App B's in its
second panel, beside its middle block, and on the poster. Of the 29 runs, a mistake shows in one of two ways:

- **Stage 5** fails some of the seven checks, and names them (23 runs).
- **Stage 4** ends with code 1: the layer reported hazards, and the framework counted them (runs b13 and b14).

One run, a07: App A with no reprojection, last frame's reservoir read at the same pixel:

@terminal renders/appvariants.out 128-143

Four runs pass every check:

- a05, the cap left out, and a15, no barrier at the start of the frame (Step 12 says why);
- b05 and b06, the pixel itself taken as a neighbour or its own reservoir left out (Step 17).

**Run a06 is a race.** Its dispatch reads the part it is writing, at other pixels: whether a pixel reads another
pixel's result of this frame or of two frames ago depends on which invocation ran first. Its values differ from run to
run: the floor that should find its history read 0.4216 in the run kept here and 0.4181 in the run before it
(`renders/appvariants-a06-earlier.out`).

**The floor beside a block** (run b04) is Step 3's bias, made to show: Step 17 works one such pixel by numbers.

Step 3 said that a check of a noisy picture is a range. Both apps take a `--seed`. Each finished app was run as
`RunApps` runs it with the seeds 1 to 10, each region check read as `RunApps` reads it (every run is in
`renders/seeds.out`, each value with its check's range):

@terminal renders/seeds.out 1-2

@terminal renders/seeds.out 11-12

Over the 10 seeds both apps passed every check, 7 of 7. App A's three history checks came out the same for every seed,
0.4701, 0.5143 and 0.6261: a count depends only on where the camera was. So did App B's top right cell and both bars,
0.2695, 0.5351 and 0.5923: one neighbour in every square for any scramble, and bars the same length to the pixel every
time.

@details Deeper: every run, by lesson, and each check's values over the seeds
The lesson is the one each mistake belongs to: this lesson's (148), or an older one the apps use. A run named a..
changes App A, b.. App B.

| Run | Lesson | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 148 | no temporal reuse: last frame's reservoir never combined | stage 5, 2 of 7 | the middle panel's grain 0.1209, the left's; no history anywhere, 0.2118 |
| a02 | 148 | the left panel shaded with the combined reservoir too | stage 5, 6 of 7 | the left panel's grain 0.0717 |
| a03 | 148 | the combine counts 1 for the other reservoir, not its count | stage 5, 1 of 7 | the middle floor 0.6357 |
| a04 | 148 | the other reservoir weighed by its `W` and count alone, without its target here | stage 5, 4 of 7 | the middle floor 0.6382 |
| a05 | 148 | the history's count not capped | passes, 7 of 7 | every check's value the app's |
| a06 | 148 | last frame's reservoirs read from the part this frame writes | stage 5, 5 of 7 | a race: in the kept run the edge that came into [[view]] 0.3579, the floor 0.4216 |
| a07 | 147 | no reprojection: last frame's reservoir at this pixel | stage 5, 5 of 7 | the floor 0.4654; the floor a ball uncovered 0.6261 |
| a08 | 147 | last frame's [[view]]-projection matrix not kept: this frame's sent | stage 5, 5 of 7 | the edge that came into [[view]] and the uncovered floor 0.6261 |
| a09 | 147 | last frame's clip position not divided by w | stage 5, 2 of 7 | nearly every pixel off screen: no history in any region checked, 0.2118 |
| a10 | 147 | no depth test | stage 5, 6 of 7 | the floor a ball uncovered 0.6261 |
| a11 | 147 | no off-screen test | stage 5, 6 of 7 | the edge that came into [[view]] 0.6261 |
| a12 | 147 | the depth test against the point's depth in this frame's [[view]] | stage 5, 6 of 7 | the floor 0.4654 |
| a13 | 139 | the frame left out of the seed | stage 5, 6 of 7 | the near floor's grain in the middle panel 0.1094 |
| a14 | 139 | one stream for every pixel: the pixel left out of the seed | stage 5, 5 of 7 | the left panel's grain 0.0093; the middle floor 0.2047 |
| a15 | 148 | no barrier at the start of the frame | passes, 7 of 7 | every check's value the app's |

| Run | Lesson | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| b01 | 148 | no spatial reuse: the neighbours counted but never combined | stage 5, 5 of 7 | the second panel's grain 0.1518; beside the block 0.1869 |
| b02 | 148 | the combine counts 1 for the other reservoir, not its count | stage 5, 4 of 7 | the second panel 0.5903 |
| b03 | 148 | a neighbour weighed by its `W` and count alone, without its target here | stage 5, 5 of 7 | the second panel 0.5056, its grain 0.2824 |
| b04 | 148 | neighbours on another [[surface]] not left out | stage 5, 4 of 7 | beside the block 0.1612; the bars 0.5625 and 0.6243 |
| b05 | 148 | the pixel itself not left out of its neighbours | passes, 7 of 7 | every check's value the app's |
| b06 | 148 | the pixel's own reservoir not combined in | passes, 7 of 7 | the second panel's grain 0.0888, 0.0870 as written |
| b07 | 144 | the Sobol set's second dimension the same as its first | stage 5, 6 of 7 | the top right cell 0.2230 |
| b08 | 144 | the Sobol points not scrambled: every pixel the same 16 neighbours | stage 5, 5 of 7 | the 16 pixels' dots 0.0898; the Sobol bar 0.5643 |
| b09 | 144 | the scramble without its two bit reversals | stage 5, 6 of 7 | the top right cell 0.3053 |
| b10 | 62 | every invocation adds its subgroup's sum | stage 5, 5 of 7 | both bars full, 0.5830 and 0.6484 |
| b11 | 62 | one invocation a subgroup adds its own count, not the subgroup's sum | stage 5, 5 of 7 | the bars 0.2445 and 0.2520 |
| b12 | 62 | the counters not filled with 0 at the start of each frame | stage 5, 5 of 7 | both bars full, 0.5830 and 0.6484 |
| b13 | 148 | no barrier between the fresh reservoirs and their reuse | stage 4 | `WRITE_AFTER_WRITE` hazards on the picture, the heights and the reservoirs |
| b14 | 62 | no barrier between the counts and the poster | stage 4 | the same three hazards |

Over the seeds 1 to 10 (`renders/seeds.out`), App A:

- the grain of the middle panel's near floor from 0.0645 to 0.0713 (at most 0.10), and 0.0670 to 0.0723 (at most
  0.09);
- the left panel's grain from 0.1129 to 0.1198 (at least 0.10);
- the middle floor from 0.2333 to 0.2356 (0.21 to 0.29).

App B:

- the second panel's grain from 0.0858 to 0.0943 (at most 0.12), its floor from 0.2002 to 0.2055 (0.16 to 0.26);
- the floor beside the block from 0.2091 to 0.2530 (0.195 to 0.30), the widest, since there the reuse makes
  neighbouring pixels alike and a few lamps' choices [[move]] the whole region;
- the 16 pixels' dots from 0.1345 to 0.1398 (0.12 to 0.155).
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, four files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/148a/Source/` (new) | `main.cpp`, `Carousel.hpp`, `Carousel.cpp`, `Shaders/carousel.comp` | 8 to 13 |
| `Apps/148b/Source/` (new) | `main.cpp`, `Neighbours.hpp`, `Neighbours.cpp`, `Shaders/neighbours.comp` | 14 to 19 |

Given: each app's `README.md`, the whole assignment (what it draws, its scene and camera, its numbers, its options,
its checks), and `expected.spec` (the checks). Each README gives its shader's first lines. They are the contract
between the shader and its app: the set, the camera's uniform block (App A) or the push constants (App B), and the
16-byte reservoir, Lesson 145's `GpuReservoir` as a GLSL struct. Each README also gives the order in which
every random number is drawn, since the checks were measured with those numbers.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Both trace with ray queries from a compute shader, as
[Lesson 146](lesson:146)'s apps did, and both port Lesson 145's reservoir to GLSL, with `CombineReservoirs` now. The
older lessons each app also uses are named in Step 5.

The page works every step's numbers on the CPU, in C++ with the course's engine, before you write the shader that
works them on the GPU. The pixel a step follows is the same one from step to step: (40, 210) of App A's [[view]] and
(128, 128) of App B's.

`RunApps.bat 148` runs both apps, App A and then App B, each through the five stages of [Lesson 56](lesson:56#step-6),
Step 6; `RunApps.bat 148a` runs only App A. Run `RunApps.bat 148a` before writing anything; its first line names the
compiler it builds with, cl of MSVC 19.51:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, its options, and a device that can trace {quick sim=8}

App A's first form runs. It has four options of its own, a device that can build acceleration structures and ask ray
queries, and a frame that clears the whole target to a dark grey until Step 10 draws:

```
VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                           // the stand-in until Step 10 draws
VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
float step = 3.0f;                                                         // --step: the degrees the camera turns a frame
uint32_t turns = 6u, candidates = 8u, seed = 148u;                         // --turns, --candidates and --seed
float stops = step * static_cast<float>(turns);                            // 18 degrees round: where the camera stops
double seen = Seen(glm::vec3{grey.float32[0], grey.float32[1], grey.float32[2]});  // 0.1020: each byte 26 of 255
```

`Seen(colour)` is this page's own helper, from here to the last step. It gives a colour as a region check reads
it back from the 8-bit picture: each channel rounded to its byte, the mean of the three bytes over 255.

**The contract.** The constructor declares `--step` (3), `--turns` (6), `--candidates` (8) and `--seed` (148); `Setup`
runs `"device"`, Lesson 146's device. Each frame clears `whole` to `grey` and leaves the target in `FinalLayout()`.

`AddOption` names an option without its dashes, a line of help and the member it is read into; the framework parses the
command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17), Step 17). The step is a `float`:
degrees need not be whole.

The device is the one Lesson 146's App A made with `CreateDevice` ([Lesson 146](lesson:146#step-9), Step 9):

- a `DeviceFeatureSet` with `ComputeOperations()`;
- the extensions `VK_KHR_acceleration_structure` for the structures, `VK_KHR_ray_query` for the queries, and
  `VK_KHR_deferred_host_operations`, which the first requires;
- the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`, since a build reads its
  inputs by address.

The target is in `UNDEFINED` at the start of every frame. It is transitioned ([Lesson 26](lesson:26#step-14), Step 14)
to `TRANSFER_DST_OPTIMAL`, the layout a clear writes in, and after the clear to `FinalLayout()`, the layout the
framework captures it from.

@details Deeper: what the options decide, a device that cannot be made, and the clear's rule
The step and the turns decide where the camera is in every frame, so how far every point [[moves]] on the picture. The
candidates are the fresh lights a pixel weighs each frame. The seed is mixed into every pixel's random numbers, so
that a run can be repeated exactly, or with other numbers (Step 6).

A GPU without one of the extensions or features is not chosen. A device that cannot be made comes back from `Setup` as
an error, which the framework logs before it ends the run with code 1 ([Lesson 37](lesson:37#step-21), Step 21). Lesson
126 measured a device without `rayQuery`: the layer reports at the shader's module and stage 4 stops
([Lesson 126](lesson:126#step-6), Step 6, its run a19).

The clear's rule: "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or
VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`).
@end

**Also required.** The class `Apps::Carousel`, final, in `Source/Carousel.hpp` and `Source/Carousel.cpp`, `main.cpp`
only running it (the README's names; `RunApps` builds every `.cpp` of `Source/`). One `Submit` a frame. No run here
changed them, so they are checked only by reading.

**Write** `main.cpp`, `Carousel.hpp` and `Carousel.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen Every stage runs: the spec names no shader function, so stage 3 has nothing to look for, and the grey frame is checked. 2 of 7, both by accident: grey has no grain, and two checks ask for little grain. The grey reads 0.1020 everywhere (`renders/steps.out` has every step's values).

## Step 9 · The scene, and a thousand lights {quick sim=9}

`Setup` gains two steps. `"scene"` builds what the rays will meet: a floor and four balls in one top-level
acceleration structure. `"buffers"` makes the 1,024 lights, as data the shader will read. `MakeLight(i)` is the
README's formula; the first two lights, and ball 1 as its transform takes the unit ball:

```
Light first = MakeLight(0u);    // at (0.0663, 1, 0), 0.0663 from the middle: hue 0, red; intensity (0.035, 0, 0)
float brightness = first.brightness;   // 0.01167: (0.035 + 0 + 0) / 3
Light second = MakeLight(1u);   // turned 137.5 degrees, 0.1148 out: at (-0.0847, 1.4529, 0.0776); (0, 0.035, 0.0102)
size_t bytes = sizeof(Light);   // 32: position and brightness fill the first 16, intensity and a padding float the second
glm::mat4 ball = glm::scale(glm::translate(glm::mat4{1.f}, glm::vec3{-1.3f, 0.45f, 0.3f}), glm::vec3{0.45f});  // ball 1
glm::vec4 top = ball * glm::vec4{0.f, 1.f, 0.f, 1.f};    // (-1.3, 0.9, 0.3): the unit ball's top, scaled, then lifted
glm::vec4 foot = ball * glm::vec4{0.f, -1.f, 0.f, 1.f};  // (-1.3, 0, 0.3): the ball stands on the floor
```

The lights hang on a sunflower spiral: light i is `3 sqrt((i + 0.5) / 1024)` from the middle, turned from the last by
the golden angle, 2.39996 radians. So the 1,024 cover the disc of radius 3 evenly, at heights of 1 to 1.6. Each
light's colour is the hue of its angle, so the floor becomes a wheel of colour; its intensity is 0.035 times the
colour. Its **brightness** is the mean of the intensity's red, green and blue: Step 11's target weighs lights by it.

**The contract.** `"scene"` builds one top level: the floor, `Common::MakePlane(12, 1)`, custom index 0, and ball i,
`Common::MakeSphere(1, 48, 24)` scaled and [[moved]], custom index i. `"buffers"` puts the lights in a storage buffer.

Each mesh is built as Lesson 146's App A built its own ([Lesson 146](lesson:146#step-10), Step 10):

- its vertices and indices in two `HostBuffer`s with the build-input and device-address usages;
- a `TriangleMeshDesc` of their addresses and counts;
- `ValidateTriangles`; `DescribeTriangles`; `BuildBottomLevel`.

`MakeInstance` makes each record from a transform,
a custom index and a bottom level's address, and `BuildTopLevel` makes the scene.

@details Deeper: the custom index, the lights, and a light's 32 bytes
The custom index is how the shader learns what a ray met: 0 is the floor, i is ball i, whose centre the shader keeps
beside it to find the normal. The lights are points: they are not in the scene, so a shadow ray that reaches one meets
nothing. In a std430 buffer a `vec3` starts on a multiple of 16 bytes, so the shader reads 32 bytes a light: the
position and the brightness, then the intensity and a float of padding.
@end

@byhand
Q: The scale and the translation swapped, `glm::translate(glm::scale(one, radius), centre)`. Where is ball 1's top?
A: (-0.585, 0.6525, 0.135): the centre is scaled by 0.45 too. A product acts on a point from the right, so the scale must be the right-hand matrix. No run here measured it.
Q: A `Light` of 28 bytes, the padding float left out?
A: Light 1 would be read 4 bytes early, and every light after it further off. A `static_assert` that a `Light` is 32 bytes stops the build first. No run here measured the picture.

**Also required.** `kLights` is 1,024; the lights' buffer is a host buffer named `"lights"`. Ball i is scaled by its
radius and [[moved]] to its centre; the balls' centres and radii are the README's: every check reads where things are on
the picture. A mesh `ValidateTriangles` finds a problem in, or a record `MakeInstance` refuses, returns
`InvalidArgument`; a failed build returns as it was. No run here took those paths or changed the constants, so they are
checked only by reading.

**Write** the steps `"scene"` and `"buffers"`, a private `BuildScene()` and `MakeBuffers()`, the struct `Light`,
`MakeLight`, the README's balls as constants, and the members that keep the three structures and the lights.

@details Need a reminder? static_assert
`static_assert(condition, "message")` is checked while the program is compiled: if the condition is false the build
stops with the message. `static_assert(sizeof(int) == 4, "int is 4 bytes")` costs nothing when the program runs.
@end

@mine

@seen Still grey, 2 of 7: the scene and the lights are made, and nothing reads them yet. They are used from Step 10 on.

## Step 10 · The picture, the camera, the pipeline, and what each ray meets {think sim=10}

App A draws at last: a picture of its own, the camera in a uniform buffer, a compute pipeline, and a shader that
traces one ray a pixel and stores what it met, flat. Pixel (40, 210) in the frame the checks read, frame 15:

```
float angle = glm::radians(std::min(15.f, 6.f) * 3.0f);                    // frame 15: 18 degrees, it stopped after 6 turns
glm::vec3 eye{4.6f * std::sin(angle), 3.2f, 4.6f * std::cos(angle)};       // (1.4215, 3.2, 4.3749)
glm::mat4 viewProjection = Common::Perspective(glm::radians(60.0f), 1.0f, 0.1f, 100.0f) * Common::LookAt(eye, glm::vec3{0.f});
glm::vec2 ndc = (glm::vec2{40.f, 210.f} + 0.5f) / 256.f * 2.f - 1.f;       // (-0.6836, 0.6445): pixel (40, 210)'s centre
glm::vec4 far = glm::inverse(viewProjection) * glm::vec4{ndc, 1.f, 1.f};   // a point of the far plane, its w 0.0100
glm::vec3 d = glm::normalize(glm::vec3(far) / far.w - eye);                // (-0.4952, -0.7705, -0.4014): the pixel's ray
float t = -eye.y / d.y;                                                    // 4.1532: where the ray meets the floor, y = 0
glm::vec3 p = eye + t * d;                                                 // (-0.6352, 0, 2.7077): what the pixel shows
float depth = (viewProjection * glm::vec4{p, 1.f}).w;                      // 3.6507: the point's depth, kept for Step 13
Pipelines::DispatchSize groups = Pipelines::DispatchFor({256u, 256u, 1u}, {8u, 8u, 1u});   // 32 x 32 x 1
double flat = Seen(glm::vec3{0.5f});                                       // 0.5020: the floor's albedo as a check reads it
```

**The contract.** A new step `"pipeline"` makes the compute pipeline of `Shaders/carousel.comp`, which stores the albedo
of what each pixel's ray met in all three panels; each frame writes the camera, dispatches, and blits onto the target.

`"buffers"` first refuses a target whose width is not three times its height, and `--candidates 0`, with
`InvalidArgument`. Then it makes the picture, `R8G8B8A8_UNORM`, the target's size, with storage and transfer-source
usage, and the camera's uniform buffer of one `Carousel::Camera`.

**Three panels, one [[view]].** The picture is 768 by 256, three squares side by side. Every pixel of the left square
is one invocation: it writes its own pixel in all three panels, at x, x + 256 and x + 512. So the dispatch covers the
height by the height: `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) gives 32 by 32 groups of 8 by 8.
`ValidateDispatch` checks them against the device's limits, a problem returned as `NotSupported`.

**The camera and the ray** are Lesson 147's ([Lesson 147](lesson:147#step-9), Step 9 there). The [[view]]-projection
matrix, its inverse and the eye are in a uniform buffer, the README's block of 224 bytes, written and flushed before
the frame's command buffer is submitted. The ray goes from the eye to the pixel's centre on the far plane, found
through the inverse matrix and divided by its w. The shader's `Trace` runs one ray query to its end, as Lesson 146's
App A did, and returns the custom index of what the ray met, or -1, and how far.

@details Deeper: why a picture of the app's own, and why one camera buffer is enough
With `--window` the target is a swapchain's image, which has no storage usage ([Lesson 37](lesson:37#step-16), Step 16),
so a shader cannot store to it. The shader writes the app's picture, in `GENERAL`, and `vkCmdBlitImage` copies it onto
the target, pixel for pixel. One frame is in flight, so last frame's dispatch has finished with the camera's buffer by
the time it is written again. The block holds three matrices, the eye, and four `uint`s that Steps 11 to 13 fill.
@end

@byhand
Q: The half left out: `pixel / size x 2 - 1`. Pixel (40, 210)'s `ndc`?
A: (-0.6875, 0.6406): the pixel's corner, not its centre. Every ray is half a pixel off. No run here measured it: checked only by reading.
Q: The groups made for the whole target, 768 by 256?
A: 96 by 32, three times the work. The shader returns at once for an invocation outside the left square, so the picture is the same. Checked only by reading.
Q: The picture made without transfer-source usage?
A: Not measured here. The blit's rule is "srcImage must have been created with the VK_IMAGE_USAGE_TRANSFER_SRC_BIT usage flag set" (`VUID-vkCmdBlitImage-srcImage-00219`).

**Also required.** The set's bindings as the README's shader declares them: 0 the camera, 1 the picture, 2 the scene,
3 the lights. Each frame the picture goes from `UNDEFINED` to `GENERAL`, then to `TRANSFER_SRC_OPTIMAL`; the target
from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, then to `FinalLayout()`. The eye is 4.6 from the middle and 3.2 up, turned
`min(frame, turns) x step` degrees, looking at the origin; `Common::Perspective` of 60 degrees, aspect 1, near 0.1 and
far 100. In the shader: nothing met is the sky in the left and middle panels and black on the right; the floor's
albedo is 0.5 and a ball's 0.8. The app logs `32 x 32 groups of 8 x 8; 8 fresh candidates a pixel a frame; 3 degrees a
frame for 6 frames`. Only the picture checks these.

**Write** the struct `Camera`, the picture and the camera's buffer in `MakeBuffers()`, a private `MakePipeline()` and
its step, the frame, and `carousel.comp`: the README's first lines, `Trace`, and `main`.

@nudge
The [[view]] is the height by the height. How wide is the target, and which of the two does the dispatch cover?

@nudge
After the inverse matrix the far point's w is 0.01, not 1. What must happen before it is a point you can subtract the
eye from?

@mine

@seen The three panels show the same [[view]], flat: the grey floor, 0.5020, its far edge against the dark sky at the top, and the four balls lighter. 4 of 7, all by accident: a flat picture has no grain, and the flat floor's 0.5020 falls inside two of the history panel's three ranges.

## Step 11 · A fresh reservoir a frame, and one shadow ray {think sim=11}

`carousel.comp` again: light. The shader ports three lessons to GLSL, and the app sends three numbers in the camera
block: `frame`, `seed` and `candidates`.

- **A stream of random numbers for every pixel, new every frame**: Lesson 139's `PcgHash`, `NextUint` and `NextFloat`
  ([Lesson 139](lesson:139#step-9), Step 9), and `PixelRng(x, y, width, seed)`, which hashes the pixel's index with a
  seed ([Lesson 139](lesson:139#step-10), Step 10). The seed here is `frame + 65536 x seed`.
- **A reservoir**: Lesson 145's. `UpdateReservoir(reservoir, candidate, weight, target, u)` adds the weight to the sum
  and 1 to the count, and keeps the candidate when `u` times the new sum is below the weight. `FinalizeReservoir` sets
  `W` to sum / (count x the kept target), or to 0 when nothing was kept.
- **Resampling**, as Lesson 146's App A did it ([Lesson 146](lesson:146#step-13), Step 13): each candidate is one of
  the 1,024 lights, drawn with the same chance, 1 / 1024. It is offered with the weight `target x 1024`, its target
  over its chance. The target of a light at a point is `brightness x max(cos(theta), 0) / d^2`.

Step 10's pixel. `See(frame, x, y)` is this page's helper for Step 10's ray: the point a pixel shows in a frame, with
its normal and albedo. `Target(s, k)` is light k's target at it:

```
Surface s = See(15u, 40, 210);                               // Step 10's point: the floor at (-0.6352, 0, 2.7077)
uint32_t seed = 15u + 65536u * 148u;                         // 9699343: frame 15 and the option's 148
PathTracing::Rng rng = PathTracing::PixelRng(40u, 210u, 256u, seed);   // this pixel's stream in this frame
float first = PathTracing::NextFloat(rng);                   // 0.8396
uint32_t k = std::min(uint32_t(first * 1024.f), 1023u);      // light 859, at (2.1310, 1.2640, 1.7359)
float target = Target(s, k);                                 // 0.000749: brightness 0.01928 x cosine 0.3959 / 10.194
PathTracing::Reservoir reservoir{};
float u = PathTracing::NextFloat(rng);
PathTracing::UpdateReservoir(reservoir, k, target * 1024.f, target, u);   // weight 0.7668; the first candidate is always kept
for (uint32_t m = 1u; m < 8u; ++m)                           // seven more: lights 902, 33, 644, 421, 117, 522 and 77
{
    k = std::min(uint32_t(PathTracing::NextFloat(rng) * 1024.f), 1023u);
    target = Target(s, k);
    u = PathTracing::NextFloat(rng);
    PathTracing::UpdateReservoir(reservoir, k, target * 1024.f, target, u);
}
PathTracing::FinalizeReservoir(reservoir);                       // light 77, target 0.001159, sum 6.0175, count 8: W 648.9
float brought = 0.5f / glm::pi<float>() * reservoir.targetPdf * reservoir.contributionWeight;   // 0.1197: albedo / pi x sum / count
```

**The contract.** Each pixel that meets a [[surface]] fills a reservoir of zeros with `candidates` lights and finalizes
it. The left and middle panels store the kept light's contribution times `W`, black if its shadow ray is stopped.

**The shadow ray** starts at `OffsetRayOrigin(p, n)` ([Lesson 129](lesson:129#step-8), Step 8): the point [[moved]]
off its [[surface]] so the ray does not meet what it starts on. It stops just short of the light, at `|d| x (1 -
1e-4)`.

@details Deeper: why the checks see only the reservoir's grain, and a shadow ray a panel
**The target is the brightness the checks read.** A region check takes the mean of red, green and blue of every pixel.
The target is made with the same mean, the light's brightness. So `contribution x W` has the mean `brought` whichever
light was kept: the albedo over pi, times the sum over the count. The grain the checks read is then the reservoir's,
not the lights' colours: the grain that reuse can remove.

Each panel spends a shadow ray of its own, so that the panels compare reuse and nothing else.
@end

@byhand
Q: The first candidate's keep test draws `u` = 0.99. Is it kept?
A: Yes. The sum is its own weight, and `u` times the sum is below the weight for every `u` below 1.
Q: The frame left out of the seed. What does this step's picture show, and what does the finished app's?
A: This step's picture looks right: one frame's candidates are as good as another's. In the finished app every frame draws the same candidates, and the history adds nothing new to them. The near floor's grain in the middle panel is 0.1094, and "Every frame draws new candidates" fails (run a13, 6 of 7).
Q: One stream for every pixel, the pixel left out of the seed?
A: Every pixel keeps the same light: no grain at all. The left panel's grain is 0.0093, and "Without reuse the left panel stays grainy" fails (run a14, 5 of 7).

**Also required.** The README's order of numbers, each candidate's number followed by the number of its keep test: the
checks' ranges were measured with it. The right panel is `kNoHistory`, a dark blue of (0.05, 0.1, 0.4). `kLights` is
1,024 in the shader too. GLSL keeps `sample` as a word of its own, so the shader's reservoir needs another name for the
light it kept.

**Write** the three numbers in `ExecuteIteration`, and in `carousel.comp`:

- Lesson 139's four functions and Lesson 129's `OffsetRayOrigin`;
- the struct `Reservoir` with `UpdateReservoir` and `FinalizeReservoir`;
- `Target`, the unshadowed contribution of a light, the shadow ray, `Shade`;
- in `main`, the fresh reservoir and the three panels.

@nudge
`UpdateReservoir` needs a number of its own for every candidate. In which order does the README draw the two?

@nudge
`W` is 0 for a reservoir that kept nothing. What must `Shade` return then, before it traces anything?

@mine

@seen The floor is lit by the 1,024 lights, a wheel of colour with the balls' soft shadows, one shadow ray a pixel. The left and middle panels are the same, grainy, the near floor's grain 0.1209; the right panel is all the "no history" blue, 0.1843. 2 of 7: the left panel's grain and the floor's brightness, 0.2299. The middle panel's grain waits for Step 12.

## Step 12 · Two parts of reservoirs, and last frame's at the same pixel {think sim=12}

Temporal reuse, the lesson's first topic, without reprojection yet: each pixel combines its fresh reservoir with the
one **the same pixel** stored last frame. Step 13 finds last frame's pixel properly.

**The maths, whole.** A pixel's result starts from zeros and takes two combines (Step 1). First the fresh
reservoir, with its own target: its weight, `target x W x count`, is its own sum, so nothing is lost. Then, from frame
1 on, the history: last frame's stored reservoir, its count cut to `20 x candidates` first, its kept light's target
worked out **at this frame's point**. Each combine has a number of its own, the second drawn whether or not it is
used. Then `FinalizeReservoir`.

What is stored is the 16 bytes of Lesson 145's `GpuReservoir`: the light, the sum, the count and `W`. The target is
left behind, and worked out again where it is needed. The middle panel shades the result. The right panel shows its
count over the cap, 0 to 1, on a ramp: `kNoHistory` to magenta, (0.7, 0.15, 0.55), over the first half, magenta to
gold, (1, 0.85, 0.35), over the second.

Pixel (40, 210) in frame 1, the first frame with a history. `Fresh(s, rng)` is Step 11's eight candidates;
`StoredAt(frame, x, y, false)` is what this step's app stores at a pixel in a frame; `FromStored(stored)` reads the 16
bytes back as a reservoir; `Ramp(count)` is the right panel's colour:

```
StoredA last = StoredAt(0u, 40, 210, false);        // what frame 0 stored here: light 598, sum 14.387, count 8, W 503.84
Surface s = See(1u, 40, 210);                       // frame 1 at the same pixel: the floor at (-1.3144, 0, 2.4510)
PathTracing::Rng rng = PathTracing::PixelRng(40u, 210u, 256u, 1u + 65536u * 148u);
PathTracing::Reservoir fresh = Fresh(s, rng);       // frame 1's eight: light 51, target 0.001331, sum 3.0519, W 286.5
PathTracing::Reservoir result{};
float u = PathTracing::NextFloat(rng);              // 0.9730
PathTracing::CombineReservoirs(result, fresh, fresh.targetPdf, u);   // weight 0.001331 x 286.5 x 8 = 3.0519: its own sum
u = PathTracing::NextFloat(rng);                    // 0.7289
PathTracing::Reservoir history = FromStored(last.r);
history.count = std::min(history.count, 20u * 8u);  // 8: far under the cap of 160
float here = Target(s, history.sample);             // 0.003095: light 598's target at this frame's point
PathTracing::CombineReservoirs(result, history, here, u);   // weight 0.003095 x 503.84 x 8 = 12.474; sum 15.526
PathTracing::FinalizeReservoir(result);             // 0.7289 x 15.526 = 11.32, below 12.474: light 598 kept; count 16; W 313.6
glm::vec3 colour = Ramp(128u);                      // 16 frames later: 128 of 160 is 0.8, on the ramp (0.88, 0.57, 0.43)
double seen = Seen(colour);                         // 0.6261: bytes 224, 145 and 110
```

The camera turned between the two frames, so frame 0's reservoir at this pixel was made at another point,
(-1.4408, 0, 2.3789), where light 598's target was 0.003569. Here it is 0.003095, and that is the number its weight
takes.

@question 137.96 0.05
**Standing still.** In frame 15 the camera has stood still for 9 frames. Frame 14 stored light 522 at this pixel, with
a count of 120 and a `W` of 522.52; light 522's target at frame 15's point is 0.0022003. The history's weight?
@hint
`target here x W x count`.
@worked
`0.0022003 x 522.52 x 120 = 137.96`. It is the sum frame 14 stored: where the point is the same, the target here is
the target there, and a history comes in with exactly its own sum.
@end

@question 128 0
**The count.** Every frame adds 8 fresh candidates to what the pixel held. What count does frame 15, the 16th frame,
store?
@hint
Frame 0 stores 8.
@worked
`16 x 8 = 128`, under the cap of 160: in this run the cap never cuts anything.
@end

@question 168 0
**The cap.** The camera stands still for a hundred frames. What count does a pixel store in frame 90?
@hint
The history goes in as at most 160; then the fresh candidates are added.
@worked
`min(count, 160) + 8 = 168`, in every frame from frame 20 on. The 8 fresh candidates stay 4.8% of the result, however
long the history.
@end

@question 0.4654 0.0005
**Half way.** A pixel holds a count of 80. What does a check read in the right panel?
@hint
80 of 160 is the ramp's middle colour, (0.7, 0.15, 0.55): bytes 178, 38 and 140.
@worked
`(178 + 38 + 140) / (3 x 255) = 0.4654`. A pixel that lost its history while the camera turned and has gathered 8 a
frame since reads so; Step 13 meets it.
@end

**The app's side.** The reservoirs live in two parts that take turns, and the depths Step 13 needs follow the same
plan:

```
PathTracing::ReservoirPlan plan = PathTracing::PlanReservoirBuffers({256u, 256u});  // 2 buffers of 1048576 bytes: 2097152
uint32_t pixels = 256u * 256u;                      // 65536 reservoirs a part, 16 bytes each
uint32_t current = (15u % 2u) * pixels;             // 65536: frame 15 writes the second part
uint32_t previous = ((15u + 1u) % 2u) * pixels;     // 0: and reads the first, which frame 14 wrote
uint32_t index = 210u * 256u + 40u;                 // 53800: pixel (40, 210)'s place in either part
uint32_t depthBytes = plan.buffers * pixels * 4u;   // 524288: the depths, two parts of one float a pixel
```

`PlanReservoirBuffers` is Lesson 145's ([Lesson 145](lesson:145#step-11), Step 11). Each frame starts with a barrier
from the compute shader's storage writes to its storage reads and writes, `RecordMemoryBarrier`
([Lesson 26](lesson:26#step-25), Step 25): last frame's dispatch wrote the part this frame reads.

@details Deeper: why two parts, and why a barrier after the fence
Two parts, because one dispatch will read other pixels' results of last frame while it writes this frame's (Step 13).
With one part, a pixel could read another pixel's result of this frame or of last frame, by chance of who ran first
(run a06, Step 6). The framework waits on last frame's fence, but by the specification a fence makes work visible to
the host, not to the next frame's commands. No run here shows the difference (the By-hand question on the barrier,
below).
@end

**Write** in the app: the reservoirs, `totalBytes` of the plan, and the depths, both device-local storage buffers, at
bindings 4 and 5; the log line `2 parts of 65536 reservoirs, 2097152 bytes`; the barrier, first in every frame's
command buffer. In `carousel.comp`:

- the README's `StoredReservoir` and the two buffers;
- `CombineReservoirs`;
- in `main`, the two combines, the store, and the three panels: the fresh reservoir on the left, the result in the
  middle, the ramp on the right.

Its edge cases:

- `UpdateReservoir` adds 1 to the count, and the combine must leave the two counts added;
- frame 0 has no history, and still draws the history's number;
- the count is cut before the combine, not after;
- a pixel of the sky stores an empty reservoir and a depth of 0;
- the depth stored is the w of the [[view]]-projection matrix times the point.

@byhand
Q: The combine leaves the count as `UpdateReservoir` left it, 1 more, not the other's count more. Frame 1's `W` at this pixel?
A: The sum 15.526 over a count of 2, not 16: 8 times too large, and more every frame. The middle panel's floor reads 0.6357 where 0.2351 belongs, and "Reuse keeps the floor's brightness" fails (run a03, 1 of 7).
Q: The history weighed by its `W` and count alone, without its target here?
A: At this pixel in frame 1 the history would weigh 503.84 x 8 = 4,031 where 12.474 belongs, and swamp the fresh candidates. The middle floor reads 0.6382 (run a04, 4 of 7).
Q: The cap left out?
A: Every check passes, every value the same (run a05): 128 is under 160. Checked only by reading.
Q: The barrier left out?
A: Every check passes, and the layer, 1.4.357 with the framework's settings, says nothing (run a15): the framework waits on every frame's fence, and lavapipe runs work in order. Vulkan promises nothing without the barrier. Checked only by reading.
Q: The left panel shaded with the combined reservoir too?
A: Its grain falls to 0.0717, and "Without reuse the left panel stays grainy" fails (run a02, 6 of 7): the left panel is the comparison.

@nudge
`UpdateReservoir` changes the count. What must you save before you call it, to set the count right after?

@nudge
A stored reservoir has no target. Which point is the kept light's target worked out at: last frame's, or this one's?

@mine

@seen The middle panel is smoother than the left, the near floor's grain 0.0757 against 0.1209, and the right panel shows every pixel with the same history, a count of 128, 0.6261: even the edge that came into [[view]] and the floor a ball uncovered, which reused other points' reservoirs. 5 of 7: those two fail until Step 13.

## Step 13 · Reprojection: the same surface, not the same pixel {think sim=13}

The camera turns, so what a pixel shows was at another pixel last frame. Lesson 147 found it for a colour; here the
same three tests find a reservoir.

**The maths, whole.** Last frame's clip position of this frame's point is `last = previousViewProjection x (p, 1)`
([Lesson 147](lesson:147#step-11), Step 11 there). Divided by its w it is in -1 to 1; times 0.5, plus 0.5, times the
size, it is a place on last frame's picture, and the floor of that is the pixel, `from`. The history is taken from
`from`, and only if all three hold:

1. There was a last frame: not on frame 0. The app says so in `hasHistory`.
2. `from` is on screen, inside 0 to `size` both ways ([Lesson 147](lesson:147#step-12), Step 12 there). This is tested
   before anything is read: the index of a pixel off screen is another row's, or outside the buffer.
3. Last frame saw this point there ([Lesson 147](lesson:147#step-13), Step 13 there): the depth stored at `from` is
   within 1% of `last.w`, the point's depth in last frame's [[view]]. Further apart, last frame saw something else
   there, a ball in front, and the floor behind it has just been uncovered.

A pixel that fails a test starts again from its 8 fresh candidates. Last frame's matrix is not in this frame's
anywhere: the app keeps each frame's matrix for the next, and sends this frame's own on frame 0.

Frame 6, the camera's last turn. `ViewProjection(frame)` is Step 10's matrix for a frame, `LastPixel(frame, p)` the
pixel worked as above, `StoredAt(frame, x, y, true)` what this step's app stores, and `Count` the count it holds:

```
Surface s = See(6u, 40, 210);                       // frame 6, the last turn: the floor at (-0.6352, 0, 2.7077)
glm::vec4 last = ViewProjection(5u) * glm::vec4{s.p, 1.f};   // (-2.2766, 2.4244, 3.4950, 3.5915) in frame 5's clip space
glm::vec2 ndc = glm::vec2(last) / last.w;           // (-0.6339, 0.6750)
glm::ivec2 from = glm::ivec2(glm::floor((ndc * 0.5f + 0.5f) * 256.f));   // (46, 214): where frame 5 saw this point
float there = StoredAt(5u, from.x, from.y, true).depth;      // 3.5901: the depth frame 5 stored at (46, 214)
bool same = std::abs(there - last.w) <= 0.01f * last.w;      // true: 0.04% apart, the same floor
float here = StoredAt(5u, 40, 210, true).depth;              // 3.6507 at (40, 210) itself: 1.65% off, another point
Surface edge = See(6u, 4, 87);                               // floor at the picture's left edge
glm::ivec2 outside = LastPixel(6u, edge.p);                  // (-3, 90): left of frame 5's picture
Surface bare = See(6u, 92, 105);                             // floor beside ball 1, at (-1.359, 0, -0.784)
float w = 0.f;
glm::ivec2 hidden = LastPixel(6u, bare.p, &w);               // (90, 106), and w 6.5143
float ball = StoredAt(5u, hidden.x, hidden.y, true).depth;   // 5.3369: frame 5 saw ball 1 there, 18% nearer
uint32_t count = Count(15u, 92, 105, true);                  // 80: 8 a frame from frame 6 to frame 15
```

Pixel (40, 210) finds its floor 6 pixels to the right and 4 down, and keeps its history.
Pixel (4, 87) shows floor that was outside last frame's picture. Pixel (92, 105) shows floor that ball 1 hid. The last
two start again in frame 6, the camera stops, and by frame 15 they hold 80 where the others hold 128.

@question 166 0
**The pixel.** A point's clip position in last frame's [[view]] is (1.2, -0.6, 3.9, 4.0), and the size is 256. What is
`from.x`?
@hint
Divide by w first; then `x 0.5 + 0.5`, times the size, and the floor.
@worked
`1.2 / 4.0 = 0.3`; `(0.3 x 0.5 + 0.5) x 256 = 166.4`; the floor is 166. The same way `from.y` is 108.
@end

@question -164 0
**Without the divide.** The trace's `last.x` is -2.2766. With the division by w left out, what is `from.x`?
@hint
`(-2.2766 x 0.5 + 0.5) x 256`, then the floor.
@worked
`-163.4`, and its floor is -164: off screen, where 46 belongs. A clip position is a place on the picture only after
its divide.
@end

@question 18.07 0.05
**How far apart.** At (90, 106) frame 5 stored 5.3369, and the floor's `w` is 6.5143. How far apart are they, in
percent of `w`?
@hint
The difference over `w`.
@worked
`(6.5143 - 5.3369) / 6.5143 = 18.07%`, eighteen times the 1% allowed: that was the ball.
@end

@question 96 0
**Uncovered in frame 4.** A floor pixel loses its history in frame 4 and keeps it from then on. What count does it
hold after frame 15?
@hint
Count the frames from 4 to 15.
@worked
12 frames of 8: 96. So the floor beside a ball is a band of counts, 80 for what the last turn uncovered and more for
what earlier turns did: its check reads 0.5143, between 0.4654 and 0.6261.
@end

**Write** in the app: a member that keeps the frame's matrix after the command buffer ends; `previousViewProjection`,
this frame's own on frame 0; `hasHistory`, 0 on frame 0 and 1 after. In `carousel.comp`, in place of Step 12's same
pixel: `last`, `from`, the three tests, and the history read at `from` in last frame's part. Its edge cases:

- the history's number is drawn before the tests, whether or not it is used;
- the off-screen test comes before any read;
- the depth compared with is `last.w`, not this frame's depth;
- the 1% is of `last.w`.

@byhand
Q: No reprojection: the history read at the pixel itself, the tests kept. What happens at (40, 210) in frame 6?
A: The depth frame 5 stored there is 3.6507, and `last.w` is 3.5915: 1.65% apart, so the test refuses it, in every frame the camera turns. The floor that should find its history holds 80, 0.4654, and the floor a ball uncovered, tested at its own pixel, keeps one, 0.6261 (run a07, 5 of 7, shown in Step 6).
Q: This frame's matrix sent as last frame's?
A: Every point lands on its own pixel with its own depth. The edge that came into [[view]] and the floor a ball uncovered both keep a history, 0.6261 (run a08, 5 of 7).
Q: The division by w left out?
A: Nearly every pixel lands off screen, as in the question above, and no region checked holds a history: 0.2118, a count of 8 (run a09, 2 of 7). `renders/a09_nodiv.out` counts the last frame's pixels on the CPU: of 50,875 that show a [[surface]], 2,346 land on screen, and none of those passes the depth test.
Q: No off-screen test?
A: Pixel (4, 87)'s `from` is (-3, 90): its index is the end of row 89, another pixel's reservoir. The edge reads 0.6261 where 0.4701 belongs, and "What came into [[view]] has no history yet" fails (run a11, 6 of 7).
Q: No depth test?
A: Pixel (92, 105) takes the ball's reservoir: the uncovered floor reads 0.6261 where 0.5143 belongs, and "The floor a ball uncovered starts again" fails (run a10, 6 of 7).
Q: The depth test against the point's depth in this frame's [[view]]?
A: At (40, 210) that depth is 3.6507, and frame 5 stored 3.5901 at (46, 214): 1.66% apart, refused while the camera turns. The floor reads 0.4654, and "The floor finds its history" fails (run a12, 6 of 7).
Q: Last frame's reservoirs read from the part this frame writes?
A: A race, now that a pixel reads other pixels' results: Step 6 has run a06's values, which differ from run to run.

@nudge
Which matrix made the depths that last frame stored: this frame's, or last frame's? Which w do you compare them with?

@nudge
`from` can be negative. What would `from.y x size + from.x` index then?

@mine

@seen All five stages pass, 7 of 7: App A is done. The right panel shows where the history broke while the camera turned: a stepped strip at the edges that came into [[view]], 0.4701, and crescents beside the balls, 0.5143, against 0.6261 on the floor that kept its history.

## Step 14 · App B: the app, its options, a device, and its subgroups {quick sim=14}

App B starts as App A did, with two options in place of four, and one question more for the device: what its
subgroups can do. A subgroup is the set of invocations a GPU runs side by side ([Lesson 62](lesson:62#step-3), Step 3
there); Step 19 sums a count over one in a single operation. What a device's subgroups can do is a property: nothing
can be switched on, the device can or it cannot. The answer comes as a mask, read as Lesson 62's `SubgroupOps`:

```
Devices::SubgroupOps wanted = Devices::SubgroupOp::Basic | Devices::SubgroupOp::Arithmetic;   // subgroupElect's and subgroupAdd's
Devices::SubgroupOps three = Devices::SubgroupOps::FromMask(0x7u);   // a GPU with basic, vote and arithmetic
bool enough = three.Contains(wanted);                                 // yes: more than asked for is fine
Devices::SubgroupOps two = Devices::SubgroupOps::FromMask(0x3u);     // a GPU with basic and vote only
bool lacking = !two.Contains(wanted);                                 // yes: no subgroupAdd, so NotSupported
VkShaderStageFlags stages = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;   // subgroups in two stages only
bool compute = (stages & VK_SHADER_STAGE_COMPUTE_BIT) != 0u;          // no: NotSupported too
```

**The contract.** `Setup` runs `"device"`, App A's (Step 8), then `"subgroups"`: `NotSupported` unless compute has
subgroups with basic and arithmetic operations, else the log `subgroups: N lanes`. Each frame clears to App A's grey.

The question is asked as [Lesson 62](lesson:62#step-10)'s App A asked it (Step 10 there):

- a `VkPhysicalDeviceSubgroupProperties` chained behind a `VkPhysicalDeviceProperties2` with `LinkExtensionStructs`
  ([Lesson 06](lesson:6#step-14), Step 14);
- one call of `vkGetPhysicalDeviceProperties2`;
- then its `supportedStages` and its `supportedOperations`, the second through `SubgroupOps::FromMask`.

`N` is its `subgroupSize`. Asked in `Setup`,
before anything is built, a device without the two operations stops the run with a message that says why, where the
shader would otherwise fail to build or run.

**Also required.** The constructor declares `--candidates` (8) and `--seed` (148). The class `Apps::Neighbours`, final,
in `Source/Neighbours.hpp` and `Source/Neighbours.cpp`, `main.cpp` only running it. The course's GPU has both operations
in the compute stage, so no run here took either `NotSupported` path: they are checked only by reading.

**Write** `main.cpp`, `Neighbours.hpp` and `Neighbours.cpp`.

@mine

@seen Every stage runs, and the grey frame is checked: 1 of 7, by accident, "Sixteen neighbours leave less grain": grey has no grain. The app's log says `subgroups: 8 lanes` (`RunApps` keeps the log in `Apps\148b\Output\RunApps`; no check reads it).

## Step 15 · The floor, three blocks, 64 lamps, and the buffers {quick sim=15}

`Setup` gains `"scene"` and `"buffers"`: a 4 by 4 floor and three blocks 0.5 high, 64 lamps, and one reservoir and one
height for every pixel. `MakeLamp(i)` is the README's formula: an 8 by 8 grid of lamps over the floor, each nudged off
its grid point, at a height of 0.15 to 0.65. A lamp that would stand inside a block is lifted 0.6, over it.

```
Light low = MakeLamp(0u);       // at (-1.9, 0.15, -1.9), the lowest; intensity (0.15, 0, 0), brightness 0.05
Light lifted = MakeLamp(17u);   // at (-1.248, 1.0936, -0.6501): at 0.4936 it stood in the first block, so 0.6 higher
int below = 0;
for (uint32_t i = 0u; i < 64u; ++i)
    below += MakeLamp(i).position.y < 0.5f ? 1 : 0;   // 38 of the 64 hang lower than a block's top
glm::mat4 block = glm::scale(glm::translate(glm::mat4{1.f}, glm::vec3{0.8f, 0.25f, 0.2f}), glm::vec3{0.6f, 0.5f, 1.0f});
glm::vec4 corner = block * glm::vec4{-0.5f, -0.5f, -0.5f, 1.f};   // (0.5, 0, -0.3): the middle block stands on the floor
glm::vec4 opposite = block * glm::vec4{0.5f, 0.5f, 0.5f, 1.f};    // (1.1, 0.5, 0.7): its top is 0.5 up
size_t bytes = 256u * 256u * sizeof(PathTracing::GpuReservoir);   // 1048576: 16 bytes a pixel, one part
```

**The contract.** `"scene"` builds a top level of the floor, `Common::MakePlane(4, 1)`, and three blocks of
`Common::MakeCube(1)`, scaled and lifted; `"buffers"` makes the picture, the lamps, and pixels' reservoirs and heights.

The scene is built as App A's (Step 9). A `Lamp` is App A's `Light` under another name, 32 bytes. The reservoir's 16
bytes are `sizeof(PathTracing::GpuReservoir)`, Lesson 145's ([Lesson 145](lesson:145#step-11), Step 11), which the
shader's `StoredReservoir` mirrors: a buffer of another stride would read the wrong reservoirs. One part of each is
enough: this app has no last frame.

@byhand
Q: A block scaled but not lifted. Where is its top?
A: At 0.25, with its lower half under the floor: `MakeCube(1)` is centred on the origin. No run here measured it.
Q: How many lamps are lifted over a block, and how high is the highest?
A: Eight: lamps 17, 18, 29, 37, 42, 43, 51 and 52. The highest hangs at 1.2166. With the 38 below 0.5, that leaves 18 between a top's height and 0.65.

**Also required.** `kLamps` is 64; the blocks at the README's places, each the cube scaled to the block's width, 0.5 and
depth, and lifted by half its height; custom index 0 the floor, i block i. The picture is App A's; the lamps are in a
host buffer; the reservoirs, 16 bytes a pixel of the [[view]], and the heights, 4 bytes a pixel, in two device-local
storage buffers. `"buffers"` refuses a target that is not four times as wide as high, and `--candidates 0`, with
`InvalidArgument`. The app logs `64 lamps; 65536 reservoirs of 16 bytes`. Only the picture checks the scene, from Step
16 on.

**Write** the steps `"scene"` and `"buffers"`, `BuildScene()` and `MakeBuffers()`, the struct `Lamp`, `MakeLamp`, the
README's blocks as constants, and the members.

@mine

@seen Still grey, 1 of 7: the scene, the lamps and the buffers are made, and nothing reads them yet. The log says `64 lamps; 65536 reservoirs of 16 bytes`.

## Step 16 · Three passes, and a fresh reservoir a pixel {think sim=16}

App B draws: one compute pipeline, run three times a frame. A push constant says which pass runs. Pass 0 makes each
pixel a reservoir of 8 fresh candidate lamps and stores it, with the height of what the pixel sees. Pass 1 reads them
back and shades each with one shadow ray, for now the same in the first three panels. Pass 2 paints the poster's panel
its background.

Pixel (128, 128), in the frame the checks read, frame 1. `PointAt(pixel, height)` is the shader's own function in
C++: the point straight below a pixel, the [[view]] 4 wide. `StoredFresh(pixel)` is what pass 0 stores there, and
`Height(pixel)` the height it finds:

```
glm::vec3 p = PointAt({128, 128}, 0.f);            // (0.0078, 0, 0.0078): the pixel's centre on the floor, 4 wide
uint32_t pass0 = 2u * 1u + 65536u * 148u;          // 9699330: pass 0's seed in frame 1
uint32_t pass1 = pass0 + 1u;                       // 9699331: pass 1's, so the two never draw the same numbers
PathTracing::Rng rng = PathTracing::PixelRng(128u, 128u, 256u, pass0);
float first = PathTracing::NextFloat(rng);         // 0.0499
uint32_t k = std::min(uint32_t(first * 64.f), 63u);   // lamp 3, at (-0.1438, 0.5048, -1.8206)
float target = Target(p, k);                       // 0.00687: brightness 0.09377 x cosine 0.2653 / 3.6209
float weight = target * 64.f;                      // 0.4396: the target over the chance, 1 / 64
PathTracing::GpuReservoir stored = StoredFresh({128, 128});   // all 8: lamp 26, sum 13.222, count 8, W 51.47
float again = Target(p, stored.sample);            // 0.03211: pass 1 works lamp 26's target out again
float height = Height({190, 140});                 // 0.5: over the middle block; a ray from 10 down met it at 9.5
double poster = Seen(glm::vec3{0.08f, 0.08f, 0.1f});   // 0.0863: the poster's background as a check reads it
```

**The contract.** `"pipeline"` makes one pipeline of `Shaders/neighbours.comp`; each frame runs it as passes 0, 1 and 2,
three dispatches with their own push constants and a barrier before passes 1 and 2, then App A's blit.

**Why three dispatches.** Pass 1 reads what pass 0 wrote at other pixels. A dispatch has no order between its groups,
so the two cannot be one dispatch. A barrier between them, from the compute shader's storage writes to its storage
reads and writes, makes pass 0's writes visible to pass 1.

**Straight down.** Every pixel sees its point from above, so a ray from height 10 straight down finds it, and every
[[surface]] faces up. The height, 10 less the distance met, is all that pass 1 needs of a neighbour: the floor is at
0, a top at 0.5.

**The fresh reservoir** is App A's (Step 11) with the lamps: 8 candidates, each one of 64 with the chance 1 / 64,
offered with `target x 64`. The stored reservoir has no target: pass 1 works it out again from the lamp, and spends
one shadow ray.

@byhand
Q: The barrier before pass 1 left out. What does `RunApps` show?
A: Stage 4 fails. The layer, 1.4.357, reports six errors, three in each of the two frames: "vkCmdDispatch(): WRITE_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT writes to VkBuffer 0x1d000000001d[reservoirs], which was previously written by another vkCmdDispatch command.", and the same for the heights and for the picture's view. The framework's messenger lets the calls go on, so the app runs to its end; then "The validation layer reported 6 error(s)" and code 1 (run b13).
Q: Pass 1 stores nothing to the reservoirs. Why does the layer say it writes them?
A: The layer, with the framework's settings, judges a dispatch by the instructions its shader contains, not by the ones a pass reaches. One shader that can store to the reservoirs, the heights and the picture is a store to each in every dispatch. The barrier before pass 2 left out gives the same three hazards (run b14).
Q: Pass 1 seeded as pass 0?
A: It would draw pass 0's numbers again: the offsets of Step 17 would be tied to the candidates. No run here measured it: checked only by reading.

**Also required.** The push-constant range is the README's 16 bytes. The set: 0 the picture, 1 the scene, 2 the lamps, 3
the reservoirs, 4 the heights; the groups of the [[view]]. Each frame starts with a barrier and the picture to
`GENERAL`, and the shader's `main` calls one function a pass. The barrier at the start is there because last frame's
passes read what this frame's write again. App A's run a15 showed nothing without its own (Step 12), and no run here
left out App B's, so it is checked only by reading. The albedo is 0.6, and the poster's background (0.08, 0.08, 0.1).
The app logs `32 x 32 groups of 8 x 8, three passes; 8 fresh candidates a pixel; 16 neighbours`.

**Write** the struct `Push`, `MakePipeline()` and its step, the frame, and `neighbours.comp`:

- the README's first lines without the subgroup extensions and the counts;
- Lesson 139's stream, `OffsetRayOrigin`, the reservoir, `PointAt`;
- the target, the contribution and the shadow ray with the normal +y;
- a function for each pass, and `main`.

@nudge
Pass 0 and pass 1 are the same pipeline and the same set. What is the only thing that differs between the two
dispatches?

@nudge
Pass 1 never traces down again. What did pass 0 store that gives it the pixel's point?

@mine

@seen The first three panels show the floor and the three blocks from above, lit by the lamps through each pixel's own reservoir, one shadow ray a pixel, the same three times, grainy, 0.1518; the poster is its background, 0.0863. 1 of 7: the floor's brightness, 0.1819, inside its range; the grain waits for Step 17.

## Step 17 · Sixteen random neighbours, on the same surface {think sim=17}

Spatial reuse, the lesson's second topic: in pass 1 each pixel combines its own reservoir with 16 neighbours', and
spends its one shadow ray on the lamp the combined reservoir kept. The second panel.

**The maths, whole.** Pass 0 drew 8 candidates for every pixel, and they are paid for. A neighbour's reservoir stands
for its 8, so the pixel's own and 16 neighbours' stand for up to 136 candidates, for 17 combines and no ray more.

A neighbour is the pixel plus an offset. An offset comes from two numbers of pass 1's stream, each made a whole
number of -16 to 15 by `floor(u x 32) - 16`. The 16 offsets are drawn first; then one number for each combine, drawn
whether or not the neighbour is taken.

The result starts from zeros. The pixel's own reservoir goes in first, with its target here: it comes in with its own
sum (Step 12). Then each neighbour **taken**: its stored reservoir, its lamp's target worked out **at this pixel's
point**, the weight `target here x W x count`, and the counts added. A neighbour's lamp is a sample of the
neighbour's distribution; only this point's target says what it is worth here.

A neighbour is taken when it is inside the [[view]], is not the pixel itself, and is on **the same [[surface]]**: its
stored height within 0.05 of the pixel's.

Pixel (128, 128), on the open floor, then pixel (200, 140), on the floor just right of the middle block.
`ReuseStream(pixel)` is pass 1's stream; `RandomOffset` draws one offset; `Accept` is the three tests;
`Reuse(pixel)` works the whole of pass 1 for a pixel, and with its last argument `false` takes neighbours on any
[[surface]]:

```
glm::ivec2 pixel{128, 128};
PathTracing::Rng rng = ReuseStream(pixel);         // pass 1's stream of this pixel
std::array<glm::ivec2, 16> random;
for (glm::ivec2& offset : random)
    offset = RandomOffset(rng);                    // (-5, -10), (-6, 3), (15, -1) and 13 more: two numbers each
glm::vec3 p = PointAt(pixel, 0.f);
PathTracing::Reservoir own = FromStored(StoredFresh(pixel));   // Step 16's: lamp 26, sum 13.222, count 8, W 51.47
PathTracing::Reservoir byRandom{};
float u = PathTracing::NextFloat(rng);             // 0.0156
PathTracing::CombineReservoirs(byRandom, own, Target(p, own.sample), u);   // weight 0.03211 x 51.47 x 8 = 13.222: its own sum
u = PathTracing::NextFloat(rng);                   // the README's next number is Step 18's: drawn, not used yet
glm::ivec2 q = pixel + random[0];                  // (123, 118), the first neighbour: floor too, so taken
u = PathTracing::NextFloat(rng);                   // 0.2750
PathTracing::Reservoir other = FromStored(StoredFresh(q));   // the neighbour's: lamp 5, count 8, W 189.11
float here = Target(p, other.sample);              // 0.006701: lamp 5 at this pixel's point; 0.008016 at the neighbour's
PathTracing::CombineReservoirs(byRandom, other, here, u);    // weight 0.006701 x 189.11 x 8 = 10.139; sum 23.361; kept
Reused all = Reuse(pixel);                         // all 16 taken: lamp 34, target 0.01777, sum 168.97, count 136, W 69.92
Reused beside = Reuse({200, 140});                 // floor beside the middle block: 8 taken, 8 on the block's top refused
float kept = beside.byRandom.contributionWeight;   // lamp 31, sum 110.24, count 72: W 19.99
Reused any = Reuse({200, 140}, true, false);       // the same with the 8 on the top taken too: sum 155.39, count 136
float darker = any.byRandom.contributionWeight;    // W 14.91: the same lamp, a quarter less light
```

The eight neighbours on the block's top bring 64 to the count and only 45.15 to the sum. That is 0.71 for each
candidate they stand for, where the pixel's own reservoir and the eight on the floor, 72 candidates, bring 1.53. A top
sees only the lamps above it: at a point of the top, 38 of the 64 lamps have a target of 0. A top's reservoir counts 8
candidates, but none of them could have been one of those 38, and they are the lamps that light the floor most. The
floor's `W` divides by a count too large, and the floor beside every block comes out darker: Step 3's bias.
The height test keeps each pixel to neighbours that saw the lamps it sees.

@question -5 0
**An offset.** The two numbers are 0.35 and 0.2. The offset's x?
@hint
`floor(0.35 x 32)`, less 16.
@worked
`floor(11.2) - 16 = -5`; the y is `floor(6.4) - 16 = -10`. The largest offset is 15: `floor(u x 32)` is 31 at most.
@end

@question 136 0
**All sixteen.** Every neighbour taken, each with 8 candidates, and the pixel's own 8. The count?
@hint
17 reservoirs.
@worked
`17 x 8 = 136`, as pixel (128, 128) holds.
@end

@question 72 0
**Beside the block.** Pixel (200, 140) takes 8 of its 16 neighbours. The count?
@hint
Its own reservoir counts too.
@worked
`(1 + 8) x 8 = 72`.
@end

@question 14.91 0.01
**Every [[surface]].** With all 16 taken, pixel (200, 140) holds a sum of 155.39 and a count of 136, and its kept lamp's
target here is 0.07661. `W`?
@hint
`sum / (count x target)`.
@worked
`155.39 / (136 x 0.07661) = 14.91`, where the height test gives `110.24 / (72 x 0.07661) = 19.99`: the same lamp, a
quarter less light.
@end

**Write** in `neighbours.comp`:

- `CombineReservoirs`, as App A's;
- the stream of pass 1;
- the offset of a point of the unit square;
- the three tests;
- in pass 1, the 16 offsets, the own combine, the 16 neighbours, `FinalizeReservoir`, and the second panel.

Its edge cases:

- a neighbour outside the [[view]] is refused before its height is read, since its index is another row's or outside
  the buffer;
- the pixel itself is not a neighbour;
- a neighbour's number is drawn even when it is refused;
- the README's order of numbers, where the number after the own combine belongs to Step 18.

@byhand
Q: The neighbours counted but never combined?
A: The second panel is the first: its grain 0.1518, and the floor beside the block 0.1869 (run b01, 5 of 7).
Q: A neighbour weighed by its `W` and count alone, without its target here?
A: The second panel reads 0.5056 where 0.2039 belongs, its grain 0.2824, and "A neighbour's lamp is weighed by its target here" fails (run b03, 5 of 7).
Q: The counts not added?
A: 0.5903 there (run b02, 4 of 7): `W` divides by a count 8 times too small.
Q: Neighbours on another [[surface]] taken too?
A: The floor right of the middle block reads 0.1612 where 0.2319 belongs, and "The floor beside a block is not darkened" fails (run b04, 4 of 7).
Q: The pixel's own reservoir left out, or the pixel itself allowed as a neighbour?
A: Every check passes (runs b06 and b05): with 16 neighbours a pixel nearly always has others to combine. The grain goes from 0.0870 to 0.0888 without the own reservoir. Checked only by reading.

@nudge
A neighbour's stored reservoir has a `W`, made with the neighbour's target. Which target does its weight here need?

@nudge
`Accept` reads a height from a buffer. Which of its tests must come before that read?

@mine

@seen The second panel is smoother, the grain 0.0868, pools of colour round the lamps; the floor beside the middle block 0.2482. 3 of 7; the poster is still empty.

## Step 18 · Sixteen Sobol neighbours, and where they fall {think sim=18}

The third panel: the same reuse, the neighbours taken from the first 16 points of Lesson 144's Sobol set. And the
poster's first three cells, which draw where the neighbours fall.

Random points clump. Cut the 32 by 32 window of offsets into 4 by 4 squares of 8 by 8: 16 random offsets leave some
squares empty and put two or three in others ([Lesson 144](lesson:144#step-1), Step 1). The first 16 points of the
Sobol set put exactly one in every square, whatever the scramble: every part of the window round the pixel gets a
neighbour. Lesson 144's three functions give them: `SobolDimension0(k)` and `SobolDimension1(k)` are point k's two
coordinates as 32 bits each. `OwenScramble(bits, seed)` shuffles a coordinate so points that shared a square
still do ([Lesson 144](lesson:144#step-10), Step 10). Each coordinate becomes a float by `ToUnitFloat`, then an offset
as Step 17's.

@figure pattern

Pixel (128, 128) again. `Squares(offsets)` counts the squares that hold none, one, and two or more of 16 offsets;
`CellSeen(offsets)` and `DotsSeen(true, &slots)` are a poster cell as a check reads it:

```
glm::ivec2 pixel{128, 128};
uint32_t seedX = PathTracing::PcgHash(ReuseStream(pixel).state);   // 1544417550, from the stream's start, 2756105581
uint32_t seedY = PathTracing::PcgHash(seedX);                      // 3739149679
uint32_t x = PathTracing::OwenScramble(PathTracing::SobolDimension0(0u), seedX);   // point 0, first dimension, scrambled
uint32_t y = PathTracing::OwenScramble(PathTracing::SobolDimension1(0u), seedY);   // and its second
glm::ivec2 first = Offset({PathTracing::ToUnitFloat(x), PathTracing::ToUnitFloat(y)});   // (-4, 10)
Reused both = Reuse(pixel, false);                    // the pixel's 16 offsets each way, nothing combined
std::array<int, 3> random = Squares(both.random);     // 7 squares with none, 5 with one, 4 with two or more
std::array<int, 3> sobol = Squares(both.sobol);       // 0, 16, 0: one in every square
double left = CellSeen(both.random);                  // 0.2633: the top left cell as a check would read it
double right = CellSeen(both.sobol);                  // 0.2695: the top right cell, every square green
int slots = 0;
double dots = DotsSeen(true, &slots);                 // 0.1367: 16 pixels' 256 offsets fall on 226 slots
```

**The contract.** Pass 1 makes a second result as Step 17's with the pixel's 16 Sobol offsets, shaded into the third
panel. Its seeds are `PcgHash` of the start of pass 1's stream, and `PcgHash` of that. Pass 2 draws three poster
cells.

**The poster draws what pass 1 used.** Pass 2 makes the offsets of the pixel (128, 128) again, from the same stream
and the same seeds. An offset plus 16 is a slot of 4 by 4 pixels in a cell of 128 by 128. Each square of 8 by 8 slots
is coloured by its count: none dark red, one green, two or more amber, with a white dot at each neighbour. The bottom
left cell holds the Sobol dots of 16 pixels at once, on the background.

@details Deeper: why each pixel scrambles its own points
Unscrambled, every pixel would take the same 16 offsets: the same pattern of reuse across the whole picture, an error
that does not average away ([Lesson 144](lesson:144#step-4), Step 4). The seeds come from the pixel's stream, so no two
pixels scramble alike.
@end

@byhand
Q: The second dimension made the same as the first?
A: Both coordinates then choose their square from the same bits: the 16 fall in 4 of the 16 squares, four in each. The top right cell reads 0.2230 where 0.2695 belongs, and "Sobol neighbours fill every square once" fails (run b07, 6 of 7).
Q: The points not scrambled?
A: Every pixel takes the same 16 offsets, so the 16 pixels' 256 dots fall on 16 slots, not 226. The bottom left cell reads 0.0898 where 0.1367 belongs, and "Each pixel scrambles its own points" fails. The Sobol bar of Step 19 reads 0.5643 (run b08, 5 of 7).
Q: The scramble without its two bit reversals?
A: The top right cell reads 0.3053 where 0.2695 belongs: brighter, since some squares now hold two or more, amber, and "Sobol neighbours fill every square once" fails (run b09, 6 of 7).
Q: One dot more or less in the bottom left cell. By how much does its check change?
A: By 0.000223: 4 white pixels of 16,384, each 0.9137 above the background's 0.0863. 226 slots give 0.1367.

**Also required.** The number of each Sobol neighbour's combine is drawn after all the random neighbours' numbers
(the README's order). The poster's colours are the README's. Only the picture checks them.

**Write** in `neighbours.comp`:

- Lesson 144's three functions in GLSL (`bitfieldReverse` reverses the bits of a `uint`);
- the Sobol offset of a point k for two seeds;
- the second result in pass 1 and the third panel;
- the colour of one pixel of a cell for 16 offsets;
- the three cells in pass 2.

@nudge
The poster's cell and pass 1 must agree on every offset. What two things must pass 2 make exactly as pass 1 made them?

@nudge
A slot is 4 by 4 pixels and its dot the inner 2 by 2. Which values of `at % 4` are inside the dot?

@mine

@seen The third panel is about as smooth as the second, 0.0891 against 0.0870 in the same place. The poster shows the pixel's random neighbours, squares of none, one and two or more, and its Sobol neighbours, one in every square, green, 0.2695; and the 16 pixels' Sobol dots, 0.1367. 5 of 7: the two bars are not drawn yet.

## Step 19 · The share taken, counted a subgroup at a time {think sim=19}

The poster's last cell: two bars, the share of the neighbours offered that were taken, random above and Sobol below.
It is a sum over the whole picture: 65,536 pixels, each taking up to 16 neighbours of each kind.

An `atomicAdd` from every invocation would be 65,536 adds to one word. Lesson 62's App B counted another way
([Lesson 62](lesson:62#step-19), Step 19 there): `subgroupAdd(x)` gives every invocation of a subgroup the sum of `x`
over the subgroup, in one operation. `subgroupElect()` is true in exactly one of them, which then does the one
`atomicAdd`. The lanes of one subgroup, then the whole picture, each pixel worked as pass 1 works it. `Lit(share)` is
how many of a bar's 112 pixels a share lights, and `BarSeen(lit, colour)` the bar as its check reads it:

```
std::array<uint32_t, 8> lanes{16u, 16u, 15u, 12u, 8u, 16u, 16u, 13u};    // one subgroup: its 8 pixels' neighbours taken
uint32_t sum = std::accumulate(lanes.begin(), lanes.end(), 0u);          // 112: what subgroupAdd gives every one of the 8
uint32_t takenRandom = 0u, takenSobol = 0u;
for (int y = 0; y < 256; ++y)
    for (int x = 0; x < 256; ++x)
    {
        Reused pixel = Reuse({x, y}, false);     // each pixel's offsets and tests, as pass 1 works them
        takenRandom += pixel.takenRandom;        // what the atomic adds come to, one a subgroup
        takenSobol += pixel.takenSobol;
    }
uint32_t offered = 256u * 256u * 16u;                          // 1048576 neighbours offered, each way
float shareRandom = float(takenRandom) / float(offered);       // 914247 taken: 0.8719
float shareSobol = float(takenSobol) / float(offered);         // 914270 taken: 0.8719
int lit = Lit(shareRandom);                                    // 98 of the bar's 112 pixels: 0.8719 x 112 = 97.65
double barRandom = BarSeen(lit, glm::vec3{0.95f, 0.6f, 0.2f});   // 0.5351: the random bar as its check reads it
double barSobol = BarSeen(lit, glm::vec3{0.3f, 0.7f, 0.95f});    // 0.5923: the Sobol bar
uint32_t adds = 256u * 256u / 8u;                              // 8192 atomic adds a counter, not 65536
```

**The contract.** Pass 1 sums each invocation's neighbours taken, random and Sobol, over the subgroup, and the elected
invocation adds the sums to two counters at binding 5. Pass 2 draws each bar, 112 pixels for a share of 1.

**The counters start from 0 every frame.** Device memory keeps what the last frame left: `vkCmdFillBuffer` writes 0
into both. The checks run 2 frames for this: without the fill, the second frame's bars hold both frames' counts. Two
barriers go round the fill. The frame's first barrier now also orders last frame's pass 2, which read the counters,
before the fill. It goes from the compute shader's storage writes to the transfer stage's writes and the compute
shader's storage reads and writes. A second, from the transfer's write to the compute shader's storage reads and
writes, orders the fill before pass 1's adds.
@byhand
Q: Every invocation adds its subgroup's sum?
A: The lanes above add 8 x 112 = 896, not 112: every count 8 times too large, and both bars full, 0.5830 and 0.6484 where 0.5351 and 0.5923 belong. "Each subgroup's count is added once" fails (run b10, 5 of 7).
Q: The elected invocation adds its own count, not the subgroup's sum?
A: Only one lane in eight is counted: the share is an eighth, 13 pixels of each bar, and the bars read 0.2445 and 0.2520 (run b11, 5 of 7).
Q: The counters not filled with 0?
A: The second frame's bars hold two frames' counts, a share above 1: both full, 0.5830 and 0.6484 (run b12, 5 of 7).
Q: The barrier before pass 2 left out?
A: Stage 4: Step 16's three hazards (run b14).
Q: Neighbours on another [[surface]] taken too. How long are the bars?
A: 983,160 and 983,104 are taken, a share of 0.9376: 106 pixels, not 98. The bars read 0.5625 and 0.6243, and "Neighbours on another [[surface]] are not taken" fails (run b04): the bars count the height test's work.
Q: How large must a share be to light a bar's last pixel?
A: Above 111 / 112, 0.991. A bar of 98 says the share is above 0.866 and at most 0.875.

**Also required.** The share is the count over `16 x size x size`. The extensions `GL_KHR_shader_subgroup_basic` and
`GL_KHR_shader_subgroup_arithmetic`, and the counts' buffer, as the README's first lines give them; the counters' buffer
needs the transfer-destination usage for the fill. The bars' rows, columns and colours are the README's; the bar's unlit
part is a grey of 0.2. The course's GPU has subgroups of 8 (Step 14's log), so its pass 1 does 8,192 adds a counter; no
run here used another size.

**Write** the counters' buffer and its binding, the fill and its two barriers, the counts in pass 1, and the bars in
pass 2.

@nudge
`subgroupAdd` returns the same sum in all eight lanes. How many of them may add it to the counter?

@nudge
The fill is a transfer; the adds are a compute shader's. Which stages and accesses does each of the two barriers name?

@mine

@seen All five stages pass, 7 of 7: App B is done, and with it both apps. The bars show the share of the neighbours taken, each count summed a subgroup at a time: both 98 of their 112 pixels long, random and Sobol alike.

# Run it

## Step 20 · Run it {quick}

```
RunApps.bat 148
```

**Done when** both apps pass all five stages, 7 of 7 each. Each step's What you see now comes from `RunApps` run here,
on lavapipe, with the course's [[reference]] framework in place of yours. Every picture check is a range that held for
the seeds 1 to 10 (Step 6). Another GPU's arithmetic should stay inside them, but no run here used another GPU or
opened a window.

@box At work
ReSTIR's renderers do exactly this, with more care in the combine where it matters:

- the history reprojected with Lesson 147's tests, as App A's;
- neighbours rejected by depth and normal, as App B's height test does for [[surfaces]] that all face up;
- neighbour patterns from a low-discrepancy set, as App B's Sobol set;
- combines weighed so they stay unbiased where neighbours see other lights, which App B's height test only keeps
  away.

Lesson 149 checks the reservoirs themselves for the values that break it.
@end

# Where this shows up next

- [Lesson 149](lesson:149) is reservoir validation.
