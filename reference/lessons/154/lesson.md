lesson: 154
title: Capstone integration
emoji: 🏆
kind: Shader
time: about five hours: ten minutes of warm-up, forty-five of reading with measurements, then thirteen steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 153, about ten minutes. A colleague's matrix product gives back a matrix mirrored across its
diagonal. Before you open a hint, say where element (2, 3) of a 4 x 4 row-major matrix lies in memory.

@fixit 153a

# Before you start

@outcome
First, measured with a program in plain Vulkan: Part 6's real-time path tracer in one frame, on Lesson 146's floor,
box and 32 lights. One path a pixel, with **direct light at every vertex**, a cosine-weighted **bounce**, **Russian
roulette**, **accumulation** and three **guided a-trous passes**. Three checks say whether the whole is right. Then
two apps of yours on your framework, checked by `RunApps`, built the way a real-time renderer makes a frame. App A,
**a courtyard in one frame**: a raster **G-buffer**, hard shadows by **ray queries**, one **bounce** of light by rays,
an a-trous **filter** that takes its noise out, and the compose. [Lesson 66](lesson:66)'s **render graph** chooses the
barriers between the passes, and [Lesson 80](lesson:80)'s **timestamps** time every pass. App B, **the courtyard for
less**: the G-buffer drawn by [Lesson 90](lesson:90)'s **task and mesh shaders**, which cull the patches the view
cannot see. Their decisions are read back and **checked frame by frame**, as [Lesson 112](lesson:112) taught. The
light is shaded at [Lesson 102](lesson:102)'s **variable rates**, applied by the GPU where it can and emulated where
it cannot.

**Time:** about five hours. Ten minutes of warm-up, forty-five of reading with measurements, then thirteen steps over
two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One path, every lesson {background}

@figure path

The camera stands at Lesson 147's second eye, (0.3, 1.6, 2.2), and looks straight at (0, 0.2, 0). (Lesson 147 aimed both
its eyes parallel, along the line from (0, 1.6, 2.2) to the target; this one is turned a little towards the target.)
From there the box's sides, and the light that bounces off them, are in [[view]]. The box's normal is the face the ray
hit, found from the hit point in the box's own unit coordinates. The image has four panels of 128 x 128. Top left is
one frame of one path, top right 8 frames accumulated, bottom left 8 frames denoised, bottom right the reference
converged at 2,048 paths a pixel. "8 frames accumulated" is Lesson 152's accumulation: a plain average for the first
five frames, then each new frame given 20%.

This shader counts differently from Lessons 134 and 142. Those count a path's bounces after
the first [[surface]]: 0 bounces is what the camera sees directly. The shader's `maxBounces` counts the [[surfaces]] a
path may reach: 1 is direct light at the first [[surface]] and no bounce, and 8 is up to 7 bounces. On this page
"8 [[surfaces]]" means what those lessons call 7 bounces.

## Step 2 · Knowing that it is right {background}

@figure checks

The first check needs exact values. Direct light alone, one [[surface]] and no bounce, has them: the CPU sums every
light's contribution at the first [[surface]], the box hiding some from the floor, through the same camera. The second
compares the renderer with itself. Roulette must change the noise of a path and never its mean. So two converged
references must agree: one with roulette and one without, which ends a path only when it escapes or reaches its 8th
[[surface]]. The third is the one that matters to someone looking at the frame: how far each panel is from the
converged answer.

## Step 3 · Measured: the three checks {background}

Part 1's shader (`renders/shaders/shader.comp`) gives the direct-light reference, the two references of up to 8
[[surfaces]], then the frames. Last, two windows of the picture: a shadow on the floor beside the box and the
box's top (`renders/measure154.cpp`). What the program printed is in `renders/make.out`. What the validation layer
said goes to `renders/words.out`:

@terminal renders/make.out 1-17

@image 154-given.png,154-novariance.png Left: Part 1's shader. Right: the denoiser without variance guidance. In each, one frame and 8 frames above, 8 frames denoised and the reference below.

- **Check 1**: direct light converged to 0.1753 against an exact 0.1754, -0.05%, 0.0077 off a pixel after 256 paths.
- **Check 2**: 0.1809 with roulette and without, the difference below 0.01% and 0.0003 a pixel. The reason: the two
  references use the same random numbers (both add 100000 to the frame), and the one without roulette only skips
  roulette's draws. So each pair of paths is the same path up to the first roulette draw. Measured
  below with the reference without roulette given numbers of its own: 0.1809 and 0.1810, -0.02% apart, 0.0038 a pixel.
- **Check 3**: one frame 0.1238 off the reference a pixel, 8 frames 0.0455, denoised 0.0080: fifteen times closer than
  one frame, nearly six times closer than 8 frames alone.
- **The windows**: the box's top denoised 0.4364 against the [[reference]]'s 0.4365. The shadow is where the denoiser
  pays: 0.0939 against 0.0781, 20% bright, where 8 frames alone measured 0.0828. Three guided passes still carry some
  lit floor into the shadow. The likely reason: after 8 frames the variance at the shadow's edge is still too large
  to tell the edge from noise; this lesson does not measure that reason.

How the paths end, and check 2 with numbers of its own. The shader was changed to return, instead of its light, a code
for how each path ended, read from the one-frame panel of the last frame. Then check 2 again, the reference without
roulette given its own random numbers:

@terminal renders/make.out 66-73

Of the last frame's 16,384 paths, 14,787 escaped to the sky at their first bounce. The scene has no ceiling or walls, so
a bounce hits something only if it runs into the box or, from the box's sides, the floor. 939 escaped later, 655 were
ended by roulette and 3 reached their 8th [[surface]].

Validation layer 1.4.357 reported nothing: "layer: nothing" under every case, and `renders/words.out` is empty.

@details Deeper: how the program ran the layer
The program was run under validation layer 1.4.357 on lavapipe (llvmpipe, LLVM 21.1.7, a software GPU; Vulkan
1.4.318). It turns the layer on itself, core validation without synchronization validation, with a messenger of its
own that records what the layer says and never stops a call. The last line of `renders/make.out` names the three
versions, as `vulkaninfo --summary` reports them.
@end

## Step 4 · Measured: four mistakes {background}

@terminal renders/make.out 18-65

| The change | What shows it | What it shows |
|---|---|---|
| roulette without dividing by the survival chance | check 2: -0.14% | too little light from the paths that survive roulette |
| every normal pointing up | check 1: +1.24%; the reference 0.1881 | the box's sides lit as if they faced the sky |
| a bounce not multiplied by the albedo | the reference 0.1932; its shadow 0.1578 | the shadow twice as bright |
| the denoiser without variance guidance | the denoised shadow 0.1033 | depth and normal cannot see a shadow |

@details Deeper: why each of the four shows where it does
- **Roulette not divided**: the survivors must carry the light of the paths that were ended, so their throughput is
  divided by the chance of surviving. Without it the mean drops, but only by 0.14%: roulette is played on few paths here
  (Step 3: 1,597 of 16,384 paths in a frame reach a second [[surface]], and it ends 655). A tolerance of 0.2% on check 2
  would let it through. Sharing their random numbers, the references agree to better than 0.01% when right, so a
  tolerance of 0.03% catches it. With numbers of their own (Step 3: 0.02% apart) it would be too close to tell.
- **Normals up**: the box's sides then face the sky and the lights above it; check 1 sees it in direct light alone.
- **No albedo**: every bounce passes on all of its light, so bounced light fills the shadow.
- **No variance guide**: the passes are guided by depth and normal only, and the shadow on the flat floor has neither an
  edge in depth nor one in its normal.
@end

## Step 5 · Two apps: a courtyard in one frame, and the courtyard for less {background}

Part 1's path tracer spends every ray on one pixel's one path. A real-time renderer seldom does. It makes a frame out
of parts, each the cheapest that is right enough for its job. The work is in putting them together and knowing
the whole is right. Two apps of yours, on your framework, do that with one small scene, a courtyard of 48 patches in a
low sun and a blue sky. It has a floor, a red wall, a white wall, a tall white box and a low blue box.

