lesson: 135
title: The rendering equation term by term
emoji: ∫
kind: Shader
time: about four and a half hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 134, about ten minutes. A colleague's furnace pixel comes out right with one sample and far too
dark with four. Before you open a hint, say what the throughput is at the start of the second path.

@fixit 134a

# Before you start

@outcome
Two apps of yours on your framework, and `RunApps` checks both. App A path traces one ball, painted in four bands, by
ray queries from a compute shader, twice side by side. On the left, inside a **furnace**, a closed room whose every
surface gives off the same light and reflects all it receives. There a band whose weights are right **vanishes**, and
only the grey band shows. On the right, in a sky. App B draws a Cornell box six times side by side, one **term** of
the rendering equation a view: from what a surface gives off to what leaves it. Four samples a pixel, resolved into
one picture. Measured first, on the course's GPU, with a program in plain Vulkan
(and Lesson 134's `PlanPathTracer` for its groups): a floor whose answer is exactly 0.5, and five mistakes. The floor
is estimated with uniform and with cosine-weighted directions.

**Time:** about four and a half hours. Ten minutes of warm-up, forty of reading with measurements, then eleven steps
over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · The rendering equation, one term at a time {background}

The light a point of a [[surface]] sends towards the camera is what it emits, plus what it [[reflects]]. Of the light
arriving from every direction of the hemisphere above it, that is the share the [[surface]] sends the camera's way.
The *hemisphere* is every direction above the [[surface]]. A *solid angle* measures a set of directions by the area
they cover on a sphere of radius 1 round the point. So the hemisphere is a solid angle of 2 pi
([Lesson 35](lesson:35#step-2), Step 2). *Radiance* is the light carried along one direction, per unit of solid angle
and of area facing it: what a ray brings back, and what a pixel shows. Written as an integral, for a [[surface]] that
emits nothing:

@figure terms

Each term is a line of a shader. The names here are those of Part 1's shader, which Steps 3 and 4 measure. App A's
shader weighs its paths by the same terms (Steps 11 to 13), and App B shows each one in a [[view]] of its own (Steps 16
to 18):

- `f`, the **BRDF**: how much of the light arriving from one direction leaves in another. A matte [[surface]] sends the
  same into every direction: its albedo over pi, `0.75 / pi` here.
- `incoming`, **L_i**: the light arriving along the direction. A ray query answers it: if the ray escapes, the sky's
  radiance in that direction, `cos(theta)` here; if it meets something, 0 in this scene, which has no other light.
- `cosTheta`, the **cosine term**: light arriving at a slant spreads over more of the floor, so it lights each bit of
  it less, by the cosine of its angle from the normal.
- The integral adds up every direction of the hemisphere, 2 pi of solid angle.

For this floor and sky the integral is `(0.75 / pi) x (2 pi / 3) = 0.5`, at every pixel. No real scene has an answer in
closed form; this one is built to, so the estimates can be checked against it.

## Step 2 · Estimating it with random directions {background}

A shader cannot add up every direction. It chooses some at random, and for each works out `f x L_i x cos(theta)`, then
divides by `pdf`, how likely that direction was to be chosen. A direction chosen twice as often must count half as
much, or the directions chosen often would outweigh the rest. The average of many such samples is the integral; that it
always is, and how fast it gets there, is Lesson 136's.

@figure directions

- **Uniform**: `cos(theta)` uniform in [0, 1), so every bit of the hemisphere is as likely as every other. The band of
  a hemisphere between two heights has an area of 2 pi times the difference in height. `cos(theta)` is the height, so
  equal steps of it hold equal areas. `pdf` is 1 over the hemisphere's 2 pi. One sample is `1.5 cos(theta)^2`: 0 near
  the horizon, 1.5 straight up.
- **Cosine-weighted**: `r` a random number uniform in [0, 1), a point `sqrt(r)` from the centre of a disc of radius 1,
  at a random angle around it. The square root makes equal areas of the disc equally likely, not equal distances from
  its centre. The point is then lifted straight up onto the hemisphere: more directions near the normal, `pdf`
  `cos(theta) / pi`.
  Then `f x cos(theta) / pdf` is `(0.75 / pi) x cos(theta) / (cos(theta) / pi)`, the albedo, 0.75: one sample is the
  albedo times what arrives, `0.75 cos(theta)`.

That cancellation is why Lesson 134's bounce loop multiplies the throughput by the albedo and nothing else: its
directions are cosine-weighted. With uniform directions the weight is `f x cos(theta) / pdf`, `2 x albedo x
cos(theta)`, and the albedo alone is wrong.

Both kinds of sample average 0.5. They differ in how far one sample strays. Worked out from the two formulas: a
spread of 0.4472 (the square root of 0.2) for uniform directions and 0.1768 (the square root of 0.03125) for
cosine-weighted ones. An average of N samples strays that over the square root of N.

## Step 3 · Measured: the two halves {background}

Part 1's shader, one bounce, with the floor and the sky above; 256 by 128. Each half's mean and spread taken as
`RunApps`' checks take them, the standard deviation of a half's pixels. (A program in plain Vulkan with Lesson 134's
`PlanPathTracer` for the groups; everything it printed is in `renders/make.out`.) It was measured with the validation
layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318), through the program's own messenger. That
messenger reports each error and lets the call go on (it returns `VK_FALSE`). Here "layer: nothing" means it heard no
error in that case.

@terminal renders/make.out 1-17

@image 135-given.png,135-sixteen.png Left: 256 samples a pixel. Right: 16 samples a pixel. In each, uniform directions on the left, cosine-weighted on the right.

Both halves came out 0.5 at every sample count, to the third decimal. The spreads follow the square root: 0.4472 / 16 is
0.0280, measured 0.0277; 0.1768 / 16 is 0.0110, measured 0.0112; at 16 samples 0.1107 and 0.0447, at 1,024, 0.0140 and
0.0057. Cosine-weighted directions were 2.5 times less noisy for the same samples; the same noise from uniform ones
would take 6 times the samples. The line of each case that starts `(64, 64)` is one pixel of each half, its red
byte from 0 to 255: (64, 64) in the uniform half, (192, 64) in the cosine half. The exact 0.5 is 127.5.

## Step 4 · Measured: five mistakes {background}

@terminal renders/make.out 18-42

| The change | The uniform half | The cosine half |
|---|---|---|
| the albedo alone as the weight, in both halves | 0.3751 | 0.5001, right |
| the uniform pdf written 1 / pi | 0.2501 | 0.5001, right |
| the cosine term left out | 0.7502 | 0.7490, spread 0 |
| cosine-weighted directions in both halves | 0.4999, spread 0.0110 | 0.5001 |
| the bounce ray from the hit point itself, not offset | {os|0.4256|0.4410} | {os|0.4253|0.4407} |

@details Deeper: why the first four come out so
The albedo alone is right only where the cosine and the pdf cancel: with uniform directions it is the average of `0.75
cos(theta)`, 0.375. A pdf of 1 / pi says the hemisphere is pi of solid angle, half its real 2 pi, so every sample counts
half, and the answer halves. Without the cosine term, the cosine half's every sample is `(0.75 / pi) x cos(theta) /
(cos(theta) / pi)`, where the `cos(theta)` on top is now the sky's L_i, not the cosine term: 0.75 exactly, no noise at
all, and wrong. 0.75 is 191.25 of 255, which the 8-bit frame stores as 191: the 0.7490 measured. Cosine-weighted
directions in both halves give two right answers; only the left half's spread shows that it is not the estimator the
lesson asked for.
@end

A bounce ray started on the floor itself, with no offset, lost {os|15%|12%} of the light on the course's GPU, because some
rays met the floor they started on. Lesson 129's offset is for that mistake. Another GPU may lose more, less or none:
how often a ray from exactly on a [[surface]] meets it is the GPU's.

## Step 5 · Two apps: a ball in a furnace, a box term by term {background}

Steps 1 to 4 measured one estimator on a floor, with a program in plain Vulkan (and Lesson 134's `PlanPathTracer`). Now
two apps of yours, on your framework, use the rendering equation: App A to trace paths whose answer is known, App B to
look at its terms one at a time.

**App A, a ball in a furnace.** [Lesson 134](lesson:134#step-3)'s furnace (Step 3 there) is a closed room whose every
wall gives off the same light E and [[reflects]] the same share a. Whichever way a path goes, every step finds a wall
like that. So every path brings back E + aE + a²E + ..., at every pixel, with no grain. App A builds one from a single
sphere: scaled by 100 and seen from inside, it is the room; as it is, at the centre, it is a ball. Every [[surface]]
gives off E = (0.11, 0.13, 0.15), and the room [[reflects]] all it receives, a = 1. So a path of 4 bounces collects E
five times: 5 E = (0.55, 0.65, 0.75), Lesson 134's `FurnaceRadiance` of E, 1 and 4 bounces
([Lesson 134](lesson:134#step-9), Step 9).

The ball is painted in four bands, by the height of its normal, from the top:

- white, its directions cosine-weighted;
- white under a clear coat, which [[reflects]] Schlick's share F and lets 1 - F through to the white beneath
  ([Lesson 38](lesson:38#step-4), Steps 2 and 4);
- grey, albedo 0.5;
- white, its directions uniform over the hemisphere.

A white band [[reflects]] all it receives, so in the furnace it vanishes into the walls, but only
if its weight, `f x cos(theta) / pdf`, is right. The grey band shows, at exactly E + 0.5 x 4 E = 3 E. The uniform
band vanishes on average, but each of its samples weighs `2 cos(theta)`, from 0 to 2 (Step 2), so it shows as grain.
Twelve rows under the furnace are painted with `FurnaceRadiance` worked out on the CPU, beside the GPU's walls: where
the paths are right, there is no line between them. The right half is the same ball in a sky: a cull mask keeps the
room out of its rays ([Lesson 115](lesson:115#step-3), Step 3), so they meet the ball or nothing.

@figure furnace

**App B, a Cornell box term by term.** A white room with a red wall on the left and a green wall on the right, two balls
on its floor, and a square lamp in its ceiling of radiance (40, 36, 28). The only light is the lamp's, so the integral
over the hemisphere is taken over the lamp instead, as a sum over sixteen of its points (Step 17 works it out). Each of
six [[views]] shows one term of it at every pixel:

- what the [[surface]] gives off, L_e;
- its BRDF, f, shown times pi;
- the share of the lamp that reaches it, L_i;
- Lambert's cosine, the very term of [Lesson 09](lesson:9#step-2) (Step 2 there);
- the solid angle the lamp covers;
- what leaves, L_o, the sum of their products over the sixteen points.

The balls are Lesson 09's coarse sphere, 12 slices by 6 stacks, so a normal left short shows. All six [[views]]
are drawn at four samples a pixel into one image and resolved into the target at the end
([Lesson 45](lesson:45#step-5), Step 5). The [[views]] show only light that comes straight from the lamp: no light
that bounced off a wall first, which App A's paths would add.

@figure views

@image 135-reference-a.png,135-reference-b.png The two finished apps, as `RunApps` captures them: App A, 500 by 250, and App B, 768 by 512.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework. The mistakes
are `renders/variants/*.patch`. What `RunApps` said is in `renders/appvariants.out`, without the "Why this matters"
and "Hint" paragraphs under each failed check. The validation layer is 1.4.357, on lavapipe, through the framework's
own messenger, which reports each error and lets the call go on (it returns `VK_FALSE`). A run in which the layer
reported an error fails at its end, on the count of errors, and `RunApps` stops at stage 4. Of a run's log,
`appvariants.out` keeps the first 10 lines that name an error. The values each check reads in the two reference
pictures (0.7606, 0.0595, 0.2055, 0.3754 and the rest) are read by the course's own `shadertool`, as `RunApps` reads
them, in `renders/refvalues.out`. There every check is set to fail on purpose, with a range no picture can meet
(2 to 3) or the colour (0, 0, 1), so `shadertool` prints the value it read. A run named a.. changes App A, b..
App B. Each build step's By hand names the runs that make its mistakes; the table has all of them:

@details Deeper: every run, in one table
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

The lessons are those each mistake belongs to: this lesson's (135), and the older ones the apps use (134 and 38 in App
A, 09 and 45 in App B). Three more belong to lessons the apps lean on: a01 to Lesson 126's queries, a query never
walked; a14 to Lesson 115's masks; and a18 to Lesson 129's offset from the [[surface]].
@end

Two of them, as `RunApps` captured them (Steps 13 and 17 say why each looks so):

@image 135-a11-coat-no-one-minus-f.png,135-b08-lamp-direction-not-unit.png Left: App A with the white under the coat not taking 1 - F (run a11). Right: App B with the direction to the lamp not made unit length (run b08).

Every check of both apps fails for at least one mistake aimed at it. Every older lesson has mistakes
caught: by a check of the picture, at stage 3, or at stage 4.

Two mistakes pass, each pass measured: the coat's F0 (a13) and a room ten times smaller (a16). Steps 13 and 9 say
why.

# Part 2 · Where the code goes

## Step 7 · Two apps, four files and five {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/135a/Source/` (new) | `main.cpp`, `Furnace.hpp`, `Furnace.cpp`, `Shaders/furnace.comp` | 8 to 13 |
| `Apps/135b/Source/` (new) | `main.cpp`, `Cornell.hpp`, `Cornell.cpp`, `Shaders/box.vert`, `Shaders/terms.frag` | 14 to 18 |

Given: each app's `README.md` (the whole assignment, what it draws, its numbers, its options and its checks)
and `expected.spec` (the checks). App A's README gives its shader's first lines: the set, the push constants and the
constants are the contract between the shader and its app, and the numbers the checks read the picture by. App B's
README gives the box, wall by wall, and the lamp's and the [[views]]' constants, for the same reason.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 134](lesson:134): the furnace and its exact answer, `FurnaceRadiance`; the bounce loop; and
  `PlanPathTracer`, the groups and the most rays of a frame. The loop adds what each [[surface]] gives off times the
  throughput, then multiplies the throughput. And [Lesson 38](lesson:38): Schlick's F, and the white beneath a coat
  taking only the 1 - F that the coat lets through, so the two together [[reflect]] no more than arrives.
- App B uses [Lesson 09](lesson:9): Lambert's cosine, kept at 0 or above, between a normal and a direction both of
  length 1, the blended normal made unit length again. And [Lesson 45](lesson:45): `ChooseSampleCount`, images of four
  samples a pixel, and `MakeResolvingColorAttachment`, which averages each pixel's samples into the target.

`RunApps.bat 135` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 135a` runs only App A. Run `RunApps.bat 135a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, its options, and a device that can trace {think sim=8}

App A's first form declares its two options and makes a device that can build acceleration structures and ask ray
queries. Each frame clears the target to one dark grey, a stand-in until Step 10 traces:

```
uint32_t samples = 64u;                            // --samples: paths a pixel, when the command line names none
uint32_t maxBounces = 4u;                          // --max_bounces: bounces after the camera's ray
uint32_t raysAPath = maxBounces + 1u;              // 5 at most: the camera's ray, then one a bounce
VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};   // the stand-in's colour, each channel from 0 to 1
```

**The contract.** The constructor declares `--samples`, default 64, and `--max_bounces`, default 4. `Setup` runs one
step, `"device"`: a device whose queue family computes, with the three extensions and the three features below. Each
frame clears the whole target to that grey, leaves it in `FinalLayout()`, and submits once.

An option is declared in the constructor: `AddOption` takes its name without the dashes, a line of help and the
variable it is read into. The framework parses the command line before `Setup`, so the variable keeps its default
unless the command line names another value ([Lesson 37](lesson:37#step-17), Step 17).

The device is the one Lesson 126's App A made ([Lesson 126](lesson:126#step-8), Step 8). There an **extension** was a
set of calls and types added to Vulkan, and a **feature** a switch inside one, off until the device is made with it
on:

| Asked for | Kind | Why |
|---|---|---|
| `VK_KHR_acceleration_structure` | extension | the structures and their builds |
| `accelerationStructure` of `VkPhysicalDeviceAccelerationStructureFeaturesKHR` | feature | the same, switched on |
| `VK_KHR_ray_query` | extension | any shader may ask a ray query |
| `rayQuery` of `VkPhysicalDeviceRayQueryFeaturesKHR` | feature | the same, switched on |
| `VK_KHR_deferred_host_operations` | extension | the first extension requires it |
| `bufferDeviceAddress` of `VkPhysicalDeviceVulkan12Features` | feature | a build reads every input by its address |

`RequireExtension` and `Require` of a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) ask for them, each
returning the set; `ComputeOperations()` asks for a queue family that can dispatch. `CreateDevice`
([Lesson 37](lesson:37#step-16), Step 16) chooses a GPU that has all of it and makes the device, or returns the error.
`RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs the step and logs it if it fails, which ends `Setup`.

@byhand
Q: Run with `--max_bounces 1`?
A: Every path is at most two steps: the walls collect 2 E, (56, 66, 76), and the strip under the furnace follows, since the CPU's answer is asked for the same bounces. The checks, made for 4 bounces, pass 3 of 9 (`renders/play.out`, Step 19).
Q: Run with `--samples 4`? Which check sees that the paths are fewer?
A: None: all nine pass. The grain grows, the uniform band's spread 0.1488 where 64 paths gave 0.0350, but its check asks only for more than 0.02 (`renders/play.out`). The number of paths is checked only by reading your code.
Q: The device made without `rayQuery`?
A: Lesson 126 measured it on its App A: stage 4 stops at the shader's module (its run a19, [Lesson 126](lesson:126#step-8), Step 8). Not run on this app.

**Also required.** The class `Apps::Furnace`, final, in `Source/Furnace.hpp` and `Source/Furnace.cpp`, `main.cpp`
only running it: `RunApps` builds every `.cpp` of `Source/` into one program, and the README asks for these names.
Drawing stays asked for, as it is by default: Step 10's blit needs a queue that draws
(`VUID-vkCmdBlitImage-commandBuffer-cmdpool`). The target is in `UNDEFINED` at the start of every frame. It is
transitioned ([Lesson 26](lesson:26#step-14), Step 14) to `TRANSFER_DST_OPTIMAL` for `vkCmdClearColorImage`, which
takes only that layout, `GENERAL` or a shared present one (`VUID-vkCmdClearColorImage-imageLayout-01394`). After the
clear, to `FinalLayout()`.

**Write** `main.cpp`, `Furnace.hpp` and `Furnace.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@nudge
`Require` takes a pointer to a member. How do you write a pointer to the member `rayQuery` of its structure?

@nudge
`AddOption` writes the command line's value into the variable you give it. Where must that variable live, so that
`Setup` and every frame read the same value?

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · One sphere: the room and the ball {think sim=9}

A step of `Setup`, `"scene"`, builds what the rays will ask: one sphere in one bottom level, used twice in one top
level. Scaled by 100 and seen from inside it is the room, closed, so no path gets out; as it is, at the centre, it
is the ball. The masks decide which rays see which:

```
Common::Mesh sphere = Common::MakeSphere(1.f, 64u, 32u);   // 2145 vertices, 11904 indices: 3968 triangles
glm::mat4 room = glm::scale(glm::mat4(1.f), glm::vec3(100.f));
glm::vec3 top = glm::vec3(room * glm::vec4(0.f, 1.f, 0.f, 1.f));   // (0, 100, 0): the sphere's top, scaled by 100
bool furnaceSeesRoom = (0x03u & 0x01u) != 0u;      // true: the furnace's rays share the bit 0x01 with the room
bool skySeesRoom = (0x02u & 0x01u) != 0u;          // false: the sky half's rays pass through the room
bool skySeesBall = (0x02u & 0x02u) != 0u;          // true
```

**The contract.** `"scene"` builds `Common::MakeSphere(1, 64, 32)` into one bottom level, then a top level of two
records. First the room, the sphere scaled by 100, custom index 0, mask `0x01`; then the ball, the sphere as it is,
custom index 1, mask `0x02`. It logs the top level's size. A mesh a build would refuse, or a record `MakeInstance`
refuses, ends `Setup` with `InvalidArgument`; a build that fails comes back as it was.

The bottom level is made as Lesson 126's App A made its own ([Lesson 126](lesson:126#step-9), Step 9). The mesh's
vertices and indices go into `HostBuffer`s ([Lesson 15](lesson:15#step-19), Step 19) with the usages build input, read
only, and shader device address, each asked for its `DeviceAddress()` ([Lesson 15](lesson:15#step-18), Step 18). A
`TriangleMeshDesc` names the two addresses, the counts and the stride, 32 bytes, the size of `Common::Vertex3D`;
`ValidateTriangles` lists what a build would refuse, and `DescribeTriangles` turns it into a geometry
([Lesson 114](lesson:114#step-8), Step 8). `BuildBottomLevel` ([Lesson 118](lesson:118#step-10), Step 10) builds it and
waits, so the buffers can be locals. `BuildTopLevel` does the same for the records, each packed by `MakeInstance`
([Lesson 114](lesson:114#step-9), Step 9) from its transform, column by column as glm keeps it, its custom index, its
mask and the bottom level's `Address()`.

The custom index says what a ray hit: Step 11's shader turns the room's normal inwards and the ball's outwards by it.
The mask says which rays may hit: a ray's cull mask must share a bit with an [[instance]]'s mask
([Lesson 115](lesson:115#step-3), Step 3).

@byhand
Q: The sky half's rays given the furnace's mask, `0x03`?
A: They meet the room, which gives off nothing in the sky half and lets nothing out. The last pixel, sky in the reference, is black, and "The last row and column are traced" fails, 8 of 9 (run a14).
Q: From a wall 100 away the ball covers a solid angle of about pi / 100², 0.000314 steradians. What share of the wall's cosine-weighted bounce rays meets it? And with the room 10 in radius?
A: About 1 in 10,000: towards the ball the density of a cosine-weighted direction is about 1 / pi, so the share is the solid angle over pi. At 10, about 1 in 100 (arithmetic). Measured with the room 10 in radius: all five stages still pass (run a16). No check sees the difference: the radius is checked only by reading it.
Q: The stride given as 12, the size of a position alone?
A: The build would read a position every 12 bytes, mostly normals and uvs: Lesson 115 measured it on meshes of `Common::Vertex3D`, and its spheres came out as splinters (its run b12). Not run on this app.

**Also required.** The log line `the scene: a room of radius 100 round a ball of radius 1, a top level of N bytes`, as
the README gives it. Two members for the two structures; they are made in `Setup` and live as long as the app.

**Write** the step `"scene"` and the function it calls, `BuildScene`.

@details Need a reminder? A lambda that captures by reference
`auto add = [&](int x) { total += x; };` makes a small function on the spot; `[&]` lets its body use the variables
around it, such as `total`, by reference, so what it changes stays changed. A lambda called twice saves writing the
same lines twice.
@end

@nudge
The two records differ only in their transform, custom index and mask. What could one lambda, given those three, do
for you?

@nudge
The mask is a field of its own beside the custom index. What is it if you never set it, and what would the sky half's
rays then see?

@mine

@seen Still stage 3: `RunApps` checks the shader before it runs the app, so the scene is first built at Step 10.

## Step 10 · The picture, the plan, and the camera's rays {think sim=10}

Everything a frame needs, and `Shaders/furnace.comp` in its first form. Two steps of `Setup` make a picture the shader
writes, its set, Lesson 134's plan of the frame, the furnace's answer worked out on the CPU, and the compute pipeline.
Each frame dispatches the plan's groups and blits the picture onto the target:

```
PathTracing::PathTracerPlan plan = PathTracing::PlanPathTracer({500u, 250u}, 64u, 4u, {8u, 8u, 1u});
// plan.groups: 63 x 32 x 1, the size over 8 rounded up; plan.maxRaysPerFrame: 40000000
RayTracing::Vec3 answer = PathTracing::FurnaceRadiance({0.11f, 0.13f, 0.15f}, {1.f, 1.f, 1.f}, 4u);
// answer: 0.55, 0.65, 0.75: 5 E, for the strip under the furnace
```

**The contract.** `"picture"` makes an `R8G8B8A8_UNORM` image of the target's size, with storage and transfer-source
usage. `"pipeline"` makes the set (the picture at binding 0, the top level at binding 1), the plan, the push constants
and the pipeline; a plan whose groups the GPU cannot dispatch ends `Setup` with `NotSupported`. Each frame dispatches
the plan's groups and blits the whole picture onto the whole target. The shader paints the furnace's last 12 rows with
`push.furnace`. Every other pixel is what its camera ray meets: in the furnace E, whatever it meets. In the sky half:
the sky if it meets nothing, black where it meets the ball, which gives off nothing.

**The picture and its set.** A compute shader writes through a storage image. With `--window` the target is a
swapchain image, which the framework makes for drawing and copying only ([Lesson 37](lesson:37#step-16), Step 16). So
the shader writes a picture of its own, and the frame blits it onto the target, pixel for pixel, as Lesson 126's apps
did. `ImageBuilder` ([Lesson 26](lesson:26#step-19), Step 19) makes it. `DescriptorSetLayoutBuilder`
([Lesson 30](lesson:30#step-14), Step 14) builds the set layout, and `DescriptorAllocatorBuilder` (Lesson 30, Step 18)
an allocator whose `Allocate` returns the set. `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Steps 11 and 13)
writes both bindings into the set, the picture in `GENERAL`, the layout a storage image is written in.

**The plan and the push constants.** `PlanPathTracer` ([Lesson 134](lesson:134#step-10), Step 10) takes the frame's
size, the paths a pixel, the bounces and the group's size. It returns the groups, rounded up, and the most rays a
frame can trace: 500 x 250 pixels, 64 paths of up to 5 rays. The 63 x 32 groups reach past the picture's edge, so an
invocation with no pixel returns. `ValidateDispatch` ([Lesson 55](lesson:55#step-11), Step 11) checks the groups
against the GPU's limits, which `QueryComputeLimits` (Step 10 there) reads, and lists the problems, none when they fit.
`FurnaceRadiance` ([Lesson 134](lesson:134#step-9), Step 9) of E, an albedo of 1 and the bounces is the furnace's exact
answer. It goes to the shader in the push constants, beside the bounces and the paths: a `vec4` and two `uint`s, 24
bytes, the `vec4` first, so nothing needs padding. `ComputePipelineBuilder` ([Lesson 55](lesson:55#step-13), Step 13)
builds the pipeline.

**The camera.** Each half is a square of 250 by 250 with its own pinhole at the same eye, so a pixel's place in its
half is its column modulo half the width. The direction is built as in Lesson 126 ([Lesson 126](lesson:126#step-11),
Step 11), with the README's numbers. For the last pixel, (499, 249):

```
glm::vec3 eye{0.f, 0.3f, 3.2f}, lookAt{0.f, 0.f, 0.f};                            // the README's kEye and kLookAt
glm::vec3 forward = glm::normalize(lookAt - eye);                                 // (0, -0.093, -0.996)
glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.f, 1.f, 0.f)));  // (1, 0, 0)
glm::vec3 up = glm::cross(right, forward);                                        // (0, 0.996, -0.093)
int column = 499 % 250;                                                           // 249: pixel 499 is in the sky half
glm::vec2 screen = (glm::vec2(float(column), 249.f) + 0.5f) / glm::vec2(250.f, 250.f) * 2.f - 1.f;   // (0.996, 0.996)
float aspect = 250.f / 250.f;                                                     // 1: each half is square
glm::vec3 primary = glm::normalize(forward + screen.x * aspect * 0.5f * right - screen.y * 0.5f * up);
// primary: (0.407, -0.482, -0.776): down and to the right, past the ball, to the sky's ground: (41, 33, 28)
```

**The query** (GLSL 4.60 with `GL_EXT_ray_query`, as in Lesson 126, Step 11): `rayQueryInitializeEXT(query, scene,
flags, cullMask, origin, tMin, direction, tMax)` starts it, `rayQueryProceedEXT` walks it and returns false when the
walk is over, and `rayQueryGetIntersectionTypeEXT(query, true)` is `gl_RayQueryCommittedIntersectionTriangleEXT` when
it committed a hit. `gl_RayFlagsOpaqueEXT` alone keeps the closest hit. The cull mask is `0x03` in the furnace and
`0x02` in the sky half: Step 9's masks.

**The frame.** What it must achieve:

- the shader writes the picture in `GENERAL`;
- the blit copies it onto the target pixel for pixel (`VK_FILTER_NEAREST`), each image in the layout a blit needs;
- the target ends in its `FinalLayout()`.

Neither image's content from the frame before is kept.

@byhand
Q: The groups the size over 8, rounded down?
A: 62 by 31. The last 4 columns and 2 rows are never written, and the corner pixel is black. "The last row and column are traced" and "No seam between the furnace and FurnaceRadiance" fail, 7 of 9 (run a06).
Q: The CPU's answer asked for one bounce more than the shader runs?
A: The strip is 6 E, and "No seam between the furnace and FurnaceRadiance" fails, spread 0.0654, 8 of 9 (run a03).
Q: No `rayQueryProceedEXT` anywhere?
A: Stage 3 stops: it looks for `OpRayQueryProceedKHR`, "Every ray query is walked through the scene" (run a01).
Q: The column not taken modulo half the width?
A: The left half's checks would not see it: there the column modulo half the width is the column itself. In the right half only the corner pixel is checked, and no run left the modulo out: checked only by reading it.

**Also required.** `furnace.comp`'s first lines and constants as the README gives them, but `kPi`, `kRoom`, `kGrey`,
`kF0` and `kLift`, which later steps add, and `Sky()` as the README gives it. The app's set and push constants match
these declarations, and the checks read the picture where these numbers put the ball and its bands. `Furnace::Push` as
the README gives it, with a `static_assert` that it is 24 bytes. The log lines `the plan: ...` and `the furnace's
answer: ...`, as the README gives them.

**Write** the steps `"picture"` and `"pipeline"`, their functions `MakePicture` and `MakePipeline`, and the frame in
place of Step 8's clear. And `furnace.comp` in its first form: one invocation a pixel, the strip, the camera's ray,
and one query walked to its end. Its edge cases: an invocation whose pixel is outside the image returns; in the
furnace a ray that meets nothing brings nothing, never the sky, since the room is closed.

@details Need a reminder? static_assert and sizeof
`sizeof(T)` is the size of a `T` in bytes, padding included. `static_assert(condition, "message")` is checked by the
compiler: if the condition is false, the build stops with the message. Together they hold a struct to the size another
program, such as a shader, reads it at.
@end

@nudge
The plan's `groups` is a `DispatchSize`. Which function you already have takes that type, the group's size and the
GPU's limits?

@nudge
The strip is painted, not traced. In the shader, what must happen right after its `imageStore`?

@mine

@seen Every stage runs now. In the furnace each pixel shows what its camera ray meets, which gives off E, a dark (28, 33, 38), and the ball is gone already: it gives off E too. The strip at the bottom is the CPU's 5 E. In the sky half the sky shows, and the ball, which gives off nothing, is black. Two checks pass: the corner pixel, which is sky, and the white band's grain, since a picture of one colour has none.

## Step 11 · Lesson 134's loop: every surface white {think sim=11}

`Shaders/furnace.comp` again: the first step's stand-in becomes paths. For now every [[surface]], the ball's four bands
too, is white with cosine-weighted directions: Step 12 paints the bands.

**The maths, whole.** A path is Lesson 134's loop ([Lesson 134](lesson:134#step-9), Step 9), at most `maxBounces + 1`
steps. At each [[surface]] it meets, it adds what the [[surface]] gives off times the throughput, the share of light
that has survived so far. After the last bounce it stops. Otherwise it chooses a direction w, multiplies the throughput
by that sample's weight, `f x cos(theta) / pdf` (Step 2), and goes on from just off the [[surface]]. The emission comes
first, at the throughput the path arrived with. A ray that meets nothing adds the sky in the sky half, nothing in the
furnace, and ends the path. The pixel is the mean of its paths.

The ball is at the centre, so its normal is the hit point made unit length; the room's is the opposite, inwards,
chosen by the committed custom index (`rayQueryGetIntersectionInstanceCustomIndexEXT`, an `int`). The next ray starts
`kLift`, 0.001, along the normal, with a least distance of 0. Every coordinate here is under 100, where a float's step
is far below 0.001 ([Lesson 129](lesson:129), whose `OffsetRayOrigin` [[handles]] any size).

The random numbers: a state for each pixel, from its x and y through the README's "lowbias32" `Hash`, as in
Lesson 126. Each number is the state hashed again, its top 24 bits over 2^24, from 0 to just under 1 (a float holds
24 bits exactly). The constant `0x9E3779B9` is XORed in because the hash sends 0 to 0: without it pixel (0, 0)'s
state would be 0, and so would every number it draws.

A cosine-weighted direction: a number r, then the angle φ, 2π times the next number. The point of the unit disc
`sqrt(r)` from its centre at the angle φ, lifted onto the hemisphere, `(cos φ sqrt(r), sin φ sqrt(r), sqrt(1 - r))`,
about +z. The README's `AboutNormal`, Duff and others' basis, turns it to stand on the normal, as Lesson 126's
occlusion rays were turned ([Lesson 126](lesson:126#step-13), Step 13). About any normal the local height is
cos(theta), and `pdf = cos(theta) / pi`. A white [[surface]] has `f = 1 / pi`, so the weight is exactly 1. One sample,
for pixel (125, 60), whose camera ray lands on the white top band:

```
uint32_t state = Hash(125u * 9781u ^ 60u * 6271u ^ 0x9E3779B9u);   // 0xE792BF6D: pixel (125, 60), on the white top band
float r = Random(state);                         // 0.940: the state hashed again, its top 24 bits over 2^24
float phi = 2.f * kPi * Random(state);           // 1.960: the angle round the normal, in radians
glm::vec3 local{std::cos(phi) * std::sqrt(r), std::sin(phi) * std::sqrt(r), std::sqrt(1.f - r)};
// local: (-0.368, 0.897, 0.245): the point of the disc sqrt(r) from its centre, lifted to height sqrt(1 - r)
float cosTheta = local.z;                        // 0.245: about any normal, the height is the cosine
float f = 1.f / kPi;                             // 0.318: white, its albedo 1 over pi
float pdf = cosTheta / kPi;                      // 0.078: cosine-weighted
float weight = f * cosTheta / pdf;               // 1: the cosine and the pi cancel
```

In the furnace every [[surface]] now gives off E and keeps all it receives at a weight of exactly 1. Every path brings
back E five times, 5 E, and the ball, white all over, vanishes into the walls (Step 5's figure).

@question 1 0.001
**Another direction.** The white band chooses a direction whose cos(theta) is 0.8. What is its weight?
@hint
f is 1 / pi, and pdf is cos(theta) / pi.
@worked
(1 / pi) × 0.8 / (0.8 / pi) = 1. Any cosine gives 1: that is why white with cosine-weighted directions has no grain.
@end

@question 56 0
**One bounce.** Run with `--max_bounces 1`, every path is at most two steps. What red byte, 0 to 255, does a wall of
the furnace come out?
@hint
Count how many times E is added; E's red is 0.11.
@worked
Twice: 2 E, red 0.22, and 0.22 × 255 = 56.1, so 56. Measured: (56, 66, 76) (`renders/play.out`).
@end

@question 4.08 0.01
**The cosine left out.** Suppose the weight were `f / pdf`. What is it for the trace's sample, cos(theta) 0.245?
@hint
f / pdf is 1 / cos(theta).
@worked
1 / 0.245 = 4.08. Every bounce multiplies the throughput by 1 or more, most at a grazing angle, and the furnace turns
white (run a07).
@end

**Write** in `furnace.comp`, in place of Step 10's one query:

- the constants `kPi`, `kRoom` and `kLift`, as the README gives them;
- `Hash`, `Random`, `AboutNormal` and `CosineDirection`;
- the state for each pixel, `Hash(x * 9781u ^ y * 6271u ^ 0x9E3779B9u)`;
- the loop over `push.samples` paths, each over the bounces from 0 up to and including `push.maxBounces`, with `w`,
  `f` and `pdf` for now those of white.

Its edge cases:

- a ray that meets nothing adds the sky in the sky half only, then ends the path;
- at a hit, the emission is added (in the furnace) before the test for the last bounce, and the throughput is
  multiplied after it;
- a path that leaves the loop by a miss or after its last bounce still adds its radiance to the sum;
- the pixel is the sum over `push.samples`, alpha 1.

@byhand
Q: The loop runs while `bounce < maxBounces`?
A: Every path collects one E fewer: the walls 4 E, (112, 133, 153), and 3 of 9 checks pass (run a02).
Q: The throughput multiplied before the emission is added?
A: The walls are 4 E too, 3 of 9 (run a04).
Q: The emission added without the throughput?
A: Every [[surface]] adds E whatever the path kept: once Step 12 paints the grey band, it comes out the walls' 0.6497, and 7 of 9 pass (run a05).
Q: `f` the albedo, 1, not the albedo over pi?
A: Every bounce is pi times too bright: the furnace white, 2 of 9 (run a08).
Q: The cosine-weighted `pdf` written 1 / pi, without its cosine?
A: The weight is then cos(theta), below 1: the walls (75, 88, 102), the white band grainy, spread 0.0115, 2 of 9 (run a15).
Q: Every bounce ray started on its [[surface]], with no lift?
A: Some rays meet the triangle they start on: the coated band 0.6397 and the grey band 0.3330, 7 of 9 (run a18). Step 4 measured the same on the floor; how often it happens is the GPU's.
Q: The constant `0x9E3779B9` left out?
A: Pixel (0, 0)'s state starts at 0 and every number it draws is 0. No check reads that pixel: checked only by reading it.

@nudge
`Random` must change the caller's state, so that the next call gives another number. Which GLSL qualifier lets a
parameter do that?

@nudge
`pdf` is cos(theta) over pi. Why is cos(theta) the dot of w and the normal here, and not w's y?

@mine

@seen The ball has vanished from the furnace: every [[surface]] is white, the walls 5 E, (140, 166, 191), and there is no line above the strip. In the sky half the ball is lit by the sky, grainy. Seven checks pass; the grey band and the uniform band's grain wait for Step 12.

## Step 12 · The grey band and the uniform band {think sim=12}

`Shaders/furnace.comp` again: the ball is painted by the height of its normal. The loop does not change: only `w`, `f`
and `pdf` do.

**The maths, whole.** The ball is centred at the origin, so its normal's y is the height of the point on it. The room,
and the ball where the normal's y is above 0, stay white and cosine-weighted (Step 13 coats the part from 0 to 0.5).
From 0 down to -0.5 the ball is grey; below -0.5 it is white with directions uniform over the hemisphere. The checks
read rectangles well inside each band.

Grey: the albedo goes into `f`, `0.5 / pi`, with the same cosine-weighted directions and the same `pdf`, so each sample
weighs 0.5. A grey pixel collects E where the camera's ray lands. Then half of what each of the four bounces
brings from the white walls, which is 4 E: E + 0.5 × 4 E = 3 E, with no grain.

Uniform: the height c, which is the cosine, uniform from 0 to 1, since equal steps of height hold equal areas of the
hemisphere (Step 2). The angle φ as before, and the radius `sqrt(1 - c²)`, as far out as a direction of length 1 can
be: `(cos φ s, sin φ s, c)` about +z. Every direction is then as likely as any other, so `pdf = 1 / (2 pi)`, the
hemisphere's 2 pi of solid angle. The weight `(1 / pi) × c × 2 pi = 2c` is 1 on average, but from 0 to 2, sample by
sample. In the furnace the band vanishes into its mean and shows only its grain. For pixel (125, 190), on the uniform
band:

```
uint32_t state = Hash(125u * 9781u ^ 190u * 6271u ^ 0x9E3779B9u);   // 0x90EA169A: pixel (125, 190), the uniform band
float c = Random(state);                         // 0.779: the height, which is the cosine
float phi = 2.f * kPi * Random(state);           // 3.324: the angle round the normal
float s = std::sqrt(std::max(0.f, 1.f - c * c)); // 0.627: as far out as a direction of length 1 can be
float f = 1.f / kPi;                             // 0.318: white
float pdf = 1.f / (2.f * kPi);                   // 0.159: every direction of the 2 pi as likely
float weight = f * c / pdf;                      // 1.559: 2c, from 0 to 2, 1 on average
```

@question 0.39 0.005
**The grey band.** Its pixels are 3 E. What is their brightness, the mean of red, green and blue?
@hint
E is (0.11, 0.13, 0.15).
@worked
3 E is (0.33, 0.39, 0.45), and the mean of the three is 0.39. `RunApps` read 0.3895 in the reference capture
(`renders/refvalues.out`).
@end

@question 0.5 0.001
**A grazing sample.** The uniform band draws c = 0.25. What is that sample's weight?
@hint
The weight is 2c.
@worked
(1 / pi) × 0.25 × 2 pi = 0.5: this sample counts half.
@end

@question 0.39 0.005
**The uniform pdf written 1 / pi.** Every uniform sample then weighs c, not 2c. What brightness does the uniform band
come out in the furnace?
@hint
c averages 0.5 over 0 to 1: the grey band's weight.
@worked
The band's bounce keeps half on average, as the grey band's does, and the walls after it keep all: 3 E, 0.39. Measured
0.3902, and "Uniform directions: right on average" fails (run a09).
@end

**Write** `kGrey` and `UniformDirection`, as the README gives them, and the cases in the loop, in place of Step 11's
one line. Its edge cases: the room is white and cosine-weighted, whatever its normal's y; a normal's y of exactly 0 is
grey and of exactly -0.5 uniform. The README's bands: above 0, -0.5 to 0, -0.5 and below. The README's
`max(0, ...)` under the square root never changes anything here, since `Random` returns at most 1 - 2^-24, and over
all its 2^24 values, the least `1 - c²` in float is about 1.19 × 10^-7. A trace tries every one, on the CPU.

@byhand
Q: The uniform band's weight taken with the cosine-weighted `pdf`, as if its directions were cosine-weighted?
A: Every sample then weighs the albedo alone, 1. The band's mean still passes, since the furnace's light is the same from every direction. But its grain is gone, spread 0.0001, and "Uniform directions: grainy" fails, 8 of 9 (run a10).

@nudge
The uniform height is the random number itself. Why not its square root, as the cosine-weighted radius was?

@nudge
The grey band chooses its directions as white does. Which of `w`, `f` and `pdf` changes, and which stay?

@mine

@seen All five stages pass. In the furnace only the grey band shows, and the uniform band's grain below it; the band from 0 to 0.5 is still plain white, and vanishes, so its check passes already.

## Step 13 · The clear coat: energy kept {think sim=13}

`Shaders/furnace.comp` again: the band where the normal's y is from 0 to 0.5 becomes white under a clear coat, as
Lesson 38 built one. In the furnace it must vanish like the white above it.

**The maths, whole.** The coat [[reflects]] Schlick's share F of the light ([Lesson 38](lesson:38#step-2), Step 2):
`F = F0 + (1 - F0)(1 - c)^5`. Here F0 is 0.04 and c the cosine between the normal and V, the direction back towards
where the ray came from, the negated ray direction. For a mirror the halfway vector H is the normal itself, so H · V
is N · V ([Lesson 38](lesson:38#step-3), Step 3). Straight on, 4% is [[reflected]]; at a grazing angle, nearly all.

The white beneath takes only what the coat lets through ([Lesson 38](lesson:38#step-4), Step 4): `(1 - F)` of the
light, so its `f` is `(1 - F) / pi`. Together F + (1 - F) = 1: no more than arrives.

A path follows one way out, chosen at random. With probability F it takes the mirror: one direction exactly, GLSL's
`reflect(d, n)` of the ray's direction about the plane of the normal (n of length 1). One direction has no density, so
its weight is what the mirror [[reflects]] over the probability of choosing it, F / F, 1. Otherwise, with probability
1 - F, a cosine-weighted direction, whose density is the probability of this way times the way's own,
`pdf = (1 - F) cos(theta) / pi`; the weight `f x cos(theta) / pdf` is 1 again:

```
float c = 0.5f;                                              // N · V: the way back 60 degrees from the normal
float F = 0.04f + (1.f - 0.04f) * std::pow(1.f - c, 5.f);   // 0.07: Schlick's share, F0 0.04
float mirror = F / F;                                        // 1: what the mirror reflects, over the chance of taking it
float cosTheta = 0.6f;                                       // a direction the white beneath chose
float f = (1.f - F) / kPi;                                   // 0.296: what the coat lets through, over pi
float pdf = (1.f - F) * cosTheta / kPi;                      // 0.178: chosen with probability 1 - F, then cosine-weighted
float weight = f * cosTheta / pdf;                           // 1: either way out keeps the throughput
```

The furnace sees energy: a coat that sends back more or less than arrives shows against the walls. It cannot see F's
value: any F0 keeps the sum at 1, and the band vanishes just the same.

@figure coat

@question 0.04 0.0001
**Straight on.** What is F when the way back is along the normal, c = 1?
@hint
(1 - c) is 0.
@worked
F0 + (1 - F0) × 0 = 0.04: the coat [[reflects]] 4% straight on.
@end

@question 0.355 0.001
**Grazing.** What is F at c = 0.2?
@hint
0.8 to the fifth is 0.32768.
@worked
0.04 + 0.96 × 0.32768 = 0.355.
@end

@question 1.075 0.001
**The coat's share forgotten.** The white beneath keeps `f = 1 / pi` but its `pdf` is still `(1 - F) cos(theta) / pi`.
What is its weight at F = 0.07?
@hint
The cosines and the pis cancel; what is left?
@worked
1 / (1 - F) = 1 / 0.93 = 1.075: more than arrives. Measured: the band glows brightest at its rim, where F is largest,
mean 0.6763, and "The coated band conserves energy: it vanishes too" fails, 8 of 9 (run a11; Step 6 shows its
picture).
@end

**Write** `kF0` and `Schlick`, as the README gives them; the white test [[moved]] to the normal's y above 0.5; and the
coat's case between it and the grey. Its edge cases:

- the cosine for F is with the way back, the negated ray direction, not the new direction, and kept at 0 or above;
- the mirror's case sets the next origin and direction itself and goes on to the next bounce with `continue`,
  skipping the lines after the cases.

@byhand
Q: The mirror's weight F, not F over the probability of choosing it?
A: The mirror's paths keep only F of their light: the band darkens, 0.6257, and the same check fails, 8 of 9 (run a12).
Q: The coat's F0 0.5, not 0.04?
A: All five stages pass (run a13): F + (1 - F) is still 1. In the sky half F decides how much sky the band mirrors, which the eye sees and no check reads: F0 is checked only by reading it.

@nudge
`continue` skips the lines after the cases. What must the mirror's case set before it, that those lines would
otherwise set?

@nudge
Is the cosine for F that of the new direction, or of the way the ray came in?

@mine

@seen All five stages pass, as at Step 12: in the furnace the coated band still vanishes. In the sky half it now mirrors the sky, most at its rim. No check starts passing here: the coat's check passed from Step 11 on, when the band was plain white.

## Step 14 · App B: the app, and the box {think sim=14}

App B's first form makes a device that can draw and builds the box once, in `Setup`. It holds five walls, the lamp and
two balls, in one list of vertices and one of indices, each copied into a buffer the GPU reads. Each frame clears the
target to black for now:

```
Common::Mesh ball = Common::MakeSphere(1.f, 12u, 6u);         // 91 vertices, 360 indices: 120 triangles
size_t stride = 3u * sizeof(glm::vec3) + sizeof(float);       // 40: position, normal, albedo, then the emission
size_t vertices = 6u * 4u + 2u * ball.vertices.size();        // 206: five walls and the lamp, 4 corners each, two balls
size_t triangles = 6u * 2u + 2u * ball.indices.size() / 3u;   // 252: the log's "the box: 206 vertices, 252 triangles"
glm::vec3 top = glm::vec3(0.45f, 0.33f, 0.35f) + 0.33f * ball.vertices[0].position;   // (0.45, 0.66, 0.35)
```

The last line places the unit sphere's top vertex on the small ball: its centre plus its radius times the position.

**The contract.** `"device"` makes a device whose queue family draws (`GraphicsOperations()`, nothing more). `"box"`
builds the README's five walls, then the lamp, then the two balls, as `Cornell::Vertex`es and indices, copies them into
a vertex buffer and an index buffer, keeps the index count, and logs `the box: 206 vertices, 252 triangles`. Each frame
clears the target to black, leaves it in `FinalLayout()`, and submits once. A buffer that cannot be made ends `Setup`
with its error.

Every corner carries its position, its normal, its albedo and its emission: `Cornell::Vertex`, 40 bytes. The box is
built straight in the world, so the vertex shader needs no model matrix. Each wall is one rectangle, a corner and two
edges u and v. Four corners: the corner, plus u, plus u and v, plus v. Two triangles: indices 0, 1, 2 and 0, 2, 3,
each plus the number of the rectangle's first vertex. Every wall's normal points into the box. The lamp is one more
rectangle, just under the ceiling, facing down, emission 1, albedo 0. The balls are `Common::MakeSphere(1, 12, 6)`,
Lesson 09's coarse sphere ([Lesson 09](lesson:9#step-4), Step 4), each vertex [[moved]] to its ball's centre plus its
radius times its position, its normal kept. `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) copies the lists
into buffers with vertex-buffer and index-buffer usage, which Step 15's draw binds.

@byhand
Q: The small ball's vertices come after the 24 corners and the big ball's. Its index 0 stands for which vertex of the whole list?
A: 24 + 91 = 115: each ball's indices count from its own first vertex.
Q: The floor's normal pointing down, out of the box?
A: Lambert's cosine is kept at 0 or above, so the floor receives nothing: its cosine and its L_o are 0, and 9 of 11 checks pass (run b20).
Q: The balls made finer, `MakeSphere(1, 64, 32)`?
A: The check "cos(theta): the ball's blended normal is unit length" reads the big ball between its corners, where the blend of this sphere's normals is shortest; a finer sphere shades there otherwise. No run made it: checked only by reading it.

**Also required.** The class `Apps::Cornell`, final, in `Source/Cornell.hpp` and `Source/Cornell.cpp`, `main.cpp` only
running it. `Cornell::Vertex`'s members in the README's order, position, normal, albedo, emission, with a
`static_assert` that it is 40 bytes: Step 15's attributes read each at its offset. The lamp after the walls: no check
reads the order, which is checked only by reading it.

**Write** `main.cpp`, `Cornell.hpp` and `Cornell.cpp`.

@details Need a reminder? A for loop over a list in braces
`for (int x : {3, 5, 8}) total += x;` runs its body once for each value in the braces, in order, with `x` holding
that value. It saves writing a small array just to walk it once.
@end

@nudge
Each rectangle's indices count from its own first vertex. What is that number, just before its four corners are added?

@nudge
A ball's corner is the unit sphere's corner [[moved]]. Which of its parts changes, and which is kept?

@mine

@seen Every stage runs: App B's spec has no shader method checks, so stage 3 has nothing to look for, and the app clears the target to black. Two checks pass on black, for the wrong reason: a wall in the [[view]] of L_e gives off nothing, and the small ball's shadow in the [[view]] of L_i is black. Steps 16 and 18 make them pass for the right one.

## Step 15 · Four samples a pixel, six views, one resolve {think sim=15}

`MakeSamples` and `MakePipeline`, two more steps of `Setup`, and a frame that draws the whole box six times, once into
each [[view]], all into an image of four samples a pixel. The rendering resolves it into the target as it ends.
`Shaders/box.vert` and `Shaders/terms.frag`, new; for now every [[view]] shows the albedo:

```
uint32_t width = 768u / 3u, height = 512u / 2u;      // 256 by 256: each view
uint32_t view = 4u;                                  // the view of the solid angle
int32_t x = int32_t(view % 3u * width), y = int32_t(view / 3u * height);   // (256, 256): the middle of the bottom row
glm::vec3 red{0.63f, 0.065f, 0.05f}, white{0.725f, 0.71f, 0.68f};
glm::vec3 edge = (red + red + white + white) / 4.f;  // (0.678, 0.388, 0.365): two samples of each, averaged
// edge in bytes: (173, 99, 93), the pixel on the red wall's edge with the ceiling
```

**The contract.** `"samples"` chooses four samples a pixel for the target's format and `D32_SFLOAT`, refusing any other
count with `NotSupported`. It makes a colour image in the target's format and a depth image, both of four samples,
used only as attachments. `"pipeline"` makes one graphics pipeline from `box.vert` and `terms.frag` at that count,
with 80 bytes of push constants. Each frame draws every index once a [[view]], each [[view]] with its own viewport,
scissor and `term`, into the four-sample image, and resolves it into the target.

`ChooseSampleCount` ([Lesson 45](lesson:45#step-13), Step 13) gives the highest count, up to the one asked for, that
both formats can be drawn with; anything but four is refused, since the checks read edges averaged over four. The vertex
input is as Lesson 21 taught it ([Lesson 21](lesson:21#step-16), Step 16): binding 0 of 40 bytes and four attributes,
each at its `offsetof()`, the three `vec3`s as `VK_FORMAT_R32G32B32_SFLOAT` and the emission as `VK_FORMAT_R32_SFLOAT`.
The pipeline's sample count must be the images' ([Lesson 21](lesson:21#step-18), Step 18). No culling, since the walls
are seen from inside; the depth test `LESS` with writes, so the balls hide the walls behind them.
`MakeResolvingColorAttachment` ([Lesson 45](lesson:45#step-15), Step 15) makes the colour attachment: the four-sample
image, cleared, and the target as its resolve image, in `VK_RESOLVE_MODE_AVERAGE_BIT`. So when the rendering ends,
each pixel of the target is the mean of its four samples. The depth attachment is cleared to 1 and not stored. The six
[[views]] do not overlap, so one clear of each attachment serves all six. The camera is the same in each: `Perspective`
of 40 degrees, in radians (`glm::radians()`), the [[view]]'s width over its height, 0.1 and 10, times `LookAt` from (0,
1, 3.6) towards (0, 1, 0).

`box.vert` is a pass-through: it hands `terms.frag` what each fragment's terms need and places the corner with the
push block's matrix; the README gives its inputs and outputs. `terms.frag`, for now, writes the albedo
with alpha 1.

@byhand
Q: The [[views]] drawn at one sample a pixel, straight into the target?
A: The edge pixel is all white, (185, 181, 173), and "Four samples a pixel, averaged: the edge is half and half" fails, 10 of 11 (run b01).
Q: The pipeline left at one sample, the images at four?
A: At every draw the layer (1.4.357) reports "vkCmdDrawIndexed(): VkRenderingInfo::pColorAttachments[0].imageView was created with an image sample count (VK_SAMPLE_COUNT_4_BIT) which does not match the corresponding VkPipelineMultisampleStateCreateInfo::rasterizationSamples (VK_SAMPLE_COUNT_1_BIT).", `VUID-vkCmdDrawIndexed-multisampledRenderToSingleSampled-07285`, and the same of the depth image, `-07286`. That is six times each, 12 errors, and stage 4 stops (run b03; every VUID of its log, counted, in `renders/b03log.out`).
Q: The resolve in `VK_RESOLVE_MODE_SAMPLE_ZERO_BIT`?
A: The layer (1.4.357) reports "vkCmdBeginRendering(): pRenderingInfo->pColorAttachments[0].resolveMode (VK_RESOLVE_MODE_SAMPLE_ZERO_BIT) must be VK_RESOLVE_MODE_NONE or VK_RESOLVE_MODE_AVERAGE_BIT for non-integer formats (VK_FORMAT_R8G8B8A8_UNORM).", `VUID-VkRenderingAttachmentInfo-imageView-06129`, and stage 4 stops (run b02). The specification also allows `VK_RESOLVE_MODE_CUSTOM_BIT_EXT`, from an extension this app does not use.
Q: The resolve in `VK_RESOLVE_MODE_NONE`?
A: The target is never written: black, 2 of 11 (run b04).
Q: No depth test, or back faces culled?
A: No run left them out: checked only by reading it.

**Also required.** `Cornell::Push`, the matrix at 0 and `term` at 64, then three `uint32_t` of padding, with a
`static_assert` that it is 80 bytes: both shaders' push block in the README. `kViews`, 6. The log line
`4 samples a pixel, resolved into the target`. While the rendering runs, each image is in the layout its use there
needs, the target's use being the resolve image's; after it, the target is in its `FinalLayout()`.

**Write** the steps `"samples"` and `"pipeline"`, their functions `MakeSamples` and `MakePipeline`, the frame in place
of Step 14's clear, `box.vert`, and `terms.frag` in its first form.

@details Need a reminder? offsetof
`offsetof(T, member)` is the member's distance in bytes from the start of a `T`, worked out by the compiler: for
`struct P { float a; float b[3]; };` it is 0 for `a` and 4 for `b`.
@end

@nudge
The target is the resolve image, not the attachment drawn into. Which layout must it be in before the rendering begins?

@nudge
A `VkViewport` takes floats and a `VkRect2D` whole numbers. From [[view]] k, how do you get its corner?

@mine

@seen Six [[views]] of the box, each showing the albedo for now. Two checks pass: the red wall's f, and the pixel on the 45-degree edge, half red and half white, which is the resolve's average of four samples. The two checks that passed on black at Step 14 fail now: every [[view]] shows colour.

## Step 16 · L_e and f: what is given off, and the BRDF {quick sim=16}

`Shaders/terms.frag` again: the two terms that need no lamp. The lamp's radiance is (40, 36, 28), and an 8-bit pixel
holds 0 to 1, so the [[view]] of L_e shows it over 40; f times pi is the albedo itself:

```
glm::vec3 lamp{40.f, 36.f, 28.f};                // kLamp, the lamp's radiance
glm::vec3 shown = 1.f * lamp * (1.f / 40.f);     // (1, 0.9, 0.7): L_e on the lamp, its emission 1, times kShow
glm::vec3 red{0.63f, 0.065f, 0.05f};             // the red wall's albedo
glm::vec3 f = red / kPi;                         // (0.201, 0.021, 0.016): its BRDF, which in bytes is (51, 5, 4)
glm::vec3 fShown = f * kPi;                      // (0.63, 0.065, 0.05): f times pi is the albedo, (161, 17, 13)
```

**The contract.** `terms.frag` works out six colours and writes the one at `push.term`, alpha 1. On the lamp (an
emission above 0): `emitted` (the emission times `kLamp`) times `kShow`, black four times, and `emitted` itself, for
L_o. The lamp [[reflects]] nothing but gives off its light. Elsewhere, for now: `emitted` times `kShow`, the albedo,
black three times, and `emitted`.

GLSL builds an array in one expression, `vec3[6](a, b, c, d, e, f)`; `[push.term]` picks one. Measured:

- with the [[view]] of f showing f itself, the red wall is (51, 5, 4), 9 of 11 (run b16);
- with the vertex shader passing 0 for the emission, the lamp is black in L_e and in L_o, 9 of 11 (run b18);
- with the lamp's L_o left black, 10 of 11 (run b15).

**Write** the constants `kLamp` and `kShow`, as the README gives them, and the six colours.

@mine

@seen The [[view]] of L_e shows the lamp alone, the [[view]] of f the albedo, and the [[view]] of L_o the lamp, white; the rest is black. Six checks pass, among them the small ball's shadow in L_i, still on black until Step 18.

## Step 17 · The lamp's points: Lambert's cosine and the solid angle {think sim=17}

`Shaders/terms.frag` again: the integral over the lamp, its first two terms. The [[view]] of the cosine shows its mean
over the lamp's 16 points; the [[view]] of the solid angle shows their sum, times 4.

**The maths, whole.** Light arrives only from the lamp, so of all the directions of the hemisphere only those towards
the lamp bring anything. A piece of the lamp of area dA, at a distance r, whose normal makes an angle theta' with the
direction to the [[surface]], covers a solid angle `cos(theta') dA / r²`. A lamp seen at a slant is narrower, and a
farther one smaller. Sixteen points of the lamp, the middle of each cell of a 4 by 4 grid, each standing for a
sixteenth of its area A, turn the integral into a sum. The lamp is a square 0.5 across, its centre at (0, 1.99, 0),
facing down: cell (i, j)'s middle is the centre plus 0.25 times `((i + 0.5) / 4 × 2 - 1, 0, (j + 0.5) / 4 × 2 - 1)`.

For each point q: the direction l from the fragment to q, the difference over its length, whose square is r². Lambert's
cosine, as Lesson 09 wrote it ([Lesson 09](lesson:9#step-2), Step 2): the dot product of the normal and l, both of
length 1. The cosine is never below 0, since light from behind a [[surface]] does not reach it. The lamp's own
cosine: its normal, straight down, with the direction from the lamp to the [[surface]], the negated l, also kept at 0
or above.

The normal arrives blended: between a triangle's corners the rasteriser blends their normals, and a blend of unit
vectors is shorter than 1 ([Lesson 09](lesson:9#step-4), Step 4). Made unit length again in the fragment shader, the
cosine is right everywhere on the ball. For a point of the floor near the front, and the lamp's point of cell (0, 0):

```
glm::vec3 p{0.f, 0.f, 0.8f}, n{0.f, 1.f, 0.f};      // a point of the floor near the front, and its normal
float area = 4.f * 0.25f * 0.25f;                   // 0.25: the lamp, 0.5 by 0.5
glm::vec2 cell = (glm::vec2(0.f, 0.f) + 0.5f) / 4.f * 2.f - 1.f;                  // (-0.75, -0.75): cell (0, 0)'s middle
glm::vec3 q = glm::vec3(0.f, 1.99f, 0.f) + 0.25f * glm::vec3(cell.x, 0.f, cell.y);   // (-0.1875, 1.99, -0.1875)
glm::vec3 toLamp = q - p;
float r2 = glm::dot(toLamp, toLamp);                // 4.970: the distance squared
glm::vec3 l = toLamp / std::sqrt(r2);               // (-0.084, 0.893, -0.443): towards that point, length 1
float cosTheta = std::max(glm::dot(n, l), 0.f);     // 0.893: Lambert's cosine at the floor
float cosLamp = std::max(glm::dot(glm::vec3(0.f, -1.f, 0.f), -l), 0.f);   // 0.893: the lamp's own, the same here
float dw = cosLamp * (area / 16.f) / r2;            // 0.00281 steradians: the sixteenth of the lamp this point stands for
```

@figure lamp

@question 0.00395 0.00002
**Straight under a point.** A point of the floor straight under cell (0, 0)'s middle, 1.99 below it. What is that
point's dw?
@hint
Both cosines are 1; r² is 1.99².
@worked
1 × (0.25 / 16) / 3.9601 = 0.015625 / 3.9601 = 0.00395 steradians.
@end

@question 0.937 0.001
**A short normal.** Two corners' unit normals are 41 degrees apart. Halfway between the corners the rasteriser blends
them half and half. How long is the blend?
@hint
The blend points halfway between them, 20.5 degrees from each; its length is the cosine of that.
@worked
cos(20.5°) = 0.937: a cosine worked with it comes out 6% short.
@end

@question 0.200 0.002
**The [[view]] of the solid angle.** At the trace's floor point, (0, 0, 0.8), the 16 values of dw add up to 0.0500. What
does the [[view]] of the solid angle show there, 0 to 1?
@hint
`kShowAngle` is 4.
@worked
0.0500 × 4 = 0.200. `RunApps` reads 0.2055 in a region of the floor near the front of the reference capture
(`renders/refvalues.out`).
@end

**Write** the constants `kLampCentre`, `kLampHalf`, `kLampNormal`, `kSide` and `kShowAngle`, as the README gives them.
Off the lamp, write the normal made unit length again and the loop over the 16 points, adding up the cosines and the
dw. The [[view]] of the cosine shows the mean of the cosines, the [[view]] of the solid angle the sum of dw times
`kShowAngle`. Its edge cases: both cosines kept at 0 or above; the direction divided by its length, not used as it is.

@byhand
Q: The normal used as it arrives?
A: The big ball between its corners comes out darker, 0.7291 where the reference has 0.7606 (`renders/refvalues.out`), and "cos(theta): the ball's blended normal is unit length" fails, 10 of 11 (run b05). The same, 0.7291, with the direction to the lamp made unit length by `normalize` instead of the division (run b06).
Q: `cosTheta` the bare dot product, not kept at 0 or above?
A: Near the big ball's shadow line the points of the lamp below the horizon count negative. So the region is 0.0422, not the reference's 0.0595, and "cos(theta): a point of the lamp below the horizon adds nothing" fails (run b07).
Q: The direction to the lamp used as `toLamp` itself?
A: The cosine is multiplied by the distance: the [[view]] of the cosine white on the floor, 6 of 11 (run b08; Step 6 shows its picture).
Q: dw without the lamp's cosine? Without the distance squared? Without the area over the points?
A: 0.2199, not the reference's 0.2055 (run b10); 0.9329 (run b11); white (run b12). Each fails "The lamp's solid angle: cos(theta') A / r^2, added up".
Q: One point, the lamp's centre, standing for the whole lamp?
A: The solid angle on the floor still passes, but the shading of the ball [[moves]], and the ball's two checks fail, 9 of 11 (run b19).

@nudge
`kLampNormal` points down, out of the lamp. With which direction must it be dotted to give the lamp's own cosine?

@nudge
Which of the cell's two numbers [[moves]] the point across x, and which across z?

@mine

@seen The [[views]] of the cosine and of the solid angle appear. Ten checks pass; L_o is still black but for the lamp, and waits for Step 18.

## Step 18 · L_i and L_o: the shadows, and the sum {think sim=18}

`Shaders/terms.frag`, finished: the last two terms. The [[view]] of L_i shows the share of the lamp's points that
arrive, times the lamp's colour over 40; L_o is the rendering equation's answer at the pixel, light straight from the
lamp.

**The maths, whole.** L_i along a direction is the lamp's radiance if nothing is in the way, and nothing if something
is. The only things in the way here are the two balls, so the test needs no acceleration structure. Does the segment
from the [[surface]] point p to the lamp's point q enter a ball between its ends? Take d = q - p and m = p - c, for a
ball of centre c and radius R. The points p + t d on the sphere solve `a t² + 2 b t + c' = 0`, with a = d · d,
b = m · d and c' = m · m - R². No real root, `b² - a c'` of 0 or less: the line misses. Else the smaller root,
`(-b - sqrt(b² - a c')) / a`, is where the segment enters; between 0.0001 and 1, the ball is in the way. A point of a
ball is a hair inside the true sphere, since the ball is made of flat triangles. So its segment never enters its own
ball: the test is of the entry point only.

A point of the lamp below the [[surface]]'s horizon sends it nothing either: the light would have to come through the
[[surface]]. So a point counts as arriving only if the dot of the normal and l is above 0 and no ball is in the way.

Each point brings `f x L x visible x cos(theta) x dw`, with `f` the albedo over pi. The integral of a product is not
the product of the [[views]]' means. So each term is worked out at each point and multiplied there. The [[views]] of
L_i, the cosine and the solid angle are each one factor, to look at. Only the lamp gives off light, so off
the lamp L_o is the sum alone, and on the lamp Step 16's L_e. The floor's centre and the lamp's point of cell (0, 0),
past the big ball:

```
glm::vec3 p{0.f, 0.f, 0.f}, q{-0.1875f, 1.99f, -0.1875f};   // the floor's centre, and the lamp's point of cell (0, 0)
glm::vec3 d = q - p;
glm::vec3 m = p - glm::vec3(-0.40f, 0.50f, -0.30f);          // from the big ball's centre to p
float a = glm::dot(d, d);                                    // 4.030
float b = glm::dot(m, d);                                    // -1.126
float cq = glm::dot(m, m) - 0.50f * 0.50f;                   // c' 0.25: p is outside the ball
float disc = b * b - a * cq;                                 // 0.261: above 0, so the line meets the ball
float t = (-b - std::sqrt(disc)) / a;                        // 0.153: it enters between 0.0001 and 1: blocked
```

@question 8 0
**The floor's centre.** Of the lamp's 16 points, how many arrive at (0, 0, 0)?
@hint
The big ball, at (-0.4, 0.5, -0.3), stands between the floor's centre and the half of the lamp on its side.
@worked
8: the trace's point is blocked, and so are the other seven nearest the big ball; the other eight arrive. Worked out by
a trace that tests all 16.
@end

@question 0.5 0.001
**L_i there.** What red does the [[view]] of L_i show at the floor's centre, 0 to 1?
@hint
`kLamp` times `kShow`, times the share of points that arrive.
@worked
40 × (1 / 40) × 8 / 16 = 0.5.
@end

@question 0.428 0.002
**L_o.** At the floor point of Step 17, (0, 0, 0.8), all 16 points arrive, and the 16 products of cos(theta) and dw add
up to 0.04632. What is L_o's red there? The floor's albedo is 0.725 in red.
@hint
f is 0.725 / pi; L is 40 in red.
@worked
(0.725 / pi) × 40 × 0.04632 = 0.428. The lamp alone lights this floor; no light bounced off a wall is in it.
@end

**Write** the constant `kPi`, the array `kBalls` and `Blocked()`, as the README gives them; `f`, the albedo over pi;
and in the loop `visible`, its sum, and the products. Finish the six colours: the [[view]] of L_i `kLamp` times
`kShow` times the share of points that arrive, the [[view]] of L_o `emitted` plus the sum of the products. Its edge
cases:

- a ball whose quadratic has no real root is passed by;
- a root at 0.0001 or below, or at 1 or above, is no block;
- a point below the horizon does not arrive.

@byhand
Q: `f` the albedo itself in the sum, not over pi?
A: The floor comes out 0.9707, not the reference's 0.3754 (`renders/refvalues.out`), and "L_o: f x L_i x cos(theta) x dw, added up over the lamp" fails (run b09).
Q: The cosine left out of each product?
A: The floor 0.4013, and the same check fails (run b13).
Q: No test for the balls?
A: The lamp reaches the small ball's shadow whole: (255, 230, 178) where "L_i: the small ball hides the lamp" reads black (run b14).
Q: The horizon test left out of `visible`?
A: In L_o the cosine is 0 there anyway; in the [[view]] of L_i it shows as the dark side of each ball. No run left it out: checked only by reading it.

@nudge
`Blocked` is asked about the segment, not the whole line. Which values of t lie between the [[surface]] and the lamp?

@nudge
A [[surface]] point on a ball sits a hair inside the true sphere. Which of the two roots would wrongly say its own ball
is in the way?

@mine

@seen All five stages pass, 11 of 11: the shadows in L_i, and in L_o the box lit by the lamp alone.

# Run it

## Step 19 · Run it {quick}

```
RunApps.bat 135
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's reference framework in place of yours. In a window, `RunApps.bat 135a window` and `RunApps.bat 135b window`.
Both finished apps ran so here, on the course's GPU, each capture checked against its spec, with no validation error.
Validation layer 1.4.357, through the framework's own messenger; the last line of each run counts the error
lines in its log:

@terminal renders/window.out

Neither app was run here on a hardware GPU: how close another GPU comes to these pictures is not measured.

Then play. App A, run with one option changed, and a few of its pixels read back:

@terminal renders/play.out

`--samples 4` makes the grain of four paths a pixel: the uniform band's spread 0.1488 where 64 paths gave 0.0350,
the sky half's ball 0.0742 where it was 0.0216. The furnace's walls stay (140, 166, 191), as flat as before, since
there every path brings back the same. All nine checks still pass. `--max_bounces 1` dims the furnace to 2 E,
(56, 66, 76), and the strip follows, since the CPU's answer is asked for the same bounces; the checks, made for 4
bounces, pass 3 of 9.

@box At work
The furnace is a common test of a renderer's materials: a white material that is right vanishes, at every angle,
and one that gains or loses energy shows as a bright or a dark rim. A rough BRDF that loses the
light its single bounce does not follow shows as a darker ball, which energy compensation sets out to fix.
Debug [[views]] of the terms, like App B's, are how a renderer is taken apart when a picture is wrong.
@end

# Where this shows up next

- [Lesson 136](lesson:136) is Monte Carlo estimation.
