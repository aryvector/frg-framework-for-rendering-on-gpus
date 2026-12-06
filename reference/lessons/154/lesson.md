lesson: 154
title: Capstone integration
emoji: 🏆
kind: Shader
time: about five hours: ten minutes of warm-up, forty-five of reading with measurements, then thirteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 153, about ten minutes. A colleague's matrix product gives back a matrix mirrored across its
diagonal. Before you open a hint, say where element (2, 3) of a 4 x 4 row-major matrix lies in memory.

@fixit 153a

# Before you start

@outcome
The whole is more than its parts, and has to be checked as a whole. First, measured with a program in plain Vulkan: Part
6's real-time path tracer in one frame, Lesson 146's floor, box and 32 lights, one path a pixel with **direct light at
every vertex**, a cosine-weighted **bounce**, **Russian roulette**, **accumulation** and three **guided a-trous passes**,
and three checks of whether the whole is right. Then two apps of yours on your framework, checked by `RunApps`, built
the way a real-time renderer makes a frame. App A, **a courtyard in one frame**: a raster **G-buffer**, hard shadows by
**ray queries**, one **bounce** of light by rays, an a-trous **filter** that takes its noise out, and the compose; the
barriers between the passes chosen by [Lesson 66](lesson:66)'s **render graph**, every pass timed by
[Lesson 80](lesson:80)'s **timestamps**. App B, **the courtyard for less**: the G-buffer drawn by
[Lesson 90](lesson:90)'s **task and mesh shaders**, which cull the patches the view cannot see; their decisions read
back and **checked frame by frame**, as [Lesson 112](lesson:112) taught; and the light shaded at
[Lesson 102](lesson:102)'s **variable rates**, applied by the GPU where it can and emulated where it cannot.

**Time:** about five hours: ten minutes of warm-up, forty-five of reading with measurements, then thirteen steps over
two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One path, every lesson {background}

@figure path

The camera stands at Lesson 147's second eye, (0.3, 1.6, 2.2), and looks straight at (0, 0.2, 0). (Lesson 147 aimed both
its eyes parallel, along the line from (0, 1.6, 2.2) to the target; this one is turned a little towards the target.)
From there the box's sides, and the light that bounces off them, are in [[view]]. The box's normal is the face the ray
hit, found from the hit point in the box's own unit coordinates. The image has four panels of 128 x 128: one frame of
one path (top left), 8 frames accumulated (top right), 8 frames denoised (bottom left), and the reference converged at
2,048 paths a pixel (bottom right). "8 frames accumulated" is Lesson 152's accumulation: a plain average for the first
five frames, then each new frame given 20%.

A word on counting, because this shader counts differently from Lessons 134 and 142. Those count a path's bounces after
the first [[surface]]: 0 bounces is what the camera sees directly. The shader's `maxBounces` counts the [[surfaces]] a path
may reach: 1 is direct light at the first [[surface]] and no bounce at all, and 8 is up to 7 bounces. On this page "8
[[surfaces]]" means what those lessons call 7 bounces.

## Step 2 · Knowing that it is right {background}

@figure checks

The first check needs exact values, and with direct light alone, one [[surface]] and no bounce, there are: the CPU sums
every light's contribution at the first [[surface]], the box hiding some from the floor, through the same camera. The
second compares the renderer with itself: roulette must change the noise of a path and never its mean, so two converged
references, one with roulette and one without, which ends a path only when it escapes or reaches its 8th [[surface]],
must agree. The third is the one that matters to someone looking at the frame: how far
each panel is from the converged answer.


## Step 3 · Measured: the three checks {background}

Part 1's shader (`renders/shaders/shader.comp`): the direct-light reference, the two references of up to 8
[[surfaces]], then the frames, and two windows of the picture, a shadow on the floor beside the box and the box's top
(`renders/measure154.cpp`, run by `renders/make.sh`; what the program printed is in `renders/make.out`, and what the
validation layer said goes to `renders/words.out`, which is empty):

@terminal renders/make.out 1-17

@image 154-given.png,154-novariance.png Left: Part 1's shader. Right: the denoiser without variance guidance. In each, one frame and 8 frames above, 8 frames denoised and the reference below.

- **Check 1**: direct light converged to 0.1753 against an exact 0.1754, -0.05%, 0.0077 off a pixel after 256 paths.
- **Check 2**: 0.1809 with roulette and without, the difference below 0.01% and 0.0003 a pixel. That closeness has a
  reason of its own: the two references use the same random numbers (both add 100000 to the frame), and the one
  without roulette only skips roulette's draws, so each pair of paths is the same path up to the first roulette draw.
  Measured below with the reference without roulette given numbers of its own: 0.1809 and 0.1810, -0.02% apart,
  0.0038 a pixel.
- **Check 3**: one frame 0.1238 off the reference a pixel, 8 frames 0.0455, denoised 0.0080: fifteen times closer
  than one frame, and nearly six times closer than 8 frames alone.
- **The windows**: the box's top denoised 0.4364 against the reference's 0.4365. The shadow is where the denoiser
  pays: 0.0939 against 0.0781, 20% bright, where 8 frames alone measured 0.0828. Three guided passes still carry some
  lit floor into the shadow. The likely reason is that after 8 frames the variance at the shadow's edge is still too
  large to tell the edge from noise; this lesson does not measure that reason.

How the paths end, and check 2 with numbers of its own: the shader changed to return, instead of its light, a code for
how each path ended, read from the one-frame panel of the last frame; then check 2 again, the reference without
roulette given its own random numbers:

@terminal renders/make.out 66-73

Of the last frame's 16,384 paths, 14,787 escaped to the sky at their first bounce: the scene has no ceiling or walls, so a bounce
hits something only if it runs into the box or, from the box's sides, the floor. 939 escaped later, 655 were ended by roulette and 3 reached their 8th
[[surface]]. So most paths end by escaping, long before roulette is played, and that is why little light is left for
roulette to change.

The validation layer reported nothing: "layer: nothing" under every case, and `renders/words.out` is empty. The
program was run under validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). It turns the
layer on itself, core validation without synchronization validation, with a messenger of its own that records what the
layer says and never stops a call. (`renders/make.out` does not print those versions: they are the ones installed on
the machine the course was written on.)

## Step 4 · Measured: four mistakes {background}

@terminal renders/make.out 18-65

| The change | What shows it | What it shows |
|---|---|---|
| roulette without dividing by the survival chance | check 2: -0.14% | too little light from the paths that survive roulette |
| every normal pointing up | check 1: +1.24%; the reference 0.1881 | the box's sides lit as if they faced the sky |
| a bounce not multiplied by the albedo | the reference 0.1932; its shadow 0.1578 | the shadow twice as bright |
| the denoiser without variance guidance | the denoised shadow 0.1033 | depth and normal cannot see a shadow |

- **Roulette not divided**: the survivors must carry the light of the paths that were ended, so their throughput is
  divided by the chance of surviving. Without it the mean drops, but only by 0.14%: roulette is played on few paths
  here (Step 3: 1,597 of 16,384 paths in a frame reach a second [[surface]], and it ends 655). A tolerance of 0.2% on
  check 2 would let it through. With the two references sharing their random numbers they agree to better than 0.01%
  when right, so a tolerance of 0.03% catches it; given numbers of their own they differed by 0.02%, and a tolerance of
  0.03% would then be too close to tell. So a check of roulette compares references that share their numbers.
- **Normals up**: the box's sides then face the sky and the lights above it; check 1 sees it in direct light alone.
- **No albedo**: every bounce passes on all of its light, so bounced light fills the shadow.
- **No variance guide**: the passes are guided by depth and normal only, and the shadow on the flat floor has neither
  an edge in depth nor one in its normal.

Each of the four was seen by asking the whole frame something with a known answer: an exact value, the renderer
against itself, or a converged reference. The two apps below are checked in the same spirit: each part where its
mistake shows, and some by reading what the picture alone cannot show.

## Step 5 · Two apps: a courtyard in one frame, and the courtyard for less {background}

Part 1's path tracer spends every ray on one pixel's one path. A real-time renderer seldom does: it makes a frame out
of parts, each the cheapest that is right enough for its job, and the work is in putting them together and knowing
that the whole is right. Two apps of yours, on your framework, do that with one small scene: a courtyard of 48
patches, a floor, a red wall, a white wall, a tall white box and a low blue box, in a low sun and a blue sky.

