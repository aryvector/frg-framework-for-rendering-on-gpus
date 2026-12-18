lesson: 135
title: The rendering equation term by term
emoji: ∫
kind: Shader
time: about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 134, about ten minutes. A colleague's furnace pixel comes out right with one sample and far too
dark with four. Before you open a hint, say what the throughput is at the start of the second path.

@fixit 134a

# Before you start

@outcome
Two apps of yours on your framework, and `RunApps` checks both. App A path traces one ball, painted in four bands, by
ray queries from a compute shader, twice side by side: on the left inside a **furnace**, a closed room whose every
surface gives off the same light and reflects all it receives, where a band whose weights are right **vanishes** and
only the grey band shows; on the right in a sky. App B draws a Cornell box six times side by side, one **term** of the
rendering equation a view, from what a surface gives off to what leaves it, at four samples a pixel resolved into one
picture. Measured first, on the course's GPU, with a program in plain Vulkan (and Lesson 134's `PlanPathTracer` for its
groups): a floor whose answer is exactly 0.5, estimated with uniform and with cosine-weighted directions, and five
mistakes.

**Time:** about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · The rendering equation, one term at a time {background}

The light a point of a [[surface]] sends towards the camera is what it emits, plus what it [[reflects]]: of the light arriving
from every direction of the hemisphere above it, the share the [[surface]] sends the camera's way. Written as an integral,
for a [[surface]] that emits nothing:

@figure terms

Each term is a line of a shader. The names here are those of Part 1's shader, `renders/shaders/terms.comp`, which
Steps 3 and 4 measure. App A's shader weighs its paths by the same terms (Steps 11 to 13), and App B shows each one
in a [[view]] of its own (Steps 16 to 18):

- `f`, the **BRDF**: how much of the light arriving from one direction leaves in another. A matte [[surface]] sends the
  same into every direction: its albedo over pi, `0.75 / pi` here.
- `incoming`, **L_i**: the light arriving along the direction. A ray query answers it: if the ray escapes, the sky's
  radiance in that direction, `cos(theta)` here; if it meets something, 0 in this scene, which has no other light.
- `cosTheta`, the **cosine term**: light arriving at a slant spreads over more of the floor, so it lights each bit of
  it less, by the cosine of its angle from the normal.
- The integral adds up every direction of the hemisphere, 2 pi of solid angle.

For this floor and sky the integral is `(0.75 / pi) x (2 pi / 3) = 0.5`, at every pixel. No real scene has an answer in
closed form; this one is built to, so that the estimates can be checked against it.

## Step 2 · Estimating it with random directions {background}

A shader cannot add up every direction. It chooses some at random, and for each works out `f x L_i x cos(theta)`, then
divides by `pdf`, how likely that direction was to be chosen: a direction chosen twice as often must count half as
much, or the directions chosen often would outweigh the rest. The average of many such samples is the integral; that it
always is, and how fast it gets there, is Lesson 136's.

@figure directions

- **Uniform**: `cos(theta)` uniform in [0, 1), so every bit of the hemisphere is as likely as every other: the band of a
  hemisphere between two heights has an area of 2 pi times the difference in height, and `cos(theta)` is the height, so
  equal steps of it hold equal areas. `pdf` is 1 over the hemisphere's 2 pi. One sample is `1.5 cos(theta)^2`: 0 near
  the horizon, 1.5 straight up.
- **Cosine-weighted**: `r` a random number uniform in [0, 1), a point `sqrt(r)` from the centre of a disc of radius 1, at
  a random angle around it (the square root makes equal areas of the disc equally likely, not equal distances from its
  centre), then lifted straight up onto the hemisphere: more directions near the normal, `pdf` `cos(theta) / pi`. Then `f x cos(theta) / pdf` is `(0.75 / pi) x cos(theta) /
  (cos(theta) / pi)`, the albedo, 0.75: one sample is the albedo times what arrives, `0.75 cos(theta)`.

That cancellation is why Lesson 134's bounce loop multiplies the throughput by the albedo and nothing else: its
directions are cosine-weighted. With uniform directions the weight is `f x cos(theta) / pdf`, `2 x albedo x
cos(theta)`, and the albedo alone is wrong.

Both kinds of sample average 0.5. They differ in how far one sample strays: worked out from the two formulas, a spread
of 0.4472 (the square root of 0.2) for uniform directions and 0.1768 (the square root of 0.03125) for cosine-weighted
ones; an average of N samples strays that over the square root of N.

## Step 3 · Measured: the two halves {background}

Part 1's shader, one bounce, with the floor and the sky above; 256 by 128, each half's mean and spread taken as
`RunApps`' checks take them, the standard deviation of a half's pixels (`renders/measure135.cpp`, a program in plain
Vulkan with Lesson 134's `PlanPathTracer` for the groups, run by `renders/make.sh`, with the shader beside it,
`renders/shaders/terms.comp`; everything it printed is in `renders/make.out`). It was measured with the validation layer
1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318), through the program's own messenger, which reports each
error and lets the call go on (it returns `VK_FALSE`): "layer: nothing" means that messenger heard no error in that
case.

@terminal renders/make.out 1-17

@image 135-given.png,135-sixteen.png Left: 256 samples a pixel. Right: 16 samples a pixel. In each, uniform directions on the left, cosine-weighted on the right.

Both halves came out 0.5 at every sample count, to the third decimal. The spreads follow the square root: 0.4472 / 16 is
0.0280, measured 0.0277; 0.1768 / 16 is 0.0110, measured 0.0112; at 16 samples 0.1107 and 0.0447, at 1,024, 0.0140 and
0.0057. Cosine-weighted directions were 2.5 times less noisy for the same samples; the same noise from uniform ones
would take 6 times the samples. The third line of each case is one pixel of each half, its red byte from 0 to 255:
(64, 64) in the uniform half, (192, 64) in the cosine half; the exact 0.5 is 127.5.

## Step 4 · Measured: five mistakes {background}

@terminal renders/make.out 18-42

| The change | The uniform half | The cosine half |
|---|---|---|
| the albedo alone as the weight, in both halves | 0.3751 | 0.5001, right |
| the uniform pdf written 1 / pi | 0.2501 | 0.5001, right |
| the cosine term left out | 0.7502 | 0.7490, spread 0 |
| cosine-weighted directions in both halves | 0.4999, spread 0.0110 | 0.5001 |
| the bounce ray from the hit point itself, not offset | 0.4256 | 0.4253 |