**App A, a courtyard in one frame.** Five passes. A raster pass draws the scene into a **G-[[buffer]]**: for every pixel
of the [[view]], the albedo of what it sees, its point in the world with the [[surface]]'s number, and its normal. A
compute pass asks one **ray query** towards the sun from every pixel's point: hard shadows, exact, one ray a pixel, as
[Lesson 126](lesson:126#step-13) asked its occlusion rays (Step 13 there). Another sends two rays out from every point,
in cosine-weighted directions ([Lesson 135](lesson:135#step-2), Step 2), for the light the courtyard **bounces**: one
bounce of global illumination, fair and noisy. Four a-trous passes of [Lesson 151](lesson:151#step-10)'s [[filter]] take
the noise out, guided by depth and normal. The compose lights the [[view]]: the albedo times the sun that reaches the
point plus the filtered bounce. Beside the [[view]], four of the passes' images at half size; under them a strip.

@figure frame

The **render graph** decides the barriers. Before each pass the app says which images it uses and how.
[Lesson 66](lesson:66#step-9)'s `BarrierFor` (Step 9 there) gives the barrier from each image's last use to this one,
or none when a read follows a read in the same layout. The strip shows one tick for each barrier the graph recorded,
20 of them, and five bars, each pass's time in the frame before, measured by [Lesson 80](lesson:80#step-9)'s
`GpuTimer` (Steps 8 to 11 there). The times are this machine's and change from run to run; a bar's colour says whether
its time was read and was a time.

**App B, the courtyard for less.** The same courtyard, the same light, App A's bounce and [[filter]] unchanged, and
three changes, each saving work and checked:

- The G-[[buffer]] is drawn by **mesh shaders** ([Lesson 90](lesson:90#step-8), Steps 7 to 10 there). One task workgroup
  tests the 48 patches' bounding spheres against the [[view]]'s six planes ([Lesson 85](lesson:85#step-5), Step 5) and
  launches a mesh workgroup only for the patches it keeps: 33 of 48 here.
- Those decisions are **checked frame by frame**, as [Lesson 112](lesson:112#step-10)'s harbour checks its boats
  (Steps 10 and 11 there). The task shader also writes each kept patch's number into a list. A frame later the CPU
  counts how many times each patch is there. It compares that with its own test in `double`, with a band where `float`
  may decide either way. A map shows every patch's verdict. To show the check works, the app can plant three
  faults the picture cannot show: the tall box's back face left out, a patch behind the camera kept, and one drawn
  twice.
- The light is shaded at **variable rates** ([Lesson 102](lesson:102#step-5), Steps 5, 12 and 13 there). One fragment
  shader reads the G-[[buffer]], asks the sun's ray query itself, as [Lesson 125](lesson:125#step-11)'s did (Step 11
  there), and adds the filtered bounce. It runs once for each pixel at the edges and near, once for two pixels further
  away, once for four far away. Fewer shadings, fewer rays.

@figure thrifty

**The GPU's rates, and this machine.** As in Lesson 102, App B looks at its device. Where it offers
`VK_KHR_fragment_shading_rate` with `attachmentFragmentShadingRate` and rate images of 8 by 8 texels, the GPU applies
the rate image. Where it does not, the light's fragment shader emulates it: each pixel shades at the centre of the
fragment area it falls in. The course's GPU (lavapipe) has no such extension, so everything here was run with the
rates emulated, and **the GPU's path was not run here**. Step 20 says what was checked of it, and why the same checks
judge both paths.

@details Deeper: the mesh limits
A mesh workgroup here writes at most 25 vertices and 32 triangles, and a task workgroup has 64 invocations;
`QueryMeshSupport` ([Lesson 89](lesson:89#step-7), Step 7) compares the two counts with the device's limits on any GPU.
@end

@image 154-reference-a.png,154-reference-b.png The two finished apps, as `RunApps` captures them: App A, 1024 by 640, frame 2, and App B, 768 by 512, frame 2, with the planted faults.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]] framework
and the validation layer 1.4.357, with the framework's settings, on the course's GPU. Each mistake is a patch in
`renders/variants/`. What each run printed is in `renders/appvariants.out`, and under each run that made a capture,
every region check's value, passing or not, as `renders/regions.py` reads it from the capture. App A has 19 picture
checks and 2 of its shader, App B 17 and 2. A mistake
here shows in one of three ways:

- **Stage 3** stops: the compiled shader lacks an instruction the spec looks for (runs a08, a24, b13 and b14).
- **Stage 4** stops: the validation layer reported an error, or the app ended with a code other than 0 (runs a15, a16,
  a18, a21, {os||b06, }b12 and b17).
- **Stage 5** fails some of the picture's checks, and names them ({os|every other run but one|every other run}).

One run, a03, App A with its shadow rays started at the point itself:

@terminal renders/appvariants.out 50-69

@details Deeper: which lesson's checks each mistake fails
Every topic's checks fail for its own mistakes:

- the capstone's (raster, ray queries, bounce, compose) for a01, a02, a04, a06, a08, a13, a14, a22, a24 and b11, with
  b12 stopped at stage 4;
- Lesson 129's for a03;
- Lesson 139's for a05;
- Lesson 151's for a09 to a12;
- Lesson 66's for a17 and a23 in the picture, with a15, a16 and a18 stopped at stage 4;
- Lesson 80's for a19 and a20, with a21 stopped at stage 4;
- Lesson 90's for b01 to b03 and b13 to b15;
- Lesson 112's for b04, b05 and b16{os||, with b06 stopped at stage 4};
- Lesson 102's for b07 to b10.

And {os|every one of the 40 checks, the 21 of App A and the 19 of App B, fails in at least one of these runs|39 of the 40 checks, the 21 of App A and the 19 of App B, fail in at least one of these runs. The other, "The shadows: the floor in the sun has the sun's cosine", fails only in the Windows recording, for a03}. Run b17 is
not a mistake in a topic: it is why Step 15 declares an option that Step 17 uses.
@end

{os|One passes:|One is caught by the layer alone:}

- **b06**, no barrier after the count is set to 0: the count is set by `vkCmdFillBuffer`, a transfer, and read and
  written by the task shader's `atomicAdd`. Nothing in Vulkan orders the two without a dependency. {os|But the layer,
  1.4.357 with the framework's settings, reported nothing, and nothing the run printed shows a fault. The rule stays,
  checked only by reading it.|The layer,
  1.4.370, reports a `WRITE_AFTER_WRITE` hazard at `vkCmdDrawMeshTasksEXT`, three in the run, and stage 4 stops. The
  Windows recording's layer, 1.4.357, reported nothing, and all 17 picture checks passed.}

a15, a16, a18{os||, b06} and b12 change no region check's value (the values under each of them in `renders/appvariants.out` are the
[[reference]]'s): lavapipe runs the passes in order and keeps an image's bytes whatever its layout. What stops them is
the validation layer. With the framework's messenger a report does not stop the call it is about. The layer reports
and the run goes on to its end. The framework counts the reports ("The validation layer reported 9 error(s)", run a15)
and ends with exit code 1, and `RunApps` stops at stage 4. a21 ends the same way, without a capture.

The faults App B plants change nothing in the [[view]]. Both ways, the finished App B built once and run as `RunApps`
runs it (`renders/faults.out`):

@terminal renders/faults.out

The By-hand answers of Part 3 name the runs; the tables have all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (154), or an older one the apps use. A run named a..
changes App A, b.. App B.

| Run | Lesson | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 154 | the G-[[buffer]] drawn without the depth test | stage 5, 18 of 19 | the tall box's back face over its front |
| a02 | 154 | no shadow ray: the sun seen from every point that faces it | stage 5, 17 of 19 | the tall box's shadow gone |
| a03 | 129 | the shadow ray from the point itself, not `OffsetRayOrigin` | stage 5, {os|16|17} of 19 | the open floor speckled, spread {os|0.2980|0.2840} |
| a04 | 154 | a bounce ray brings back the sunlight on what it hit, not times its albedo | stage 5, 13 of 19 | no red beside the red wall; the bounce too bright, 0.5049 |
| a05 | 139 | the same random numbers in every pixel | stage 5, 13 of 19 | the bounce an even colour, spread 0.0000 |
| a06 | 154 | the sun counted at a bounce ray's hit without its shadow ray | stage 5, 17 of 19 | the white wall in the shadow 0.5216, not 0.2976 |
| a08 | 154 | the hit's record found by the [[instance]]'s custom index | stage 3 | "OpRayQueryGetIntersectionPrimitiveIndexKHR does not appear in the compiled shader" |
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
| a19 | 80 | the G-[[buffer]]'s region ended before it begins | stage 5, 18 of 19 | its bar red |
| a20 | 80 | the [[filter]]'s region never ended | stage 5, 18 of 19 | its bar red |
| a21 | 80 | the timer's queries never reset | stage 4 | "query not reset" |
| a22 | 154 | the G-[[buffer]] writes the floor's albedo for every [[surface]] | stage 5, 16 of 19 | the blue box the floor's grey |
| a23 | 66 | the graph counts one barrier a pass, however many images the pass changes | stage 5, 18 of 19 | fewer than 20 ticks: the 20th dark |
| a24 | 154 | the bounce taken as the sky's light: no ray query in `bounce.comp` | stage 3 | "OpRayQueryInitializeKHR does not appear in the compiled shader" |

| Run | Lesson | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| b01 | 90 | the mesh shader's second triangle (b, c, d), not (a, c, d) | stage 5, 10 of 17 | holes in every patch: the floor 0.6964 |
| b02 | 90 | the mesh shader declares half its triangles | stage 5, 10 of 17 | half of every patch missing |
| b03 | 90 | the task shader tests the patch's middle alone | stage 5, 15 of 17 | patches 27 and 22, whose middles are outside the [[view]], missing (red) |
| b04 | 112 | the check asks whether a patch is in the list, not how many times | stage 5, 16 of 17 | patch 22 kept twice not found |
| b05 | 112 | the list's count never set back to 0 | stage 5, 14 of 17 | patches 0, 27 and 35 found kept twice: frame 0's list still in it |
| b06 | 112 | no barrier between setting the count to 0 and the task shader | {os|passes, 17 of 17|stage 4} | {os|the layer said nothing|`WRITE_AFTER_WRITE` hazards at the task shader's writes} |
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
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, nine files and twelve {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/154a/Source/` (new) | `main.cpp`, `Courtyard.hpp`, `Courtyard.cpp`, `Shaders/gbuffer.vert`, `Shaders/gbuffer.frag`, `Shaders/direct.comp`, `Shaders/bounce.comp`, `Shaders/filter.comp`, `Shaders/compose.comp` | 8 to 14 |
| `Apps/154b/Source/` (new) | `main.cpp`, `Thrifty.hpp`, `Thrifty.cpp`, `Shaders/gbuffer.task`, `Shaders/gbuffer.mesh`, `Shaders/gbuffer.frag`, `Shaders/rates.comp`, `Shaders/bounce.comp`, `Shaders/filter.comp`, `Shaders/light.vert`, `Shaders/light.frag`, `Shaders/panel.comp` | 15 to 20 |

App B's `gbuffer.frag`, `bounce.comp` and `filter.comp` are App A's, copied unchanged: their bindings are the same in
both.

Given: each app's `README.md` and `expected.spec` (the checks). The README is the whole assignment:

- what it draws, the 48 patches, the camera, the sun, the light;
- the images, the sets and their bindings, the uniform block, the push constants;
- the options, the lines it logs, the checks.

The README's blocks and bindings are the contract between the shaders and their app,
and its numbers are the ones the checks read the picture by.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37#step-21), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and
submits one frame, and `main.cpp` is the one line that runs it. Both compose a picture of their own with a compute
shader and blit it onto the target. With `--window` the target is a swapchain's `B8G8R8A8_UNORM` image, made with no
storage usage (Lesson 37, Step 16), so a compute shader cannot write it there. Each app also uses older lessons,
where it needs them; each step of Part 3 names the one it uses.

@details Deeper: the older lessons each app uses
- App A uses [Lesson 66](lesson:66#step-9) for the render graph's barriers: `StageAccessFor`, Step 7, and
  `BarrierFor`, Step 9, which gives none where `NeedsBarrier`, Step 8, says none is needed. It uses
  [Lesson 80](lesson:80#step-9) for timestamps: `QueryTimestampProperties`, Step 8; a `GpuTimer` of regions, Step 9;
  `Read`, Step 10; and `ValidateTimings`, Step 11.
- App B uses [Lesson 90](lesson:90#step-8) for a task shader that culls and launches and a mesh shader that makes the
  geometry, Steps 7 to 10. It uses [Lesson 102](lesson:102#step-12) for a rate image of 8 by 8 tiles, emulated in the
  fragment shader, Step 12, or applied by the GPU, Step 13. It uses [Lesson 112](lesson:112#step-10) for a GPU's
  decisions read back and counted against the CPU's, Step 10, with a band for the arithmetic, Step 11.

Both use Lesson 129's `OffsetRayOrigin` in GLSL, as [Lesson 132](lesson:132#step-12)'s App A ported it (Step 12 there;
the function is [Lesson 129](lesson:129#step-8)'s, Step 8), and Lesson 139's `PixelRng`
([Lesson 139](lesson:139#step-10), Step 10).
@end

In Part 3 a step that teaches a shader's idea gives the maths whole, a trace of it on the CPU, and questions to work
before you write. A step of C++, or of a shader that only carries data, gives a trace and a contract. Every trace was
run with the course's engine (the numbers in its comments are checked), and "the square" in a trace's comments is the
[[view]], 512 pixels a side.

`RunApps.bat 154` runs both apps, App A and then App B, each through the five stages of [Lesson 56](lesson:56#step-6),
Step 6. Stage 3 checks one shader's instructions (App A's `bounce.comp`, App B's `gbuffer.task`). Stage 4 runs the app
without a window, with the validation layer and synchronization validation, and wants exit code 0, a capture and no
error. Stage 5 checks the picture. `RunApps.bat 154a` runs only App A. Run `RunApps.bat 154a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, its options, and a device that can trace {quick sim=8}

App A's first form runs: two options of its own, a size it checks before any device is made, and a device that
can draw, compute and ask ray queries. Its frame clears the whole target to a dark grey until Step 10 draws:

```
VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};  // the stand-in until Step 10 draws
VkImageSubresourceRange whole{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1u, .layerCount = 1u};  // level 0, layer 0
uint32_t width = 1024u, height = 640u, strip = 128u;  // the size RunApps runs App A at
bool refused = width % 2u != 0u || width < 256u || height != width / 2u + strip;  // false: 640 is 512 + 128
uint32_t side = width / 2u;                           // 512: the square on the left of the picture
```

**The contract.** The constructor declares `--samples` (bounce rays a pixel, 2) and `--passes` (the [[filter]]'s a-trous
passes, 4). `Setup` runs one step, `"device"`. It returns `InvalidArgument` for a width that is odd or under 256, a
height that is not half the width plus 128, 0 samples or more than 5 passes. Else it keeps the [[view]]'s side, half
the width, and returns what `CreateDevice` gives. Each frame clears `whole` of the target to `grey`, leaves it in
`FinalLayout()`, and submits once.

`AddOption` names an option without its dashes, a line of help and the member it is read into; the framework parses the
command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17), Step 17). The picture is the
[[view]], a square on the left, four half-size images beside it and a strip of 128 rows under them. So the target is
twice the [[view]] across and the [[view]] plus 128 down. The target does not exist until the device does: the size is
read from the standard options, `Standard()`, as the command line gave them, and `RunApps` gives 1024 by 640 (the spec's
`args` line).

The device is the one [Lesson 146](lesson:146#step-9)'s App A asked for (Step 9 there), with drawing kept:

- a `DeviceFeatureSet` with `GraphicsOperations()` and `ComputeOperations()`;
- the extensions `VK_KHR_acceleration_structure`, `VK_KHR_ray_query`, and `VK_KHR_deferred_host_operations`, which the
  first requires;
- the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`, since a build reads its
  inputs by address.

`RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs the step and logs it if it fails; a failed `Setup`
ends the run with code 1 ([Lesson 37](lesson:37#step-21), Step 21).

@details Deeper: a device without rayQuery
Lesson 126 measured a device without `rayQuery`: the
layer reports at the shader's module and stage 4 stops ([Lesson 126](lesson:126#step-6), Step 6, its run a19).
@end

The target is in `UNDEFINED` at the start of every frame. It is transitioned ([Lesson 26](lesson:26#step-14), Step 14)
to `TRANSFER_DST_OPTIMAL`, the layout a clear writes in ("imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR,
VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL", `VUID-vkCmdClearColorImage-imageLayout-01394`).
After the clear it goes to `FinalLayout()`, the layout the framework captures it from.

**Also required.** The class `Apps::Courtyard`, final, in `Source/Courtyard.hpp` and `Source/Courtyard.cpp`, `main.cpp`
only running it (the README's names; `RunApps` builds every `.cpp` of `Source/`). One `Submit` a frame. No run here
changed them, or gave a refused size: checked only by reading.

**Write** `main.cpp`, `Courtyard.hpp` and `Courtyard.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into `CreateDevice`.
@end

@mine

@seen RunApps stops at stage 3: its shader checks are for `bounce.comp`, which Step 12 writes. Stages 1 and 2 pass: your app builds.

## Step 9 · The courtyard: patches, a bottom level, the images and the set {think sim=9}

`Setup` gains three steps, and the picture is still Step 8's grey. `"scene"` cuts the README's 48 patches into a mesh
and builds what the rays will meet; `"images"` makes the nine images the passes share; `"sets"` writes the one set every
pass binds. Every [[surface]] of the courtyard is a rectangle, a corner and two edges, cut into a grid. The red wall, as
the README's table gives it:

```
glm::vec3 corner{-3.f, 0.f, 3.f}, across{0.f, 0.f, -6.f}, down{0.f, 3.f, 0.f};  // patch 36, the red wall: 4 by 2
glm::vec3 facing = glm::normalize(glm::cross(across, down));           // (1, 0, 0): the wall faces the courtyard
uint32_t cutAcross = 4u, cutDown = 2u, row = cutAcross + 1u;           // 5 grid points in each row
glm::vec3 point = corner + across * (3.f / 4.f) + down * (1.f / 2.f);  // grid point (3, 1): (-3, 1.5, -1.5)
uint32_t a = 1u * row + 3u, b = a + 1u, c = b + row, d = a + row;      // the piece at (3, 1): corners 8, 9, 14, 13
uint32_t triangles[2][3]{{a, b, c}, {a, c, d}};                        // (8, 9, 14) and (8, 14, 13)
uint32_t points = row * (cutDown + 1u), count = 2u * cutAcross * cutDown;  // 15 vertices and 16 triangles
```

**The contract.** `"scene"` makes one mesh of all 48 patches in the README's order. Each patch gives its grid points
as `Common::Vertex3D` (the position, the patch's normal, the [[surface]]'s number in `uv.x`). Then each piece of the
grid gives the triangles (a, b, c) and (a, c, d) and two records, each the normal and the [[surface]]'s number. It
builds one bottom level of the mesh and a top level of one [[instance]] of it, keeps both, and logs
`the courtyard: 48 patches, N vertices, M triangles`. It returns `InvalidArgument` for a mesh `ValidateTriangles`
finds a problem in, and a failed build as it was. `"images"` makes nine images (the albedo, position, normal and depth
of the G-[[buffer]], the sunlight, the bounce, ping, pong and the picture) and a uniform buffer of one `Scene`, the
README's block of 112 bytes. `"sets"` writes set 0: binding 0 the block, 1 the top level, 2 the records, 3 to 8 the
albedo, position, normal, sunlight, bounce and picture as storage images in `GENERAL`.

Grid point (i, j) is the corner plus i parts of one edge and j of the other. The normal is the edges' cross product,
normalized, so the order of the two edges decides which way a patch faces. The same vertices and indices are the
raster pass's vertex and index buffers (Step 10) and the bottom level's triangles, so the rays meet what the camera
sees. They are two `HostBuffer`s (a host-visible buffer holding the data it is given, [Lesson 15](lesson:15#step-19),
Step 19) with the usages build input, read only, and shader device address, and the vertex or the index usage. A
`TriangleMeshDesc` names the two buffers by address, with their counts, the vertex stride and format and the index
type. `ValidateTriangles` lists what would stop a build, and `DescribeTriangles` turns the mesh into a build's
geometry ([Lesson 114](lesson:114#step-8), Step 8). `BuildBottomLevel` builds the bottom level from it; `MakeInstance`
makes one [[instance]] of it with the identity ([Lesson 114](lesson:114#step-9), Step 9), and `BuildTopLevel` builds
the top level of that instance ([Lesson 118](lesson:118#step-10), Step 10). [Lesson 146](lesson:146#step-10)'s App A
built its scene the same way (Step 10 there).

A bounce ray must know what it hit. One [[instance]] means one custom index for everything, so Step 12's shader asks
for the number of the triangle in the bottom level. A storage buffer of records, one a triangle in the mesh's order,
gives that triangle's normal and [[surface]].

The G-[[buffer]]'s images are written by the raster pass and read by compute shaders, so each is a colour attachment
and a storage image. The albedo is `R8G8B8A8_UNORM`, the position `R32G32B32A32_SFLOAT`, the normal
`R16G16B16A16_SFLOAT`. The depth is `D32_SFLOAT`. Each of those formats must support both uses on every Vulkan GPU
(the specification's tables of required format features). The sunlight, the bounce, ping and pong are
`R16G16B16A16_SFLOAT` storage images, and the picture is the target's size, as the README lists them. Ping and pong
are not in set 0: Step 13 gives the [[filter]] a set of its own.

@byhand
Q: How many vertices and triangles do the 48 patches make?
A: 986 and 1,220. The floor's 36 patches are 4 by 4: 25 vertices and 32 triangles each, 900 and 1,152. The two walls are 4 by 2: 15 and 16 each. The boxes' eight sides are 1 by 2, 6 and 4 each, and their two tops 1 by 1, 4 and 2: 56 and 36. The app logs `the courtyard: 48 patches, 986 vertices, 1220 triangles` (`renders/stepruns.out`).
Q: A ray meets the red wall. What is the smallest triangle number it can report?
A: 1,152: the floor's triangles come first, 0 to 1,151, and the red wall is patch 36. Record 1,152 holds the normal (1, 0, 0) and [[surface]] 1.
Q: The tall box's top has the edges (1.2, 0, 0) and (0, 0, -1.2). Which way is its normal?
A: Up: the cross product is (0, 1.44, 0). With the edges in the other order it would point down, and the sun would never light it.
Q: The records written in another order than the triangles?
A: A hit takes another triangle's normal and [[surface]], and so another patch's albedo. No run here measured it: checked only by reading.
Q: The [[surface]]'s number left out of `uv.x`?
A: Step 10's raster pass picks the albedo by it: every [[surface]] would take [[surface]] 0's, the floor's grey. Run a22 measured that from the shader's side: 16 of 19, the blue box the floor's grey.

**Also required.** The block in the README's order, held to 112 bytes by a `static_assert`: std140 is how the shaders
read it. The images under names of their slots, so Step 10's graph can speak of them by slot: an enum of nine and a
table of formats and usages is one way. Checked only by reading.

**Write** the steps `"scene"`, `"images"` and `"sets"`, the README's table of patches, the camera and the sun as
constants in the unnamed namespace, the struct `Scene`, and the members they fill.

@details Need a reminder? glm::cross, and which way it points
`glm::cross(a, b)` is at right angles to both, its length the area of the parallelogram they span, and it points the way
a right hand's thumb does when the fingers curl from `a` to `b`. Swapping the two turns it round.
@end

@nudge
Which edge comes first in the cross product for the wall to face the courtyard, and not away from it?

@nudge
A record is found by a triangle's number. In what order must the records be written?

@mine

@seen The same as after Step 8: stage 3 waits for `bounce.comp`. Built and run by hand with the spec's arguments (`renders/stepruns.out`), the app logs `the courtyard: 48 patches, 986 vertices, 1220 triangles`, the layer says nothing, and the picture is still grey.

## Step 10 · The G-buffer, through a render graph {think sim=10}

The first picture. Each frame writes the block, draws the G-[[buffer]], runs a first compose and blits the picture onto
the target; a small render graph of yours records every barrier between the passes. `gbuffer.vert`, `gbuffer.frag` and
`compose.comp` are new, and carry data only. The camera's matrix, from your engine's `Common::Perspective` and
`Common::LookAt`, and three of the graph's questions:

```
glm::mat4 matrix = Common::Perspective(glm::radians(50.f), 1.f, 0.1f, 100.f) * Common::LookAt(glm::vec3{5.f, 3.6f, 6.5f}, glm::vec3{-0.6f, 0.7f, -0.6f});
glm::vec4 clip = matrix * glm::vec4{3.01f, 0.f, 1.39f, 1.f};      // a point of the floor, in the sun
glm::vec2 at = (glm::vec2{clip} / clip.w * 0.5f + 0.5f) * 512.f;  // (400.3, 420.6): in the square's pixel (400, 420)
using FrameGraph::Usage;
FrameGraph::StageAccess write = FrameGraph::StageAccessFor(Usage::ColourAttachment);  // COLOR_ATTACHMENT_OUTPUT, COLOR_ATTACHMENT_OPTIMAL
std::optional<FrameGraph::Barrier> toRead = FrameGraph::BarrierFor(Usage::ColourAttachment, Usage::StorageRead);  // to COMPUTE_SHADER, GENERAL
std::optional<FrameGraph::Barrier> again = FrameGraph::BarrierFor(Usage::StorageRead, Usage::StorageRead);        // nothing: a read after a read
uint32_t recorded = 4u + 3u;  // 7: the G-buffer's four first uses, then the compose's albedo, position and picture
```

**The contract.** A private `Pass(cb, uses)` takes a list of (slot, `FrameGraph::Usage`). For each: at the slot's
first use in the frame, a barrier from no stage and `UNDEFINED` to `StageAccessFor(usage)`; else
`BarrierFor(last use, this use)`, and nothing when that is empty. It remembers every use, records all the pass's
barriers in one `vkCmdPipelineBarrier2`, and adds their number to a count the frame sets to 0. Each frame:

- the block (the matrix above, the eye, the sun, the frame's number, the samples, the [[view]]'s side), written and
  flushed;
- `Pass` of the albedo, position and normal as `ColourAttachment` and the depth as `DepthAttachment`;
- the G-[[buffer]] drawn over the [[view]];
- `Pass` of the albedo and position as `StorageRead` and the picture as `StorageWrite`;
- the compose dispatched over the picture;
- the picture blitted onto the target;
- on frame 0 the line `the graph recorded N image barriers`.

@details Deeper: what Lesson 66's functions give
[Lesson 66](lesson:66#step-7)'s `Usage` (Step 7 there) says what a pass does with an image, and `StageAccessFor` gives
the stage, the access and the layout that use needs. `BarrierFor(before, after)` ([Lesson 66](lesson:66#step-9), Step 9)
gives the barrier between two uses: its source the earlier use's stage and its writes, its destination the later use's
stage and access, the old and new layouts. When both only read in one layout it gives nothing
([Lesson 66](lesson:66#step-8), Step 8), and the graph records nothing. A barrier recorded where `BarrierFor` gives
none draws no word from the layer. In run a17 only the strip's count of ticks fails (Lesson 66, Step 4 saw the layer
silent about a barrier of zeros). At a slot's first use in a frame nothing the image held is kept, which is right
here: every image is written before it is read.
@end

The G-[[buffer]] pass is dynamic rendering of three colour attachments and the depth over the [[view]]'s square, in the
layouts `StageAccessFor` gave, so the graph and the rendering agree. The position is cleared to w = -1, by which
every later pass tells the sky; the mesh is drawn with its vertex and index buffers, the depth test `LESS` with writes,
no culling. `Perspective` takes its angle in radians, and the README gives 50 degrees. The compose is one invocation a
pixel of the picture, in groups of 8 by 8. `DispatchFor` gives the number of groups that covers the picture.
`ValidateDispatch` lists any count or size over the device's limits, which `QueryComputeLimits` reads
([Lesson 55](lesson:55#step-9), Steps 9 to 11). For now it shows the [[view]]'s albedo with
the README's `Show`, the sky where w is below 0, the albedo again at half size, top left of the right half, and the
README's background elsewhere.

The picture then goes to `TRANSFER_SRC_OPTIMAL` and is blitted onto the target outside the graph: Lesson 66's copy rows
name the `COPY` stage, and a blit runs at `BLIT`, which `COPY` does not cover.

@byhand
Q: The compose reads the albedo and the position and writes the picture. How many barriers does its `Pass` record, and how many the frame?
A: 3, and 7 with the G-[[buffer]]'s 4: the albedo and the position from colour writes to the compute shader's reads, the picture from nothing. The app logs `the graph recorded 7 image barriers` (`renders/stepruns.out`).
Q: A pass reads the position, and the next pass reads it again?
A: No barrier: `BarrierFor(StorageRead, StorageRead)` is empty. Recorded anyway, the strip of Step 14 shows more than 20 ticks, 18 of 19 (run a17).
Q: `Pass` forgets each slot's last use, and takes every use from `UNDEFINED`?
A: Stage 4 stops: the layer reports `WRITE_AFTER_WRITE` and `WRITE_AFTER_READ` hazards (run a18, on the finished app).
Q: Only each slot's first transition recorded, and no barrier between passes?
A: Stage 4 stops: images in the wrong layout ("Cannot use VkImage ... with specific layout VK_IMAGE_LAYOUT_GENERAL") and `READ_AFTER_WRITE` hazards, 26 errors in the run (run a16).
Q: The compose's read given as `SampledTexture`?
A: `StageAccessFor` then asks for `SHADER_READ_ONLY_OPTIMAL`, which an image made without sampled usage cannot take, and the storage descriptor wants `GENERAL`. The layer reports both in every frame, and stage 4 stops (run a15, measured on the finished app's read of the [[filter]]'s result).
Q: The G-[[buffer]] drawn without the depth test?
A: The last triangle drawn wins: the tall box's back face comes out over its front, 18 of 19 (run a01).
Q: Where is the albedo's pixel (172, 280) in the picture?
A: At (598, 140): half of (172, 280) is (86, 140), and the right half starts at x = 512. The spec reads the blue box there.

**Also required.** The position cleared to w = -1, and the rendering in the layouts `StageAccessFor` gives. The
picture's blit outside the graph. No run here changed them: checked only by reading.

**Write** `Pass`, the step `"pipelines"` (the G-[[buffer]]'s graphics pipeline, the groups, the compose's pipeline), the
frame in place of Step 8's clear, and the three shaders as the README declares them. `gbuffer.vert` passes the world
position, the normal and the [[surface]] on. `gbuffer.frag` writes the [[surface]]'s albedo, the position with the
[[surface]] in w, and the normal.

@details Need a reminder? std::optional and std::initializer_list
A `std::optional<T>` holds a `T` or nothing: `if (x)` asks which, and `*x` or `x->member` reads the value. `BarrierFor`
returns one, empty when no barrier is needed. A parameter of type `std::initializer_list<T>` takes a braced list at the
call, `Pass(cb, {{albedo, usage}, {depth, usage}})`, and is walked with a range-`for`.
@end

@nudge
`BarrierFor` gave nothing for a slot. What must the graph still remember about that slot?

@nudge
Which aspect does a barrier of the depth image name?

@mine

@seen Still stage 3, for `bounce.comp`. Run by hand (`renders/stepruns.out`): the [[view]] shows the courtyard's albedo, flat and unlit, under the sky, and the albedo again at half size, top left of the right half; the log says `the graph recorded 7 image barriers`, and the layer says nothing.

## Step 11 · The sun, by ray queries {think sim=11}

The second pass: `direct.comp`, new, writes into the sunlight image how much sunlight reaches each pixel's point. The
compose lights the [[view]] by it, and shows it at half size, top right.

**The maths, whole.** The G-[[buffer]] gives each pixel its point `p` and its normal `n`; the block gives the unit
direction to the sun. A [[surface]] facing the sun squarely gets all its light, and one turned away from it gets the
cosine of the angle between `n` and the direction: `max(dot(n, toSun), 0)`. Facing away, the dot product at or below 0,
the point gets nothing, and no ray is needed.

A point that faces the sun still gets nothing when something stands between them. One ray query answers that: from the
point towards the sun, as far as 100, opaque, ended at its first hit, since any hit means shadow
([Lesson 126](lesson:126#step-13), Step 13). Walk it with `rayQueryProceedEXT` until that returns false; the sun is seen
when the committed intersection, the hit the query kept when its walk ended, is none.

The ray must not start on the [[surface]] itself. The G-[[buffer]]'s point is rounded, and may lie a float's step under
the floor: a ray from there can meet the floor's own triangle. [Lesson 129](lesson:129#step-8)'s `OffsetRayOrigin` (Step
8 there), in GLSL as the README gives it ([Lesson 132](lesson:132#step-12), Step 12), [[moves]] the start off along the
normal. Each coordinate shifts 256 float steps times the normal's part along it, or that part over 65,536
where the coordinate is under 1/32. The ray then starts at tMin 0.

The sunlight image holds `(sun, sun, sun, 1)`, and 0 for the sky, where the position's w is below 0. Pixel (256, 316) of
the [[view]], a point of the floor 1 m from the tall box's foot, on the CPU, with your engine's
`RayTracing::OffsetRayOrigin` (a `RayTracing::Vec3` is three floats):

```
glm::vec3 toSun = glm::normalize(glm::vec3{0.7f, 0.55f, -0.25f});  // (0.757, 0.595, -0.270): the README's sun
glm::vec3 p{0.0152f, 0.f, 0.167f}, n{0.f, 1.f, 0.f};               // pixel (256, 316): the floor in front of the tall box
float cosine = std::max(glm::dot(n, toSun), 0.f);                  // 0.595: what the floor gets where the sun reaches it
RayTracing::Vec3 start = RayTracing::OffsetRayOrigin({p.x, p.y, p.z}, {n.x, n.y, n.z});  // y 0.0000153: 1 / 65536 up
float t = (-0.3f - start[2]) / toSun.z;                            // 1.727: the ray reaches z = -0.3, the box's front
glm::vec3 hit = glm::vec3{start[0], start[1], start[2]} + t * toSun;  // (1.323, 1.027, -0.3)
bool met = hit.x > 0.3f && hit.x < 1.5f && hit.y > 0.f && hit.y < 2.f;  // true: inside the front, so the sunlight is 0
```

@question 152 0.5
**The floor in the sun.** The compose shows the sunlight image as it is, a value of 1 as the byte 255. Which byte does
the floor show where the sun reaches it?
@hint
The floor's normal is (0, 1, 0), so its cosine is the sun direction's y.
@worked
`0.595 x 255 = 151.7`, stored as 152. The spec's "The shadows: the floor in the sun has the sun's cosine" reads that
byte at the picture's pixel (968, 210), the sunlight image's pixel (400, 420) at half size.
@end

@question 0.757 0.001
**The red wall.** Its normal is (1, 0, 0). How much sunlight does it get where nothing is in the way?
@hint
A dot product with (1, 0, 0) picks one number of the other vector.
@worked
`dot((1, 0, 0), (0.757, 0.595, -0.270)) = 0.757`: the sun is low, and lights the red wall more than the floor.
@end

@question 0 0
**The white wall.** Its normal is (0, 0, 1). How much sunlight does it get?
@hint
Which sign has the dot product?
@worked
`dot((0, 0, 1), toSun) = -0.270`, below 0, so 0, and no ray is asked: the white wall faces away from the sun, and only
bounced light reaches it.
@end

@question 2.70 0.01
**The shadow's length.** The tall box is 2 m high. How far from its top edge's foot does its shadow reach on the floor?
@hint
A ray from the shadow's tip to the box's top edge rises 2 m. How far does it travel across the floor while it rises
0.595 for each unit of its length?
@worked
Across the floor the sun's direction covers `sqrt(0.757^2 + 0.270^2) = 0.804` for each 0.595 it rises:
`2 / 0.595 x 0.804 = 2.70` m. The trace's point is inside it: its ray met the box's front 1.03 m up.
@end

**Write** `direct.comp` as the README declares it (the block, the top level, the position, the normal and the
sunlight). Give it `OffsetRayOrigin` and a function of your own that says whether the sun is seen from a point. Its
edge cases:

- a pixel outside the [[view]]'s square is left alone;
- the sky gets 0;
- a point facing away gets 0 without a ray;
- the ray starts at `OffsetRayOrigin(p, n)` with tMin 0, never at `p`.

In C++: the sun's pipeline and pass, and in `compose.comp` the [[view]] as `Show` of the albedo times the README's
`kSun` times the sunlight, and the sunlight at half size, top
right.

**The contract.** Between the G-[[buffer]] and the compose, the sun's pass reads the position and the normal and writes
the sunlight, and the compose reads the sunlight too: the log says `the graph recorded 10 image barriers`.

@byhand
Q: The shadow ray started at the point itself, not at `OffsetRayOrigin`?
A: The open floor is speckled with false shadow. "The shadows: no speckles on the open floor" fails, a spread of {os|0.2980|0.2840} where at most 0.0020 is let through, {os|16|17} of 19 (run a03, shown in Step 6).
Q: No shadow ray: the cosine alone?
A: The tall box's shadow is gone: "The shadows: the tall box's shadow on the floor" reads 152 there, the sunlit floor's byte, 17 of 19 (run a02).
Q: How many image barriers does the graph record now?
A: 10. The sun's pass records 3: the position and the normal from the G-[[buffer]]'s colour writes to its reads, and the sunlight from nothing. The compose records 3 again: the albedo, the sunlight, the picture. The position needs none the second time (`renders/stepruns.out` says 10).
Q: Where does `OffsetRayOrigin` start a ray from the white wall's point (-2.77, 0.33, -3)?
A: At z = -2.99994: 256 float steps off the wall, each 0.00000024 at 3, along the normal (0, 0, 1). x and y stay, since the normal has nothing along them.

@nudge
Which of the query's two flags makes it stop at the first triangle it meets?

@nudge
After the walk, which intersection do you ask about: the committed one, or the candidate?

@mine

@seen Still stage 3 until Step 12. Run by hand (`renders/stepruns.out`): the [[view]] is lit by the sun alone, every shadow black and the white wall black too, since it faces away from the sun; the sunlight image at half size beside the albedo; 10 image barriers now.

## Step 12 · One bounce {think sim=12}

The third pass: `bounce.comp`, new, writes into the bounce image the light the courtyard sends back to each pixel's
point. The compose adds it to the [[view]]'s light, as traced for now, and shows it at half size, bottom left.

**The maths, whole.** The floor in the tall box's shadow is not black in a real courtyard: the sky, the walls and the
sunlit floor all send it light. One bounce of that light is most of what Step 11 leaves out. For each pixel, `--samples`
rays leave its point, and the bounce is the mean of what they bring back.

Each ray's direction is drawn with the density `cos(theta) / pi` about the normal. With that density a ray's weight is
the [[surface]]'s albedo times what comes back along it: the cosine and the 1 / pi cancel
([Lesson 135](lesson:135#step-2), Step 2). The compose multiplies by the albedo, so the bounce image holds the mean of
what came back. From two numbers `r` and `turn` in [0, 1): `phi = 2 pi turn`, and the direction is
`normalize(t cos(phi) sqrt(r) + b sin(phi) sqrt(r) + n sqrt(1 - r))`. The README's tangent is
`t = normalize(cross(n, up))`, with `up` (0, 1, 0), or (1, 0, 0) where `n`'s y is 0.9 or more either way, and
`b = cross(n, t)`. `sqrt(1 - r)` is the cosine of the ray's angle to the normal.

The two numbers come from the pixel's own stream: Lesson 139's PCG in GLSL as the README gives it. The stream
`PixelRng(x, y, view, frame)` ([Lesson 139](lesson:139#step-10), Step 10) is made once a pixel, `r` then `turn` for
each ray, the state passed `inout`. Neighbouring pixels draw different directions, so the bounce is noise around the
right mean.

What a ray brings back: the ray is one query from `OffsetRayOrigin(p, n)`, opaque, walked to its end. Nothing committed
is the sky, `kSky`, the same in every direction. Otherwise the committed triangle's number,
`rayQueryGetIntersectionPrimitiveIndexEXT`, gives its record (Step 9): the normal, turned round when the ray met a wall
from behind (`dot(m, d) > 0`), and the [[surface]]. The hit point is the start plus the direction times the committed
distance. The hit is lit by the sun only if its cosine is above 0 and a second ray, from the hit towards the sun, meets
nothing: then the ray brings `kAlbedo[surface] x kSun x cosine`, else 0.

Pixel (246, 228) of the [[view]] in frame 2, the frame `RunApps` captures: the white wall near the red wall,
0.33 m above the floor, where the sun never reaches. `PathTracing::PixelRng` and `NextFloat` are your engine's, Lesson
139's; `kPi` is the README's constant:

```
PathTracing::Rng rng = PathTracing::PixelRng(246u, 228u, 512u, 2u);         // pixel (246, 228) in frame 2: the white wall, in shadow
float r = PathTracing::NextFloat(rng), turn = PathTracing::NextFloat(rng);  // 0.2677 and 0.7871: the first ray's two numbers
glm::vec3 n{0.f, 0.f, 1.f}, t = glm::normalize(glm::cross(n, glm::vec3{0.f, 1.f, 0.f})), b = glm::cross(n, t);  // t (-1, 0, 0), b (0, -1, 0)
float phi = 2.f * kPi * turn, s = std::sqrt(r);                             // 4.945 radians round n, 0.517 out from it
glm::vec3 d = glm::normalize(t * std::cos(phi) * s + b * std::sin(phi) * s + n * std::sqrt(1.f - r));  // (-0.120, 0.503, 0.856)
glm::vec3 brought = glm::vec3{0.80f, 0.12f, 0.10f} * glm::vec3{1.8f, 1.7f, 1.5f} * 0.757f;  // it meets the red wall, in the sun: (1.090, 0.154, 0.114)
glm::vec3 mean = (brought + glm::vec3{0.f}) / 2.f;  // the second ray meets the floor in shadow, and brings 0: (0.545, 0.077, 0.057)
```

The first ray leaves the wall upwards and to the left, and after 1.90 m meets the red wall 1.29 m up, in the sun. The
second, drawn from 0.4676 and 0.1842, goes down to the floor 0.53 m away, which lies in the white wall's own shadow. So
this pixel's bounce is red, and its neighbours', whose rays go elsewhere, are not: the image is speckled, and "The
bounce as traced is noisy" checks that it is.

@question 0.856 0.001
**A ray's cosine.** The first ray's `r` is 0.2677. What is the cosine of its angle to the wall's normal?
@hint
It is the direction's part along `n`.
@worked
`sqrt(1 - 0.2677) = sqrt(0.7323) = 0.856`, about 31 degrees from the normal: d's z in the trace.
@end

@question 1.090 0.001
**The red wall's light.** How much red does a ray bring back from the red wall in the sun? Its albedo's red is 0.80,
`kSun`'s red is 1.8, and Step 11 gave its cosine.
@hint
The cosine is 0.757.
@worked
`0.80 x 1.8 x 0.757 = 1.090`. More than 1: the bounce image is `R16G16B16A16_SFLOAT`, which holds it.
@end

@question 0.566 0.001
**The floor's light.** And how much green from the floor in the sun? Its albedo's green is 0.56, `kSun`'s 1.7.
@hint
The floor's cosine is 0.595.
@worked
`0.56 x 1.7 x 0.595 = 0.566`.
@end

@question 1048576 0
**The rays of a frame.** The [[view]] is 512 by 512 and `--samples` is 2. How many rays at most does this pass ask in a
frame, the hits' rays towards the sun included?
@hint
Each bounce ray may ask one more, from its hit.
@worked
`512 x 512 x 2 x 2 = 1,048,576`: two bounce rays a pixel, and one towards the sun from each hit that faces it. Fewer in
fact: the sky's pixels ask none, and a ray that meets the sky or a [[surface]] turned from the sun asks no second.
@end

**Write** `bounce.comp` as the README declares it, with its constants, the generator's four functions and
`OffsetRayOrigin`. Add a function for a direction about a normal, Step 11's function for the sun, and one for what a
ray brings back. Its edge cases:

- the sky's pixels store 0;
- the stream is made once a pixel, before the rays;
- a record's normal is turned to face the ray;
- a hit turned from the sun, or one that does not see it, brings 0;
- the sum is divided by the samples.

In C++: the bounce's pipeline and pass, and in `compose.comp` the bounce added to the sun's light
before the albedo multiplies, and shown at half size, bottom left.

**The contract.** After the sun's pass, the bounce's pass reads the position and the normal and writes the bounce, and
the compose reads the bounce too: 12 image barriers a frame (By hand).

@byhand
Q: A bounce ray brings back the sunlight on what it met, without that [[surface]]'s albedo?
A: The red wall bounces white light, (1.363, 1.287, 1.136) for (1.090, 0.154, 0.114): no red on the floor beside it, and the bounce too bright, 0.5049, 13 of 19 (run a04).
Q: The same stream in every pixel?
A: Every pixel draws the same two directions: the bounce comes out in even patches, its spread 0.0000 where the noise check wants at least 0.02, 13 of 19 (run a05).
Q: The sun counted at a hit without the second ray?
A: Every hit that faces the sun counts as lit, in a shadow too, so the shadowed walls get light they should not. The white wall in the shadow is 0.5216 for 0.2976, 17 of 19 (run a06).
Q: The record found by `rayQueryGetIntersectionInstanceCustomIndexEXT`?
A: Stage 3 stops: "OpRayQueryGetIntersectionPrimitiveIndexKHR does not appear in the compiled shader" (run a08). There is one [[instance]], so every hit would take record 0, the floor's.
Q: No ray at all, the bounce taken as the sky's light?
A: Stage 3 stops: "OpRayQueryInitializeKHR does not appear in the compiled shader" (run a24).
Q: Both rays of a pixel meet the sky. What is its bounce?
A: `kSky`, (0.16, 0.22, 0.34), a brightness of 0.24. Pixel (256, 316), the floor in the tall box's shadow, is one in frame 2.
Q: How many image barriers now?
A: 12: the bounce's pass adds 1, its own image from nothing (the position and the normal were last read), and the compose's read of the bounce 1.

@nudge
Which built-in gives the number of the triangle a query committed, and which the number of its [[instance]]?

@nudge
A ray from inside the courtyard meets a wall from the front. What if it met it from behind: which way must the normal
point for the sun's cosine to be right?

@mine

@seen Every stage runs. The [[view]]'s shadows are lit now, by the bounce as traced: speckled everywhere the sun does not reach, the red wall's light on the floor beside it. 8 of 19: the G-[[buffer]]'s two, the shadows' three, the bounce's noise and the floor in the sun pass, and "The [[filter]] takes the noise out" by accident: the panel it reads is still the even background. The [[filter]]'s other checks, the bounce's colours and the strip's wait.

## Step 13 · The filter {think sim=13}

The fourth pass: `filter.comp`, new, run `--passes` times, takes the bounce's noise out. The compose lights the [[view]]
by the filtered bounce, and shows it at half size, bottom right.

**The maths, whole.** One pass replaces each pixel by a weighted mean of 25 taps around it, 5 by 5, a tap's weight from
the B3 spline, (1/16, 1/4, 3/8, 1/4, 1/16) across times the same down. In pass i the taps are `1 << i` pixels apart: 1,
2, 4, 8. Each pass reads what the pass before wrote, so four passes reach far with few reads
([Lesson 151](lesson:151#step-8), Steps 8 and 10).

A plain mean would smear light across edges, so each tap also counts by how like this pixel it is, with
[Lesson 151](lesson:151#step-9)'s two guides (Step 9 there). By depth:
`exp(-|zP - zQ| / max(|slope| x distance, 0.0001))`. `z` is how far a pixel's point is from the eye, and
`distance` how many pixels away the tap is. `slope` is how much the depth changes from one pixel to the next on this
pixel's [[surface]]. By normal: `max(dot(nP, nQ), 0)` to the power 128.

The slope is taken as [Lesson 152](lesson:152#step-12)'s App A takes it (Step 12 there). Across, it is the smaller of
the changes to the left neighbour and to the right one, so a neighbour on another [[surface]] does not count as a
slope. Down, the same; then the larger of the two. A neighbour outside the [[view]] is left out.

The weights of the taps that count do not add up to 1 once some are skipped or weighed down, so the sum of `w x source`
is divided by the sum of `w`. A tap outside the [[view]] or on the sky is skipped; a pixel of the sky is copied as it
is.

The tall box's front and the white wall behind it face the same way: only depth tells them apart. The floor and the wall
at its foot are at one depth: only the normals do. Pass 3 at pixel (282, 242) of the [[view]], on the white wall beside
the box, with your engine's Lesson 151 functions (`ATrousStepWidth` gives a pass's gap, `ATrousWeight` the kernel's
weight of a tap):

```
uint32_t gap = PathTracing::ATrousStepWidth(3u);  // 8: the last of four passes, its taps 8 pixels apart
float zP = 12.144f, slope = 0.01638f;             // pixel (282, 242): the white wall, left of the tall box
float zQ = 8.600f;                                // the tap 8 pixels to its right: the tall box's front, 3.5 m nearer
float byDepth = PathTracing::DepthWeight(zP, zQ, slope, float(gap), 1.f);  // e^(-3.544 / 0.131) = 1.8e-12
float byNormal = std::pow(std::max(glm::dot(glm::vec3{0.f, 0.f, 1.f}, glm::vec3{0.f, 0.f, 1.f}), 0.f), 128.f);  // 1: both face +z
float weight = PathTracing::ATrousWeight(1, 0) * byDepth * byNormal;  // 0.094 times nothing: the box's light stays off the wall
```

@question 30 0
**The reach.** With four passes, how many pixels to each side can the bounce of one pixel travel?
@hint
In one pass a tap is at most 2 gaps away.
@worked
`2 x (1 + 2 + 4 + 8) = 30` pixels.
@end

@question 100 0
**The reads.** How many taps does a pixel read in four passes?
@hint
5 by 5, four times.
@worked
`4 x 25 = 100`. One pass reaching 30 pixels each way would be 61 by 61 taps, 3,721.
@end

@question 0.614 0.001
**Five degrees.** Two normals 5 degrees apart: the normal's weight?
@hint
`cos(5 degrees)` is 0.99619.
@worked
`0.99619^128 = 0.614`. The power 128 makes the guide strict: at 10 degrees it is 0.14.
@end

@question 0.0439 0.0001
**A step in depth.** `zP` 10, `zQ` 10.5, a slope of 0.02 a pixel, the tap 8 pixels away: the depth's weight?
@hint
The slope allows 0.16 over 8 pixels; the tap is 0.5 away.
@worked
`exp(-0.5 / (0.02 x 8)) = exp(-3.125) = 0.0439`.
@end

@question 0.1406 0.0001
**The middle tap.** The kernel's weight of the pixel itself?
@hint
3/8 across, 3/8 down.
@worked
`3/8 x 3/8 = 9/64 = 0.1406`. A corner tap's is `1/16 x 1/16 = 0.0039`.
@end

**Write** `filter.comp` as the README declares it:

- the position and the normal from set 0;
- the source (read only) at set 1, binding 0;
- the destination (write only) at set 1, binding 1;
- the push block of the pass's number and its gap.

Its edge cases:

- the sky's pixel copied;
- a tap outside the [[view]] or on the sky skipped;
- the slope from the smaller change on each side, and a neighbour outside the [[view]] left out;
- the distance of a tap `length(dx, dy) x gap`;
- the sum divided by the weights used.

In C++: the [[filter]]'s set layout of two storage images and its three sets, set 1 in
every compute pipeline's layout, and the passes in the frame.

**The contract.** Pass i of `--passes` reads its source and writes its destination, a pair bound as set 1 (bounce to
ping, then ping to pong and pong to ping in turn), with the push constants `{i, 1 << i}`. The compose reads the result
through set 1, binding 0, as the README declares it: the set whose source the next pass would read.

@details Deeper: why a source and a destination
A source and a destination, not ping and pong both in one set. The reason: the layer's synchronization checks read a
shader's instructions without running them. They count a store as a write and a load as a read
([Lesson 68](lesson:68#step-4), Step 4). A [[filter]] that could load and store both images would be taken to write
both in every pass, and the graph's `StorageRead` of the source would not describe it. No run here measured that
shape: checked only by reading.
@end

@byhand
Q: Which pair does each of four passes bind, and which the compose?
A: Pass 0 bounce to ping, pass 1 ping to pong, pass 2 pong to ping, pass 3 ping to pong; the compose the pair whose source is pong. Numbering the pairs 0, 1, 2 in that order: 0 for pass 0, then `2 - i % 2`.
Q: How many image barriers does a frame record now?
A: 20: the G-[[buffer]] 4, the sun 3, the bounce 1, each [[filter]] pass 2 (its source from a write to a read, its destination), the compose 4 (the albedo, the sunlight, the result, the picture). The position and the normal are read by every pass after the G-[[buffer]] and need a barrier only once.
Q: Every pass with its taps 1 apart?
A: The [[filter]] reaches 8 pixels, not 30, and leaves noise: "The [[filter]] takes the noise out" fails, the filtered floor's spread 0.0061, 16 of 19 (run a10).
Q: The sum not divided by the weights?
A: Wherever taps were skipped or weighed down the light falls: the filtered floor 0.2205 for 0.4736, 12 of 19 (run a09).
Q: No depth weight?
A: The box's light comes onto the wall beside it, 0.4144 for 0.3678, 18 of 19 (run a12).
Q: No normal weight?
A: The wall's light comes onto the floor at its foot, 0.4611 for 0.4363, 18 of 19 (run a11).
Q: The [[view]] lit by the bounce as traced, not the [[filter]]'s result?
A: The shadowed wall is speckled, a spread of 0.1956 for 0.0144, 15 of 19 (run a13). Lit by the sun alone, every shadow is black, 15 of 19 (run a14).
Q: On the floor in the tall box's shadow, pixel (256, 316), which way is the slope, and what is the depth's weight of a tap 8 pixels to the right?
A: Down the picture, 0.035 a pixel; across, the depth does not change. The tap is at nearly the same depth, and its weight is above 0.99: on one flat [[surface]] the depth guide lets every tap through.

@nudge
The neighbour to the right is on another [[surface]]. Which of the two changes across should the slope take?

@nudge
After pass 3 of four, which image holds the result: ping or pong?

@mine

@seen The speckles are gone: the [[view]] lit by the filtered bounce, the shadows soft and coloured, the floor's red stain smooth. 15 of 19: only the strip's four checks wait, the bars and the ticks.

## Step 14 · Every pass timed, and the strip {think sim=14}

The last part of App A: [Lesson 80](lesson:80#step-9)'s timer round every pass, and the strip under the picture.
`compose.comp` draws its five bars, each pass's share of the frame before, and a tick for every image barrier
the graph recorded. One pass's time, and the places of a bar and of the ticks:

```
std::vector<std::string> problems = Profiling::ValidateTimings({{"G-buffer", 1.1e6}}, 30.0e6);  // none: 1.1 ms inside a frame of 30 ms
float share = float(1.1e6 / 30.0e6);                    // 0.0367 of the frame
int bar = std::max(4, int(share * 480.f));              // 17 of the bar's 480 pixels; never under 4, so a bar always shows
uint32_t firstTick = 544u, last = firstTick + 19u * 12u;  // ticks 12 apart, 8 wide: the 20th covers x 772 to 779
```

**The contract.** `Setup` gains `"timer"`: `QueryTimestampProperties` of the GPU and the graphics queue's family,
logged, and a `GpuTimer` of six regions, one for each pass and one round the whole frame. From frame 1 on, each frame
first reads the frame before's times with `Read`. A pass gets kind 1 and its share of the frame when its time and the
frame's both came back, and `ValidateTimings` of that one region inside the frame's time finds no problem. Any other
gets kind 2 and a share of 1. Then `Reset`, the frame's region begun, each pass between its `Begin` and `End`,
and the frame's region ended after the blit. The compose's push block is the README's `Strip`, 48 bytes: the five
shares, the five kinds, the count of barriers and the number of [[filter]] passes.

@details Deeper: Lesson 80's timer, call by call
`QueryTimestampProperties` ([Lesson 80](lesson:80#step-8), Step 8) says how many nanoseconds a tick is and how many of
a timestamp's bits are valid, for the queue the frames run on. A query must be reset before it is written, so `Reset`
comes before the first `Begin` of the frame ([Lesson 80](lesson:80#step-9), Step 9). The framework waited on the
frame's fence before this frame began, so the frame before's queries are written. `Read`
([Lesson 80](lesson:80#step-10), Step 10) at the start of the next frame, before `Reset`, gives each region's
nanoseconds, or nothing for one that was not written. `ValidateTimings` ([Lesson 80](lesson:80#step-11), Step 11) says
whether a number can be a time inside the frame's.
@end

The bars' lengths are this machine's and change from run to run; no check reads one. A bar's colour says only whether
its time was read and was a time: the pass's own colour for kind 1, red for kind 2, dark while there is none (frame 0).
Bar k is 14 rows high from row `12 + 22 k`, starting at x = 16; the ticks stand right of the [[view]], from x = 544, one
lit for each barrier, as the README gives them.

@byhand
Q: A region ended before it begins: its time comes back negative, or 0. What does `ValidateTimings` say?
A: "G-[[buffer]]: not a duration; the query was probably never written": kind 2, and the G-[[buffer]]'s bar is red, 18 of 19 (run a19).
Q: The [[filter]]'s region never ended?
A: Its second timestamp is never written, `Read` gives nothing for it, and its bar is red, 18 of 19 (run a20).
Q: No `Reset`?
A: Stage 4 stops: the layer reports "query not reset" at `vkCmdWriteTimestamp2` (`VUID-vkCmdWriteTimestamp2-None-03864`), ten times before it stops repeating a message, and the run ends with exit code 1 without a capture (run a21).
Q: A time of 40 ms in a frame of 30 ms?
A: "G-[[buffer]]: longer than the frame containing it; suspect a counter wrap": kind 2. No run here produced one: checked with the engine's function alone.
Q: Which x does the 21st tick start at, and when is it lit?
A: 784. It is lit when the graph recorded more than 20 barriers: the spec reads it dark, and reads the 20th, at 772, lit. One barrier too many lights it (run a17); a graph that counts one barrier a pass counts 8, and the 20th is dark (run a23).
Q: A pass that took a thousandth of the frame: how long is its bar?
A: 4 pixels, the least: `0.001 x 480` is under half a pixel, and a bar that could not be seen could not be checked.

**Also required.** `Read` before `Reset`, and not on frame 0, when nothing has been written. The frame's region ended
after the blit, so it holds every pass. No run here changed them: checked only by reading.

**Write** the step `"timer"`, the struct `Strip` with its `static_assert`, and a function that reads the times and
fills the kinds and shares. Add the regions in the frame, the compose's push constants, and in `compose.comp` the
strip's rows as the README gives them.

@nudge
Which region must still be open when the blit is recorded?

@nudge
On frame 0 no frame came before. What do the bars show?

@mine

@seen All five stages pass, 19 of 19: App A is done. Under the picture, five bars, each pass's share of the frame before, and 20 ticks, one for each image barrier the graph recorded.

## Step 15 · App B: the app, its options, and a device for mesh shaders {quick sim=15}

App B starts as App A did. The class, `main`, the options, one step `"device"` and the grey frame are Step 8's, with
another size rule, one more option and one more extension:

```
uint32_t width = 768u, height = 512u, tile = 8u, column = 256u;  // the size RunApps runs App B at
bool refused = height < 256u || height % tile != 0u || width != height + column;  // false
uint32_t side = height, tiles = side / tile;  // the square is 512 a side: 64 tiles of 8 pixels each way
```

**The contract.** The constructor declares `--faults`, a choice of `none` (the default) and `planted`, then App A's
`--samples` and `--passes`. `"device"` returns `InvalidArgument` for a height under 256 or not a multiple of 8, a width
that is not the height plus 256, and App A's bad options. Else it keeps the [[view]]'s side, the height, and makes App
A's device with `VK_EXT_mesh_shader` and its features `meshShader` and `taskShader` added. Each frame is Step 8's grey
frame.

The [[view]] is the height's square, and the column right of it, 256 pixels wide, will hold two maps. The rate image's
tiles are 8 by 8 pixels (Step 19), so the [[view]] must be a whole number of tiles. Mesh shaders are asked for as
[Lesson 90](lesson:90#step-7)'s App A asked for them (Step 7 there); a GPU without them is not chosen.

@details Deeper: why --faults is declared now
Nothing reads `--faults` until Step 17, and it is declared now for a reason. `RunApps` runs App B with
`--faults planted` every time (the spec's `args` line). The framework refuses a command line that holds an option
the app never declared: a bad command line ends the run with exit code 2, before `Setup`
([Lesson 37](lesson:37#step-17), Step 17). The first run that reaches stage 4 is Step 16's. `AddChoiceOption` declares
an option that takes one of a list of words, each standing for a value of an enum, as [Lesson 112](lesson:112#step-7)'s
harbour declared its own in its first step (Step 7 there). Measured on the finished app with the declaration taken out:
the framework logged "unknown option --faults", the app ended with exit code 2, and `RunApps` stopped at stage 4 (run
b17).
@end

**Also required.** The class `Apps::Thrifty`, final, in `Source/Thrifty.hpp` and `Source/Thrifty.cpp` (the README's
names). Without `taskShader`, Lesson 90's App A stopped at stage 4 on a validation error at the pipeline
([Lesson 90](lesson:90#step-5), Step 5, its run a15); no run here left it out.

**Write** `main.cpp`, `Thrifty.hpp` and `Thrifty.cpp`.

@mine

@seen RunApps stops at stage 3: its shader checks are for `gbuffer.task`, which Step 16 writes. Stages 1 and 2 pass: your app builds.

## Step 16 · The courtyard as meshlets: a task shader and a mesh shader {think sim=16}

App B's G-[[buffer]], drawn without a vertex buffer: `gbuffer.task` decides which patches are drawn, `gbuffer.mesh`
makes each kept patch's triangles, and `gbuffer.frag` is App A's. `panel.comp`, new, shows the [[view]]'s albedo for
now.

**The maths, whole.** A patch can be skipped when no part of it is in [[view]]. The [[view]] is the space between six
planes: left, right, top, bottom, near and far. Each plane is four numbers `(a, b, c, d)` with `a x + b y + c z + d` at
or above 0 for a point inside. They are rows of the camera's matrix added or subtracted:

- row 3 plus row 0 for the left, row 3 less row 0 for the right;
- row 3 plus and less row 1 for the top and the bottom;
- row 2 for the near, row 3 less row 2 for the far.

Each is divided by the length of its `(a, b, c)` ([Lesson 85](lesson:85#step-5), Step 5), so the sum is a
distance in metres. The CPU works them out once and puts them in the block.

A patch's bounding sphere has its middle at the corner plus half of each edge, and half its diagonal as radius. The
sphere is wholly outside a plane when the plane's sum at its middle is below minus the radius. A patch is culled when
that holds for any of the six, and kept otherwise ([Lesson 90](lesson:90#step-8), Step 8, tested four sides). The test
is on the safe side: a patch it keeps may still be out of [[view]], and a patch it culls never is in [[view]].

One task workgroup of 64 invocations tests the 48 patches, invocation `p` patch `p`. Invocation 0 sets a shared count
to 0. After a `barrier()` each invocation that keeps its patch takes a slot of the payload with `atomicAdd` on the
count, and writes its patch's number there. After a second `barrier()` the workgroup calls
`EmitMeshTasksEXT(count, 1, 1)`: one mesh workgroup for each kept patch. Mesh workgroup `k` reads its patch's number
from slot `k`. It makes Step 9's grid from the patch's record: `(across + 1)(down + 1)` vertices and two triangles a
piece of the grid, in Step 9's order, so the raster and the rays agree.

Patch 27, a floor patch near the camera, against the bottom plane:

```
glm::vec4 bottom{-0.4206f, 0.7340f, -0.5333f, 2.9272f};  // the bottom plane: row 3 less row 1 of the matrix, over its length
glm::vec3 corner{0.f, 0.f, 4.f}, across{0.f, 0.f, 4.f}, down{4.f, 0.f, 0.f};  // patch 27: the floor under the camera's gaze
glm::vec3 middle = corner + 0.5f * (across + down);  // (2, 0, 6)
float radius = 0.5f * glm::length(across + down);    // 2.828: half the diagonal
float sum = bottom.x * middle.x + bottom.y * middle.y + bottom.z * middle.z + bottom.w;  // -1.114: the middle is below the bottom edge
bool outside = sum < -radius;                        // false: the sphere reaches 1.71 past the plane, so the patch is kept
```

@question -8.387 0.002
**Patch 5.** Its middle is (10, 0, -10), and the right plane is (-0.9608, -0.1291, 0.2453, 3.6743). The plane's sum at
the middle?
@hint
The middle's y is 0, so the plane's second number does not count.
@worked
`-0.9608 x 10 + 0.2453 x -10 + 3.6743 = -9.608 - 2.453 + 3.674 = -8.387`. The radius is 2.828, so the sphere is 5.56 m
outside: culled.
@end

@question 3.354 0.001
**The red wall's sphere.** The wall's edges are 6 m and 3 m long. Its sphere's radius?
@hint
Half the diagonal of a rectangle of 6 by 3.
@worked
`0.5 x sqrt(36 + 9) = 0.5 x 6.708 = 3.354`.
@end

@question 25 0
**A floor patch's vertices.** A floor patch is cut 4 by 4. How many vertices does its mesh workgroup write?
@hint
Grid points, not pieces.
@worked
`5 x 5 = 25`, and `2 x 4 x 4 = 32` triangles: the largest any patch needs, and what the mesh shader declares as
`max_vertices` and `max_primitives`.
@end

**Write** `gbuffer.task` and `gbuffer.mesh` as the README declares them (the block with its six planes, the patches'
records at binding 10, the mesh shader's outputs the inputs of `gbuffer.frag`). Their edge cases:

- invocations 48 to 63 test nothing;
- the count is set to 0 by one invocation, before a `barrier()`;
- `EmitMeshTasksEXT` after a second `barrier()`;
- `SetMeshOutputsEXT` of the patch's own counts, not the largest;
- a mesh workgroup of 32 invocations writes 25 vertices, so each invocation writes every vertex whose number is its
  own plus a multiple of 32.

The array of patches needs a name other than `patch`: GLSL keeps that word for itself.

**The contract.** In C++, `Setup` gains `"shaders"` before the device (`LoadShaderCode` of the task and the mesh
shader), and `"scene"`, `"images"`, `"sets"` and `"pipelines"` after it. `"device"` asks for `maintenance4` when
`NeedsMaintenance4` of either code says so, and logs `maintenance4 on` or `off`. `"scene"` builds App A's mesh, bottom
level, top level and records (Step 9). It adds a record for each patch as the README lays it out, 80 bytes (its
corner, its edges with their cuts, its normal with the [[surface]], its sphere). It makes the block too, 208 bytes:
App A's fields, `faults`, and the six planes. The G-[[buffer]]'s pipeline is the task, mesh and fragment stages; each
frame draws it with `vkCmdDrawMeshTasksEXT` of one task workgroup, takes the G-[[buffer]] to `GENERAL`, and runs the
panel and the blit.

`QueryMeshSupport`
([Lesson 89](lesson:89#step-7), Step 7) is asked for 25 vertices and 32 triangles before the pipeline is made, and
`ValidateMeshStages` for the three stages. App B has no graph: its barriers are written by hand, one image barrier at a
time.

@details Deeper: why maintenance4
glslangValidator here writes a local size as `LocalSizeId` (`renders/rounding.out`), which needs `maintenance4`
([Lesson 89](lesson:89#step-10), Step 10). The code is read before the device is made, and App B's log says
`maintenance4 on` (`renders/faults.out`): the app's own compiled code needs it too. Never asked for, Lesson 90's App A
stopped at stage 4 on a validation error at each shader's module ([Lesson 90](lesson:90#step-5), Step 5, its run a20).
@end

@byhand
Q: The task shader tests the patch's middle alone, `sum < 0`?
A: Eight patches whose middles are outside the [[view]] but whose spheres reach into it are culled: 3, 16, 18, 19, 22, 26, 27 and 28. Step 17's check finds them missing, and the two checks that read patches 27 and 22 fail, 15 of 17 (run b03).
Q: How far past the bottom plane does patch 27's sphere reach?
A: 1.71 m: the middle is 1.114 below, the radius 2.828.
Q: No test at all: every patch kept?
A: The picture is the same, since a patch out of [[view]] is clipped away; only Step 17's check sees it: patch 5 kept though culled, 16 of 17 (run b15).
Q: The mesh shader's second triangle (b, c, d), not (a, c, d)?
A: A corner of every piece of the grid is left open: holes let the sky through the floor, 0.6964 for 0.6602, 10 of 17 (run b01).
Q: `SetMeshOutputsEXT` given half the triangles?
A: Half of every patch is not drawn, 10 of 17 (run b02).
Q: No `EmitMeshTasksEXT`? The slot taken by reading the count and adding 1 by hand?
A: Stage 3 stops, for each: "OpEmitMeshTasksEXT does not appear in the compiled shader" (run b13) and "OpAtomicIAdd does not appear in the compiled shader" (run b14). Two invocations that read the same count take the same slot.
Q: The count set to 0 with no `barrier()` after it?
A: An invocation may add to the count before it is set. Lesson 90's App A measured it, the count set by another invocation than the first: a crash, exit code -1073741819, in four of five runs ([Lesson 90](lesson:90#step-5), Step 5, its run a10). No run here changed it.

@nudge
The sum at the middle is -1.1 and the radius 2.8. Is any part of the sphere on the plane's inner side?

@nudge
A mesh workgroup has 32 invocations and 25 vertices to write. Which vertices does invocation 3 write? And for a patch of
6 vertices, invocation 7?

@mine

@seen Every stage runs. The [[view]] shows the courtyard's albedo, every patch drawn by its mesh workgroup, the sky dark for now; the column on the right is empty. 1 of 17, by accident: the far red wall is even, being flat and unlit.

## Step 17 · The check, frame by frame {think sim=17}

The task shader's decisions, checked. It also writes each kept patch's number into a list the CPU can read. A frame
later the CPU counts how many times each patch is in the list and compares that with its own test of every patch. A
verdict each, drawn on a map by `panel.comp`. And Step 15's option gets its job: `--faults planted` makes the task
shader leave out patch 41, keep patch 35 and keep patch 22 twice. The CPU's test of patch 27 on the bottom plane:

```
double step = std::ldexp(1.0, -24);  // u, 2^-24: half the gap between two floats just above 1
double terms[5]{-0.4206 * 2.0, 0.7340 * 0.0, -0.5333 * 6.0, 2.9272, 2.8284};  // patch 27 and the bottom plane: three products, w, the radius
double margin = 0.0, sizes = 0.0;
for (double term : terms) { margin += term; sizes += std::fabs(term); }  // margin 1.715, sizes 9.797
double band = 10.0 * step * sizes;                   // 0.0000058: as far as the shader's float sum may be off
bool culled = margin < -band, sure = margin > band;  // false and true: kept, and no float can say otherwise
```

**The contract.** The list is a host-visible storage buffer, binding 11: a count, three words of padding, and 64
slots. Each frame sets the count to 0 with `vkCmdFillBuffer` before the G-[[buffer]] pass, with a barrier from the
transfer to the task shader. After the pass it records a host-read barrier from the task shader's writes. The task
shader takes a slot of the list for each patch it keeps, with `atomicAdd` on the list's count, and writes the patch's
number there if the slot is under 64. At the start of each frame but the first, the CPU reads the list of the frame
before and counts each patch's times. For each patch it works out a reference over the six planes as the trace does:
culled if any margin is below minus its band, kept if every margin is above its band, else either. The verdict is the
README's table: twice or more, kept twice; kept by the reference and 0 times, missing; culled by the reference and
once, kept though culled; else the [[reference]]'s own answer. The verdicts go to a buffer at binding 12, and the
README's line is logged: `frame N's list: S slots; the reference: K keep, C cull, E either;` and the faults found, or
`no fault`.

The GPU decides and the CPU checks, as [Lesson 112](lesson:112#step-10)'s harbour (Step 10 there): not whether each
patch is in the list, but how many times. Kept twice is a fault too: two mesh workgroups draw the same patch.

The reference uses the same `float` planes and spheres the shader has, in `double`. The shader's own sum is three
products and three additions in `float`, and it declares no rounding mode (`renders/rounding.out`: its only execution
mode is its local size). So each of the six may be off by a whole float step, at most 2 u of its result, with u =
2^-24 ([Lesson 53](lesson:53#step-4), Step 4). That gives 2 u of each product and 2 u of a partial sum for each
addition, together at most 8 u times the sum of the terms' sizes. The band is 10 u times that sum, on the safe side.
Where the `double` margin is within the band of 0, the shader's `float` may decide either way, and either is right:
the third answer of [Lesson 112](lesson:112#step-11)'s reference (Step 11 there). Here no patch falls in a band: 33
keep, 15 cull, 0 either.

The list a frame wrote is read after the framework has waited on that frame's fence, and the host-read barrier makes the
task shader's writes visible to the CPU by then.

The picture cannot show the three faults. Patch 41 is the tall box's back face, hidden by its front. Patch 35
is behind the camera: kept, its triangles are clipped away. Patch 22 drawn twice: the second draw's fragments fail the
depth test `LESS` at the same depth. With and without the faults the [[view]] is the same, pixel for pixel, 0 of 262,144
differing (`renders/faults.out`); only the check sees them.

@byhand
Q: With the faults planted, how many slots does a frame's list take?
A: 34: the 33 kept, less patch 41, plus patch 35, plus patch 22's second. The log: `frame 1's list: 34 slots` and "patch 22 kept twice; patch 35 kept though culled; patch 41 missing;" (`renders/faults.out`).
Q: The check asks whether a patch is in the list, not how many times?
A: Patch 22, kept twice, is not found: 16 of 17 (run b04).
Q: The count never set back to 0?
A: Frame 1's list still holds frame 0's entries. Two frames ask for 68 slots, and the task shader writes only the 64 below the limit. Patches 0, 27 and 35 come out kept twice, 14 of 17 (run b05).
Q: The check never asks whether a patch the reference keeps is missing?
A: Patch 41, left out, is shown as kept: 16 of 17 (run b16).
Q: No barrier between the fill and the task shader?
A: {os|Every check passes, and the layer says nothing (run b06, Step 6). Vulkan orders a transfer and a later shader access only with a dependency: the rule is checked only by reading it.|Stage 4: the layer reports a `WRITE_AFTER_WRITE` hazard, the task shader writing the list that `vkCmdFillBuffer` wrote (run b06, Step 6). Vulkan orders a transfer and a later shader access only with a dependency. The Windows recording's layer, 1.4.357, said nothing.}
Q: The band left out: culled when the margin is below 0, kept otherwise?
A: Nothing changes in this picture, since no patch lies in a band. On another camera a patch could, and the check would then call a right decision a fault. Checked only by reading.
Q: A band of 5 u?
A: It would promise more than a GPU must keep: without a declared rounding mode each multiply and add may round up or down, 2 u of its result, not u (Lesson 53, Step 4). Checked only by reading.

**Also required.** The faults only when the option says `planted`: the block's `faults` is 1 then, and the task shader
reads it. The list read with `Invalidate` first, and the count taken as at most 64. Checked only by reading.

**Write** the list and the verdicts' buffers, bindings 11 and 12, a function that checks the list, and the fill and
its two barriers in the frame. In `gbuffer.task`, the list and the three faults; in `panel.comp`, the verdict map
as the README describes it.

@details Need a reminder? std::ldexp
`std::ldexp(x, n)` is `x` times 2 to the power `n`, exactly: `std::ldexp(1.0, -24)` is 2^-24.
@end

@nudge
A patch is in the list twice and the reference says culled. Which verdict comes first in the README's table?

@nudge
Which frame's list does frame 1 read, and why not its own?

@mine

@seen The verdict map appears: the floor's patches green where the task shader kept them and slate where it culled them, patch 22 magenta, 35 yellow, and among the twelve below, patch 41 red. 7 of 17: the six verdicts, and the far wall's evenness.

## Step 18 · The light, with App A's bounce and filter {think sim=18}

App B lights its [[view]]. App A's `bounce.comp` and `filter.comp` run unchanged; then one triangle over the [[view]],
whose fragment shader does App A's compose with the sun's ray query asked on the spot. `light.vert` and `light.frag` are
new and carry nothing App A's shaders did not have. The floor in the sun before the bounce is added, and the triangle:

```
glm::vec3 floorAlbedo{0.58f, 0.56f, 0.52f}, sunLight{1.8f, 1.7f, 1.5f};  // the floor, and the README's kSun
float cosine = 0.595f;                                    // the floor's, where the fragment shader's own query meets nothing
glm::vec3 lit = floorAlbedo * (sunLight * cosine);        // (0.621, 0.566, 0.464), before the bounce is added
glm::vec3 shown = glm::pow(lit / (1.f + lit), glm::vec3{1.f / 2.2f});  // (0.647, 0.630, 0.593): what Show makes of it
glm::vec2 corners[3]{{-1.f, -1.f}, {3.f, -1.f}, {-1.f, 3.f}};  // light.vert's one triangle: it covers the -1 to 1 square
// the triangle's edge from (3, -1) to (-1, 3) passes through (1, 1): the square's far corner is on it
```

**The contract.** The bounce, ping and pong (`R16G16B16A16_SFLOAT`, storage) and the lit [[view]] (`R8G8B8A8_UNORM`, a
colour attachment and a storage image) are new, with App A's pairs as set 1. Each frame, after the G-[[buffer]]:

- the three images from `UNDEFINED` to `GENERAL`;
- the bounce dispatched;
- for each [[filter]] pass a barrier from the compute shader's writes to its reads, then App A's pair, push constants
  and dispatch;
- a barrier from the compute shader's writes to the fragment shader's reads;
- the lit [[view]] rendered with `vkCmdDraw` of 3 vertices, sets 0 and the pair whose source is the [[filter]]'s result;
- the lit [[view]] to `GENERAL`;
- the panel showing it.

`light.frag` works out everything at one point, a function `ShadingPoint()` that returns `gl_FragCoord.xy` for now. It
reads the G-[[buffer]] at `ivec2(point)`. It writes the sky where w is below 0, else `Show` of the albedo
times (`kSun` times the sunlight plus the filtered bounce), the sunlight being Step 11's, ray query and all.

@details Deeper: the copied shaders, the fragment shader's query, the triangle
App A's `bounce.comp` and `filter.comp` have the same bindings here (0, 1, 2, 4, 5, 7, and set 1), so the files are
copied as they are. The fragment shader asks its ray query as [Lesson 125](lesson:125#step-11)'s App A did (Step 11
there): the stage that shades asks, and no sunlight image is needed. The triangle is [Lesson 102](lesson:102#step-11)'s
(Step 11 there): three corners from `gl_VertexIndex`, no vertex buffer. `Show` is the README's: `x / (1 + x)` to the
power 1 / 2.2.
@end

Step 19 moves that one point to the middle of a fragment area, and every colour must follow it.

@byhand
Q: The light without its ray query?
A: The tall box's shadow on the floor is gone: 16 of 17 (run b11).
Q: No barrier between the compute passes and the light?
A: Stage 4 stops: the layer reports `READ_AFTER_WRITE` hazards at the fragment shader's reads, 6 errors in the run (run b12).
Q: The shadowed white wall is 0.2976 in App A. What is it here after this step?
A: 0.2976, App A's value to the last digit: the same shaders, the same numbers. Step 19's grain makes it 0.2959 (`renders/means.out`).
Q: The triangle's corners (3, -1) and (-1, 3): where does the edge between them pass?
A: Through (1, 1), its middle: the [[view]]'s far corner lies on it, so the triangle just covers the -1 to 1 square.

**Also required.** The G-[[buffer]] read at `ivec2(point)`, not at the fragment's own pixel. It is the same pixel in
this step, so no run here tells them apart: checked only by reading, and by Step 19's runs.

**Write** the four images, the pairs, the light's pipeline, the frame's new passes and barriers, `light.vert`,
`light.frag`, and the panel's read of the lit [[view]].

@nudge
Which stage reads the [[filter]]'s result now, and which stage wrote it?

@nudge
The lit [[view]] is a colour attachment in one pass and read by a compute shader in the next. Which layout does each
want?

@mine

@seen The [[view]] is lit: the shadows asked by the fragment shader's own ray queries, App A's filtered bounce in them. 11 of 17. Every pixel is shaded on its own, with no grain yet, so the rate checks wait; the far wall's two checks pass, since with no grain a pixel at full rate is what 2 by 2 gives there.

## Step 19 · The rates, decided and emulated {think sim=19}

The rates. `rates.comp`, new, decides a rate for each 8 by 8 tile of the [[view]] and writes it into the rate image.
`light.frag` emulates the rates, and gives every [[surface]] a fine grain so each rate shows. The panel draws the
rate map.

**The maths, whole.** Far away a 2 by 2 area of pixels is a small piece of the courtyard, and the light changes little
across it: shading it once is safe. At an edge two [[surfaces]] meet within one tile, and shaded coarsely it would show
stair-steps. So a tile whose 64 pixels hold more than one [[surface]] (the position's w, the sky's -1 included) is
shaded at full rate. A tile of one [[surface]] goes by its nearest point's distance from the eye: under 8 m at full
rate, under 11 m 2 by 1, further 2 by 2. A tile of sky is 2 by 2.

The rate image is `R8_UINT`, one texel a tile. It holds Vulkan's own code, `(log2(width) << 2) | log2(height)`: 0 for 1
by 1, 4 for 2 by 1, 5 for 2 by 2 ([Lesson 102](lesson:102#step-10), Steps 1 and 10). It is the code the GPU's path reads
(Step 20).

The emulation, as [Lesson 102](lesson:102#step-12)'s App A (Step 12 there): a pixel reads its tile's code at
`ivec2(gl_FragCoord.xy) / 8`. The area's width is 1 shifted by bits 2 and 3 of the code, its height 1 shifted by bits 0
and 1. The areas are laid from the [[view]]'s corner, and the pixel shades at the middle of the one it falls in,
`(floor(gl_FragCoord.xy / size) + 0.5) x size`. Every pixel of an area then gets the colour worked out at one point. The
emulation saves no work, but its picture is the one the GPU's path makes.

The grain is finer than any area: `0.5 (sin(pi mod(x, 2)) + sin(pi mod(y, 2)))`, Lesson 102's. At a pixel's centre each
sine is +1 or -1; on a whole number it is 0. The middle of an area 2 wide is a whole number across. So 1 by 1 keeps the
grain, 2 by 1 the rows' half of it, and 2 by 2 loses it all. The albedo is multiplied by 1 plus a quarter of the
grain.

Tile (10, 16), on the red wall, and pixel (81, 128) in it:

```
float nearest = 9.724f;  // tile (10, 16): the red wall alone, its nearest point 9.72 m from the eye
bool edge = false;       // one surface in all 64 of its pixels
uint32_t rate = edge || nearest < 8.f ? 0u : nearest < 11.f ? 1u << 2u : (1u << 2u) | 1u;  // 4: 2 by 1
glm::vec2 area{float(1u << ((rate >> 2u) & 3u)), float(1u << (rate & 3u))};  // (2, 1): bits 2 and 3 the width, bits 0 and 1 the height
glm::vec2 centre{81.5f, 128.5f};                                 // gl_FragCoord of pixel (81, 128), which is in that tile
glm::vec2 shadedAt = (glm::floor(centre / area) + 0.5f) * area;  // (81, 128.5): the middle of its 2 by 1 area
float grain = 0.5f * (std::sin(kPi * std::fmod(shadedAt.x, 2.f)) + std::sin(kPi * std::fmod(shadedAt.y, 2.f)));  // 0.5: the rows' half
```

@question 5 0
**The code.** Vulkan's code for 2 by 2?
@hint
`log2(2)` is 1, for the width and for the height.
@worked
`(1 << 2) | 1 = 5`.
@end

@question 1 0
**The near floor.** Pixel (320, 440) is on the floor 6 m from the eye, at full rate. The grain at its shading point?
@hint
At full rate the point is the pixel's centre, (320.5, 440.5).
@worked
`mod(320.5, 2) = 0.5` and `mod(440.5, 2) = 0.5`; `sin(pi / 2) = 1` for both: `0.5 x (1 + 1) = 1`. The pixel to its right
gets 0, and the one below it too: a checkerboard of 1, 0 and -1.
@end

@question 0 0
**The far wall.** Pixel (193, 121) is on the red wall 11.4 m away, in a 2 by 2 tile. The grain at its shading point?
@hint
Where is the middle of the 2 by 2 area that holds (193.5, 121.5)?
@worked
`floor(193.5 / 2) = 96` and `floor(121.5 / 2) = 60`: the middle is `(96.5 x 2, 60.5 x 2) = (193, 121)`, whole numbers
both, and both sines are 0. At full rate the same pixel's grain would be -1.
@end

@question 1.125 0
**The trace's pixel.** By what is the albedo multiplied at pixel (81, 128)?
@hint
Its grain is 0.5.
@worked
`1 + 0.25 x 0.5 = 1.125`. Every pixel of that row of the wall gets it, and the row below `1 - 0.125`: at 2 by 1 the wall
is striped along its rows.
@end

**Write** `rates.comp` as the README declares it, one invocation a tile, and in `light.frag` the rate image at binding
6, `ShadingPoint()` as the emulation, and the grain. Their edge cases:

- an invocation past the last tile returns;
- a pixel past the [[view]]'s edge is not read;
- a tile is mixed when any pixel's w differs from its first pixel's;
- the sky's pixels do not count for the nearest distance;
- the width comes from bits 2 and 3, the height from bits 0 and 1.

In C++: the rate image, its transition from `UNDEFINED` to `GENERAL` with the bounce's images, the pipeline and the
dispatch.

**The contract.** `"device"` also requires `shaderStorageImageExtendedFormats` (the rate image is `r8ui`). Each frame
`rates.comp` writes the rate image, `VK_FORMAT_R8_UINT`, one texel a tile, before the bounce, and the panel draws the
rate map as the README describes it. The barrier before the light already covers that write.

@byhand
Q: A tile where the two walls meet, 12.3 m away: which rate?
A: Full rate, code 0: it holds two [[surfaces]]. Without the edge test it is 2 by 2, and "An edge is shaded at full rate" fails, 16 of 17 (run b07).
Q: The width and the height read from the wrong bits?
A: A 2 by 1 tile is shaded 1 by 2: the trace's pixel shades at (81.5, 129) and its grain is -0.5, the columns' half, not 0.5. "Further, two pixels across share one shading (2 x 1)" fails, 16 of 17 (run b08).
Q: Every pixel shaded at its own centre?
A: The rate image is ignored: the far wall keeps its grain, 14 of 17 (run b09).
Q: Shaded at the area's corner, `floor(p / size) x size`?
A: A 1 by 1 area's corner is a whole number both ways, and the grain there is 0: the near floor loses its grain, 14 of 17 (run b10).
Q: App A shows the floor at pixel (256, 316) as the byte 89. And App B?
A: 93: its tile is 2 by 1 and the grain at its shading point 0.5, so the albedo, and with it the light before `Show`, is 1.125 times App A's.
Q: How many tiles, and how many workgroups of 8 by 8 decide them?
A: 64 by 64 tiles, 4,096, in 8 by 8 workgroups.

@nudge
`mixed` compares every pixel with the tile's first. What does the first pixel hold when the tile is all sky?

@nudge
A pixel at x = 81 in a 2-wide area: which x does the area start at, and where is its middle?

@mine

@seen All five stages pass, 17 of 17: App B is done on this machine. The rate map shows the edges and the near floor light grey, the middle distance orange, the far walls and the sky purple; the near floor is finely grained, the far walls smooth, and where the rates are coarse a shadow's edge shows small steps.

## Step 20 · The rates, applied by the GPU {think sim=20}

The GPU's path. A new option, `--vrs auto` (the default) or `--vrs emulate`. On a device that offers
`VK_KHR_fragment_shading_rate` with `attachmentFragmentShadingRate` and takes rate images of 8 by 8 texels, `--vrs auto`
lets the GPU apply the rate image. The app logs which path it took. On this machine the log says "rates: emulated in the
fragment shader", and the picture is Step 19's: **this step's GPU path was not run here.** The choice:

```
bool offered = false, feature = false;         // written in from renders/faults.out: lavapipe offers no VK_KHR_fragment_shading_rate
VkExtent2D smallest{8u, 8u}, largest{8u, 8u};  // a rate image's texel sizes on the learner's GPU (Lesson 102, Step 5)
bool fits = smallest.width <= 8u && 8u <= largest.width && smallest.height <= 8u && 8u <= largest.height;  // true
bool byTheGpu = offered && feature && fits;    // false here: the fragment shader emulates the rates
VkFragmentShadingRateCombinerOpKHR combine[2]{VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR, VK_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE_KHR};  // the pipeline's rate kept, then the rate image's in its place
```

**The contract.** `"device"` asks for the extension with `OptionalExtension` and for the feature with `Optional`.
`Setup` gains `"rates"` after the device. It decides as the trace does from `Features()` and the GPU's
`minFragmentShadingRateAttachmentTexelSize` and `maxFragmentShadingRateAttachmentTexelSize`. It logs the README's line:
`rates: applied by the GPU (VK_KHR_fragment_shading_rate), tiles of 8 x 8`, or
`rates: emulated in the fragment shader (WHY)`. On the GPU's path:

- the rate image also has the usage `VK_IMAGE_USAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR`;
- the light's pipeline is made with the rate state 1 by 1 and `combine`, the flag
  `VK_PIPELINE_CREATE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR`;
- `light.frag` is compiled with the define `DEVICE_RATES`, under which `ShadingPoint()` returns `gl_FragCoord.xy`;
- each frame takes the rate image to `VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR` before the light,
  names it in the rendering with a `VkRenderingFragmentShadingRateAttachmentInfoKHR` of 8 by 8 texels, and takes it
  back to `GENERAL` for the panel.

@details Deeper: the combiners, and why the same checks judge both paths
The extension and the feature are optional, as in [Lesson 102](lesson:102#step-13)'s App A (Step 13 there): the device
is made without them where they are missing, and `Features()` says afterwards whether it has them. The pipeline's own
rate is 1 by 1; the first combiner keeps it, and the second replaces it by the rate image's, so the rate image's rate is
the one used.

The same checks judge both paths. On the GPU's path the shader runs once for each fragment area. There "the x and y
components of FragCoord reflect the location of the center of the fragment" (Lesson 102, Step 5): the emulation's point.
Only rates every GPU with the extension must offer are used. "Implementations must support at least the following
shading rates", and 1 by 1, 2 by 1 and 2 by 2 are among them (Lesson 102, Step 5). So none is changed into another. The
specification does not say where a GPU starts its areas. But each checked pixel is in a tile of one [[surface]], and the
areas left, right, above and below of it have the same colour, so the GPU's own start cannot change it.
@end

@byhand
Q: What does the app log here, and why?
A: "rates: emulated in the fragment shader (VK_KHR_fragment_shading_rate not offered)" (`renders/faults.out`): lavapipe has no such extension. Every check passes, 17 of 17.
Q: `--vrs emulate` on a GPU that has the extension?
A: The emulation, and the log gives "--vrs emulate" as the reason. Not run here: no GPU here offers the extension.
Q: The rate image without the attachment usage, read in `GENERAL`, or the pipeline without its flag, on the GPU's path?
A: The specification's rules name each: `VUID-VkRenderingFragmentShadingRateAttachmentInfoKHR-imageView-06148` (the usage), `-06147` (the layout) and `VUID-vkCmdDraw-imageView-06183` (the flag), which Lesson 102, Step 5 quotes. Not run here: checked only by reading.
Q: Does `light.frag` compile with `DEVICE_RATES`?
A: Yes, and it passes `spirv-val`: "154b light.frag with DEVICE_RATES: compiled, spirv-val ok" (`renders/shaders.out`). It was not run.
Q: A GPU whose smallest rate image texel is 16 by 16?
A: `fits` is false: the app emulates, and logs "its rate image texels cannot be 8 x 8" as the reason. Not run here.

**Also required.** The option's name and its two words, `vrs` with `auto` and `emulate`, the README's. Checked only by
reading.

**Write** the option, the step `"rates"`, the rate image's usage, the pipeline's rate state and flag, the frame's two
transitions and the attachment info, and `light.frag`'s two forms of `ShadingPoint()`.

@nudge
`Optional` asked for a feature. Where do you find out whether the device got it?

@nudge
Two combiners: which pair of rates does each combine, and which result do you want to win?

@mine

@seen The same as after Step 19, 17 of 17. Lavapipe offers no `VK_KHR_fragment_shading_rate`, so the app takes the emulation and logs "rates: emulated in the fragment shader (VK_KHR_fragment_shading_rate not offered)" (`renders/faults.out`).

# Run it

## Step 21 · Run it {quick}

```
RunApps.bat 154
```

**Done when** both apps pass all five stages: App A 19 of 19, App B 17 of 17. The [[reference]] apps, run here through
`RunApps.bat` with the course's [[reference]] framework in place of yours, on lavapipe:

@terminal sim/final_a.txt

@terminal sim/final_b.txt

On your RX 9070 XT App B's log should say "rates: applied by the GPU (VK_KHR_fragment_shading_rate), tiles of 8 x 8",
with the same checks passing: that run was not made here. `--vrs emulate` runs the emulation there too, to compare the
two pictures. The times in App A's log and on its bars differ from device to device and from run to run; no check
reads one.

@box At work
This is the shape of a hybrid real-time renderer: rasterized primary visibility into a G-[[buffer]], ray queries where
rays pay (shadows, one bounce), a denoiser for what rays leave noisy. It is all scheduled by a render graph and timed
every frame. Then the economies: mesh shaders that cull before anything is drawn, and shading at a lower rate
where the eye will not see it. What this capstone leaves out, earlier lessons taught:

- reservoirs reused across pixels and frames (Lessons 148 and 150);
- history reprojected as the camera [[moves]] (Lessons 147 and 152);
- a learned denoiser running on matrix hardware (Lesson 153).
@end

# Where this shows up next

- This is the course's last lesson: both apps are built from parts you wrote, and nothing new comes after it. The maths
  days and the review that close Part 6 are on the map.