**App A, a courtyard in one frame.** Five passes. A raster pass draws the scene into a **G-buffer**: for every pixel
of the [[view]], the albedo of what it sees, its point in the world with the [[surface]]'s number, and its normal. A compute
pass asks one **ray query** towards the sun from every pixel's point: hard shadows, exact, one ray a pixel, as
[Lesson 126](lesson:126#step-13) asked its occlusion rays (Step 13 there). Another sends two rays out from every point,
in cosine-weighted directions ([Lesson 135](lesson:135#step-2), Step 2), for the light the courtyard **bounces**: one
bounce of global illumination, fair and noisy. Four a-trous passes of [Lesson 151](lesson:151#step-10)'s [[filter]] take
the noise out, guided by depth and normal. The compose lights the [[view]]: the albedo times the sun that reaches the point
plus the filtered bounce. Beside the [[view]], four of the passes' images at half size; under them a strip.

@figure frame

The **render graph** decides the barriers. Before each pass the app says which images it uses and how, and
[Lesson 66](lesson:66#step-9)'s `BarrierFor` (Step 9 there) gives the barrier from each image's last use to this one,
or none when a read follows a read in the same layout. The strip shows one tick for each barrier the graph recorded,
20 of them, and five bars, each pass's time in the frame before, measured by [Lesson 80](lesson:80#step-9)'s
`GpuTimer` (Steps 8 to 11 there). The times are this machine's and change from run to run; a bar's colour says whether
its time was read and was a time.

**App B, the courtyard for less.** The same courtyard, the same light, App A's bounce and [[filter]] unchanged, and three
changes, each saving work and each checked:

- The G-buffer is drawn by **mesh shaders** ([Lesson 90](lesson:90#step-8), Steps 7 to 12 there). One task workgroup
  tests the 48 patches' bounding spheres against the [[view]]'s six planes ([Lesson 85](lesson:85#step-5), Step 5) and
  launches a mesh workgroup only for the patches it keeps: 33 of 48 here.
- Those decisions are **checked frame by frame**, as [Lesson 112](lesson:112#step-10)'s harbour checks its boats (Steps
  10 and 11 there): the task shader also writes each kept patch's number into a list; a frame later the CPU counts how
  many times each patch is there and compares it with its own test in `double`, with a band where `float` may decide
  either way. A map shows every patch's verdict. To show that the check works, the app can plant three faults the
  picture cannot show: the tall box's back face left out, a patch behind the camera kept, and one drawn twice.
- The light is shaded at **variable rates** ([Lesson 102](lesson:102#step-5), Steps 5, 12 and 13 there): one
  fragment shader reads the G-buffer, asks the sun's ray query itself, as [Lesson 125](lesson:125#step-11)'s did (Step
  11 there), and adds the filtered bounce, once for each pixel at the edges and near, once for two pixels further
  away, once for four far away. Fewer shadings, fewer rays.

@figure thrifty

**The GPU's rates, and this machine.** As in Lesson 102, App B looks at its device: where it offers
`VK_KHR_fragment_shading_rate` with `attachmentFragmentShadingRate` and rate images of 8 by 8 texels, the GPU applies
the rate image; where it does not, the light's fragment shader emulates it, each pixel shading at the centre of the
fragment area it falls in. The course's GPU (lavapipe) has no such extension, so everything here was run with the rates
emulated, and **the GPU's path was not run here**: it was compiled, its shaders compiled and passed `spirv-val`
(`renders/shaders.sh`, `renders/shaders.out`), and its code follows the specification's rules, which Lesson 102, Step
5 quotes. Every check reads only what the specification pins down on both paths: `gl_FragCoord` is the centre of the
fragment area, the rates used (1 by 1, 2 by 1, 2 by 2) are ones every GPU with the extension must offer, nothing is
interpolated, and each checked pixel's neighbouring areas have the same colour, so it does not matter where a GPU
starts its areas. Your GPU, an AMD Radeon RX 9070 XT, has the extension, 8 by 8 texels and fragments up to 2 by 2: run
`RunApps.bat 154` there, and App B's log should say "rates: applied by the GPU", with the same checks passing. Its mesh
shaders stay within its limits too: a task workgroup of 64 invocations (it takes 1,024), a mesh workgroup of 32 (it
takes 256), 25 vertices and 32 triangles (it takes 256 of each).

@image 154-reference-a.png,154-reference-b.png The two finished apps, as `RunApps` captures them: App A, 1024 by 640, frame 2, and App B, 768 by 512, frame 2, with the planted faults.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every run
is in `renders/appvariants.out`, and under each run that made a capture, every region check's value, passing or
not). App A has 19 picture checks and 2 of its shader, App B 17 and 2. The runs used validation layer 1.4.357 with the
framework's settings, on lavapipe.

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 154 | the G-buffer drawn without the depth test | stage 5, 18 of 19 | the tall box's back face over its front |
| a02 | 154 | no shadow ray: the sun seen from every point that faces it | stage 5, 17 of 19 | the tall box's shadow gone |
| a03 | 129 | the shadow ray from the point itself, not `OffsetRayOrigin` | stage 5, 16 of 19 | the open floor speckled, spread 0.2980 |
| a04 | 154 | a bounce ray brings back the sunlight on what it hit, not times its albedo | stage 5, 13 of 19 | no red beside the red wall; the bounce too bright, 0.5049 |
| a05 | 139 | the same random numbers in every pixel | stage 5, 13 of 19 | the bounce an even colour, spread 0.0000 |
| a06 | 154 | the sun counted at a bounce ray's hit without its shadow ray | stage 5, 17 of 19 | the white wall in the shadow 0.5216, not 0.2976 |
| a08 | 154 | the hit's record found by the instance's custom index | stage 3 | "OpRayQueryGetIntersectionPrimitiveIndexKHR does not appear in the compiled shader" |
| a09 | 151 | the [[filter]]'s sum not divided by the weights | stage 5, 12 of 19 | the filtered floor 0.2205, not 0.4736 |
| a10 | 151 | every [[filter]] pass with taps 1 apart | stage 5, 16 of 19 | the filtered floor's spread 0.0061 |
| a11 | 151 | the [[filter]] without its normal weight | stage 5, 18 of 19 | the wall's light on the floor at its foot, 0.4611 |
| a12 | 151 | the [[filter]] without its depth weight | stage 5, 18 of 19 | the box's light on the wall beside it, 0.4144 |
| a13 | 154 | the [[view]] lit by the bounce as traced, not filtered | stage 5, 15 of 19 | the shadowed wall speckled, spread 0.1956 |
| a14 | 154 | the [[view]] lit by the sun alone | stage 5, 15 of 19 | every shadow black |
| a15 | 66 | the compose's read of the result given as a sampled texture | stage 4 | "newLayout (VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) is not compatible with VkImage ... [pong] usage flags" |
| a16 | 66 | the first use's transition, and no barrier between passes | stage 4 | images in the wrong layout, and `READ_AFTER_WRITE` hazards |
| a17 | 66 | a barrier recorded where `BarrierFor` says none is needed | stage 5, 18 of 19 | more than 20 ticks |
| a18 | 66 | each image's last use forgotten: every use from `UNDEFINED` | stage 4 | `WRITE_AFTER_WRITE` and `WRITE_AFTER_READ` hazards |
| a19 | 80 | the G-buffer's region ended before it begins | stage 5, 18 of 19 | its bar red |
| a20 | 80 | the [[filter]]'s region never ended | stage 5, 18 of 19 | its bar red |
| a21 | 80 | the timer's queries never reset | stage 4 | "query not reset" |
| a22 | 154 | the G-buffer writes the floor's albedo for every [[surface]] | stage 5, 16 of 19 | the blue box's top the floor's grey |
| a23 | 66 | the graph counts one barrier a pass, however many images the pass changes | stage 5, 18 of 19 | fewer than 20 ticks: the 20th dark |
| a24 | 154 | the bounce taken as the sky's light: no ray query in `bounce.comp` | stage 3 | "OpRayQueryInitializeKHR does not appear in the compiled shader" |
| b01 | 90 | the mesh shader's second triangle (b, c, d), not (a, c, d) | stage 5, 10 of 17 | holes in every patch: the floor 0.6964 |
| b02 | 90 | the mesh shader declares half its triangles | stage 5, 10 of 17 | half of every patch missing |
| b03 | 90 | the task shader tests the patch's middle alone | stage 5, 15 of 17 | patches 27 and 22, whose middles are outside the [[view]], missing (red) |
| b04 | 112 | the check asks whether a patch is in the list, not how many times | stage 5, 16 of 17 | patch 22 kept twice not found |
| b05 | 112 | the list's count never set back to 0 | stage 5, 14 of 17 | patches 0, 27 and 35 found kept twice: frame 0's list still in it |
| b06 | 112 | no barrier between setting the count to 0 and the task shader | passes, 17 of 17 | the layer said nothing |
| b07 | 102 | the rates without the edge test | stage 5, 16 of 17 | the walls' corner shaded 2 by 2 |
| b08 | 102 | the emulation reads the width and the height swapped | stage 5, 16 of 17 | 2 by 1 shaded as 1 by 2 |
| b09 | 102 | the emulation shades every pixel at its own centre | stage 5, 14 of 17 | the far wall keeps its grain |
| b10 | 102 | the emulation shades at the area's corner | stage 5, 14 of 17 | the near floor loses its grain |
| b11 | 154 | the light without its shadow ray | stage 5, 16 of 17 | the tall box's shadow gone |
| b12 | 154 | no barrier between the compute passes and the light's fragment shader | stage 4 | `READ_AFTER_WRITE` hazards at the fragment shader's reads |
| b13 | 90 | the task shader never calls `EmitMeshTasksEXT` | stage 3 | "OpEmitMeshTasksEXT does not appear in the compiled shader" |
| b14 | 90 | each slot taken by reading the count and adding to it by hand, not `atomicAdd` | stage 3 | "OpAtomicIAdd does not appear in the compiled shader" |
| b15 | 90 | the task shader keeps every patch: no test against the planes | stage 5, 16 of 17 | patch 5, outside the [[view]], kept though culled (yellow) |
| b16 | 112 | the check never asks whether a patch the reference keeps is missing | stage 5, 16 of 17 | patch 41, left out, shown as kept (green) |
| b17 | 37 | the option `--faults` never declared | stage 4 | "unknown option --faults", exit code 2 |

Every topic's checks fail for its own mistakes: the capstone's (raster, ray queries, bounce, compose) for a01, a02, a04,
a06, a08, a13, a14, a22, a24 and b11, with b12 stopped at stage 4; Lesson 129's for a03; Lesson 139's for a05; Lesson
151's for a09 to a12; Lesson 66's for a17 and a23 in the picture, with a15, a16 and a18 stopped at stage 4; Lesson 80's
for a19 and a20, with a21 stopped at stage 4; Lesson 90's for b01 to b03 and b13 to b15; Lesson 112's for b04, b05 and
b16; Lesson 102's for b07 to b10. And every one of the 40 checks, the 21 of App A and the 19 of App B, fails in at
least one of these runs. b17 is not a mistake in a topic: it is why Step 15 declares an option that Step 17 uses.

One passes:

- **b06**, no barrier after the count is set to 0: the count is set by `vkCmdFillBuffer`, a transfer, and read and
  written by the task shader's `atomicAdd`; nothing in Vulkan orders the two without a dependency, but the layer, 1.4.357
  with the framework's settings, reported nothing, and lavapipe ran them in order. The rule stays, checked only by
  reading it.

a15, a16, a18 and b12 change no region check's value (the values under each of them in `renders/appvariants.out` are
the reference's): lavapipe runs the passes in order and keeps an image's bytes whatever its layout. What stops them is
the validation layer. With the framework's messenger a report does not stop the call it is about: the layer reports,
the run goes on to its end, the framework counts the reports ("The validation layer reported 9 error(s)", run a15) and
ends with exit code 1, and `RunApps` stops at stage 4. a21 ends the same way, without a capture.

The faults App B plants change nothing in the [[view]]. Both ways, the finished App B built once and run as `RunApps` runs
it (`renders/faults.sh`, `renders/faults.out`):

@terminal renders/faults.out

# Part 2 · Where the code goes

## Step 7 · Two apps, nine files and twelve {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/154a/Source/` (new) | `main.cpp`, `Courtyard.hpp`, `Courtyard.cpp`, `Shaders/gbuffer.vert`, `Shaders/gbuffer.frag`, `Shaders/direct.comp`, `Shaders/bounce.comp`, `Shaders/filter.comp`, `Shaders/compose.comp` | 8 to 14 |
| `Apps/154b/Source/` (new) | `main.cpp`, `Thrifty.hpp`, `Thrifty.cpp`, `Shaders/gbuffer.task`, `Shaders/gbuffer.mesh`, `Shaders/gbuffer.frag`, `Shaders/rates.comp`, `Shaders/bounce.comp`, `Shaders/filter.comp`, `Shaders/light.vert`, `Shaders/light.frag`, `Shaders/panel.comp` | 15 to 20 |

App B's `gbuffer.frag`, `bounce.comp` and `filter.comp` are App A's, copied unchanged: their bindings are the same in
both apps.

Given: each app's `README.md` (the whole assignment: what it draws, the 48 patches, the camera, the sun, the light, the
images, the sets and their bindings, the uniform block, the push constants, the options, the checks) and
`expected.spec` (the checks). The README's blocks and bindings are the contract between the shaders and their app.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37#step-21), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and
submits one frame, and `main.cpp` is the one line that runs it. Both compose a picture of their own with a compute shader
and blit it onto the target: with `--window` the target is a swapchain's `B8G8R8A8_UNORM` image, made with no storage
usage (Lesson 37, Step 16), so a compute shader cannot write it there. Each app also uses older lessons, where it needs
them:

- App A uses [Lesson 66](lesson:66#step-9) (the render graph's barriers: `StageAccessFor`, Step 7, and `BarrierFor`,
  Step 9, which gives none where `NeedsBarrier`, Step 8, says none is needed) and [Lesson 80](lesson:80#step-9)
  (timestamps: `QueryTimestampProperties`, Step 8; a `GpuTimer` of regions, Step 9; `Read`, Step 10; and
  `ValidateTimings`, Step 11).
- App B uses [Lesson 90](lesson:90#step-8) (a task shader that culls and launches, a mesh shader that makes the
  geometry, Steps 7 to 10), [Lesson 102](lesson:102#step-12) (a rate image of 8 by 8 tiles, emulated in the fragment
  shader, Step 12, or applied by the GPU, Step 13) and [Lesson 112](lesson:112#step-10) (a GPU's decisions read back
  and counted against the CPU's, Step 10, with a band for the arithmetic, Step 11).

Both use Lesson 129's `OffsetRayOrigin` in GLSL, as [Lesson 132](lesson:132#step-12)'s App A ported it (Step 12
there; the function is [Lesson 129](lesson:129#step-8)'s, Step 8), and Lesson 139's `PixelRng`
([Lesson 139](lesson:139#step-10), Step 10).

`RunApps 154` runs both apps, App A and then App B, each through the five stages: stage 1 builds your framework,
stage 2 the app, stage 3 checks one shader's instructions (App A's `bounce.comp`, App B's `gbuffer.task`), stage 4
runs it headless with the validation layer and synchronization validation and wants exit code 0, a capture and no
error, and stage 5 checks the picture. `RunApps 154a` runs only App A. Run `RunApps.bat 154a` (Linux:
`./RunApps.sh 154a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, its options, and a device that can trace {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Courtyard.hpp` and `Courtyard.cpp`. The class
`Apps::Courtyard` declares two options of its own, `--samples` (bounce rays a pixel, 2) and `--passes` (the [[filter]]'s
a-trous passes, 4); refuses a target that is not twice the [[view]] across and the [[view]] plus 128 rows down, and options out
of range, before any device is made; makes a device that can draw, compute and ask ray queries; and each frame clears
the whole target to a dark grey and leaves it in the layout the framework expects. A refusal or a device that cannot be
made comes back from `Setup` as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **Two options, declared in the constructor.** `AddOption` names an option and the variable it is read into; the
   framework parses the command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17),
   Step 17).
3. **The size, before the device.** The [[view]] is a square, half the target's width; the strip under it is 128 rows. The
   target does not exist until the device does, so the size is read from the standard options, `Standard()`, and an
   impossible one stops `Setup` at once, with `InvalidArgument`.
4. **A device that draws, computes and traces**, as [Lesson 146](lesson:146#step-9)'s App A asked for one (Step 9
   there), with graphics too: the extensions `VK_KHR_acceleration_structure`, `VK_KHR_ray_query`, and
   `VK_KHR_deferred_host_operations`, which the first requires; the features `accelerationStructure`, `rayQuery` and
   Vulkan 1.2's `bufferDeviceAddress`. `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs the step and logs it
   if it fails.
5. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame: `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`, `vkCmdClearColorImage` fills it with a
   dark grey, a stand-in until Step 10 draws, and it goes on to its `FinalLayout()`.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Courtyard.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Courtyard`.
2. `Courtyard.hpp`: the class `Courtyard`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the overrides `Setup` and `ExecuteIteration`, and three `uint32_t` members: `samples_` of `2u`,
   `passes_` of `4u`, and `view_` of `0u`.
3. `Courtyard.cpp`: in an unnamed namespace `kStrip`, `128u`. The constructor passes the
   name `"Courtyard"` and a one-line brief to `App`, then calls `AddOption()` for `"samples"` and `"passes"`.
4. `Setup`: return `RunSteps()` of one step, `"device"`. In it, the width and height from `Standard()`; a width that is
   odd, under 256, or a height that is not half the width plus `kStrip`, returns `InvalidArgument`; so do no samples or
   more than 5 passes. `view_` is half the width. A `DeviceFeatureSet`: `GraphicsOperations()`, `ComputeOperations()`,
   the three `RequireExtension()` and the three `Require()`; return `CreateDevice()` given that set, [[moved]] in.
5. `ExecuteIteration`: begin the frame's command buffer for one submission; the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage()`; clear it with
   `vkCmdClearColorImage()` to `0.1f` in red, green and blue and `1.f` in alpha; [[move]] it on to its `FinalLayout()`;
   end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::Courtyard`, derived from `FRG::Framework::App`, in `Source/Courtyard.hpp` and `Source/Courtyard.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the options `samples` 2 and `passes` 4 | the checks were measured with the defaults: two rays a pixel give the bounce's noise its size, and four passes the [[filter]]'s reach.
the target twice the [[view]] across and the [[view]] plus 128 down, checked before the device | the picture is the [[view]], four half-size images beside it and the strip under them; `RunApps` runs at 1024 by 640 (the spec's `args` line).
the three extensions and the three features | the app builds acceleration structures and its shaders ask ray queries. Lesson 126 measured a device without `rayQuery`: the layer reports the shader's module and stage 4 stops (Lesson 126, Step 6, run a19).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame.

@checks

@hint
Lesson 152's App A started the same way, with other options. The trap: the target's size is not known before
`CreateDevice`; `Standard().width` and `Standard().height` are, as the command line gave them. A `DeviceFeatureSet`
cannot be copied: make it, call its setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Courtyard>(argc, argv)

Courtyard(): App("Courtyard", "A courtyard in five passes: ...")
    AddOption("samples", "Bounce rays a pixel", samples_)            2
    AddOption("passes", "A-trous passes of the filter, 0 to 5", passes_) 4

Setup: return RunSteps("Setup", {
    "device": w, h = Standard().width, height
              w odd, h != w / 2 + 128 or w < 256: InvalidArgument
              samples 0 or passes > 5: InvalidArgument
              view_ = w / 2
              features: graphics, compute, three extensions, three features
              return CreateDevice(move(features)) })

ExecuteIteration(frame): begin cb; target UNDEFINED -> TRANSFER_DST
    clear to (0.1, 0.1, 0.1, 1); target -> FinalLayout(); end; Submit

@mine

@seen RunApps stops at stage 3: its shader checks are for `bounce.comp`, which Step 12 writes. Stages 1 and 2 pass: your app builds.

## Step 9 · The courtyard: patches, a bottom level, the images and the set {think}

@job
`Setup` gains three steps; the picture is still the grey of Step 8. `"scene"`: the README's 48 patches cut into quads,
one mesh of their triangles, one bottom level of it and one instance in a top level, and a record for every triangle
(its normal and its [[surface]]). `"images"`: the nine images the passes share, the picture, and the uniform buffer of
one `Courtyard::Scene`. `"sets"`: set 0, the one every pass binds, written once. A build that fails, or a mesh
`ValidateTriangles` refuses, ends `Setup` with its error.

@idea
1. **A patch, cut into quads.** Every [[surface]] of the courtyard is a rectangle: a corner and two edges. Cut into quads
   across and down, its grid point (i, j) is the corner plus i parts of one edge and j of the other; [[quad]] (i, j) is two
   triangles, (a, b, c) and (a, c, d). Its normal is the edges' cross product, normalized. The [[surface]]'s number goes in
   each vertex's `uv.x`, so the raster pass can pick the albedo.
2. **One mesh, two uses.** The same vertices and indices are the raster pass's vertex and index buffers (Step 10) and
   the bottom level's triangles, so the rays meet what the camera sees. One bottom level, one instance of it, as
   [Lesson 146](lesson:146#step-10)'s App A built its scene (Step 10 there).
3. **A record a triangle.** A bounce ray must know what it hit: one instance means one custom index for everything, so
   the shader asks for the triangle's number in the bottom level instead, and a storage buffer gives that triangle's
   normal and [[surface]].
4. **Nine slots, one name each.** The G-buffer's three images and depth, the sunlight, the bounce, ping, pong and the
   picture: an enum `Slot` names them, a table gives each its format and usage, so that the graph of Step 10 can speak
   of them by slot.
5. **One set for every pass.** Binding 0 the block (the vertex shader reads its matrix too), 1 the top level, 2 the
   records, then six images every pass sees under one name. Ping and pong are not in it: Step 13 gives the [[filter]] a set
   of its own.

@plan
1. `Courtyard.hpp`: the includes of the set layout, the acceleration structures, the buffer, the image and
   `Common/Maths.hpp`; the struct `Scene` of the README, 112 bytes; the enum `Slot` of nine names and `kSlots`; the
   declarations of `BuildScene()`, `MakeImages()` and `MakeSets()`; members: two optional `AccelerationStructure`s,
   `patches_` and `scene_`; four optional `Buffer`s, `vertices_`, `indices_`, `triangles_`, `block_`; `indexCount_`; an
   array of `kSlots` optional `Image`s, `images_`; the set layout, the allocator, and `set_`.
2. `Courtyard.cpp`, in the unnamed namespace: a `static_assert` of 112 bytes; `kDepthFormat`; the struct `Patch` and
   `CourtyardPatches()`, the README's table; the camera and the sun; `SlotInfo` and its table, a name, a format and a
   usage for each slot.
3. `Setup`: after `"device"`, `"scene"`, `"images"` and `"sets"`, returning `BuildScene()`, `MakeImages()` and
   `MakeSets()`.
4. `BuildScene()`: for each patch, its normal; its grid points as `Common::Vertex3D`; its quads' six indices; two
   records a [[quad]]. `HostBuffer()` of each: the vertices and indices with the usages build input read only, device
   address and vertex (or index) buffer; the records with storage buffer. `TriangleMeshDesc`, `ValidateTriangles()`,
   `DescribeTriangles()`, `BuildBottomLevel()`; one `MakeInstance()` of the identity; log the counts; return
   `BuildTopLevel()` into `scene_`.
5. `MakeImages()`: for each slot an `ImageBuilder()` of the [[view]]'s square, the picture the target's size, with the
   table's format and usage; then a `HostBuffer()` of one default `Scene` with `VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT`.
6. `MakeSets()`: a `DescriptorSetLayoutBuilder()`: binding 0 a uniform buffer for the compute and vertex stages, 1 an
   acceleration structure, 2 a storage buffer, 3 to 8 storage images for the albedo, position, normal, sunlight,
   bounce and picture; an allocator; the set, written with all of them, the images in `VK_IMAGE_LAYOUT_GENERAL`.

@rules
the 48 patches of the README, in its order, each cut as it says | the mesh is the rays' world (Step 11 on) and the camera's (Step 10): the checks were measured on it, and every check pixel names a point of a patch.
two triangles a [[quad]], (a, b, c) and (a, c, d), and two records a [[quad]] in the same order | a record is found by its triangle's number in the bottom level (Step 12): records in another order give a hit another [[surface]]'s albedo.
the [[surface]]'s number in `uv.x` | the raster pass picks the albedo by it (Step 10).
the block in the README's order, 112 bytes | std140 is the shaders' [[layout]]; a `static_assert` holds the C++ struct to it.
the G-buffer's images: albedo `R8G8B8A8_UNORM`, position `R32G32B32A32_SFLOAT`, normal `R16G16B16A16_SFLOAT`, each a colour attachment and a storage image; depth `D32_SFLOAT` | the raster pass writes them and the compute passes read them. Each of those formats must support both uses on every Vulkan GPU (the specification's tables of required format features).

@checks

@hint
Lesson 146's App A, Step 10, has a bottom level from host buffers; here there is one, of every patch. The records are
`glm::vec4`: xyz the normal, w the [[surface]] as a float.

@pseudo
for each patch p: n = normalize(cross(p.across, p.down))
    for j in 0..down, i in 0..across: vertex corner + across i/qa
        + down j/qd, normal n, uv (surface, 0)
    for each quad: a, b = a+1, c = b+row, d = a+row
        indices a b c  a c d; records (n, surface) twice
buffers: vertices, indices (build input, address, vertex/index)
    records (storage)
TriangleMeshDesc; ValidateTriangles; DescribeTriangles;
    BuildBottomLevel; MakeInstance(identity); BuildTopLevel
images: each slot, view x view (picture: the target), table's format
block = HostBuffer(Scene{}, UNIFORM_BUFFER)
set 0: 0 block, 1 top level, 2 records, 3..8 six images; write all

@mine

@seen The same as after Step 8: stage 3 waits for `bounce.comp`. Built and run by hand with the spec's arguments (`renders/stepruns.sh`, `renders/stepruns.out`), the app logs `the courtyard: 48 patches, 986 vertices, 1220 triangles`, the layer says nothing, and the picture is still grey.

## Step 10 · The G-buffer, through a render graph {think}

@job
The first picture. Each frame writes the block, records the G-buffer pass and a first compose pass, and blits the
picture onto the target. A small render graph records every barrier between them: before each pass the app says which
slots it uses and how, and the graph records the barrier each needs. The compose shows the [[view]]'s albedo, and the
albedo again at half size, top left of the right half; the rest is the background for now.

@idea
1. **What each pass does with each image.** A colour attachment, a depth attachment, a storage read, a storage write:
   [Lesson 66](lesson:66#step-7)'s `Usage` (Step 7 there). For each, `StageAccessFor` gives the stage, the access
   and the layout it needs.
2. **A barrier from the last use.** The graph remembers each slot's last use in this frame. A new use asks
   `BarrierFor(last, new)` ([Lesson 66](lesson:66#step-9), Step 9): the source the last use's stage and its writes,
   the destination the new use's stage and access, the old and new layouts. When both only read in one layout it
   returns nothing ([Lesson 66](lesson:66#step-8), Step 8), and nothing is recorded: Lesson 66 measured that the layer
   says nothing about a needless barrier, so a graph that recorded one would never be told.
3. **The first use comes from nothing.** At a slot's first use in a frame the barrier comes from no stage and
   `UNDEFINED`: nothing an image held in the frame before is kept. Every image is written before it is read.
4. **One barrier call a pass.** A pass's barriers go in one `vkCmdPipelineBarrier2`, and the graph counts them; the
   strip will show the count (Step 14).
5. **The G-buffer pass.** Dynamic rendering of three colour attachments and the depth over the [[view]]'s square, the
   position cleared to w = -1 (the sky); the mesh drawn with its vertex and index buffers. The layouts are
   `StageAccessFor`'s, so the graph and the rendering agree.
6. **The compose, and the picture.** One invocation a pixel of the picture: the [[view]], the four half-size images, the
   strip. The picture then goes to `TRANSFER_SRC_OPTIMAL` and is blitted onto the target, outside the graph: Lesson
   66's copy rows name `COPY`, and a blit runs at the `BLIT` stage, which `COPY` does not cover.

@figure frame

@plan
1. `Courtyard.hpp`: the include of `FrameGraph/RenderGraph.hpp` and the pipelines; the struct `Use`, a `Slot` and a
   `FrameGraph::Usage`; the declarations of `MakePipelines()` and `Pass()`, which takes a command buffer and an
   `std::initializer_list` of uses; members `last_`, an array of `kSlots` optional usages, `barriers_`, the optional
   pipelines `gbuffer_` and `compose_`, `viewGroups_` and `pictureGroups_`.
2. `Courtyard.cpp`: `kGroup`, `8u`; `Setup` gains `"pipelines"`, returning `MakePipelines()`.
3. `MakePipelines()`: `DispatchFor()` of the [[view]]'s square and of the target, each in groups of 8 by 8, each
   checked by `ValidateDispatch()` against the GPU's limits, which `QueryComputeLimits()` gives; a `GraphicsPipelineBuilder()` of `Shaders/gbuffer.vert` and `Shaders/gbuffer.frag`, one vertex
   binding of `Common::Vertex3D` with three attributes (position, normal, uv), three colour attachments of the G-buffer's
   formats, `kDepthFormat`, the depth test `VK_COMPARE_OP_LESS` with writes, no culling, set 0; a lambda that builds a
   compute pipeline from a shader with set 0 (and push constants when given a size); `Shaders/compose.comp` into
   `compose_`.
4. `Pass()`: for each use, `StageAccessFor()` of its usage; a barrier from `VK_PIPELINE_STAGE_2_NONE` and
   `VK_IMAGE_LAYOUT_UNDEFINED` to it; if the slot has a last use, `BarrierFor()` of the last use and this one, which
   replaces it, and when it is empty the use is remembered and skipped. Remember the use; turn the barrier into a
   `VkImageMemoryBarrier2` of the slot's image, the depth aspect for the depth; record them all in one
   `vkCmdPipelineBarrier2()` when there are any, and add their number to `barriers_`.
5. `ExecuteIteration`, in place of the clear: the block written (`Perspective()` times `LookAt()`, with the README's
   50 degrees turned into radians, which is what `Perspective()` takes; the eye, the sun, the frame, the samples, the
   [[view]]) and flushed; begin; `last_` emptied and `barriers_` 0; `Pass()` of the G-buffer's
   four slots; `vkCmdBeginRendering()`, the pipeline, viewport and scissor of the [[view]], set 0, the vertex and index
   buffers, `vkCmdDrawIndexed()`, `vkCmdEndRendering()`; `Pass()` of the albedo and position read and the picture
   written; the compose dispatched over the picture; the picture to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`, the target
   to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`, `vkCmdBlitImage()`, the target to its `FinalLayout()`; end, log the count
   on frame 0, `Submit()`.
6. `gbuffer.vert` and `gbuffer.frag`, new: the README's attributes and outputs; `compose.comp`, new: the block, the
   albedo, the position and the picture; `Sky()`; the [[view]]'s albedo with a gamma of 2.2 (the sky where w is below 0);
   the albedo at half size; the background elsewhere.

@rules
before each pass, for each slot it uses: at its first use in the frame a barrier from no stage and `UNDEFINED` to `StageAccessFor(usage)`, else `BarrierFor(last use, this use)` | measured (Step 6): the last use forgotten, every use from `UNDEFINED`, the layer reported `WRITE_AFTER_WRITE` and `WRITE_AFTER_READ` hazards (run a18); `BarrierFor`'s barriers left out, hazards and images in the wrong layout (run a16).
no barrier where `BarrierFor` returns none | a barrier of nothing changes no pixel and no layer message; the strip's tick count checks it (Step 14): one recorded anyway, the count rose past 20 (run a17).
each use's usage what the pass really does | the compose's read of the result given as `SampledTexture` asked for `SHADER_READ_ONLY_OPTIMAL`, which an image without sampled usage cannot take, and the storage descriptor wants `GENERAL`: the layer reported both in every frame, and the run ended with exit code 1 (run a15).
the rendering's layouts `StageAccessFor`'s | the graph's barriers leave the images in them.
the G-buffer's depth test `LESS`, with writes | the nearer face wins: without it, the tall box's back face was drawn over its front (run a01).
the position's clear w = -1 | every later pass tells the sky by it.
the picture to `TRANSFER_SRC_OPTIMAL` outside the graph, then blitted | a blit runs at `BLIT`; Lesson 66's copy row names `COPY`, which does not cover it.

@checks

@hint
Lesson 152's App A has the picture and the blit; Lesson 66's three functions do the rest. The trap: remember the use
even when `BarrierFor` gives nothing, or the next use asks from the wrong last use.

@pseudo
Pass(cb, uses): barriers = []
    for (slot, usage) in uses:
        after = StageAccessFor(usage)
        b = {NONE, NONE, after.stage, after.access, UNDEFINED, after.layout}
        if last[slot]: need = BarrierFor(last[slot], usage)
            last[slot] = usage; if not need: continue; b = need
        last[slot] = usage; barriers += image barrier of slot from b
    if barriers: vkCmdPipelineBarrier2(all); barriers_ += count
frame: block; begin; last = {}; barriers_ = 0
    Pass(albedo, position, normal: CA; depth: DA)
    rendering: 3 colours (position clear w -1), depth; draw indexed
    Pass(albedo SR, position SR, picture SW); compose dispatch
    picture -> TRANSFER_SRC; target -> TRANSFER_DST; blit; -> final

@mine

@seen Still stage 3, for `bounce.comp`. Run by hand (`renders/stepruns.out`): the [[view]] shows the courtyard's albedo, flat and unlit, under the sky, and the albedo again at half size, top left of the right half; the log says `the graph recorded 7 image barriers`, and the layer says nothing.

## Step 11 · The sun, by ray queries {think}

@job
The second pass: at every pixel of the [[view]], how much sunlight reaches its point. `direct.comp` writes it into the
sunlight image: the cosine of the sun's angle to the normal where a ray query towards the sun meets nothing, 0 where it
meets something or the point faces away. The compose lights the [[view]] by it, and shows it at half size, top right.

@idea
1. **A point, its normal, and the way to the sun.** The G-buffer gives each pixel its point in the world and its
   normal; the block gives the sun's direction. Facing away, `dot(n, toSun)` at or below 0, the point gets nothing, and
   no ray is needed.
2. **One ray query, ended at its first hit.** Any hit means shadow, so the query is opaque and stops at the first
   triangle it meets, as [Lesson 126](lesson:126#step-13)'s occlusion rays did (Step 13 there).
3. **Off the [[surface]] first.** A ray that starts on the floor can meet the floor's own triangle again, its start rounded
   just below the [[surface]]: speckles of false shadow. [Lesson 129](lesson:129#step-8)'s `OffsetRayOrigin` (Step 8 there),
   ported to GLSL as [Lesson 132](lesson:132#step-12)'s App A has it (Step 12 there), [[moves]] the start off by a number of
   float steps along the normal; the ray then starts at tMin 0.
4. **The graph grows.** The pass reads the position and the normal and writes the sunlight: three uses, three
   barriers (the position and the normal from the G-buffer's colour writes to the compute shader's reads, the sunlight
   from nothing). The compose then reads the sunlight, one barrier more, and no longer needs one for the position,
   which this pass has already [[moved]]: the frame's count goes from 7 to 10.

@plan
1. `Courtyard.hpp`: a member `direct_`, an optional pipeline.
2. `MakePipelines()`: also `Shaders/direct.comp` into `direct_`.
3. `ExecuteIteration`, after the G-buffer: a lambda that binds a pipeline and set 0 and dispatches the given groups;
   `Pass()` of the position and normal read and the sunlight written; the lambda with `direct_` and the [[view]]'s groups.
   The compose's `Pass()` reads the sunlight too.
4. `direct.comp`, new: the block, the top level, the position, the normal and the sunlight; `OffsetRayOrigin()`;
   `SeesSun()`, one ray query; `main`: one invocation a pixel of the [[view]]; the sky 0; else the cosine, 0 when the sun is
   not seen.
5. `compose.comp`: the sunlight at binding 6; `kSun`; `Show()`; the [[view]] `Show()` of the albedo times `kSun` times the
   sunlight; the sunlight at half size, top right.

@rules
the shadow ray from `OffsetRayOrigin(point, normal)`, tMin 0, towards the sun, tMax 100, opaque and ended at its first hit | from the point itself, the floor speckled with false shadow: "The shadows: no speckles on the open floor" failed, spread 0.2980 (run a03).
the sunlight `max(dot(normal, toSun), 0)` where nothing is committed, else 0 | "The shadows: the tall box's shadow on the floor" (no shadow ray: 152, run a02) and "the floor in the sun has the sun's cosine", 152.
the pass's uses: the position and the normal `StorageRead`, the sunlight `StorageWrite` | the graph's barriers come from them (Step 10).

@checks

@hint
Lesson 152's App A traces from a compute shader with the same query; here the only ray is the sun's. `SeesSun` returns
whether `rayQueryGetIntersectionTypeEXT(q, true)` is `gl_RayQueryCommittedIntersectionNoneEXT`.

@pseudo
SeesSun(p, n): query from OffsetRayOrigin(p, n), tMin 0, toSun, tMax 100,
    Opaque | TerminateOnFirstHit; proceed to the end; nothing committed?
main: pixel; outside the view: return
    p = position[pixel]; sun = 0
    if p.w >= 0: n = normal[pixel]; sun = max(dot(n, toSun), 0)
        if sun > 0 and not SeesSun(p, n): sun = 0
    direct[pixel] = (sun, sun, sun, 1)

@mine

@seen Still stage 3 until Step 12. Run by hand (`renders/stepruns.out`): the [[view]] is lit by the sun alone, every shadow black and the white wall black too, since it faces away from the sun; the sunlight image at half size beside the albedo; 10 image barriers now.

## Step 12 · One bounce {think}

@job
The third pass: at every pixel, the light the courtyard bounces back to its point. `bounce.comp` sends `--samples`
rays out from the point, each in a cosine-weighted direction; a ray that meets nothing brings the sky's light, one that
meets a [[surface]] brings back that [[surface]]'s albedo times the sunlight on it. The mean goes into the bounce image. The
compose adds it to the [[view]]'s light, as traced for now, and shows it at half size, bottom left.

@idea
1. **The light the shadow leaves out.** The floor in the tall box's shadow is not black in a real courtyard: the sky,
   the walls and the sunlit floor all send it light. One bounce of it is most of what is missing.
2. **Directions by the cosine.** Drawn with a density of cos(theta) / pi, a direction's weight is the albedo times what
   comes back along it: the cosine and the 1 / pi cancel ([Lesson 135](lesson:135#step-2), Step 2). The [[view]]'s colour is
   the albedo times the light, so the bounce image holds the mean of what came back.
3. **What a ray met.** The triangle's number gives its record (Step 9): the normal, turned to face the ray when the ray
   hit a wall from behind, and the [[surface]]. The hit is lit by the sun only if a second ray, from the hit towards the
   sun, meets nothing.
4. **Each pixel its own numbers.** `PixelRng(x, y, view, frame)` ([Lesson 139](lesson:139#step-10), Step 10 there),
   two numbers a ray: neighbouring pixels draw different directions, so the bounce is noise around the right mean.

@plan
1. `Courtyard.hpp`: a member `bounce_`.
2. `MakePipelines()`: `Shaders/bounce.comp` into `bounce_`.
3. `ExecuteIteration`, after the shadows: `Pass()` of the position and normal read and the bounce written; the bounce
   dispatched over the [[view]]. The compose's `Pass()` reads the bounce too.
4. `bounce.comp`, new: the block, the top level, the records, the position, the normal and the bounce; `kSun`, `kSky`,
   `kAlbedo`; `PcgHash()`, `NextUint()`, `NextFloat()`, `PixelRng()`; `OffsetRayOrigin()`; `CosineAround()`;
   `SeesSun()`; `Incoming()`, one ray; `main`: the sky 0, else the mean of `Incoming()` over the samples.
5. `compose.comp`: the bounce at binding 7; the [[view]]'s light plus the bounce; the bounce at half size, bottom left.

@rules
the stream `PixelRng(x, y, view, frame)`, two numbers a ray, r then phi | each pixel its own directions: the same numbers in every pixel, the bounce came out an even colour, its noise 0.0000 (run a05). The checks' values were measured with these numbers.
the direction `normalize(t cos(2 pi phi) sqrt(r) + b sin(2 pi phi) sqrt(r) + n sqrt(1 - r))` about n | the README's tangent t and b: a density of cos(theta) / pi, so a ray's weight is the albedo alone.
a hit's record by `rayQueryGetIntersectionPrimitiveIndexEXT` | stage 3 looks for `OpRayQueryGetIntersectionPrimitiveIndexKHR`: by the custom index instead, every hit takes record 0, and stage 3 stopped (run a08).
at a hit: the record's normal, turned to face the ray; `kAlbedo[surface] x kSun x` its cosine, when a ray from it towards the sun meets nothing | without the hit's albedo the red wall bounced white light (run a04); without the second ray the shadowed floor shone, and so did the wall it lights, 0.5216 for 0.2976 (run a06).
a ray that meets nothing: `kSky` | the sky's light, every direction the same.

@checks

@hint
`SeesSun` and `OffsetRayOrigin` are Step 11's, copied. `Incoming` is one ray query, opaque, walked to the end: nothing
committed is the sky; otherwise read the committed distance and the primitive index.

@pseudo
Incoming(p, n, d): o = OffsetRayOrigin(p, n); query o, 0, d, 100, opaque
    nothing committed: return kSky
    rec = triangle[primitive index]; hit = o + d * t; m = rec.xyz
    if dot(m, d) > 0: m = -m
    c = max(dot(m, toSun), 0); if c <= 0 or not SeesSun(hit, m): 0
    return kAlbedo[rec.w] * kSun * c
main: p = position[pixel]; sum = 0
    if p.w >= 0: rng = PixelRng(x, y, view, frame)
        repeat samples: sum += Incoming(p, n, CosineAround(n, rng))
        sum /= samples
    bounce[pixel] = (sum, 1)

@mine

@seen Every stage runs. The [[view]]'s shadows are lit now, by the bounce as traced: speckled everywhere the sun does not reach, the red wall's light on the floor beside it. 8 of 19: the G-buffer's two, the shadows' three, the bounce's noise and the floor in the sun pass, and "The [[filter]] takes the noise out" by accident: the panel it reads is still the even background. The [[filter]]'s other checks, the bounce's colours and the strip's wait.

## Step 13 · The filter {think}

@job
The fourth pass: `--passes` a-trous passes of [Lesson 151](lesson:151#step-10)'s [[filter]] take the bounce's noise out.
Pass 0 reads the bounce and writes ping; then ping to pong, pong to ping, and so on, the taps 1, 2, 4 and 8 pixels
apart. Each pass reads one image and writes another through a set of its own, set 1. The compose lights the [[view]] by the
filtered bounce, and shows it at half size, bottom right.

@idea
1. **Reach far in few reads.** Five by five taps of the B3 spline, the gap doubling from pass to pass: four passes
   reach 30 pixels each way with 100 reads a pixel ([Lesson 151](lesson:151#step-8), Steps 8 and 10).
2. **Guides.** A tap counts for less the more its depth and its normal differ from this pixel's: `DepthWeight` and
   `NormalWeight` ([Lesson 151](lesson:151#step-9), Step 9). The depth's slope is taken as
   [Lesson 152](lesson:152#step-12)'s App A takes it (Step 12 there): across, the smaller of the changes to the left
   and to the right, so that a neighbour on another [[surface]] does not count as a slope; down, the same; then the
   larger of the two. The box's front and the
   white wall face the same way: only depth tells them apart. The floor and the wall at its foot are at one depth: only
   the normals do.
3. **Divided by the weights.** The weights of the taps that count do not add up to 1 once some are skipped or weighed
   down; the sum over them keeps the light.
4. **A source and a destination.** A shader's accesses are judged by what it contains: a [[filter]] that could read and
   write ping and pong in every pass reads and writes both, as far as the synchronization layer can tell. So each pass
   gets set 1, a source (read only) and a destination (write only): three sets, bounce to ping, ping to pong, pong to
   ping. The compose takes the set whose source is the result.

@plan
1. `Courtyard.hpp`: the struct `FilterPass`, `iteration` and `gap`; members `pairLayout_`, `pairs_` (three sets) and
   `filter_`.
2. `Courtyard.cpp`: `kPair`, the three pairs of slots; `PairFor()`, 0 for pass 0, then 1 for odd passes and 2 for even.
3. `MakeSets()`: also a [[layout]] of two storage images, and three sets of it, each written with its pair.
4. `MakePipelines()`: every compute pipeline with set 1 too; `Shaders/filter.comp` with `FilterPass` push constants.
5. `ExecuteIteration`, after the bounce: for each pass i, the source (the bounce for 0, ping for odd, pong for even) and
   the destination (ping for even, pong for odd); `Pass()` of the position, normal and source read and the destination
   written; the [[filter]] bound with set 0 and its pair; the push constants, i and the gap; the dispatch. The compose's
   `Pass()` reads the result too; the compose bound with set 0 and `pairs_` of `PairFor()` of the passes.
6. `filter.comp`, new; `compose.comp`: the result at set 1, binding 0; the [[view]] lit by it; it at half size, bottom right.

@rules
gap `1 << i` in pass i | taps 1 apart in every pass leave the noise: "The [[filter]] takes the noise out" failed, 0.0061 (run a10).
the sum divided by the weights of the taps that count | not divided, the light fell by half: 0.2205 for 0.4736 (run a09).
each tap weighed by `DepthWeight` with the slope the larger of the smaller changes across and down, and by `NormalWeight` to the 128 | without the depth weight the box's light came onto the wall beside it, 0.4144 for 0.3678 (run a12); without the normal weight the wall's came onto the floor at its foot, 0.4611 for 0.4363 (run a11).
the sky's taps skipped, the sky's pixel copied | the sky has no depth or normal to weigh.
each pass through set 1: the source read only, the destination write only | the synchronization layer judges a shader's accesses by the loads and stores it contains (Lesson 68, Step 4): a shader that loads and stores both ping and pong writes both in every pass, and the graph's `StorageRead` of the source would not describe it. No run here measures that shape: checked only by reading it.
the [[view]] lit by the filtered bounce | lit by the bounce as traced, the shadowed wall speckled, spread 0.1956 for 0.0144 (run a13).

@checks

@hint
Lesson 152's `filter.comp` has the guides and the gradient; drop its brightness guide. `PairFor` decides which set
a pass binds; the compose's set is the one the next pass would read.

@pseudo
Depth(at): p = position[at]; p.w < 0 ? -1 : distance(p.xyz, eye)
main: c = source[pixel]; zP = Depth(pixel); sky: destination = c
    nP = normal[pixel]; g = DepthGradient(pixel, zP)
    for dy, dx in -2..2: q = pixel + (dx, dy) * gap; inside, not sky
        w = B3[dx] B3[dy] DepthWeight(zP, zQ, g, |dx, dy| gap)
            NormalWeight(nP, normal[q])
        sum += w * source[q]; weights += w
    destination[pixel] = (sum / weights, 1)
frame: for i < passes: from = i ? (i odd ? ping : pong) : bounce
    to = i even ? ping : pong; Pass(position, normal, from SR, to SW)
    bind filter, sets (0, pairs[PairFor(i)]); push (i, 1 << i); dispatch

@mine

@seen The speckles are gone: the [[view]] lit by the filtered bounce, the shadows soft and coloured, the floor's red stain smooth. 15 of 19: only the strip's four checks wait, the bars and the ticks.

## Step 14 · Every pass timed, and the strip {think}

@job
The last part of App A: [Lesson 80](lesson:80#step-9)'s timer round every pass, and the strip under the picture. A
`GpuTimer` of six regions, one a pass and one round the whole frame, read at the start of the next frame; each pass's
bar shows its share of the frame before, coloured when it is a time and red when it is not; and a tick for every
image barrier the graph recorded. App A is done.

@idea
1. **The timer of the queue the frames run on.** `QueryTimestampProperties` of the GPU and the graphics queue's family
   ([Lesson 80](lesson:80#step-8), Step 8): how many nanoseconds a tick, how many bits are valid.
2. **Regions, reset, begun and ended in the frame.** `Reset` before any query is written in the frame; each pass between
   `Begin(k)` and `End(k)` ([Lesson 80](lesson:80#step-9), Step 9); region 5 round everything, ended last.
3. **Read a frame late.** The framework waited on the frame's fence before this frame, so its queries are written:
   `Read()` ([Lesson 80](lesson:80#step-10), Step 10) at the start of the next frame, before `Reset`, gives each
   region's nanoseconds or none.
4. **A time, or not.** `ValidateTimings` ([Lesson 80](lesson:80#step-11), Step 11) of a pass's time inside the
   frame's says whether it can be one: a region ended before it began is not.
5. **The strip.** The bars' lengths are this machine's and change from run to run; their colours say only whether a
   time was read and was a time. The ticks show `barriers_`: 20 here.

@plan
1. `Courtyard.hpp`: the include of `Profiling/Timestamps.hpp`; the struct `Strip` of the README, 48 bytes; the
   declarations of `MakeTimer()` and `ReadTimes()`; members `timer_` and `strip_`.
2. `Courtyard.cpp`: `kPasses`, `5u`, `kFrameRegion`, the same; the `static_assert` of 48 bytes; `kPassName`. `Setup`
   gains `"timer"`; the compose's pipeline has `Strip` push constants.
3. `MakeTimer()`: `QueryTimestampProperties()` of the GPU and the graphics queue's family, logged; `GpuTimer::Create()`
   of six regions into `timer_`.
4. `ReadTimes()`: `Read()`; for each pass, a time when it and the frame's came back and `ValidateTimings()` is empty:
   kind 1 and its share of the frame, else kind 2; one line logged.
5. `ExecuteIteration`: `ReadTimes()` first, from frame 1 on; after begin, `Reset()` and `Begin()` of region 5; each pass
   between its `Begin()` and `End()`; before the compose, `strip_.barriers` and `strip_.passes`; the compose's push
   constants `strip_`; `End()` of region 5 after the blit.
6. `compose.comp`: the push block `Strip`; `StripPixel()`, the bars and the ticks; the strip's rows from it.

@rules
`Reset` before the first `Begin` in every frame | a query must be reset before it is written: never reset, the layer reported "query not reset" at `vkCmdWriteTimestamp2`, and the run ended with exit code 1 (run a21).
each pass's region begun just before it and ended just after it | ended before it begins, the G-buffer's region was no time and its bar red (run a19); a region never ended has no second timestamp, and the [[filter]]'s bar was red (run a20).
read at the start of the next frame, before `Reset` | the fence the framework waited on says the frame before has run; after `Reset` its queries are gone.
the bars' colours from `ValidateTimings` inside the frame's region | no check reads a time: the bars' lengths are this machine's.
the ticks `barriers_`, counted by `Pass()` | 20 lit and the 21st dark: a barrier recorded where none is needed made more (run a17).

@checks

@hint
Lesson 142's App B and Lesson 127's App A time their passes the same way. The trap: the frame's region must end after
the blit, and `ReadTimes` must not run on frame 0, when nothing has been written.

@pseudo
MakeTimer: props = QueryTimestampProperties(gpu, graphics family); log
    timer = GpuTimer::Create(device, 6, props)
ReadTimes: t = Read(); for k < 5: ok = t[k] and t[5] and
        ValidateTimings({{name, t[k]}}, t[5]) empty
    kind[k] = ok ? 1 : 2; share[k] = ok ? t[k] / t[5] : 1; log
frame: if index > 0: ReadTimes
    Reset; Begin(5); each pass between Begin(k), End(k)
    strip.barriers = barriers_; push strip; compose; blit; End(5)

@mine

@seen All five stages pass, 19 of 19: App A is done. Under the picture, five bars, each pass's share of the frame before, and 20 ticks, one for each image barrier the graph recorded.

## Step 15 · App B: the app, its options, and a device for mesh shaders {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Thrifty.hpp` and `Thrifty.cpp`. The class
`Apps::Thrifty` declares App A's two options, `--samples` and `--passes`, and a third, `--faults`, a choice of `none`
and `planted` that nothing reads until Step 17; refuses a target that is not 256 pixels wider than high, its height a
multiple of 8 and at least 256, before any device is made; makes App A's device with `VK_EXT_mesh_shader` and its
features `meshShader` and `taskShader` added; and clears every frame to a dark grey, as App A's first form did.

@idea
1. **App A's first step, again.** The class, `main`, the options, `RunSteps` and the grey frame are App A's Step 8.
2. **The [[view]] is the height's square.** The column right of it, 256 pixels, holds the two maps; the rate image's tiles
   are 8 by 8, so the [[view]] is a whole number of tiles.
3. **Mesh shaders, asked for as App A asked for ray queries**: the extension and its two features, as
   [Lesson 90](lesson:90#step-7)'s App A did (Step 7 there). A GPU without them is not chosen.
4. **An option declared before it is used.** `RunApps` runs App B with `--faults planted` every time (the `args` line
   of `expected.spec`), and the framework refuses a command line that holds an option the app never declared: exit
   code 2, and nothing is run ([Lesson 37](lesson:37#step-17), Step 17). The first run that reaches stage 4 is Step
   16's. So `AddChoiceOption`, which declares an option that takes one of a list of words, declares `--faults` now, as
   [Lesson 112](lesson:112#step-7)'s harbour did in its first step (Step 7 there). Step 17 gives it something to do.

@plan
1. `main.cpp`: as App A's, for `Apps::Thrifty`.
2. `Thrifty.hpp`: the class `Thrifty`, final, in `Apps`, derived from `FRG::Framework::App`; the constructor,
   `Setup`, `ExecuteIteration`; a public enum class `Faults` of two values, one for no faults and one for
   the planted ones; the members `faults_`, which starts as no faults, `samples_` of `2u`, `passes_` of `4u`, `view_`
   of `0u`.
3. `Thrifty.cpp`: `kTile`, `8u`, and `kPanel`, `256u`; the constructor, `App` with the name
   `"Thrifty"`, then `AddChoiceOption()` of `"faults"`, the words `"none"` and `"planted"` for the two values, read
   into `faults_`, with `"none"` the default; then App A's two `AddOption()` calls.
4. `Setup`: `"device"`: the width and height from `Standard()`; a height under 256 or not a multiple of `kTile`, or a
   width other than the height plus `kPanel`, returns `InvalidArgument`, and so do App A's bad options; `view_` the
   height; App A's features and `VK_EXT_MESH_SHADER_EXTENSION_NAME` with `meshShader` and `taskShader` of
   `VkPhysicalDeviceMeshShaderFeaturesEXT`; `CreateDevice()`.
5. `ExecuteIteration`: App A's grey frame.

@rules
the class `Apps::Thrifty` in `Source/Thrifty.hpp` and `Source/Thrifty.cpp` | the README's names; `RunApps` builds every `.cpp` of `Source/`.
the target 256 wider than high, the height a multiple of 8 | the [[view]] is the height's square of whole 8 by 8 tiles; the checks run at 768 by 512.
the mesh shader extension and its two features | without `taskShader`, Lesson 90's App A stopped at stage 4 on a validation error at the pipeline (Lesson 90, Step 5, run a15).
the option `faults`, a choice of `none` and `planted`, declared in the constructor in this step | the spec's `args` line passes `--faults planted` in every run, and the framework refuses an option it was not told of. Measured on the finished app with the declaration taken out (Step 6, run b17): the framework logged "unknown option --faults", the app ended with exit code 2, and `RunApps` stopped at stage 4.

@checks

@hint
Copy App A's Step 8 and change the names, the size rule and the features.

@pseudo
Thrifty(): App("Thrifty", "App A's courtyard for less: ...")
    AddChoiceOption("faults", help, {none: None, planted: Planted},
                    faults_, default "none")
    AddOption samples, passes: App A's
Setup: "device": w, h = Standard(); h < 256, h % 8 or w != h + 256: refuse
    view_ = h; features: App A's + VK_EXT_mesh_shader, meshShader,
    taskShader; CreateDevice(move(features))
ExecuteIteration: App A's grey frame

@mine

@seen RunApps stops at stage 3: its shader checks are for `gbuffer.task`, which Step 16 writes. Stages 1 and 2 pass: your app builds.

## Step 16 · The courtyard as meshlets: a task shader and a mesh shader {think}

@job
App B's G-buffer, drawn without a vertex buffer. Before the device, the task and mesh shaders are compiled, and the
device asks for `maintenance4` when their code needs it. `"scene"` builds App A's mesh, bottom level and records, a
record for each patch (its corner, its edges and their quads, its normal and [[surface]], its bounding sphere) and the
uniform block with the [[view]]'s six planes. `"images"`, `"sets"` and `"pipelines"` make the G-buffer, set 0, the mesh
pipeline and `panel.comp`. Each frame draws the G-buffer with one task workgroup and shows the [[view]]'s albedo.

@idea
1. **One workgroup tests every patch.** 48 patches, one task workgroup of 64 invocations: invocation p tests patch p's
   bounding sphere against the [[view]]'s six planes and keeps it unless it is wholly outside one
   ([Lesson 90](lesson:90#step-8), Step 8, which tested four sides; the six planes are
   [Lesson 85](lesson:85#step-5)'s, Step 5, worked out once on the CPU).
2. **A slot each, then one launch.** Each kept patch takes a slot of the payload with `atomicAdd` on a shared count; a
   `barrier()`; then `EmitMeshTasksEXT` of the count: one mesh workgroup for each kept patch, which reads its patch from
   its slot.
3. **The mesh shader makes the quads.** A patch of up to 4 by 4 quads is 25 vertices and 32 triangles: its grid points
   and triangles in App A's order, so the raster and the rays agree. Its outputs are what App A's `gbuffer.frag` reads.
4. **`maintenance4` when the code asks.** A local size the compiler writes as `LocalSizeId` needs it:
   [Lesson 89](lesson:89#step-10)'s `NeedsMaintenance4` (Step 10 there) reads the SPIR-V before the device is made.
5. **Within the learner's GPU.** A mesh workgroup of 32 invocations, 25 vertices and 32 triangles, a task workgroup of
   64: inside the RX 9070 XT's limits as well as lavapipe's; `QueryMeshSupport` ([Lesson 89](lesson:89#step-7), Step 7)
   checks the vertices and triangles on any GPU.

@figure thrifty

@plan
1. `Thrifty.hpp`: the includes; the structs `Scene` (208 bytes) and `PatchRecord` (80 bytes) of the README; the
   declarations of `LoadShaders()`, `BuildScene()`, `MakeImages()`, `MakeSets()` and `MakePipelines()`; members
   `taskCode_` and `meshCode_`, `patchRecords_`, the structures, the buffers `triangles_`, `patchBuffer_`, `block_`, the
   images `albedo_`, `position_`, `normal_`, `depth_`, `picture_`, the set's [[layout]], allocator and `set_`, the pipelines
   `gbuffer_` and `panel_`, `stages_` and `pictureGroups_`.
2. `Thrifty.cpp`: App A's `Patch`, `CourtyardPatches()`, camera and sun; `kGroup`, `kPatches`, `kMeshVertices`,
   `kMeshTriangles`; the two `static_assert`s; `ImageBarrier()`, one image barrier from stage, access and layout to
   stage, access and layout.
3. `Setup`: `"shaders"` first, `LoadShaders()`: `LoadShaderCode()` of both files. In `"device"`, before
   `CreateDevice()`: `NeedsMaintenance4()` of either code; when true, `Require()` of `maintenance4`; log it. Then
   `"scene"`, `"images"`, `"sets"`, `"pipelines"`.
4. `BuildScene()`: App A's mesh, bottom level, top level and records; for each patch also its record, the bound's middle
   and radius worked out in `float`; a buffer of the records; the block: App A's fields and the six planes, rows of the
   matrix divided by the length of their first three numbers; a `HostBuffer()` of it.
5. `MakeImages()`: the G-buffer's four images and the picture, as App A's.
6. `MakeSets()`: a layout of bindings 0 to 5, 8 and 10 for every stage; the set, written.
7. `MakePipelines()`: `QueryMeshSupport()` of 25 vertices and 32 triangles; `Require()` of the function
   `vkCmdDrawMeshTasksEXT`; `ValidateMeshStages()` of task, mesh and fragment; the G-buffer pipeline of the two codes and
   `Shaders/gbuffer.frag` with App A's attachments; the picture's groups; `panel.comp`.
8. `ExecuteIteration`: the frame number written into the block and flushed; the G-buffer from `UNDEFINED` to its
   attachment layouts; App A's rendering, the pipeline and set 0, `vkCmdDrawMeshTasksEXT()` of one workgroup; the
   G-buffer to `GENERAL`; the picture from `UNDEFINED`; the panel; the blit.
9. `gbuffer.task` and `gbuffer.mesh`, new; `gbuffer.frag`, App A's; `panel.comp`, new, the [[view]]'s albedo.

@rules
the payload's slot from `atomicAdd` on a shared count, set to 0 before a `barrier()`, and `EmitMeshTasksEXT` after a second `barrier()` | stage 3 looks for `OpEmitMeshTasksEXT` and `OpAtomicIAdd`. Lesson 90's App A measured the count set to 0 with no barrier after it: by another invocation than the first, a crash in each of five runs (Lesson 90, Step 5, run a10).
a patch kept unless, for some plane q, `q.x m.x + q.y m.y + q.z m.z + q.w` is below minus its radius | the sphere, not its middle: tested by the middle alone, patch 27, whose sphere reaches into the [[view]], was culled, and the check of Step 17 found it missing (run b03).
the mesh shader's quads App A's: (a, b, c) and (a, c, d) | the second triangle as (b, c, d), holes let the sky through the floor, 0.6964 for 0.6602 (run b01).
`SetMeshOutputsEXT` of the patch's vertices and of two triangles a [[quad]] | half the triangles declared, half of every patch was not drawn (run b02).
`maintenance4` required when `NeedsMaintenance4` says so | the compiler here writes the local size as `LocalSizeId` (the log: "maintenance4 on"); never asked for, Lesson 90's App A stopped at stage 4 on a validation error at each shader's module (Lesson 90, Step 5, run a20).
the vertices 25 and triangles 32 within `QueryMeshSupport`'s limits | `max_vertices` and `max_primitives` above the device's limits are not allowed; the RX 9070 XT's are 256 and 256.

@checks

@hint
Lesson 90's App A, Steps 7 to 10, has the task shader, the mesh shader, the launch and `NeedsMaintenance4`; here the
meshlets are patches and there is one task workgroup. The payload's struct and its variable have names of your own
choosing; `patch` is not free: GLSL keeps that word for itself (the compiler refuses a variable called `patch`), so
name the array of patches otherwise.

@pseudo
task: kept = 0 (invocation 0); barrier()
    p = local index; if p < 48 and not Outside(patches[p].bound):
        payload.ids[atomicAdd(kept, 1)] = p
    barrier(); EmitMeshTasksEXT(kept, 1, 1)
mesh: P = patches[payload.ids[group]]; a = across, d = down
    SetMeshOutputsEXT((a + 1)(d + 1), 2 a d)
    for v from local index, step 32: grid point (v % (a+1), v / (a+1))
        gl_Position = viewProjection * point; position, normal, surface
    for q from local index, step 32: (i, j) = (q % a, q / a)
        triangles 2q = (a0, b0, c0), 2q + 1 = (a0, c0, d0)

@mine

@seen Every stage runs. The [[view]] shows the courtyard's albedo, every patch drawn by its mesh workgroup, the sky dark for now; the column on the right is empty. 1 of 17, by accident: the far red wall is even, being flat and unlit.

## Step 17 · The check, frame by frame {think}

@job
The task shader's decisions, checked. It also writes each kept patch's number into a list, a host-visible buffer whose
count the frame sets to 0 first. At the start of the next frame the CPU counts how many times each patch is in the list
and compares that with its own test of every patch; a verdict each, drawn on a map. Step 15's option gets its job:
`--faults planted` makes the task shader leave out patch 41, keep patch 35 and keep patch 22 twice: three faults the
picture cannot show, for the check to find.

@idea
1. **The GPU decides; the CPU checks.** As [Lesson 112](lesson:112#step-10)'s harbour (Step 10 there): not whether each
   patch is in the list, but how many times. Kept twice is a fault too: two mesh workgroups draw the same patch.
2. **A reference in `double`, with a band.** The CPU tests each patch with the same `float` planes and spheres the
   shader has, in `double`. The shader's own sum is three products and three additions in `float`, and the shader
   declares no rounding mode (`renders/rounding.out`: its only execution mode is its local size). So each of the six
   may be off by a whole float step, at most 2 u of its result, with u = 2^-24 ([Lesson 53](lesson:53#step-4), Step
   4): 2 u of each product, and 2 u of a partial sum for each addition, together at most 8 u times the sum of the
   terms' sizes. The band is 10 u times that sum, on the safe side. Where the `double` sum is within the band of 0,
   the shader's `float` may decide either way, and either is right: the third answer of
   [Lesson 112](lesson:112#step-11)'s reference (Step 11 there). Here no patch falls in the band: 33 keep, 15 cull, 0
   either.
3. **A frame late.** The list a frame wrote is read after the framework has waited on its fence: the host-read barrier
   at the end of the G-buffer pass makes the task shader's writes visible to the CPU then.
4. **Faults the picture cannot show.** Patch 41 is the tall box's back face, hidden by its front: left out, the [[view]] is
   the same. Patch 35 is behind the camera: kept, its triangles are clipped away. Patch 22 drawn twice: the second
   draw's fragments fail the depth test `LESS` at the same depth. With and without the faults the [[view]] is the same,
   pixel for pixel (`renders/faults.sh`, `renders/faults.out`); only the check sees them.

@plan
1. `Thrifty.hpp`: `CheckList()`; members `list_`, `verdicts_` and `planes_`, the six planes as `glm::dvec4`.
2. `Thrifty.cpp`: `kListSlots`, `64u`; the enum `Verdict`, Lesson 112's seven. `BuildScene()` sets the block's `faults`
   to 1 when Step 15's `faults_` says planted, keeps the planes in
   `planes_`, and makes the list (4 + 64 words, storage and transfer destination) and the verdicts (48 words, storage),
   both `HostBuffer()`s.
3. `MakeSets()`: bindings 11 and 12, written with the list and the verdicts.
4. `CheckList()`: on frame 0 every verdict unchecked; else `Invalidate()`, the count (at most 64) and the slots, each
   patch's times; for each patch the reference over the six planes, with the band of 10 times u times the terms'
   sizes, and the verdict by the README's table; log the line;
   `Write()` and `Flush()` the verdicts.
5. `ExecuteIteration`: `CheckList()` first; then `vkCmdFillBuffer()` of the count with 0 and a barrier from
   `VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT` to `VK_PIPELINE_STAGE_2_TASK_SHADER_BIT_EXT`; after the G-buffer pass
   `RecordHostReadBarrier()` from the task shader's writes.
6. `gbuffer.task`: the list at binding 11; `Keep()` also takes a slot of the list; the three faults when `faults` is 1.
   `panel.comp`: the verdicts at binding 12; `VerdictMap()`.

@rules
a verdict from how many times a patch is in the list: twice or more kept twice, whatever the reference | asking only whether, the check missed patch 22 (run b04).
the count set to 0 every frame, before the task shader | never reset, patches 0, 27 and 35 came out kept twice (run b05): frame 1's list still held frame 0's entries. With the faults planted a frame takes 34 slots (`renders/faults.out`), so two frames ask for 68, more than the list's 64: the task shader writes only the slots below 64.
a barrier from the fill to the task shader's reads and writes | the layer said nothing without it on this machine (run b06): its synchronization checks did not report the task shader's buffer access here. Vulkan orders a transfer and a later shader access only with a dependency: checked only by reading it.
the reference in `double` from the same `float` planes and spheres, with the band 10 u times the sum of the terms' sizes | the task shader declares no rounding mode (`renders/rounding.out`), so the specification lets each multiply and add round up or down: 2 u of its result, not u (Lesson 53, Step 4), and a band of 5 u would promise more than a GPU must keep. No patch lies in the band here, so leaving the band out changes nothing in this picture: checked only by reading it.
the faults only with `--faults planted` | the checks run with them (the spec's `args` line): the check must be seen to find them.

@checks

@hint
Lesson 112's harbour, Steps 10 and 11, has the counting, the reference and its three answers; its planes were pushed,
here they are in the block. `std::ldexp(1.0, -24)` is u.

@pseudo
CheckList(frame): verdicts = 0 (unchecked)
    if frame > 0: Invalidate; count = min(list[0], 64)
        times[p] for each slot's p (a number past 47 counted apart)
        for p: culled, sure over the six planes from five terms
               (q.x m.x, q.y m.y, q.z m.z, q.w, r): margin, band 10u size
            ref = culled ? Culled : sure ? Kept : Either
            v = times >= 2 ? KeptTwice : ref Kept, 0 times ? Missing
                : ref Culled, 1 time ? KeptThoughCulled : ref
        log the line
    Write, Flush verdicts
frame: CheckList; fill count 0; barrier ALL_TRANSFER -> TASK_SHADER
    ... draw ...; RecordHostReadBarrier(TASK_SHADER, STORAGE_WRITE)

@mine

@seen The verdict map appears: the floor's patches green where the task shader kept them and slate where it culled them, patch 22 magenta, 35 yellow, and among the twelve below, patch 41 red. 7 of 17: the six verdicts, and the far wall's evenness.

## Step 18 · The light, with App A's bounce and filter {think}

@job
App B lights its [[view]]. App A's `bounce.comp` and `filter.comp` run unchanged, into the bounce, ping and pong, with App
A's set 1. Then the light: one triangle over the [[view]], whose fragment shader reads the G-buffer, asks the sun's ray
query itself and adds the filtered bounce, App A's compose in a fragment shader, into the lit [[view]]. The panel shows the
lit [[view]]. Every pixel is shaded on its own for now.

@idea
1. **App A's bounce, copied.** Its bindings are the same here (0, 1, 2, 4, 5, 7, and set 1), so the files are copied as
   they are.
2. **A ray query from a fragment shader.** As [Lesson 125](lesson:125#step-11)'s App A asked its shadow query (Step 11
   there): the same `SeesSun` as App A's `direct.comp`, in the stage that shades. No sunlight image is needed.
3. **One point for everything.** The fragment shader works out everything at one point, `ShadingPoint()`: for now the
   pixel's centre, `gl_FragCoord`. Step 19 makes it the fragment area's centre; reading the G-buffer at that point's
   pixel, `ivec2(point)`, keeps every part of the shading at one place.
4. **The barriers by hand.** App B has no graph: a barrier from the compute shader's writes before each [[filter]] pass,
   one from the compute shader's writes to the fragment shader's reads before the light, and the lit [[view]] from colour
   attachment to `GENERAL` for the panel.

@plan
1. `Thrifty.hpp`: the struct `FilterPass`; members `bounce_`, `ping_`, `pong_`, `lit_`, `pairLayout_`, `pairs_`,
   `trace_`, `filter_`, `light_` and `viewGroups_`.
2. `Thrifty.cpp`: the include of `Sync/Sync.hpp`; `PairFor()`, App A's. `MakeImages()`: the bounce, ping and pong
   (`R16G16B16A16_SFLOAT`, storage) and the lit [[view]] (`R8G8B8A8_UNORM`, colour attachment and storage). `MakeSets()`:
   bindings 7 and 9, App A's pair [[layout]] and three pairs.
3. `MakePipelines()`: the light's `GraphicsPipelineBuilder()` of `Shaders/light.vert` and `Shaders/light.frag`, one
   colour attachment, no culling, sets 0 and 1; the [[view]]'s groups; every compute pipeline with set 1; `bounce.comp`
   into `trace_` and `filter.comp` with `FilterPass` push constants.
4. `ExecuteIteration`, after the G-buffer: the bounce, ping and pong from `UNDEFINED` to `GENERAL`; the bounce
   dispatched; for each [[filter]] pass a compute-to-compute barrier, App A's pair and push constants, the dispatch; a
   barrier from the compute shader's writes to the fragment shader's reads; the lit [[view]] to its attachment layout;
   rendering of it over the [[view]], the light pipeline, viewport and scissor, sets 0 and `pairs_` of `PairFor()` of the
   passes, `vkCmdDraw()` of 3; then the lit [[view]] to `GENERAL` for the panel.
5. `light.vert` and `light.frag`, new; `bounce.comp` and `filter.comp`, App A's; `panel.comp`: the lit [[view]] at binding 9.

@rules
the light's fragment shader works out everything from `ShadingPoint()` and reads the G-buffer at `ivec2(point)` | Step 19's emulation and Step 20's GPU path change only the point: every colour follows it.
the sun's ray query in the fragment shader, App A's `SeesSun` | without it the tall box's shadow on the floor was gone (run b11).
a barrier from the compute shader's writes to the fragment shader's reads before the light | without it the layer reported `READ_AFTER_WRITE` hazards on the fragment shader's reads of the filtered bounce (run b12).
App A's bounce and [[filter]], unchanged | "The bounce and its [[filter]] are App A's": the shadowed white wall is 0.2976 after this step, App A's value to the last digit, and 0.2959 once Step 19 gives every [[surface]] its grain (`renders/means.out`).

@checks

@hint
`light.frag` is App A's `View()` from `compose.comp` with `SeesSun` added; the triangle of `light.vert` is Lesson 102's
App A's (Step 11 there): three corners, (-1, -1), (3, -1) and (-1, 3), cover the [[view]].

@pseudo
light.frag: point = ShadingPoint(); at = ivec2(point); p = position[at]
    sky: Sky(point); else n = normal[at]; a = albedo[at]
    sun = max(dot(n, toSun), 0); if sun > 0 and not SeesSun(p, n): 0
    colour = Show(a * (kSun * sun + filtered[at]))
frame: ... G-buffer ...; bounce, ping, pong UNDEFINED -> GENERAL
    bounce; for i < passes: barrier; filter with PairFor(i), (i, 1 << i)
    barrier COMPUTE write -> FRAGMENT read; lit -> COLOR_ATTACHMENT
    rendering lit; light pipeline; sets (0, pairs[PairFor(passes)]); draw 3
    lit -> GENERAL; panel; blit

@mine

@seen The [[view]] is lit: the shadows asked by the fragment shader's own ray queries, App A's filtered bounce in them. 11 of 17. Every pixel is shaded on its own, with no grain yet, so the rate checks wait; the far wall's two checks pass, since with no grain a pixel at full rate is what 2 by 2 gives there.

## Step 19 · The rates, decided and emulated {think}

@job
The rates. `rates.comp`, one invocation for each 8 by 8 tile of the [[view]], writes a rate into the rate image, an
`R8_UINT` storage image of one texel a tile: full rate where a tile holds more than one [[surface]] (an edge) or its
nearest point is under 8 m away, 2 by 1 under 11 m, 2 by 2 further, and for the sky. The light's fragment shader
emulates them: each pixel reads its tile's code and shades at the centre of the fragment area it falls in. Every
[[surface]] gets a fine grain, so each rate shows. The panel draws the rate map.

@idea
1. **Where coarse is safe.** Far away a 2 by 2 area is a small piece of the courtyard, and the light changes little
   across it. At an edge two [[surfaces]] meet within one tile: shaded coarsely, it would show stair-steps. So: edges at full
   rate, then by distance.
2. **Vulkan's code.** `log2(width) << 2 | log2(height)`: 0 for 1 by 1, 4 for 2 by 1, 5 for 2 by 2
   ([Lesson 102](lesson:102#step-10), Step 1 and Step 10), the same code the GPU's path reads (Step 20).
3. **The emulation.** As [Lesson 102](lesson:102#step-12)'s App A (Step 12 there): the tile `ivec2(gl_FragCoord.xy) / 8`,
   the width from bits 2 and 3, the height from bits 0 and 1, the area laid from the [[view]]'s corner, its centre
   `(floor(p / size) + 0.5) x size`. Every pixel of an area then gets the colour worked out at one point; the work is
   not saved, but the picture is the GPU's.
4. **A grain finer than a pixel.** `0.5 (sin(pi mod(x, 2)) + sin(pi mod(y, 2)))`: +1 or -1 at a pixel's centre, 0 on a
   whole number, Lesson 102's. A 2-wide area's centre is on a whole number across, wherever it starts: so 1 by 1 keeps
   the grain, 2 by 1 keeps the rows' half of it, 2 by 2 none.

@plan
1. `Thrifty.hpp`: members `rateImage_`, `tiles_`, `decide_` and `tileGroups_`.
2. `Setup`'s `"device"`: `Require()` of `shaderStorageImageExtendedFormats` (the rate image is `r8ui`).
3. `MakeImages()`: `tiles_`, the [[view]]'s tiles across and down; the rate image, `VK_FORMAT_R8_UINT`, storage.
   `MakeSets()`: binding 6, the rate image. `MakePipelines()`: the tiles' groups; `rates.comp` into `decide_`.
4. `ExecuteIteration`: the rate image from `UNDEFINED` to `GENERAL` with the bounce's; `rates.comp` dispatched over the
   tiles before the bounce. The barrier to the fragment shader already covers its writes.
5. `rates.comp`, new. `light.frag`: the rate image at binding 6; `ShadingPoint()` the emulation; `Grain()`; the albedo
   times one plus a quarter of the grain. `panel.comp`: the rate image; `RateMap()` above the verdicts.

@rules
a tile whose 64 pixels hold more than one [[surface]] is 0, 1 by 1 | the edge's tiles keep their full rate: without the test, the tile where the walls meet was 2 by 2 (run b07).
one [[surface]]: under 8 m 0, under 11 m 4, else 5; the sky 5 | the rate map's checks: tile (24, 15) 2 by 2, tile (10, 16) 2 by 1.
the emulation: the width from bits 2 and 3, the height from bits 0 and 1 | swapped, the 2 by 1 tiles shaded as 1 by 2: "Further, two pixels across share one shading" failed (run b08).
every pixel of an area shaded at the area's centre, `(floor(p / size) + 0.5) x size` | at its own centre, the far wall kept its grain (run b09); at the area's corner, the near floor lost its grain at full rate (run b10).
only rates every GPU with the extension must offer: 1 by 1, 2 by 1, 2 by 2 | Lesson 102, Step 5: "Implementations must support at least the following shading rates", these among them. On the GPU's path none of them is changed into another.
the checked pixels in tiles of one [[surface]], each with its neighbouring areas the same colour | the specification does not say where a GPU starts its areas (Lesson 102, Step 5): here the areas left, right, above and below of each checked pixel were the same colour, so the GPU's own start cannot change them.

@checks

@hint
Lesson 102's App A, Steps 10 and 12, has the decision's shape and the emulation; here the tile decides by its
[[surfaces]] and its distance, not by a lamp.

@pseudo
rates.comp: tile = global id; past the image: return
    first = position[tile * 8].w; mixed = false; nearest = 1e30
    for each of the 64 pixels: p = position[at]
        mixed |= p.w != first; p.w >= 0: nearest = min(, distance(p, eye))
    code = mixed or nearest < 8 ? 0 : nearest < 11 ? 4 : 5
    imageStore(rates, tile, code)
light.frag ShadingPoint: code = rates[ivec2(FragCoord) / 8]
    size = (1 << (code >> 2 & 3), 1 << (code & 3))
    return (floor(FragCoord / size) + 0.5) * size
    albedo *= 1 + 0.25 * Grain(point)

@mine

@seen All five stages pass, 17 of 17: App B is done on this machine. The rate map shows the edges and the near floor light grey, the middle distance orange, the far walls and the sky purple; the near floor is finely grained, the far walls smooth, and where the rates are coarse a shadow's edge shows small steps.

## Step 20 · The rates, applied by the GPU {think}

@job
The GPU's path. A new option, `--vrs auto` or `--vrs emulate`. On a device that offers `VK_KHR_fragment_shading_rate`
with `attachmentFragmentShadingRate` and takes rate images of 8 by 8 texels, `--vrs auto` lets the GPU apply the rate
image: the rate image also gets the attachment usage, the light's pipeline is made for a rate attachment and compiled
with `DEVICE_RATES`, and the rendering names the rate image. The app logs which path it took. On this machine the log
says "rates: emulated in the fragment shader", and the picture is Step 19's: **this step's GPU path was not run here.**

@idea
1. **Ask, do not require.** The extension and the feature are optional ([Lesson 102](lesson:102#step-13)'s App A,
   Step 13): the device is made without them, and `Features()` says afterwards whether it has them.
2. **The texel size.** The GPU's smallest and largest rate image texel must take 8 by 8; your RX 9070 XT's are both 8 by 8.
3. **The pipeline and the rendering.** The pipeline's own rate 1 by 1, `KEEP`, then the attachment's, `REPLACE`: the
   rate image's rate is the one used. The rendering takes a `VkRenderingFragmentShadingRateAttachmentInfoKHR`.
4. **The same point.** On the GPU's path `gl_FragCoord` is the fragment area's centre, so `ShadingPoint()` returns it,
   and the same checks judge both paths.
5. **The rate image's layouts.** Written by the compute shader in `GENERAL`, read by the rasterizer in
   `FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR`, read by the panel in `GENERAL` again.

@plan
1. `Thrifty.hpp`: the enum `Rates`; `ChooseRates()`; members `rates_`, `deviceRates_` and `shadingRate_`.
2. The constructor: `AddChoiceOption()` of `"vrs"`, auto or emulate, first. `"device"`: `OptionalExtension()` of
   `VK_KHR_FRAGMENT_SHADING_RATE_EXTENSION_NAME` and `Optional()` of `attachmentFragmentShadingRate`. `Setup` gains
   `"rates"`, `ChooseRates()`, after the device: Lesson 102's, logging which path.
3. `MakeImages()`: the rate image also with `VK_IMAGE_USAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR` on the GPU's path.
4. `MakePipelines()`: on the GPU's path `shadingRate_` of 1 by 1, `KEEP` and `REPLACE`; `light.frag` with the define
   `DEVICE_RATES`, the flag `VK_PIPELINE_CREATE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR` and the struct; else
   as before.
5. `ExecuteIteration`, on the GPU's path: the rate image to its attachment layout before the light, the attachment info
   of 8 by 8 texels in the rendering, and the rate image back to `GENERAL` before the panel.
6. `light.frag`: when `DEVICE_RATES` is defined, `ShadingPoint()` returns `gl_FragCoord.xy`; otherwise the emulation.

@rules
the extension and `attachmentFragmentShadingRate` optional, and the GPU's path only when both are there and 8 by 8 texels are taken | Lesson 102, Step 13. Run here, with neither: the log says "rates: emulated in the fragment shader (VK_KHR_fragment_shading_rate not offered)" and every check passes.
the rate image with the attachment usage, read in `VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR`, and the pipeline made with `VK_PIPELINE_CREATE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR` | `VUID-VkRenderingFragmentShadingRateAttachmentInfoKHR-imageView-06148`, `-06147`, and `VUID-vkCmdDraw-imageView-06183` (Lesson 102, Step 5). Not run here: checked only by reading it.
the pipeline's rate 1 by 1, `combinerOps` `KEEP` then `REPLACE` | the attachment's rate replaces the pipeline's (Lesson 102, Step 5). Not run here.
`ShadingPoint()` `gl_FragCoord.xy` on the GPU's path | "the x and y components of FragCoord reflect the location of the center of the fragment" (Lesson 102, Step 5): the emulation's point. The shader compiles with `DEVICE_RATES` and passes `spirv-val` (`renders/shaders.out`); not run here.

@checks

@hint
Lesson 102's App A, Step 13, made the same three changes to its street. The picture here does not change: lavapipe
takes the emulation.

@pseudo
ChooseRates: auto and the extension and the feature: limits of the GPU
    deviceRates = 8 within min..max texel size, both ways; log which
images: rates usage += FRAGMENT_SHADING_RATE_ATTACHMENT when deviceRates
light pipeline, deviceRates: state 1 x 1, KEEP, REPLACE; DEVICE_RATES;
    flag RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT
frame, deviceRates: rates GENERAL -> FSR_ATTACHMENT_OPTIMAL (FSR read)
    rendering.pNext = attachment info (rates, 8 x 8); after: -> GENERAL

@mine

@seen The same as after Step 19, 17 of 17. Lavapipe offers no `VK_KHR_fragment_shading_rate`, so the app takes the emulation and logs "rates: emulated in the fragment shader (VK_KHR_fragment_shading_rate not offered)" (`renders/faults.out`). The GPU's path was not run here: run `RunApps.bat 154` on your GPU.

# Run it

## Step 21 · Run it {quick}

```
REM Linux: ./RunApps.sh 154
RunApps.bat 154
```

**Done when** both apps pass all five stages: App A 19 of 19, App B 17 of 17. The reference apps, run here through
the course's `RunApps.sh` with the reference framework as the framework, by the app simulation:

@terminal sim/final_a.txt

@terminal sim/final_b.txt

On this machine App B's log says "rates: emulated in the fragment shader (VK_KHR_fragment_shading_rate not offered)".
On your RX 9070 XT it should say "rates: applied by the GPU (VK_KHR_fragment_shading_rate), tiles of 8 x 8", and the
same checks should pass: that run has not been made here, since no GPU here offers the extension. `--vrs emulate`
runs the emulation on your GPU too, so you can compare the two pictures. The times in App A's log and on its bars are
your GPU's; no check reads one. No window was opened here (the machine has no display).

@box At work
This is the shape of a hybrid real-time renderer: rasterized primary visibility into a G-buffer, ray queries where
rays pay (shadows, one bounce), a denoiser for what rays leave noisy, all scheduled by a render graph and timed every
frame; then the economies: mesh shaders that cull before anything is drawn, and shading at a lower rate where the eye
will not see it. Renderers that ship add what this capstone leaves out: reservoirs reused across pixels and frames
(Lessons 148 and 150), history reprojected as the camera [[moves]] (Lessons 147 and 152), and often a learned denoiser
running on matrix hardware (Lesson 153).
@end

# Where this shows up next

- The end of Part 6. The maths days and the review that close it are on the map.