The albedo alone is right only where the cosine and the pdf cancel: with uniform directions it is the average of
`0.75 cos(theta)`, 0.375. A pdf of 1 / pi says the hemisphere is pi of solid angle, half its real 2 pi, so every sample
counts half, and the answer halves. Without the cosine term, the cosine half's every sample is `(0.75 / pi) x cos(theta)
/ (cos(theta) / pi)`, where the `cos(theta)` on top is now the sky's L_i, not the cosine term: 0.75 exactly, no noise at
all, and wrong. 0.75 is 191.25 of 255, which the 8-bit frame stores as 191: the 0.7490 measured. Cosine-weighted directions in both halves give two right answers; only the left half's spread shows that it
is not the estimator the lesson asked for. And a bounce ray started on the floor itself, with no offset, lost 15% of the
light on the course's GPU: some of the rays met the floor they started on, the mistake Lesson 129's offset is for.
Another GPU may lose more, less or none: how often a ray from exactly on a [[surface]] meets it is the GPU's.

## Step 5 · Two apps: a ball in a furnace, a box term by term {background}

Steps 1 to 4 measured one estimator on a floor, with a program in plain Vulkan (and Lesson 134's `PlanPathTracer`). Now two apps of yours, on your
framework, use the rendering equation: App A to trace paths whose answer is known, App B to look at its terms one at a
time.

**App A, a ball in a furnace.** [Lesson 134](lesson:134#step-3)'s furnace (Step 3 there) is a closed room whose every
wall gives off the same light E and [[reflects]] the same share a: whichever way a path goes, every step finds a wall
like that, so every path brings back E + aE + a²E + ..., at every pixel, with no grain. App A builds one from a single
sphere: scaled by 100 and seen from inside, it is the room; as it is, at the centre, it is a ball. Every [[surface]]
gives off E = (0.11, 0.13, 0.15), and the room [[reflects]] all it receives, a = 1, so a path of 4 bounces collects E five
times: 5 E = (0.55, 0.65, 0.75), which is Lesson 134's `FurnaceRadiance` of E, 1 and 4 bounces
([Lesson 134](lesson:134#step-9), Step 9).

The ball is painted in four bands, by the height of its normal, from the top: white, its directions cosine-weighted;
white under a clear coat, which [[reflects]] Schlick's share F and lets 1 - F through to the white beneath
([Lesson 38](lesson:38#step-4), Steps 2 and 4); grey, albedo 0.5; and white, its directions uniform over the
hemisphere. A white band [[reflects]] all it receives, so in the furnace it brings back the walls' 5 E and vanishes, but
only if its weight, `f x cos(theta) / pdf`, is right. The grey band shows, at exactly E + 0.5 x 4 E = 3 E. The uniform
band vanishes on average, but each of its samples weighs `2 cos(theta)`, from 0 to 2 (Step 2), so it shows as grain.
Twelve rows under the furnace are painted with `FurnaceRadiance` worked out on the CPU, beside the GPU's walls: where
the paths are right, there is no line between them. The right half is the same ball in a sky: a cull mask keeps the
room out of its rays ([Lesson 115](lesson:115#step-3), Step 3), so they meet the ball or nothing.

@figure furnace

**App B, a Cornell box term by term.** A white room with a red wall on the left and a green wall on the right, two
balls on its floor, and a square lamp in its ceiling of radiance (40, 36, 28). The only light is the lamp's, so the
integral over the hemisphere can be taken over the lamp instead: a direction that brings light is a direction towards
a point of the lamp, and a small piece of the lamp of area dA, at a distance r, seen at an angle theta' from the lamp's
own normal, covers a solid angle `dw = cos(theta') dA / r²`. Sixteen points of the lamp, the middle of each cell of a 4
by 4 grid, each standing for a sixteenth of its area, make the sum. Each of six [[views]] shows one term of it at every
pixel: what the [[surface]] gives off, L_e; its BRDF, f, shown times pi; the share of the lamp that reaches it, L_i;
Lambert's cosine, the very term of [Lesson 09](lesson:9#step-2) (Step 2 there), with the blended normal made unit length
again (Step 4 there); the solid angle the lamp covers; and what leaves, L_o, the sum of their products over the
sixteen points. The balls are Lesson 09's coarse sphere, 12 slices by 6 stacks, so that a normal left short shows. All
six [[views]] are drawn at four samples a pixel into one image and resolved into the target at the end
([Lesson 45](lesson:45#step-5), Step 5). The [[views]] show only light that comes straight from the lamp: no light that
bounced off a wall first, which App A's paths would add.

@figure lamp

@figure views

@image 135-reference-a.png,135-reference-b.png The two finished apps, as `RunApps` captures them: App A, 500 by 250, and App B, 768 by 512.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; what
`RunApps` said, without the "Why this matters" and "Hint" paragraphs under each failed check, is in
`renders/appvariants.out`). The validation layer is 1.4.357, on lavapipe, through the framework's own messenger, which
reports each error and lets the call go on (it returns `VK_FALSE`); a run in which the layer reported an error fails
at its end, on the count of errors, and `RunApps` stops at stage 4. Of a run's log, `appvariants.out` keeps the first 10 lines that name an error.
The values each check reads in the two reference pictures (0.7606, 0.0595, 0.2055, 0.3754 and the rest) are read by
the course's own `shadertool`, as `RunApps` reads them, in `renders/refvalues.out` (made by `renders/refvalues.sh`). A
run named a.. changes App A, b.. App B:

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 126 | no ray query walked: no `rayQueryProceedEXT` | stage 3 | "Every ray query is walked through the scene" |
| a02 | 134 | the loop stops a bounce early: `bounce < maxBounces` | stage 5, 3 of 9 | the walls 4 E, (112, 133, 153), and every band with them |
| a03 | 134 | the CPU's answer asked for one bounce more | stage 5, 8 of 9 | a line between the strip and the walls: spread 0.0654 |
| a04 | 134 | the throughput multiplied before the emission is added | stage 5, 3 of 9 | the walls 4 E; the grey band 0.2588 |
| a05 | 134 | the emission added without the throughput | stage 5, 7 of 9 | the grey band the walls' colour, 0.6497; the uniform band without grain |
| a06 | 134 | the groups the size over 8, rounded down, not the plan's | stage 5, 7 of 9 | the corner pixel black; the strip's last rows missing |
| a07 | 135 | the cosine term left out of the weight | stage 5, 2 of 9 | the furnace white |
| a08 | 135 | `f` the albedo, not the albedo over pi | stage 5, 2 of 9 | the furnace white |
| a09 | 135 | the uniform `pdf` written 1 / pi | stage 5, 7 of 9 | the uniform band 0.3902, as dark as the grey one |
| a10 | 135 | the uniform band weighted by the albedo alone, as if cosine-weighted | stage 5, 8 of 9 | the uniform band's grain gone: spread 0.0001 |
| a11 | 38 | the white under the coat given `f = 1 / pi`, not `(1 - F) / pi` | stage 5, 8 of 9 | the coated band glows at its rim: 0.6763 |
| a12 | 38 | the mirror's weight F, not F over the probability of choosing it | stage 5, 8 of 9 | the coated band darker: 0.6257 |
| a13 | 38 | the coat's F0 0.5, not 0.04 | passes, 9 of 9 | none: another coat, which conserves energy as well |
| a14 | 115 | the sky half's rays given the furnace's mask | stage 5, 8 of 9 | the room in the sky half: the corner pixel black |
| a15 | 135 | the cosine-weighted `pdf` written 1 / pi, without its cosine | stage 5, 2 of 9 | the walls (75, 88, 102), and grain on the white band: 0.0115 |
| a16 | 134 | the room 10 in radius, not 100 | passes, 9 of 9 | none |
| a17 | 134 | the room's normal pointing out, like the ball's | stage 5, 2 of 9 | every path leaves the room at its first bounce: the walls E, (28, 33, 38) |
| a18 | 129 | every bounce ray started on its [[surface]], not lifted off it | stage 5, 7 of 9 | the coated band 0.6397, the grey band 0.3330 |
| b01 | 45 | no multisampling: the [[views]] drawn into the target at one sample | stage 5, 10 of 11 | the edge pixel all white, (185, 181, 173) |
| b02 | 45 | the resolve keeps sample 0, not the average | stage 4 | `VUID-VkRenderingAttachmentInfo-imageView-06129` |
| b03 | 45 | the pipeline made for one sample, the images for four | stage 4 | `VUID-vkCmdDrawIndexed-multisampledRenderToSingleSampled-07285` and `-07286`, six times each (`renders/b03log.out`) |
| b04 | 45 | no resolve: `VK_RESOLVE_MODE_NONE` | stage 5, 2 of 11 | the target never written: black |
| b05 | 09 | the blended normal used as it arrives | stage 5, 10 of 11 | the ball between its corners 0.7291, not 0.7606 |
| b06 | 09 | the same, with the direction to the lamp made unit length by `normalize` | stage 5, 10 of 11 | the same, 0.7291 |
| b07 | 09 | Lambert's cosine not kept at 0 or above | stage 5, 10 of 11 | near the ball's shadow line 0.0422, not 0.0595 |
| b08 | 09 | the direction to the lamp not made unit length | stage 5, 6 of 11 | the cosine times the distance: the floor white |
| b09 | 135 | `f` the albedo, not the albedo over pi | stage 5, 10 of 11 | the floor's L_o 0.9707, not 0.3754 |
| b10 | 135 | the lamp's own cosine left out of `dw` | stage 5, 9 of 11 | the floor's solid angle 0.2199, not 0.2055; L_o 0.4013 |
| b11 | 135 | `dw` not divided by the distance squared | stage 5, 9 of 11 | the floor's solid angle 0.9329; L_o white |
| b12 | 135 | `dw` without the lamp's area over its points | stage 5, 9 of 11 | the solid angle and L_o white |
| b13 | 135 | the cosine left out of what is [[reflected]] | stage 5, 10 of 11 | the floor's L_o 0.4013 |
| b14 | 135 | no test for the balls in the way | stage 5, 10 of 11 | the small ball's shadow lit: (255, 230, 178) |
| b15 | 135 | L_o without L_e | stage 5, 10 of 11 | the lamp black in L_o |
| b16 | 135 | the [[view]] of f shows f itself, not f times pi | stage 5, 9 of 11 | the red wall (51, 5, 4) |
| b17 | 135 | the emission read at the albedo's offset | stage 5, 1 of 11 | every wall gives off light: (191, 172, 134) in L_e |
| b18 | 135 | the vertex shader passes 0 for the emission | stage 5, 9 of 11 | the lamp black in L_e and L_o |
| b19 | 135 | the lamp sampled at its centre alone | stage 5, 9 of 11 | the ball's shading [[moved]]: 0.7722 and 0.0419 |
| b20 | 09 | the floor's normal pointing down, out of the box | stage 5, 9 of 11 | the floor's cosine and L_o 0 |

The lessons are those each mistake belongs to: this lesson's (135), and the older ones the apps use (134 and 38 in
App A, 09 and 45 in App B), with three that belong to lessons the apps lean on: a01 to Lesson 126's queries, a query never walked; a14 to Lesson 115's masks; and a18 to Lesson 129's offset from the [[surface]].

Two of them, as `RunApps` captured them. In App A, the white under the coat given `f = 1 / pi`: the coat and the white
together send back more than arrives, most at a grazing angle, where F is largest, and the band glows at its rim
against the walls (run a11). In App B, the direction to the lamp left at its length: every cosine is multiplied by the
distance, and the [[views]] of the cosine and of L_o turn white (run b08):

@image 135-a11-coat-no-one-minus-f.png,135-b08-lamp-direction-not-unit.png Left: App A with the white under the coat not taking 1 - F (run a11). Right: App B with the direction to the lamp not made unit length (run b08).

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4.

Two mistakes pass, each pass measured, and its reason said where the code is written: the coat's F0 (a13: the furnace sees
energy, not F, Step 13), and a room ten times smaller (a16: a wall's bounce rays meet the ball a hundred times more often, worked out from
the solid angle it covers, still too rarely for a check to see, Step 9).

# Part 2 · Where the code goes

## Step 7 · Two apps, four files and five {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/135a/Source/` (new) | `main.cpp`, `Furnace.hpp`, `Furnace.cpp`, `Shaders/furnace.comp` | 8 to 13 |
| `Apps/135b/Source/` (new) | `main.cpp`, `Cornell.hpp`, `Cornell.cpp`, `Shaders/box.vert`, `Shaders/terms.frag` | 14 to 18 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). App A's README gives its shader's first lines: the set, the push constants and the
constants are the contract between the shader and its app, and the numbers the checks read the picture by. App B's
README gives the box, wall by wall, and the lamp's and the [[views]]' constants, for the same reason.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 134](lesson:134) (the furnace and its exact answer, `FurnaceRadiance`; the bounce loop, which adds
  what each [[surface]] gives off times the throughput, then multiplies the throughput; and `PlanPathTracer`, the
  groups and the most rays of a frame) and [Lesson 38](lesson:38) (Schlick's F, and the white beneath a coat taking
  only the 1 - F that the coat lets through, so that the two together [[reflect]] no more than arrives).
- App B uses [Lesson 09](lesson:9) (Lambert's cosine, kept at 0 or above, between a normal and a direction both of
  length 1, the blended normal made unit length again) and [Lesson 45](lesson:45) (`ChooseSampleCount`, images of four
  samples a pixel, and `MakeResolvingColorAttachment`, which averages each pixel's samples into the target).

`RunApps 135` runs both apps, App A and then App B, each through the five stages; `RunApps 135a` runs only App A. Run
`RunApps.bat 135a` (Linux: `./RunApps.sh 135a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, its options, and a device that can trace {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Furnace.hpp` and `Furnace.cpp`. The class
`Apps::Furnace` declares two options of its own, `--samples` (paths a pixel, 64) and `--max_bounces` (bounces after the
camera's ray, 4); makes a device that can build acceleration structures and ask ray queries from compute shaders; and
each frame clears the whole target to one dark grey and leaves it in the layout the framework expects. Its result: a
captured frame of one colour. A GPU without one of the three extensions or the three features is not chosen, and a
device that cannot be made comes back from `Setup` as an error, which the framework logs before it ends the run with
code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **Two options, declared in the constructor.** `AddOption` names an option and the variable it is read into; the
   framework parses the command line before `Setup`, so the variable holds the default unless the command line gave
   another value ([Lesson 37](lesson:37#step-17), Step 17). The paths a pixel and the bounces are what a path tracer
   is asked for, and Lesson 134's plan takes both.
3. **Three extensions, three features.** As Lesson 126's App A ([Lesson 126](lesson:126#step-8), Step 8):
   `VK_KHR_acceleration_structure` for the structures and their builds, `VK_KHR_ray_query` for the queries, and
   `VK_KHR_deferred_host_operations`, which the first requires; and the features `accelerationStructure`, `rayQuery`
   and Vulkan 1.2's `bufferDeviceAddress`, since every input of a build is named by an address. `RunSteps`
   ([Lesson 37](lesson:37#step-11), Step 11) runs the step and logs it if it fails; a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) with `ComputeOperations()` asks for a queue family that can dispatch. Drawing (graphics operations), on by default, stays
   asked for: Step 10's blit needs it (`VUID-vkCmdBlitImage-commandBuffer-cmdpool`).
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` fills it with
   a dark grey, (0.1, 0.1, 0.1), a stand-in until Step 10 traces; it goes on to its `FinalLayout()`. One command buffer,
   begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Furnace.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Furnace`.
2. `Furnace.hpp`: the class `Furnace`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, and two `uint32_t` members, `samples_` of `64u` and
   `maxBounces_` of `4u`.
3. `Furnace.cpp`: the constructor passes the name `"Furnace"` and a one-line brief to `App`, then calls `AddOption()`
   twice: `"samples"` into `samples_`, and `"max_bounces"` into `maxBounces_`, each with a line of help.
4. `Setup`: return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`;
   `RequireExtension()` of `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`,
   `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME` and `VK_KHR_RAY_QUERY_EXTENSION_NAME`; `Require()` of
   `accelerationStructure` of `VkPhysicalDeviceAccelerationStructureFeaturesKHR`, `rayQuery` of
   `VkPhysicalDeviceRayQueryFeaturesKHR` and `bufferDeviceAddress` of `VkPhysicalDeviceVulkan12Features`; return
   `CreateDevice()` given that set, [[moved]] in.
5. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
6. Move the target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage()`, colour aspect; clear it with `vkCmdClearColorImage()` to `0.1f` in red, green and blue and
   `1.f` in alpha, over its one level and one layer.
7. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::Furnace`, derived from `FRG::Framework::App`, in `Source/Furnace.hpp` and `Source/Furnace.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the options `samples`, default 64, and `max_bounces`, default 4 | the checks run with the defaults. With one bounce fewer the walls collect 4 E, (112, 133, 153), and "The furnace's walls bring back their light times the bounces plus one" fails (run a02 makes that loop's mistake, Step 6). No check reads the number of paths exactly (the uniform band's grain, 0.035 at 64 paths, need only be above 0.02): checked only by reading it. Run with `--max_bounces 1`, only 3 of the 9 checks pass and the walls are (56, 66, 76) (`renders/play.out`, Step 19).
the three extensions and the three features | the app builds structures and its shader asks queries. Lesson 126 measured a device without `rayQuery`: the layer reports the shader's module and stage 4 stops (Lesson 126, Step 6, run a19).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame.

@checks Stage 3 first looks for `Source/Shaders/furnace.comp`, which Step 10 writes: no check is read until then.

@hint
Lesson 126's App A started the same way; the sample in `Framework/App.hpp`'s comment is the shape of the class.
`AddOption` takes the option's name without its dashes, a line of help and the variable. `Require` takes a pointer to
a member, `&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery`, and every setter of the set returns the set, so the seven
calls chain. The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its setters, then `std::move` it into
`CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Furnace>(argc, argv)

Furnace(): App("Furnace", "A banded ball in a furnace and in a sky: ...")
    AddOption("samples", "Paths a pixel", samples_)            64
    AddOption("max_bounces", "Bounces after ...", maxBounces_)  4

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.ComputeOperations()
                  .RequireExtension(acceleration structure)
                  .RequireExtension(deferred host operations)
                  .RequireExtension(ray query)
                  .Require(accelerationStructure)
                  .Require(rayQuery)
                  .Require(bufferDeviceAddress, of Vulkan 1.2)
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST, (0.1, 0.1, 0.1, 1),
                         the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · One sphere: the room and the ball {think}

@job
`BuildScene`, a new step of `Setup`, `"scene"`: the scene both halves trace. One mesh, a sphere of radius 1, in one
bottom level; two [[instances]] of it in one top level: the room, the sphere scaled by 100, custom index 0, mask
`0x01`; and the ball, the sphere as it is at the centre, custom index 1, mask `0x02`. It logs the scene and the top
level's size. A mesh the engine finds wrong, or an [[instance]] `MakeInstance` refuses, ends `Setup` with
`InvalidArgument`; a build that fails ends it with the build's error.

@idea
1. **One mesh, two uses.** A furnace must be closed, so that no path gets out: a sphere seen from inside is a room
   with no way out. The same sphere at the centre is the ball. One bottom level serves both: each [[instance]] places
   it with its own transform.
2. **A room far larger than the ball.** A wall's bounce rays go everywhere above it, and the few that meet the ball's
   grey band come back with less (the grey band keeps half of what follows): a pixel of wall would then be a little
   darker than 5 E. Seen from 100 away,
   the ball covers so little of a wall's sky that about one bounce ray in 10,000 meets it.
3. **The bottom level.** `Common::MakeSphere(1, 64, 32)` (`Common/Shapes.hpp`, shipped with the framework) gives a
   `Common::Mesh`, its vertices and indices; two `HostBuffer`s hold them, with the usages a build reads by address;
   `ValidateTriangles` ([Lesson 114](lesson:114#step-8), Step 8) lists what is wrong with the description, none when
   nothing is, and `DescribeTriangles` (Step 8 there) makes the geometry; `BuildBottomLevel` ([Lesson 118](lesson:118#step-10), Step 10) builds it, or returns an error.
4. **Two [[instances]], told apart.** The custom index says what a ray hit: the shader turns the room's normal inwards
   and the ball's outwards by it. The mask says which rays may hit it: a ray's cull mask must share a bit with an
   [[instance]]'s mask ([Lesson 115](lesson:115#step-3), Step 3). The furnace's rays will carry `0x03` and see both;
   the sky half's carry `0x02` and see only the ball. `MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9) packs each record, or returns
   nothing for one that does not fit; `BuildTopLevel` ([Lesson 118](lesson:118#step-10), Step 10) builds the two, or
   returns an error.

@plan
1. In an unnamed namespace in `Furnace.cpp`: the custom indices `kRoom` of `0u` and `kBall` of `1u`; the masks
   `kRoomMask` of `0x01u` and `kBallMask` of `0x02u`, as `uint8_t`; and `kRoomRadius` of `100.f`.
2. `Furnace.hpp`: a private `BuildScene()` returning a result, and two optional `AccelerationStructure` members,
   `sphere_` and `scene_`.
3. `Setup`: a second step, `"scene"`, which returns `BuildScene()`.
4. `BuildScene`: `MakeSphere()` of `1.f`, `64u` and `32u`; its vertices and its indices, each in a `HostBuffer()` with
   the usages `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR` and
   `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`; any error, returned.
5. A `TriangleMeshDesc` of both buffers' `DeviceAddress()`, the vertex count, a stride of the size of
   `Common::Vertex3D`, and the index count; if `ValidateTriangles()` lists a problem, return `InvalidArgument` with
   the first; else `BuildBottomLevel()` of `DescribeTriangles()` of it, named `"sphere"`, into `sphere_`.
6. Two records through `MakeInstance()`: the room, its transform `glm::scale()` by `kRoomRadius`, `kRoom`,
   `kRoomMask`; the ball, the identity, `kBall`, `kBallMask`; each with the sphere's `Address()`. A refusal returns
   `InvalidArgument`.
7. `BuildTopLevel()` of the two records, named `"scene"`, into `scene_`; log the scene and the top level's `Size()`;
   return success.

@rules
the room: the sphere scaled by 100, custom index 0, mask `0x01`; the ball: the sphere itself, custom index 1, mask `0x02` | the shader turns the normal inwards for custom index 0 and gives the sky half's rays the cull mask `0x02`. Measured with the room's normal pointing out, like the ball's: every path leaves the room at its first bounce, the walls are E alone, (28, 33, 38), and 7 of the 9 checks fail (run a17). Measured with the sky half's rays given the furnace's mask: they meet the room, which gives off nothing there and lets nothing out, and the last pixel, sky in the reference, is black: "The last row and column are traced" fails (run a14).
the room's radius 100 | a wall's bounce ray meets the ball about once in 10,000 at 100 (the ball's solid angle seen from 100 away, cosine-weighted; worked out, not measured), a hundred times as often at 10. Measured at 10: all five stages still pass (run a16): no check here sees the difference, so it is checked only by reading it.
`Common::MakeSphere(1, 64, 32)`, a stride of 32 bytes, the size of `Common::Vertex3D` | the build reads a position every 32 bytes. Lesson 115 measured a stride of 12 on meshes of `Common::Vertex3D`: the build took normals and uvs for positions, and the spheres became splinters (Lesson 115, Step 6, run b12). The checks read regions inside the bands, away from the edges a coarser sphere would move: checked only by reading it.

@checks Still stage 3.

@hint
Lesson 126's Step 9 built a bottom level the same way; here there is one mesh where it had two. An
`AsInstanceDesc` takes the transform as 16 floats, column by column: `glm::value_ptr` gives them in that order. The
trap: the mask is a `uint8_t` field of its own, beside the custom index; left at its default, `0xFF`, the room is hit
by every ray, the sky half's too.

@pseudo
kRoom = 0, kBall = 1; kRoomMask = 0x01, kBallMask = 0x02; kRoomRadius = 100

BuildScene:
    mesh = MakeSphere(1, 64, 32)
    vertices, indices = HostBuffer of each, usages build input read only
                        and shader device address; errors returned
    desc: both DeviceAddress()es, the counts, stride 32
    if ValidateTriangles(desc) lists a problem: Failed(InvalidArgument)
    sphere_ = BuildBottomLevel(DescribeTriangles(desc), "sphere")
    records:
        room: scale(kRoomRadius), customIndex kRoom, mask kRoomMask
        ball: identity,           customIndex kBall, mask kBallMask
        each MakeInstance(...); refused: Failed(InvalidArgument)
    scene_ = BuildTopLevel(records, "scene")
    log "the scene: a room of radius 100 round a ball ..., N bytes"
    return Ok()

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the scene is first built at Step 10.

## Step 10 · The picture, the plan, and the camera's rays {think}

@job
Everything a frame needs, and the shader in its first form. `MakePicture`: an image the shader writes. `MakePipeline`:
the set (the picture at binding 0, the top level at binding 1), Lesson 134's plan of the frame, the furnace's answer
worked out on the CPU, and the compute pipeline from `Shaders/furnace.comp` with 24 bytes of push constants. Each frame
dispatches the plan's groups, then blits the picture onto the target. `Shaders/furnace.comp`, new: its first lines as
the README gives them; one invocation a pixel; the strip under the furnace painted with the CPU's answer; and for every
other pixel one ray query from the camera, through the pixel, walked to its closest hit. For now a pixel is what that
first step of a path finds: in the furnace, whatever the ray meets gives off E; in the sky half, a ray that meets
nothing brings the sky, and the ball, which gives off nothing, is black. A plan whose groups the GPU cannot dispatch
ends `Setup` with `NotSupported`.

@idea
1. **A picture of the shader's own.** A compute shader writes through a storage image. The offscreen target could be
   one, but with `--window` the target is a swapchain image, which the framework makes for drawing and copying only
   ([Lesson 37](lesson:37#step-16), Step 16): so the shader writes an `R8G8B8A8_UNORM` image of the target's size, and
   the frame blits it onto the target, pixel for pixel, as Lesson 126's apps did. `ImageBuilder`
   ([Lesson 26](lesson:26#step-19), Step 19) makes it, or returns an error. The shader reaches it and the scene through
   one set: `DescriptorSetLayoutBuilder` ([Lesson 30](lesson:30#step-14), Step 14) builds the set layout,
   `DescriptorAllocatorBuilder` (Lesson 30, Step 18) an allocator whose `Allocate` returns the set, and
   `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Steps 11 and 13) writes both bindings into it.
2. **Lesson 134's plan.** `PlanPathTracer` ([Lesson 134](lesson:134#step-10), Step 10) takes the frame's size, the
   paths a pixel, the bounces and the group's size, 8 by 8, and returns the groups, rounded up, and the most rays a
   frame can trace: 500 by 250 pixels, 64 paths of up to 5 rays, 40,000,000. 500 and 250 are not multiples of 8: the
   groups, 63 by 32, reach past the picture's edge, and an invocation with no pixel returns. `ValidateDispatch`
   ([Lesson 55](lesson:55#step-11), Step 11) checks the groups against the GPU's limits, which `QueryComputeLimits`
   (Step 10 there) reads, and returns the problems it finds, none when they fit; `ComputePipelineBuilder`
   ([Lesson 55](lesson:55#step-13), Step 13) builds the pipeline, or returns an error.
3. **The furnace's answer, from the CPU.** `FurnaceRadiance` ([Lesson 134](lesson:134#step-9), Step 9) of E, an albedo
   of 1 and the bounces is 5 E. It goes to the shader in the push constants, beside the bounces and the paths, and the
   shader paints the furnace's last 12 rows with it. The push block is a `vec4` and two `uint`s, 24 bytes: the `vec4`
   first, so nothing needs padding.
4. **The camera, one for each half.** Each half is a square of 250 by 250 with its own pinhole at the same eye: the
   pixel's place in its half, the column modulo half the width. The direction is built as Lesson 126's
   ([Lesson 126](lesson:126#step-11), Step 11): `forward`, `right` across it and the world's up, the camera's `up`
   across those two, and the pixel's centre from -1 to 1.
5. **One query, walked to the end.** `gl_RayFlagsOpaqueEXT` alone, so the traversal keeps the closest hit;
   `rayQueryProceedEXT` until it returns false; then the committed intersection's type. The cull mask is `0x03` in the
   furnace and `0x02` in the sky half: Step 9's masks.
6. **The frame.** The picture from `UNDEFINED` to `GENERAL`, the layout a storage image is written in; the pipeline,
   the set, the push constants, the dispatch; the picture to `TRANSFER_SRC_OPTIMAL`; the target to
   `TRANSFER_DST_OPTIMAL`; the blit; the target to its `FinalLayout()`.

@plan
1. `Furnace.hpp`: the struct `Push`: a `float` array `furnace` of 4, then `uint32_t` `maxBounces` and `samples`;
   private `MakePicture()` and `MakePipeline()`; the members `picture_`, `setLayout_`, `sets_`, `set_`, `trace_`,
   `groups_` and `push_`.
2. `Furnace.cpp`: `kEmission`, a `RayTracing::Vec3` of `0.11f`, `0.13f` and `0.15f`; `kGroup` of `8u`; and a
   `static_assert` that `Push` is `24u` bytes.
3. `Setup`: two more steps, `"picture"` and `"pipeline"`.
4. `MakePicture`: an `ImageBuilder()` of the target's size, `VK_FORMAT_R8G8B8A8_UNORM`, the usages
   `VK_IMAGE_USAGE_STORAGE_BIT` and `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, named `"picture"`, built into `picture_`.
5. `MakePipeline`: a set layout of binding 0, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, and binding 1,
   `VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR`, both for `VK_SHADER_STAGE_COMPUTE_BIT`; an allocator of one set
   with one of each; the set allocated; the picture's view written at binding 0 in `VK_IMAGE_LAYOUT_GENERAL`, and
   `scene_`'s handle at binding 1.
6. `PlanPathTracer()` of the target's size, `samples_`, `maxBounces_` and `kGroup` by `kGroup` by `1u`; if
   `ValidateDispatch()` of its groups, the group's size and `QueryComputeLimits()` of the GPU (`PhysicalHandle()`)
   lists a problem, return `NotSupported` with the first; keep the groups in
   `groups_`; log them and the plan's most rays.
7. `FurnaceRadiance()` of `kEmission`, `1.f` in each channel and `maxBounces_`; `push_` holds its three numbers and
   `1.f`, then `maxBounces_` and `samples_`; log the answer.
8. A `ComputePipelineBuilder()` with the shader at `ShaderPath()` of `"Shaders/furnace.comp"`, the set layout, and a
   push-constant range for the compute stage, at `0u`, the size of `Push`; built into `trace_`.
9. `ExecuteIteration`, in place of Step 8's clear: the picture from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_GENERAL`; `Bind()` the pipeline; `vkCmdBindDescriptorSets()` with the set;
   `vkCmdPushConstants()` of `push_`; `vkCmdDispatch()` of `groups_`; the picture to
   `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
10. The target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdBlitImage()` of the
    whole picture onto the whole target, `VK_FILTER_NEAREST`; the target to its `FinalLayout()`.
11. `Shaders/furnace.comp`, new: the first lines, as the README gives them, but `kPi`, `kRoom`, `kGrey`, `kF0` and
    `kLift`, which later steps add; and `Sky()`, as the README gives it.
12. `main`: the pixel from `gl_GlobalInvocationID`; the size from `imageSize()`; an invocation outside it returns. The
    half's width; the pixel is in the furnace if its x is below it.
13. In the furnace, in the last `kSwatchRows` rows: `imageStore()` of the push block's `furnace`, alpha `1.0`; return.
14. `forward`, `right`, `up`, the pixel's centre in its half from -1 to 1, the aspect and the direction, as the README
    gives them; the mask, `kFurnaceMask` in the furnace, else `kSkyMask`.
15. For now: one query, `rayQueryInitializeEXT()` with the scene, `gl_RayFlagsOpaqueEXT`, the mask, `kEye`, `0.0`, the
    direction and `1000.0`; `rayQueryProceedEXT()` until it returns false. Nothing committed: `Sky()` of the
    direction in the sky half, black in the furnace. Something committed: `kEmission` in the furnace, black in the sky
    half. `imageStore()` of it, alpha `1.0`.

@rules
== The app
the picture `R8G8B8A8_UNORM`, storage and transfer source; written in `GENERAL`; blitted onto the target | the shader declares it `rgba8` (the README's first lines), and a storage image is written in `GENERAL`. With `--window` the target, a swapchain image, has no storage usage (Lesson 37, Step 16): the blit works either way.
the groups from `PlanPathTracer`, rounded up | 500 by 250 is not a multiple of 8. Measured with the size divided by 8, 62 by 31 groups: the last 4 columns and 2 rows are never written, the corner pixel is black, "The last row and column are traced" and "No seam between the furnace and FurnaceRadiance" fail (run a06).
`push.furnace`: `FurnaceRadiance` of `kEmission`, 1 in each channel, and the same bounces the shader runs | the strip and the walls must be one colour. Measured with the CPU's answer asked for one bounce more: the strip is 6 E, and "No seam between the furnace and FurnaceRadiance" fails, spread 0.0654 (run a03).
the push block: a `vec4` at offset 0, then two `uint`s at 16 and 20, 24 bytes | the shader's `push_constant` block in the README; `Furnace::Push` must lay its bytes out the same, which the `static_assert` holds to.
== The shader
the first lines and the constants as the README gives them | the app's set and push constants match the declarations, and the checks read the picture at the places these numbers put the ball and the bands.
each half its own square view: the column modulo half the width | the README's camera: each half sees the ball the same way. The left half's checks do not depend on it (there the column modulo half the width is the column itself). In the right half only the corner pixel is checked, and no run left the modulo out: checked only by reading it.
every query walked with `rayQueryProceedEXT` until it returns false | a query commits nothing until it is walked. Measured with no `rayQueryProceedEXT` anywhere: stage 3 stops, "Every ray query is walked through the scene" (run a01).
the cull mask `0x03` in the furnace, `0x02` in the sky half | Step 9's masks: the sky half must not see the room (run a14, Step 9).

@checks

@hint
Lesson 126's App A made its picture, set and blit the same way. The plan's `groups` is a `DispatchSize`, the same type
`ValidateDispatch` takes. `FurnaceRadiance` takes and returns a `RayTracing::Vec3`, three floats in a `std::array`.
In the shader, `pixel.x % halfWidth` is the column in its half. The trap: in the furnace a ray that meets nothing
brings nothing, never the sky: the room is closed, and a path that got out would be a hole in it.

@pseudo
MakePicture: ImageBuilder: target's size, R8G8B8A8_UNORM,
             STORAGE | TRANSFER_SRC, "picture" -> picture_

MakePipeline:
    set layout: 0 storage image, 1 acceleration structure (compute)
    allocator of 1 set; set_ = Allocate; write picture view (GENERAL)
        at 0, scene_ at 1
    plan = PlanPathTracer({width, height}, samples_, maxBounces_,
                          {8, 8, 1})
    limits = QueryComputeLimits(the GPU)
    if ValidateDispatch(plan.groups, {8, 8, 1}, limits) lists a problem:
        Failed(NotSupported)
    groups_ = plan.groups; log groups and plan.maxRaysPerFrame
    answer = FurnaceRadiance(kEmission, {1, 1, 1}, maxBounces_)
    push_ = {answer, 1}, maxBounces_, samples_; log answer
    trace_ = ComputePipelineBuilder: "Shaders/furnace.comp", the layout,
             push range COMPUTE, 0, sizeof(Push)

ExecuteIteration: picture UNDEFINED -> GENERAL; bind, set, push,
    dispatch(groups_); picture -> TRANSFER_SRC; target UNDEFINED ->
    TRANSFER_DST; blit, NEAREST; target -> FinalLayout(); submit

furnace.comp main:
    pixel, size; outside: return
    halfWidth = size.x / 2; furnace = pixel.x < halfWidth
    if furnace and pixel.y >= size.y - kSwatchRows:
        imageStore(push.furnace.rgb, 1); return
    forward, right, up, screen (column pixel.x % halfWidth), primary
    mask = furnace ? kFurnaceMask : kSkyMask
    for now: one query from kEye along primary, mask, 0 to 1000, walked
        nothing: Sky(primary) in the sky half, else black
        a hit:   kEmission in the furnace, else black
        imageStore(colour, 1)

@mine

@seen Every stage runs now. In the furnace each pixel is what the camera's ray meets gives off, E, a dark (28, 33, 38), and the ball is gone already: it gives off E too. The strip at the bottom is the CPU's 5 E. In the sky half the sky shows, and the ball, which gives off nothing, is black. Two checks pass: the corner pixel, which is sky, and the white band's grain, since a picture of one colour has none.

## Step 11 · Lesson 134's loop: every surface white {think}

@job
`Shaders/furnace.comp` again: the first step's stand-in becomes paths. For each of `samples` paths a pixel, Lesson
134's loop from the eye along the camera's ray: at every [[surface]] it meets, add what the [[surface]] gives off (in
the furnace) times the throughput; after the last bounce, stop; else choose a direction, multiply the throughput by
that sample's weight, `f x cos(theta) / pdf`, and go on from just off the [[surface]]. A ray that meets nothing adds the
sky in the sky half and nothing in the furnace, and ends the path. The pixel is the mean of its paths. For now every
[[surface]], the ball's four bands too, is white with cosine-weighted directions: Step 12 paints the bands.

@idea
1. **Lesson 134's loop.** A path is a loop of at most `maxBounces + 1` steps ([Lesson 134](lesson:134#step-9), Step
   9): at each, add the [[surface]]'s emission times the throughput, the share of light that has survived so far; then,
   unless this was the last step, multiply the throughput by what the bounce keeps and trace the next ray. The order is
   the arithmetic: emission first, at the throughput the path arrived with.
2. **The weight is the rendering equation's sample.** One direction w, chosen with density `pdf`, stands for the whole
   hemisphere: the light it brings counts `f x cos(theta) / pdf` times (Step 2). Lesson 134 multiplied by the albedo
   alone because its directions were cosine-weighted; here the three terms are written out, so that Step 12 can
   change how the directions are chosen without touching the loop.
3. **Cosine-weighted directions about any normal.** A point of the unit disc, `sqrt(r)` from its centre at an angle
   2π times another number, lifted onto the hemisphere: `pdf = cos(theta) / pi`. For a white [[surface]],
   `f = 1 / pi`, so the weight is exactly 1. The direction is built about +z and turned to stand on the normal by Duff
   and others' basis, as Lesson 126's occlusion rays were ([Lesson 126](lesson:126#step-13), Step 13).
4. **Random numbers a pixel.** A state for each pixel from its x and y through Lesson 126's "lowbias32" hash, and each
   number the state hashed again, its top 24 bits over 2^24, from 0 to just under 1: a float holds 24 bits exactly. The
   constant `0x9E3779B9` is XORed in because the hash sends 0 to 0: without it, pixel (0, 0)'s state would be 0 for
   ever.
5. **The normal, and a step off the [[surface]].** The ball is at the centre: its normal is the hit point made unit
   length, and the room's the opposite, inwards, chosen by the custom index. The next ray starts 0.001 along the
   normal, with tmin 0: every coordinate here is under 100, where a float's step is far below 0.001
   ([Lesson 129](lesson:129), whose `OffsetRayOrigin` [[handles]] any size).
6. **What the furnace shows now.** Every [[surface]] gives off E and keeps all it receives at a weight of exactly 1:
   every path brings back 5 E, and the ball, white all over, vanishes into the walls.

@figure furnace

@plan
1. The constants `kPi`, `kRoom` and `kLift`, as the README gives them.
2. `Hash()` of a `uint`, the "lowbias32" mix as the README gives it; `Random()` of an `inout` state: the state becomes
   `Hash()` of itself, and the result is its top 24 bits times `1.0` over `16777216.0`.
3. `AboutNormal()` of a direction and a normal, Duff and others' basis as the README gives it; `CosineDirection()` of
   a normal and the state: `r`, then the angle from a second number, and the direction about the normal.
4. In `main`, in place of Step 10's one query: the state, `Hash()` of x times `9781u`, XOR y times `6271u`, XOR
   `0x9E3779B9u`; a sum of `0.0`.
5. For each of `samples` paths: the origin `kEye`, the direction the camera's, the throughput `1.0`, the radiance
   `0.0`; for each bounce from `0u` up to and including `maxBounces`: a query from the origin along the direction, with
   the mask, from `0.0` to `1000.0`, walked.
6. Nothing committed: in the sky half, add the throughput times `Sky()` of the direction; leave the loop.
7. Else the hit point, the origin plus the committed distance times the direction; the room if the committed custom
   index is `kRoom`; the normal, `normalize()` of the point, negated for the room. In the furnace, add the throughput
   times `kEmission`. If this was the last bounce, leave the loop.
8. For now, every [[surface]]: `w` from `CosineDirection()`, `f` of `1.0` over `kPi`, `pdf` of the dot of `w` and the
   normal over `kPi`.
9. `cosTheta`, the dot of `w` and the normal; the throughput times `f`, `cosTheta`, over `pdf`; the next origin, the
   point plus `kLift` times the normal; the next direction, `w`.
10. After the loop, add the radiance to the sum. After all the paths, `imageStore()` of the sum over `samples`, alpha
    `1.0`.

@rules
the loop: bounce from 0 up to and including `maxBounces`; at a hit, the emission times the throughput first, then leave if it was the last bounce, then the throughput multiplied | Lesson 134's order (Step 9 there). Measured with `bounce < maxBounces`: 4 E on the walls, (112, 133, 153), 3 of 9 (run a02). Measured with the throughput multiplied before the emission is added: the walls 4 E too, 3 of 9 (run a04). Measured with the emission added without the throughput: the grey band 0.6497, the walls' colour, once Step 12 paints it (run a05).
the weight `f x cos(theta) / pdf`, with `f = 1 / pi` for white and `pdf = cos(theta) / pi`, cos(theta) the dot of `w` and the normal | Step 2: one sample of the integral. Measured with the cosine left out: the weight is 1 / cos(theta), and the furnace turns white, 2 of 9 (run a07). With `f` the albedo, not over pi: white, 2 of 9 (run a08). With the cosine-weighted pdf written 1 / pi, without its cosine: the walls (75, 88, 102) and the white band grainy, spread 0.0115, 2 of 9 (run a15).
in the furnace, a ray that meets nothing adds nothing | the room is closed: no ray gets out but through a gap between triangles, so this branch is for the sky half. Checked only by reading it.
the next ray from 0.001 along the normal, tmin 0 | measured with every bounce ray started on its [[surface]] itself: the coated band 0.6397 and the grey band 0.3330, 7 of 9 (run a18). A ray from exactly on a triangle may meet that triangle again: Step 4 measured it on the floor too, 15% of the light lost on the course's GPU, and how often it happens is the GPU's. (Lesson 129, Step 2, measured a related case on the CPU: shadow rays with `tmin` 0.001 from a rounded point, none of 20,000 at magnitude 1 and more the farther from the origin; [Lesson 129](lesson:129#step-2).)
a state for each pixel, the constant XORed in; each number the top 24 bits over 2^24 | each step of the hash sends 0 to 0, so without the constant pixel (0, 0)'s state starts at 0 and every number it draws is 0. Here no check reads pixel (0, 0), the furnace's corner, whose path, with every number 0, goes wall, coat (the mirror), wall, ... and still brings back 5 E (worked out, not measured): checked only by reading it.

@checks

@hint
`inout uint state` lets `Random` change the caller's state. The throughput is a `vec3`, and so are the radiance and
the sum. `rayQueryGetIntersectionInstanceCustomIndexEXT` returns an `int`: compare it with `int(kRoom)`. A path that
leaves the loop through a miss, or after the last bounce, still adds its radiance to the sum. The trap: `pdf` is the
dot of `w` and the normal over pi, not its y: the normal here points anywhere.

@pseudo
Hash(x): lowbias32
Random(inout state): state = Hash(state)
                     return float(state >> 8) * (1.0 / 16777216.0)
AboutNormal(local, n): Duff's basis, as the README
CosineDirection(n, inout state):
    r = Random(state); phi = 2 kPi Random(state); s = sqrt(r)
    return AboutNormal((cos(phi) s, sin(phi) s, sqrt(1 - r)), n)

main, after the camera's direction and the mask:
    state = Hash(x * 9781u ^ y * 6271u ^ 0x9E3779B9u); sum = 0
    for each of push.samples paths:
        origin = kEye; direction = primary; throughput = 1; radiance = 0
        for bounce = 0 .. push.maxBounces:
            query from origin along direction, mask, 0 to 1000, walked
            if nothing: if sky half: radiance += throughput * Sky(dir)
                        leave the loop
            p = origin + t * direction; room = custom index == kRoom
            n = room ? -normalize(p) : normalize(p)
            if furnace: radiance += throughput * kEmission
            if bounce == push.maxBounces: leave the loop
            w = CosineDirection(n, state); f = 1 / kPi
            pdf = dot(w, n) / kPi                     (for now: all white)
            cosTheta = dot(w, n); throughput *= f * cosTheta / pdf
            origin = p + kLift * n; direction = w
        sum += radiance
    imageStore(sum / samples, 1)

@mine

@seen The ball has vanished from the furnace: every [[surface]] is white, every path brings back 5 E, the walls (140, 166, 191), and there is no line above the strip. In the sky half the ball is lit by the sky, grainy. Seven checks pass; the grey band and the uniform band's grain wait for Step 12.

## Step 12 · The grey band and the uniform band {think}

@job
`Shaders/furnace.comp` again: the ball is painted by the height of its normal. Where the normal's y is above 0 it stays
white and cosine-weighted (Step 13 coats the lower half of that); from 0 down to -0.5 it is grey, albedo 0.5,
cosine-weighted; below -0.5 it is white with directions uniform over the hemisphere. The room stays white and
cosine-weighted. The loop does not change: only `w`, `f` and `pdf` do.

@idea
1. **A band by the normal.** The ball is centred at the origin, so its normal's y is the height of the point on it:
   above 0.5 the top cap, below -0.5 the bottom cap. The checks read rectangles well inside each band.
2. **Grey: the albedo is in `f`.** `f = 0.5 / pi` with the same cosine-weighted directions: each sample weighs 0.5.
   What the grey band's pixels collect: E where the camera's ray lands, then half of what each of the four bounces
   brings from the white walls, E + 0.5 x 4 E = 3 E, (0.33, 0.39, 0.45), with no grain at all.
3. **Uniform: the directions change, and so must `pdf`.** The height, which is the cosine, uniform from 0 to 1: equal
   steps of height hold equal areas of the hemisphere (Step 2), so every direction is as likely as any other, and
   `pdf = 1 / (2 pi)`, the hemisphere's 2 pi of solid angle. The direction goes round the normal at a random angle, as
   far out as a direction of length 1 can, `sqrt(1 - c²)`. The weight is `(1 / pi) x cos(theta) x 2 pi =
   2 cos(theta)`: right on average, 1, but from 0 to 2, sample by sample. In the furnace the band vanishes into its mean
   and shows only its grain.
4. **The estimator stays.** One line chooses `w`, `f` and `pdf` for each band; the multiplication by
   `f x cos(theta) / pdf` after it is Step 11's, for every band. That is the rendering equation's whole point here:
   any way of choosing directions estimates the same integral, if its `pdf` is the one it chose by.

@figure directions

@plan
1. The constant `kGrey`, and `UniformDirection()` of a normal and the state, as the README gives them: the cosine
   `c`, then the angle from a second number, the radius `sqrt()` of `1.0` less `c` squared, at least `0.0`, and the
   direction about the normal.
2. In the loop, in place of Step 11's one line: if the room, or the normal's y is above `0.0` (Step 13 changes it to
   `0.5`): white, cosine-weighted, as Step 11.
3. Else if the normal's y is above `-0.5`: grey, `w` from `CosineDirection()`, `f` of `kGrey` over `kPi`, `pdf` of
   the dot of `w` and the normal over `kPi`.
4. Else: white, `w` from `UniformDirection()`, `f` of `1.0` over `kPi`, `pdf` of `1.0` over `2.0` times `kPi`.

@rules
the bands by the normal's y: above 0.5 white and cosine-weighted, 0 to 0.5 the coat (Step 13), -0.5 to 0 grey, below -0.5 white and uniform | the checks read a rectangle inside each band, in the left half.
the grey band's `f`: 0.5 over pi | "The grey band [[reflects]] half: E plus half of four E": 3 E, measured 0.3895 (`renders/refvalues.out`). Measured with `f` the albedo, not over pi: white (run a08).
the uniform `pdf`: 1 / (2 pi) | the hemisphere is 2 pi of solid angle. Measured written 1 / pi: the band's mean 0.3902, half the light of each bounce lost, and "Uniform directions: right on average" fails (run a09).
the uniform band's weight from its own `pdf`, not the cosine-weighted one | measured with the cosine-weighted `pdf`, as if the directions were cosine-weighted, which weighs every sample by the albedo alone: the band's mean still passes, since the furnace's light is the same from every direction, but its grain is gone, spread 0.0001, and "Uniform directions: grainy" fails (run a10).

@checks

@hint
`max(0.0, 1.0 - c * c)` keeps the square root from a value a rounding step under 0. The uniform direction's height is
the random number itself, not its square root. The trap: with the albedo in `f`, the grey band's `pdf` is still the
cosine-weighted one: the way of choosing and the [[surface]]'s colour are separate terms.

@pseudo
UniformDirection(n, inout state):
    c = Random(state); phi = 2 kPi Random(state)
    s = sqrt(max(0, 1 - c * c))
    return AboutNormal((cos(phi) s, sin(phi) s, c), n)

in the loop, in place of Step 11's line:
    if room or n.y > 0.0:   w = CosineDirection;  f = 1 / kPi
                            pdf = dot(w, n) / kPi      (white)
    else if n.y > -0.5:     w = CosineDirection;  f = kGrey / kPi
                            pdf = dot(w, n) / kPi      (grey)
    else:                   w = UniformDirection; f = 1 / kPi
                            pdf = 1 / (2 kPi)          (uniform)

@mine

@seen All five stages pass. In the furnace only the grey band shows, and the uniform band's grain below it; the band from 0 to 0.5 is still plain white, and vanishes, so its check passes already.

## Step 13 · The clear coat: energy kept {think}

@job
`Shaders/furnace.comp` again: the band where the normal's y is from 0 to 0.5 becomes white under a clear coat, as
Lesson 38 built one. The coat [[reflects]] Schlick's share F of the light, as a mirror; the rest, 1 - F, goes through to
the white beneath, which sends it back out cosine-weighted. Each bounce on the band chooses one of the two at random,
the mirror with probability F, and weighs it so that the two together send back exactly what arrives: in the furnace
the band vanishes like the white above it.

@idea
1. **Schlick's F** ([Lesson 38](lesson:38#step-2), Step 2): `F0 + (1 - F0)(1 - cos)^5`, with F0 0.04 and the cosine
   between the normal and V, the direction back towards where the ray came from: for a mirror, the halfway vector H
   is the normal itself, so H · V is N · V ([Lesson 38](lesson:38#step-3), Step 3). Straight on, 4% is [[reflected]];
   at a grazing angle, nearly all.
2. **The white takes what the coat lets through** ([Lesson 38](lesson:38#step-4), Step 4): the diffuse part is the
   light that went in, `(1 - F)` of it, so the white's `f` is `(1 - F) / pi`. Together F + (1 - F) = 1: no more than
   arrives.
3. **One way out, chosen with its probability.** A path follows one direction. With probability F it takes the mirror:
   one direction exactly, which has no density, so its weight is what the mirror [[reflects]] over the probability of
   choosing it, `F / F`, 1. Otherwise, with probability 1 - F, a cosine-weighted direction, whose density is the
   probability of taking this way times the way's own, `pdf = (1 - F) cos(theta) / pi`; the weight
   `f x cos(theta) / pdf` is 1 again. A path through the coat keeps its throughput either way.
4. **What the furnace can and cannot see.** It sees energy: a coat that sends back more or less than arrives shows
   against the walls. It cannot see F's value: any F0 keeps the sum at 1, and the band vanishes just the same (Step 6
   measures F0 0.5).

@figure coat

@plan
1. The constant `kF0`, and `Schlick()` of a cosine, as the README gives them.
2. In the loop: the white test becomes the normal's y above `0.5`.
3. After it, a new case, the normal's y above `0.0`: `F`, `Schlick()` of the dot of the normal and the negated
   direction, at least `0.0`.
4. If `Random()` is below `F`: the next origin, the point plus `kLift` times the normal; the next direction,
   `reflect()` of the direction about the normal; the throughput times `F` over `F`; go on to the next bounce with
   `continue`.
5. Else: `w` from `CosineDirection()`, `f` of `1.0` less `F`, over `kPi`, and `pdf` of `1.0` less `F`, times the dot
   of `w` and the normal, over `kPi`. The lines after the cases do the rest, as for every band.

@rules
the white beneath the coat: `f = (1 - F) / pi`, `pdf = (1 - F) cos(theta) / pi` | Lesson 38's rule. Measured with `f = 1 / pi`: the band [[reflects]] F + 1, brightest at its rim, mean 0.6763, and "The coated band conserves energy: it vanishes too" fails (run a11).
the mirror's weight: F over the probability of choosing it, F | measured with the weight F: the mirror's paths lose all but F of their light, the band darkens, 0.6257, and the same check fails (run a12).
F at the cosine between the normal and the way back, N · V, at least 0; F0 0.04 | the coat is a mirror, so H is N (Lesson 38, Step 3). The furnace cannot see F's value: measured with F0 0.5, all five stages pass (run a13). In the sky half F decides how much sky the band mirrors, which the eye sees and no check reads: checked only by reading it.

@checks No check starts passing here: the coat's check passed from Step 11 on, when the band was plain white, since white vanishes too. It is the check a coat without its 1 - F fails (run a11).

@hint
`reflect(d, n)` is GLSL's mirror of `d` about the plane of `n`, with `n` of length 1. `continue` skips the lines after
the cases and goes on to the next bounce, so the mirror's case sets the origin and the direction itself. The trap: the
cosine for F is between the normal and the way back, the negated ray direction, not the new direction `w`.

@pseudo
Schlick(c) = kF0 + (1 - kF0) * pow(1 - c, 5)

in the loop, the cases:
    if room or n.y > 0.5:   white, cosine-weighted (Step 11)
    else if n.y > 0.0:      F = Schlick(max(dot(n, -direction), 0))
        if Random(state) < F:
            origin = p + kLift * n; direction = reflect(direction, n)
            throughput *= F / F; continue
        w = CosineDirection; f = (1 - F) / kPi
        pdf = (1 - F) * dot(w, n) / kPi
    else if n.y > -0.5:     grey (Step 12)
    else:                   uniform (Step 12)

@mine

@seen All five stages pass, as at Step 12: in the furnace the coated band still vanishes. In the sky half it now mirrors the sky, most at its rim.

## Step 14 · App B: the app, and the box {think}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Cornell.hpp` and `Cornell.cpp`. The class
`Apps::Cornell` makes a device that can draw, and builds the box once, in `Setup`: its five walls, the lamp and two
balls, as one list of vertices and one of indices, each copied into a buffer the GPU can read. Each frame clears the
target to black for now. A GPU without a queue that can draw is not chosen; a buffer that cannot be made ends `Setup`
with its error.

@idea
1. **The class, and one line of `main`**, as App A (Step 8): the framework runs it ([Lesson 37](lesson:37#step-21),
   Step 21).
2. **A device that can draw.** `GraphicsOperations()` asks for a queue family that can draw ([Lesson 06](lesson:6#step-16),
   Step 16); App B needs nothing more. Four samples a pixel is a question for the formats, not a feature: Step 15 asks
   it.
3. **A vertex of its own.** Every corner carries its position, its normal, its albedo and its emission: 40 bytes,
   `Cornell::Vertex`. The box is built straight in the world, so the vertex shader needs no model matrix.
4. **The box, from rectangles.** Each wall is one rectangle, a corner and two edges, made of two triangles; its
   normal points into the box. The lamp is one more rectangle, just under the ceiling, facing down, emission 1,
   albedo 0. The balls are `Common::MakeSphere(1, 12, 6)`, Lesson 09's coarse sphere ([Lesson 09](lesson:9#step-4), Step
   4): each vertex [[moved]] to its ball's centre plus its radius times its position, its normal kept.
5. **Two buffers.** `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) copies the vertices and the indices into
   buffers with vertex-buffer and index-buffer usage, which Step 15's draw binds.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Cornell.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Cornell`.
2. `Cornell.hpp`: the class `Cornell`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, `Setup` and `ExecuteIteration`; the struct `Vertex`: `glm::vec3` `position`, `normal` and `albedo`,
   and a `float` `emission`; a private `MakeBox()`; the members `indexCount_`, `vertices_` and `indices_`.
3. `Cornell.cpp`: a `static_assert` that `Vertex` is `40u` bytes; the colours `kWhite`, `kRed` and `kGreen`, and the
   two balls, as the README gives them.
4. The constructor passes the name `"Cornell"` and a one-line brief to `App`. `Setup`: `RunSteps()` of `"device"`, a
   `DeviceFeatureSet` with `GraphicsOperations()` given to `CreateDevice()`, [[moved]] in; and `"box"`, `MakeBox()`.
5. `MakeBox`: two vectors, of vertices and of indices. A local function that adds a rectangle: four corners, the
   corner, plus u, plus u and v, plus v, each with the normal, albedo and emission given; six indices, `0u`, `1u`,
   `2u`, `0u`, `2u`, `3u`, each plus the first new vertex's number.
6. The five walls, then the lamp, as the README's table gives them.
7. `MakeSphere()` of `1.f`, `12u` and `6u`; for each ball, every vertex at the centre plus the radius times its
   position, its normal, the ball's albedo, emission `0.f`; every index plus the ball's first vertex's number.
8. Keep the index count; `HostBuffer()` of the vertices with `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT` into `vertices_`;
   log the counts; return `HostBuffer()` of the indices with `VK_BUFFER_USAGE_INDEX_BUFFER_BIT` into `indices_`.
9. `ExecuteIteration`: as App A's Step 8, the target cleared, here to black, and left in its `FinalLayout()`.

@rules
the class `Apps::Cornell` in `Source/Cornell.hpp` and `Source/Cornell.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program, and the README asks for these names.
`Cornell::Vertex`: position, normal, albedo, emission, in that order, 40 bytes | the pipeline's attributes (Step 15) read each at its offset. Measured with the emission read at the albedo's offset: every wall gives off light, 1 of 11 (run b17).
every wall's normal into the box | Lambert's cosine is kept at 0 or above, so a wall whose normal points out of the box receives nothing. Measured with the floor's normal pointing down: the floor's cosine and its L_o 0, 9 of 11 (run b20).
the balls `Common::MakeSphere(1, 12, 6)` | the check "cos(theta): the ball's blended normal is unit length" reads the big ball between its corners, where the blend of this sphere's normals is shortest; a finer sphere has another shading there: checked only by reading it.
the lamp after the walls, emission 1, albedo 0 | the shaders tell the lamp by its emission (Step 16). The order is the README's; no check reads it: checked only by reading it.

@checks

@hint
`Common::MakeSphere` returns a `Mesh`: `vertices`, each a `Common::Vertex3D` with `position` and `normal`, and
`indices`. The rectangle helper can be a lambda that captures both vectors. `HostBuffer` has an overload that takes a
`std::span` of any trivially copyable type. The trap: each new rectangle's and ball's indices count from its own first
vertex, the vector's size before it was added to.

@pseudo
Vertex { vec3 position; vec3 normal; vec3 albedo; float emission }  40

Setup: RunSteps: "device": GraphicsOperations -> CreateDevice
                 "box": MakeBox()

MakeBox:
    quad(c, u, v, n, albedo, e): first = vertices.size()
        corners c, c+u, c+u+v, c+v, each {p, n, albedo, e}
        indices first + 0, 1, 2, 0, 2, 3
    quad: floor, ceiling, back, left (red), right (green)
    quad: the lamp, (-0.25, 1.99, -0.25), (0.5,0,0), (0,0,0.5),
          down, albedo 0, emission 1
    sphere = MakeSphere(1, 12, 6)
    for each ball: first = vertices.size()
        each v: {centre + radius * v.position, v.normal, albedo, 0}
        each index: first + index
    indexCount_ = indices.size()
    vertices_ = HostBuffer(vertices, VERTEX_BUFFER)
    indices_  = HostBuffer(indices, INDEX_BUFFER)

ExecuteIteration: clear the target to black, as App A's Step 8

@mine

@seen Every stage runs: App B's spec has no shader method checks, so stage 3 has nothing to look for, and the app clears the target to black. Two checks pass on black, for the wrong reason: a wall in the [[view]] of L_e gives off nothing, and the small ball's shadow in the [[view]] of L_i is black. Steps 16 and 18 make them pass for the right one.

## Step 15 · Four samples a pixel, six views, one resolve {think}

@job
`MakeSamples`: the sample count, four, and two images of four samples a pixel, colour and depth. `MakePipeline`: one
graphics pipeline from `Shaders/box.vert` and `Shaders/terms.frag`, for those images, with 80 bytes of push constants.
Each frame draws the whole box six times, once into each [[view]], all into the four-sample image, and the rendering
resolves it into the target as it ends. `Shaders/box.vert`, new: each corner to the screen. `Shaders/terms.frag`, new,
in a first form: every [[view]] shows the [[surface]]'s albedo. A GPU that cannot draw the target's format and the depth
format with four samples ends `Setup` with `NotSupported`.

@idea
1. **Four samples, if the GPU can.** `ChooseSampleCount` ([Lesson 45](lesson:45#step-13), Step 13) gives the highest
   count up to four that both formats can be drawn with; anything but four is refused, since the checks read edges
   averaged over four.
2. **Two images of four samples.** A colour image in the target's format and a depth image, `D32_SFLOAT`, each four
   samples a pixel, used only as attachments: what is drawn is resolved, and the samples themselves are never read.
3. **One pipeline, at four samples.** The vertex input as Lesson 21 taught it ([Lesson 21](lesson:21#step-16), Step
   16): binding 0 of 40 bytes, and the four attributes at their offsets. No culling: the walls are seen from inside.
   The depth test `LESS` with writes, so the balls hide the walls behind them. The sample count must be the images'
   ([Lesson 21](lesson:21#step-18), Step 18).
4. **Six [[views]].** One draw of every index for each [[view]], each with its own viewport and scissor, a third of the
   target's width and half its height, and its term pushed; the same camera in each. The [[views]] do not overlap, so one
   clear of each attachment, at the start of the rendering, serves all six.
5. **One resolve, at the end.** `MakeResolvingColorAttachment` ([Lesson 45](lesson:45#step-15), Step 15) makes the
   colour attachment: the four-sample image, cleared, and the target as its resolve image, in
   `VK_RESOLVE_MODE_AVERAGE_BIT`: when the rendering ends, each pixel of the target becomes the mean of its four
   samples. An edge that covers two of a pixel's samples comes out half and half.
6. **The first shader.** `box.vert` hands the fragment shader the world position, the normal, the albedo and the
   emission, and puts the corner on the screen with the camera's matrix. For now `terms.frag` shows the albedo in
   every [[view]]: the box and its edges, before any light.

@figure views

@plan
1. `Cornell.hpp`: the struct `Push`, a `glm::mat4` `viewProjection`, a `uint32_t` `term` and three `uint32_t` of
   padding; `kViews` of `6u`; private `MakeSamples()` and `MakePipeline()`; the members `samples_`, `colour_`, `depth_`
   and `terms_`.
2. `Cornell.cpp`: `kDepthFormat`, `VK_FORMAT_D32_SFLOAT`; a `static_assert` that `Push` is `80u` bytes; two more steps
   of `Setup`, `"samples"` and `"pipeline"`.
3. `MakeSamples`: `ChooseSampleCount()` of the GPU, the target's format and `kDepthFormat`, `VK_SAMPLE_COUNT_4_BIT`
   wanted, into `samples_`; anything but `VK_SAMPLE_COUNT_4_BIT` returns `NotSupported`; log it.
4. The colour image: `ImageBuilder()` of the target's size and format, `SetSamples()` of `samples_`,
   `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT`, into `colour_`. The depth image the same, in `kDepthFormat` with
   `VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT`, into `depth_`.
5. `MakePipeline`: a `GraphicsPipelineBuilder()` with `Shaders/box.vert` and `Shaders/terms.frag`; `AddVertexBinding()`
   of `0u` and the size of `Vertex`; four `AddVertexAttribute()`, locations `0u` to `3u`, the three `vec3`s as
   `VK_FORMAT_R32G32B32_SFLOAT` and the emission as `VK_FORMAT_R32_SFLOAT`, each at its `offsetof()`.
6. `CullMode::None`; `SetColorFormat()` of the target's format; `SetDepthTest()` on with `VK_COMPARE_OP_LESS`;
   `SetDepthWrite()` on; `SetDepthFormat()` of `kDepthFormat`; `SetSampleCount()` of `samples_`; a push-constant range
   for `VK_SHADER_STAGE_VERTEX_BIT` and `VK_SHADER_STAGE_FRAGMENT_BIT`, at `0u`, the size of `Push`; built into
   `terms_`.
7. `ExecuteIteration`, in place of Step 14's clear: the colour image and the target from `VK_IMAGE_LAYOUT_UNDEFINED`
   to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`, the depth image to `VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL`, its
   aspect `VK_IMAGE_ASPECT_DEPTH_BIT`.
8. The colour attachment, `MakeResolvingColorAttachment()` of the colour image's view, the target's view and a clear
   of zeros; the depth attachment: the depth image's view, cleared to `1.f`, `VK_ATTACHMENT_STORE_OP_DONT_CARE`;
   `vkCmdBeginRendering()` over the target's `Area()`.
9. `Bind()` the pipeline; `BindAsVertexBuffer()` and `BindAsIndexBuffer()` with `VK_INDEX_TYPE_UINT32`; a `Push` whose
   matrix is `Perspective()` of 40 degrees in radians (`glm::radians()`: `Perspective` takes radians), the [[view]]'s
   width over its height, `0.1f` and `10.f`, times `LookAt()` from the eye to the point the README gives.
10. For each [[view]] k from `0u` to `kViews`: `vkCmdSetViewport()` and `vkCmdSetScissor()` at column k modulo 3 and
    row k over 3 (both are the pipeline's dynamic state); `vkCmdPushConstants()` with `term` set to k;
    `vkCmdDrawIndexed()` of `indexCount_`.
11. `vkCmdEndRendering()`; the target from `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` to its `FinalLayout()`; end;
    `Submit()`.
12. `Shaders/box.vert`, new, as the README gives it.
13. `Shaders/terms.frag`, new: version 450; the four inputs, the emission `flat`; the push block; one output; for now
    `main` writes the albedo with alpha `1.0`.

@rules
== Four samples
four samples a pixel, chosen by `ChooseSampleCount` for both formats | "Four samples a pixel, averaged: the edge is half and half" reads a pixel on the 45-degree edge between the red wall and the ceiling. Measured drawn at one sample a pixel, straight into the target: that pixel is all white, (185, 181, 173), 10 of 11 (run b01).
the pipeline at the images' sample count | measured with the pipeline left at one sample: at every draw the layer (1.4.357) reports "VkRenderingInfo::pColorAttachments[0].imageView was created with an image sample count (VK_SAMPLE_COUNT_4_BIT) which does not match the corresponding VkPipelineMultisampleStateCreateInfo::rasterizationSamples (VK_SAMPLE_COUNT_1_BIT)", `VUID-vkCmdDrawIndexed-multisampledRenderToSingleSampled-07285`, and the same of the depth image, `-07286`, six times each, once a draw: 12 errors, and stage 4 stops (run b03; every VUID of its log, counted, in `renders/b03log.out`).
the target as the colour attachment's resolve image, `VK_RESOLVE_MODE_AVERAGE_BIT` | for a colour format that is not an integer one, the resolve must be the average or none (Vulkan-Docs 1.4.357 also allows `VK_RESOLVE_MODE_CUSTOM_BIT_EXT`, from an extension this app does not use; the layer's message below names only the two). Measured with `VK_RESOLVE_MODE_SAMPLE_ZERO_BIT`, the layer (1.4.357) reports "resolveMode (VK_RESOLVE_MODE_SAMPLE_ZERO_BIT) must be VK_RESOLVE_MODE_NONE or VK_RESOLVE_MODE_AVERAGE_BIT for non-integer formats (VK_FORMAT_R8G8B8A8_UNORM)", `VUID-VkRenderingAttachmentInfo-imageView-06129`, and stage 4 stops (run b02). Measured with `VK_RESOLVE_MODE_NONE`: the target is never written, black, 2 of 11 (run b04).
== The [[views]]
six [[views]] of a third of the width and half the height, k at column k mod 3 and row k / 3, term k pushed | the checks read each term's pixels at its [[view]]'s place: L_e, f and L_i along the top, cos(theta), the solid angle and L_o along the bottom.
the camera: `Perspective` of 40 degrees in radians, near 0.1, far 10, from (0, 1, 3.6) towards (0, 1, 0) | the checks read the box where this camera puts it.
the push block: the matrix at 0, `term` at 64, 80 bytes | both shaders' `push_constant` block in the README; `Cornell::Push` must lay its bytes out the same.
the depth test `LESS`, with writes; no culling | the balls must hide the walls behind them, and the walls are seen from inside. Checked only by reading it here: no run left them out.

@checks

@hint
Lesson 105's App A drew at four samples and resolved into the target the same way. `offsetof()` of `Cornell::Vertex` and a member
gives an attribute's offset. A `VkViewport` takes floats, a `VkRect2D` integers. The trap: the target is the
resolve image, not the attachment drawn into; it must be in `COLOR_ATTACHMENT_OPTIMAL` before the rendering begins,
like the four-sample image.

@pseudo
MakeSamples:
    samples_ = ChooseSampleCount(gpu, {TargetFormat(), D32_SFLOAT}, 4)
    if samples_ != 4: Failed(NotSupported)
    colour_ = ImageBuilder: target's size and format, samples_,
              COLOR_ATTACHMENT
    depth_  = ImageBuilder: target's size, D32_SFLOAT, samples_,
              DEPTH_STENCIL_ATTACHMENT

MakePipeline: GraphicsPipelineBuilder: box.vert, terms.frag,
    binding 0 of 40, attributes 0..3 at their offsets, no culling,
    colour format, depth LESS and writes, D32_SFLOAT, samples_,
    push range VERTEX | FRAGMENT, 0, 80 -> terms_

ExecuteIteration:
    colour_, target UNDEFINED -> COLOR_ATTACHMENT; depth_ -> DEPTH
    colour = MakeResolvingColorAttachment(colour_ view, target view, 0)
    depth: depth_ view, clear 1, DONT_CARE
    begin rendering over the target's Area()
    bind terms_, the vertex and index buffers
    push.viewProjection = Perspective(radians(40), w / h, 0.1, 10) *
                          LookAt((0, 1, 3.6), (0, 1, 0))
    for view in 0 .. 5:
        viewport, scissor: (view % 3 * w, view / 3 * h), w by h
        push.term = view; vkCmdPushConstants; DrawIndexed(indexCount_)
    end rendering; target -> FinalLayout(); end; Submit

terms.frag, for now: colour = (surfaceAlbedo, 1)

@mine

@seen Six [[views]] of the box, each showing the albedo for now. Two checks pass: the red wall's f, and the pixel on the 45-degree edge, half red and half white, which is the resolve's average of four samples. The two checks that passed on black at Step 14 fail now: every [[view]] shows colour.

## Step 16 · L_e and f: what is given off, and the BRDF {quick}

@job
`Shaders/terms.frag` again: the two terms that need no lamp. L_e, what a [[surface]] gives off: the emission times the
lamp's radiance, (40, 36, 28) on the lamp and nothing elsewhere. f, the BRDF of a matte [[surface]], its albedo over pi,
shown times pi so that it reads as the albedo. On the lamp, which [[reflects]] nothing, every [[view]] but L_e and L_o is
black, and L_o is what it gives off. The [[views]] of L_i, the cosine and the solid angle stay black for now, and L_o
shows only L_e.

@idea
1. **L_e is the first term of the equation.** What leaves a [[surface]] is what it gives off plus what it
   [[reflects]]. Only the lamp gives off light: its emission attribute is 1, everything else's 0, so L_e is the emission
   times the lamp's radiance.
2. **A radiance to a screen.** The lamp's radiance is (40, 36, 28): an 8-bit pixel holds 0 to 1. The [[view]] of L_e shows
   it over 40, (1, 0.9, 0.7); the [[view]] of L_o shows L_o itself, so the lamp is white there, as it is in a photograph.
3. **f times pi is the albedo.** A matte [[surface]]'s f is its albedo over pi, the same for every pair of directions
   (Step 1). Times pi it is the albedo itself, a colour from 0 to 1: the box's red, green and white.
4. **Six values, one picked.** The fragment shader works out all six terms and writes the one its [[view]]'s `term` asks
   for: an array of six colours indexed by it.

@plan
1. The constants `kLamp` and `kShow`, as the README gives them.
2. In `main`, in place of Step 15's line: `emitted`, the emission times `kLamp`.
3. On the lamp, an emission above `0.0`: an array of six colours, `emitted` times `kShow`, then black four times,
   then `emitted`; write the one at `term`, alpha `1.0`; return.
4. Elsewhere, for now: `emitted` times `kShow`, the albedo, black three times, and `emitted`; write the one at
   `term`, alpha `1.0`.

@rules
the [[view]] of L_e: the emission times `kLamp` times `kShow`, 1 / 40 | "L_e: the lamp gives off its radiance" reads (255, 230, 178) on the lamp and "L_e: nothing but the lamp gives off light" black on a wall. Measured with the vertex shader passing 0 for the emission: the lamp black in L_e and in L_o, 9 of 11 (run b18).
the [[view]] of f: the albedo, f times pi | "f: the red wall's BRDF, shown times pi" reads (161, 17, 13). Measured showing f itself: (51, 5, 4), 9 of 11 (run b16).
on the lamp, L_o is its emission | "L_o: the lamp sends what it gives off" reads it white. Measured without it: the lamp black in the last [[view]], 10 of 11 (run b15).

@checks

@hint
GLSL builds an array in one expression: `vec3[6](a, b, c, d, e, f)`, then `[push.term]` picks one. The emission
arrives `flat`, the same over the lamp's triangles. The trap: the [[view]] of f shows the albedo, f times pi, not f.

@pseudo
emitted = surfaceEmission * kLamp
if surfaceEmission > 0:                                     (the lamp)
    shown = (emitted * kShow, 0, 0, 0, 0, emitted)
    colour = (shown[push.term], 1); return
shown = (emitted * kShow, surfaceAlbedo, 0, 0, 0, emitted)  (for now)
colour = (shown[push.term], 1)

@mine

@seen The [[view]] of L_e shows the lamp alone, the [[view]] of f the albedo, and the [[view]] of L_o the lamp, white; the rest is black. Six checks pass, among them the small ball's shadow in L_i, still on black until Step 18.

## Step 17 · The lamp's points: Lambert's cosine and the solid angle {think}

@job
`Shaders/terms.frag` again: the integral over the lamp, its first two terms. For each fragment off the lamp, its
normal made unit length again; then for each of 16 points of the lamp, the middle of each cell of a 4 by 4 grid: the
direction to it, of length 1, and the squared distance; Lambert's cosine, kept at 0 or above; the lamp's own cosine;
and the solid angle that point stands for. The [[view]] of the cosine shows its mean over the 16 points; the [[view]] of the
solid angle shows their sum, times 4.

@idea
1. **The integral over the lamp.** Light arrives only from the lamp, so of every direction of the hemisphere only those
   towards the lamp bring anything. A piece of the lamp of area dA, at a distance r, whose normal makes an angle theta'
   with the direction to the [[surface]], covers a solid angle `cos(theta') dA / r²`: a lamp seen at a slant is
   narrower, and a farther one smaller. Sixteen points of the lamp, each standing for a sixteenth of its area A, turn
   the integral into a sum.
2. **Lambert's cosine, as Lesson 09 wrote it** ([Lesson 09](lesson:9#step-2), Step 2): the dot product of the normal
   and the direction to the light, both of length 1, and nothing below 0, since light from behind a [[surface]] does
   not reach it.
3. **The blended normal is short** ([Lesson 09](lesson:9#step-4), Step 4): between a triangle's corners the rasteriser
   blends their normals, and on this coarse sphere the blend is as short as 0.935 (Lesson 09 worked it out for a sphere of this shape, 6 rings by 12 sectors). Made unit length again in the
   fragment shader, the cosine is right everywhere on the ball.
4. **The direction to each point.** The point less the fragment's world position, divided by its length; its length
   squared is r².

@figure lamp

@plan
1. The constants `kLampCentre`, `kLampHalf`, `kLampNormal`, `kSide` and `kShowAngle`, as the README gives them.
2. Off the lamp: `n`, `normalize()` of the normal as it arrives; `area`, `4.0` times `kLampHalf` squared; the sums
   `cosines` and `angle`, `0.0`.
3. For `i` and `j` each from `0` to `kSide`: the cell's middle from -1 to 1, `i` plus `0.5`, all over `kSide`, times `2.0`,
   less `1.0`, and the same of `j`; the point `q`, `kLampCentre` plus `kLampHalf` times that, across x and z.
4. `toLamp`, `q` less the world position; `r2`, its dot with itself; `l`, `toLamp` over `sqrt()` of `r2`.
5. `cosTheta`, the dot of `n` and `l`, at least `0.0`; `cosLamp`, the dot of `kLampNormal` and the negated `l`, at
   least `0.0`; `dw`, `cosLamp` times `area` over the number of points, over `r2`. Add `cosTheta` to `cosines` and
   `dw` to `angle`.
6. The six colours, for now: `emitted` times `kShow`, the albedo, black, `cosines` over the number of points,
   `angle` times `kShowAngle`, and `emitted`; write the one at `term`.

@rules
the normal made unit length again with `normalize` | Lesson 09's rule. Measured with the normal as it arrives: the big ball between its corners darker, 0.7291 where the reference has 0.7606 (`renders/refvalues.out`), and "cos(theta): the ball's blended normal is unit length" fails, 10 of 11 (run b05); the same, 0.7291, with the direction to the lamp made unit length by `normalize` instead of the division (run b06).
`cosTheta`, kept at 0 or above | measured with the bare dot product: near the big ball's shadow line the points of the lamp below the horizon count negative, the region 0.0422, not the reference's 0.0595, and "cos(theta): a point of the lamp below the horizon adds nothing" fails (run b07).
the direction to the lamp of length 1 | measured as `toLamp` itself: the cosine times the distance, the [[view]] of the cosine white on the floor, 6 of 11 (run b08).
`dw = cos(theta') (A / 16) / r²` | the solid angle. Measured without the lamp's cosine: 0.2199, not the reference's 0.2055 (run b10; the reference's values in `renders/refvalues.out`); without the distance squared: 0.9329 (run b11); without the area over the points: white (run b12); each fails "The lamp's solid angle: cos(theta') A / r^2, added up".
16 points, the middle of each cell of a 4 by 4 grid | the sum stands for the integral. Measured with one point, the lamp's centre, standing for the whole lamp: the solid angle on the floor still passes, but the shading of the ball [[moves]], and the ball's two checks fail, 9 of 11 (run b19).

@checks

@hint
Two loops, `for (int i = 0; i < kSide; ++i)` and one of `j` inside it, cover the grid. `max(x, 0.0)` keeps a value at
0 or above. The trap: `kLampNormal` points down, out of the lamp, so the lamp's cosine is its dot with the direction
from the lamp to the [[surface]], the negated `l`.

@pseudo
n = normalize(worldNormal); area = 4 kLampHalf²
cosines = 0; angle = 0
for i, j in 0 .. kSide - 1:
    cell = ((i, j) + 0.5) / kSide * 2 - 1
    q = kLampCentre + kLampHalf * (cell.x, 0, cell.y)
    toLamp = q - worldPosition; r2 = dot(toLamp, toLamp)
    l = toLamp / sqrt(r2)
    cosTheta = max(dot(n, l), 0)
    cosLamp  = max(dot(kLampNormal, -l), 0)
    dw = cosLamp * (area / kSide²) / r2
    cosines += cosTheta; angle += dw
shown = (emitted kShow, albedo, 0, cosines / kSide², angle kShowAngle,
         emitted)                                       (for now)

@mine

@seen The [[views]] of the cosine and of the solid angle appear. Ten checks pass; L_o is still black but for the lamp, and waits for Step 18.

## Step 18 · L_i and L_o: the shadows, and the sum {think}

@job
`Shaders/terms.frag`, finished: the last two terms. For each point of the lamp, whether its light arrives: above the
[[surface]]'s horizon, and with no ball in the way. The [[view]] of L_i shows the share of the lamp's points that arrive,
times the lamp's colour over 40. L_o adds up, over the 16 points, `f x L x visible x cos(theta) x dw`, and adds L_e:
the rendering equation's answer at the pixel, light straight from the lamp.

@idea
1. **L_i, what arrives along a direction.** The lamp's radiance, if nothing is in the way; nothing, if something is.
   The only things in the way here are the two balls, so the test needs no acceleration structure: for the segment from
   the [[surface]] to the point of the lamp, does it enter a ball between its ends? A sphere's equation and the
   segment's give a quadratic in the segment's fraction t; the smaller root is where the segment enters. A [[surface]]
   point on a ball is a hair inside the true sphere, since the ball is made of flat triangles: its segment never
   enters its own ball, and the horizon test below [[handles]] the light behind it.
2. **Above the horizon.** A point of the lamp below the [[surface]]'s horizon sends it nothing: the light would have
   to come through the [[surface]]. Such a point is not counted as arriving.
3. **The sum is of products.** Each point brings `f x L x visible x cos(theta) x dw`: the integral of a product is not
   the product of the [[views]]' means, which is why each term is worked out at each point and multiplied there. The [[views]]
   of L_i, the cosine and the solid angle are each a sum or mean of one factor: to look at, not to multiply.
4. **L_o = L_e + the sum.** Only the lamp gives off light, so off the lamp L_o is the sum alone; on the lamp, Step 16's
   L_e alone.

@plan
1. The constant `kPi`, the constant array `kBalls`, and `Blocked()` of two points, as the README gives them: for each
   ball, the segment's quadratic; no real root, next ball; else the smaller root over `a`; if it is above a ten-thousandth
   and below `1.0`, return `true`. After both, `false`.
2. `f`, the albedo over `kPi`.
3. Two more sums, `seen` of `0.0` and `reflected`, a `vec3` of `0.0`.
4. In the loop, after `dw`: `visible`, `1.0` if the dot of `n` and `l` is above `0.0` and `Blocked()` of the world
   position and `q` is false, else `0.0`; add it to `seen`; add `f` times `kLamp` times `visible`, `cosTheta` and `dw`
   to `reflected`.
5. The six colours: `emitted` times `kShow`; the albedo; `kLamp` times `kShow` times `seen` over the number of points;
   `cosines` over the number of points; `angle` times `kShowAngle`; `emitted` plus `reflected`. Write the one at
   `term`.

@rules
`f` = the albedo over pi in the sum | the BRDF of a matte [[surface]]. Measured as the albedo: the floor 0.9707, not the reference's 0.3754 (`renders/refvalues.out`), and "L_o: f x L_i x cos(theta) x dw, added up over the lamp" fails (run b09).
the cosine in each point's product | Lambert's law: measured without it, the floor 0.4013, and the same check fails (run b13).
a point of the lamp arrives only if a segment to it enters no ball | the small ball's shadow on the floor: "L_i: the small ball hides the lamp" reads it black. Measured without the test: the lamp reaches it whole, (255, 230, 178) (run b14).
a point below the [[surface]]'s horizon does not arrive | its light could only come through the [[surface]]. Kept out of L_o by the cosine as well, which is 0 there; in the [[view]] of L_i it shows as the dark side of each ball. Checked only by reading it: no run left it out.

@checks

@hint
For the segment p + t (q - p) and a ball of centre c and radius R: with d = q - p and m = p - c, the quadratic is
`a t² + 2 b t + c'`, a = d · d, b = m · d, c' = m · m - R²; its smaller root is `(-b - sqrt(b² - a c')) / a`. The
trap: the test is of the entry point only. The exit point of a segment that starts inside a ball, a [[surface]]
point on the flat triangles of that ball, is not a shadow.

@pseudo
Blocked(p, q):
    d = q - p
    for each ball (centre c, radius R):
        m = p - c; a = dot(d, d); b = dot(m, d); k = dot(m, m) - R * R
        disc = b * b - a * k
        if disc <= 0: next ball
        t = (-b - sqrt(disc)) / a                      where it enters
        if 1e-4 < t < 1: return true
    return false

f = surfaceAlbedo / kPi; seen = 0; reflected = 0
in the loop, after dw:
    visible = (dot(n, l) > 0 and not Blocked(worldPosition, q)) ? 1 : 0
    seen += visible
    reflected += f * kLamp * visible * cosTheta * dw
shown = (emitted kShow, albedo, kLamp kShow seen / 16, cosines / 16,
         angle kShowAngle, emitted + reflected)

@mine

@seen All five stages pass, 11 of 11: the shadows in L_i, and in L_o the box lit by the lamp alone.

# Run it

## Step 19 · Run it {quick}

```
REM Linux: ./RunApps.sh 135
RunApps.bat 135
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or on a
hardware GPU, and no window was opened: this machine has no display. The earlier app of this lesson, one program in
plain files, passed on Windows with an AMD Radeon RX 9070 XT on 10 November: in the fifth Windows run, the reference apps
of that day passed `RunApps.bat`, 56 of 56 (`docs/STATUS.md`, "The fifth Windows run"; no log of
that run is kept here). These two apps have not been run on Windows.
App A's furnace checks read numbers worked out in closed form, which any GPU should reach to within a level; its
uniform band's grain and App B's edges and shadows read pictures from fixed hashes, fixed sample positions and fixed
points of the lamp, so another GPU should come close, but has not been tried.

Then play. App A, run with one option changed, and a few of its pixels read back (`renders/play.sh`):

@terminal renders/play.out

`--samples 4` makes the grain of four paths a pixel: the uniform band's spread 0.1488 where 64 paths gave 0.0350, the
sky half's ball 0.0742 where it was 0.0216, and the furnace's walls (140, 166, 191), as flat as before, since there
every path brings back the same. All nine checks still pass. `--max_bounces 1` dims the furnace to 2 E, (56, 66, 76),
and the strip follows it, since the CPU's answer is asked for the same bounces; the checks, made for 4 bounces, pass 3
of 9.

@box At work
The furnace is a common test of a renderer's materials: a white material that is right vanishes, at every angle,
and one that gains or loses energy shows as a bright or a dark rim, as run a11 showed. A rough BRDF that loses the
light its single bounce does not follow shows as a darker ball, which is what energy compensation sets out to fix. Debug [[views]] of the terms, like App B's, are how a renderer is
taken apart when a picture is wrong: one term at a time, until the term that is wrong shows.
@end

# Where this shows up next

- [Lesson 136](lesson:136) is Monte Carlo estimation.
