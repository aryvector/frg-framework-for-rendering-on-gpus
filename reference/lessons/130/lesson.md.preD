lesson: 130
title: Traced reflections
emoji: 🪞
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two apps, each run.

# Warm-up

One fixit from Lesson 129, about ten minutes. A colleague's check says a scene may reach 4,096 before the shadow-ray
offset swallows a 0.1 contact shadow. Before you open a hint, say how far 256 float steps move a coordinate just under
4,096.

@fixit 129a

# Before you start

@outcome
Two apps of yours on your framework, and `RunApps` checks both. App A, **mirror balls**: chrome, gold, copper and black
glass balls over a polished checkerboard, drawn by a ray tracing [[pipeline]]. Every [[surface]] a ray meets sends a
second ray in the mirror direction and shows what it meets, as much of it as **Schlick's Fresnel** says, and the balls
show each other, up to four mirror rays deep. App B, **neon**: eight neon bars at night over a wet floor of four
strips, from glassy to rough. Each floor pixel sends 64 rays into its strip's **microfacet lobe**, and the bars'
[[reflections]] run down the floor, sharp on the glassy strip and smeared on the rough. Measured first, on the course's
GPU, with a program in plain Vulkan: one [[reflection]] ray from a polished floor, and what each mistake in it does.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A second ray, in the mirror direction {background}

Lesson 129's second ray went towards a light and asked only whether anything was in the way. A [[reflection]] ray asks
what is there. Part 1 measures one, with a program in plain Vulkan (`renders/measure130.cpp`) and one compute shader
with ray queries (`renders/part1/shader.comp`): it traces the camera's ray from (0, -2.4, 0.6) towards (0, 0, -0.4), a
60-degree [[view]], z up; where it meets the floor, custom index 0, it traces a second ray in the mirror direction and
colours the floor by what that ray meets: the arrow's head or shaft, the sky, or, if it meets the floor, the floor's own
dark grey, 0.1. Your two apps (Step 5) do the same with a ray tracing [[pipeline]], where a hit shader traces the second
ray itself.

@figure mirror

GLSL's `reflect(d, n)` is `d - 2 dot(d, n) n`: the part of the incoming direction along the normal turned round, the
rest kept. The ray leaves from Lesson 129's offset origin of the hit point, ported to GLSL, with `tmin` 0. Both queries
go through one function, which reads the committed hit's distance, custom index and geometry index only after
`rayQueryGetIntersectionTypeEXT` has said there is one.

## Step 2 · How much of it shows: Schlick's Fresnel {background}

A polished [[surface]] [[reflects]] little of what is in front of it when seen from above, and nearly all of it at a grazing
angle. Lesson 38 used Schlick's approximation for that share: `F = F0 + (1 - F0) * pow(1 - cos(angle), 5)`. Here `F0`
is 0.3 and the angle is between the floor's normal and the way back to the camera, `dot(-dir, n)`; the pixel is the
floor's 0.1 grey blended toward what the [[reflection]] ray saw, by `F`.

@figure fresnel

## Step 3 · Measured: the frame as Part 1's shader writes it {background}

The floor, a square 6 wide at z -0.6; Lesson 114's arrow, here two geometries, head and shaft, scaled by 2 and stood upright, its object y
the world's z, its lowest point 0.1 above the floor, and stored first in the top level, so that its place there, 0, is
not its custom index, 1 (case 6 of Step 4 shows what that order is for); 128 by 128
(`renders/measure130.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`, and what the layer
said in words would be in `renders/words.out`, empty here). It listens to the validation layer, version 1.4.357, on
lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318), for errors only, and its messenger lets every call go on to the
driver (`renders/make.out`, its last two lines). For the frame as written it printed:

@terminal renders/make.out 1-5

@image 130-right.png The frame, twice as large: the arrow, and its [[reflection]] in the floor below it.

At (54, 87) the floor shows the arrow's head at (89, 33, 33): the floor's 0.1 and the head's red mixed by an F of 0.31,
looking down there. At (70, 46), far off, the floor shows the sky at (68, 75, 95). No floor pixel saw the floor.

## Step 4 · Measured: four mistakes, one of them a crash {background}

@terminal renders/make.out 6-23

@image 130-wrong.png,130-surface.png Left: reflect(-dir, n). Right: the [[reflection]] ray from the hit point, tmin 0.

`reflect(-dir, n)` mirrors the way back to the camera instead of the way in: every [[reflection]] ray went down into the
floor, and 9,890 floor pixels showed the floor's own grey. From the hit point with `tmin` 0, 4,409 floor pixels met the
floor they started on, scattered over the whole floor, and the arrow's [[reflection]] broke up. A constant reflectance of 0.3
in place of Fresnel left the near floor nearly as it was, (87, 33, 33) at (54, 87), and dimmed the far floor from (68,
75, 95) to (52, 56, 68). The validation layer, 1.4.357, said nothing of any of them.

@image 130-flat.png A constant reflectance: the far floor darker.

Reading a committed hit's distance, custom index and geometry index when there was none killed the process, in each
of five runs. The
SPIR-V extension says it plainly of each of those reads: "behavior is undefined if there is no current committed
intersection" (`SPV_KHR_ray_query`). Here it was a crash; elsewhere it may be garbage, or nothing.

Then the [[instance]]'s own index, which changes the frame, and what changed nothing on it, against the frame as
written:

@terminal renders/make.out 24-59

The [[instance]]'s own index for its custom index drew the arrow as floor and the floor as arrow, with the arrow stored
first; stored floor first it would have passed. Both queries ended at their first hit, the [[reflection]] ray started at
the hit point with `tmin` 0.001 instead of the offset origin, the floor-sees-floor colour changed, and the two guards,
the sky's clamp and the cosine kept at 0 or more: not one pixel changed.

What each of those means. With the arrow stored first, its place in the top level is 0 and the floor's 1, the other
way from their custom indices: a shader that reads the place draws them the wrong way round (case 6); stored floor
first, the same shader would pass (case 7). Both queries ended at their first hit and drew the same frame, since this
GPU found the closest hit first, in either order of the [[instances]]; another GPU may not. A start at the hit point with
`tmin` 0.001 drew the same frame pixel for pixel: every coordinate of this floor is small, and 0.001 is many float steps
there ([Lesson 129](lesson:129) measured where it is not). And three parts of the shader change nothing here: the
floor's own grey for a [[reflection]] that meets the floor, since none does; the sky's clamp, since a direction of length
1 needs none; and the cosine kept at 0 or more, since the camera is above the floor.

## Step 5 · Two apps: mirror balls, and neon on a wet floor {background}

Steps 1 to 4 traced one [[reflection]] ray with a query from a compute shader. Your two apps trace them with a ray
tracing [[pipeline]], where the [[reflection]] ray is traced by the hit shader that needs it: the shader that runs when a
ray hits a mirror sends the mirror ray itself, and what that ray meets runs a hit shader of its own, which may send
another. Both apps build their acceleration structures with Lesson 118's `BuildBottomLevel` and `BuildTopLevel`.

**App A, mirror balls.** Four balls over a polished checkerboard: chrome, gold, copper and black glass. Every [[surface]]
a ray meets sends a ray in the mirror direction, `reflect(dir, n)` as in Step 1, and shows what it meets, as much of it
as Schlick's Fresnel says (Step 2): the floor with F0 = 0.04, as polished stone; the metals with F0 a colour, which tints
what they reflect; the black glass with 0.04 and nothing of its own, so that it is black square on and bright at its
edge. A mirror ray that meets a ball sends another, so the balls show each other, again and again: each ray carries its
depth, and at `--bounces`, 4, the next hit sends no more. The [[pipeline]] has four shaders and a binding table laid out
with [Lesson 123](lesson:123)'s functions; the hit record each [[instance]]'s rays run is chosen by its binding table
offset, the floor's 0 and the balls' 1. Fresnel is [Lesson 38](lesson:38)'s.

@figure bounces

**App B, neon.** Eight neon bars stand at night over a wet floor of four strips, glassy on the left and rough on the
right. A rough [[surface]] has no single mirror direction: it is made of tiny facets, each a mirror turned a little its
own way, [Lesson 39](lesson:39)'s microfacets. So each floor pixel sends 64 rays, each mirrored in a facet drawn from
GGX's distribution for its strip's roughness, and averages what they see, each weighted by Lesson 39's BRDF over the
chance of drawing it. The bars' [[reflections]] run down the floor towards you: sharp on the glassy strip, smeared on the
rough. Each strip is a geometry of its own in the floor's bottom level, and keeps its roughness and F0 in its own hit
record, after the record's handle; the camera's rays and the lobe rays are two ray types, with records of their own.
The records are planned with [Lesson 124](lesson:124)'s `PlanHitRecords`.

@figure records

@image 130-reference-a.png,130-reference-b.png The two finished apps, as `RunApps` captures them, each 640 by 360.

In App A, look at the chrome ball: the sky and the sun, the checkerboard curving round it, and the gold, copper and
black glass balls, each a mirror too, with its own small [[reflections]]: rays three and four deep. And the floor fading
into the sky far off, where it is seen at a grazing angle and Fresnel makes it nearly a mirror. In App B,
look at the second strip from the right: each bar's [[reflection]] is a soft column, wider than the bar, and grainy, since
64 rays a pixel are a sample of the lobe, not all of it.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; what
was said is in `renders/appvariants.out`, every line but the paragraphs under each failed check; the validation layer
is 1.4.357, on lavapipe, a software GPU). A run named a.. changes
App A, b.. App B; the lesson is the one whose topic the mistake gets wrong: this one's (130), or an older one the apps
use (38 and 123 in App A, 39 and 124 in App B).

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 130 | the balls' mirror ray [[reflects]] the way back to the camera, `reflect(-dir, normal)` | stage 5, 4 of 8 | the balls black: their mirror rays point into them |
| a02 | 130 | the floor's mirror ray [[reflects]] the way back to the camera, `reflect(-dir, normal)` | stage 5, 4 of 8 | the floor plain squares: its mirror rays point down |
| a03 | 130 | the balls' mirror ray from the hit point itself, tmin 0 | stage 5, 4 of 8 | the balls grainy: some mirror rays meet the ball they leave |
| a04 | 130 | the floor's mirror ray from the hit point itself, tmin 0 | stage 5, 7 of 8 | the far floor grainy: some mirror rays meet the floor at once |
| a05 | 130 | the mirror rays' depth never counted up, in both hit shaders: `bounce.depth = ray.depth` | stage 4 | a crash, exit code 139 (the cause, rays past the pipeline's depth, is inferred) |
| a06 | 130 | the pipeline made with a recursion depth of 1, not bounces + 1 | stage 4 | a crash: the mirror rays go deeper than the pipeline was made for |
| a07 | 130 | the ball's normal from the world's origin, not the ball's centre | stage 5, 4 of 8 | the [[reflections]] in the balls smeared |
| a08 | 130 | the floor traces no mirror ray: its own colour only | stage 5, 4 of 8 | the floor plain squares, no [[reflections]] |
| a09 | 38 | the balls' reflectance F0 at every angle, not Schlick's Fresnel | stage 5, 7 of 8 | the black glass ball's edge as dark as its middle |
| a10 | 38 | the floor's reflectance 0.04 at every angle, not Schlick's Fresnel | stage 5, 4 of 8 | the far floor dark: no sky in it |
| a11 | 38 | the floor's cosine taken with the ray's own direction, `dot(dir, normal)` | stage 5, 4 of 8 | the floor a perfect mirror everywhere |
| a12 | 38 | the floor's blend the other way round: the [[reflection]] by 1 - F, the floor by F | stage 5, 4 of 8 | the near floor mostly [[reflection]] |
| a13 | 38 | the balls' Fresnel with the first power of (1 - cosine), not the fifth | stage 5, 4 of 8 | the black glass ball grey all over |
| a14 | 123 | the hit records in the other order: the mirror first, the floor second | stage 5, 0 of 8 | the floor drawn by the mirror shader, the balls by the floor's |
| a15 | 123 | the balls' [[instances]] with binding table offset 0, the floor's | stage 5, 4 of 8 | the balls checkered: the floor's shader |
| a16 | 123 | the table planned for one hit record, not two | stage 4 | `Setup` failed: "FillSbt refused the table" |
| a17 | 123 | the table's start not [[moved]] up to a multiple of baseAlignment | stage 4 | `Setup` failed: `ValidateSbt` names `VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682` |
| a18 | 123 | the hit region made from the [[layout]]'s miss region | stage 5, 0 of 8 | the hit records read from the miss region: a picture of the wrong shaders |
| a19 | 130 | the bounces never pushed: no `vkCmdPushConstants` | stage 4 | `VUID-vkCmdTraceRaysKHR-None-08601` at the trace; the framework's messenger let it run, and the run ended with exit code 1 |
| a20 | 130 | the balls trace no mirror ray: each shows its F0 as a flat colour | stage 3 | "The mirror balls trace their own mirror rays" |
| b01 | 130 | the lobe rays from the hit point itself, tmin 0 | stage 5, 3 of 7 | the [[reflections]] streaked and dimmer |
| b02 | 130 | the lobe ray mirrors the way back to the camera, `reflect(view, h)`, not the way in | stage 5, 2 of 7 | no [[reflections]] at all |
| b03 | 130 | the sum divided by the rays that left above the floor, not by all of them | stage 5, 5 of 7 | the rough strips too bright |
| b04 | 130 | the facet normals drawn evenly over the hemisphere's heights, not from GGX's D | stage 5, 1 of 7 | the glassy strips lose their [[reflections]]; the rough ones grain |
| b05 | 130 | every pixel the same random numbers: the seed without the pixel | passes, 7 of 7 | none: streaks in the rough strips' grain; 56,444 pixels changed, every patch inside its band |
| b06 | 39 | GGX's a taken as the roughness, not its square | stage 5, 3 of 7 | every strip rougher: the [[reflections]] wider and dimmer |
| b07 | 39 | G left out: every facet reached by the light and seen by the eye | stage 5, 1 of 7 | every [[reflection]] far too bright |
| b08 | 39 | Fresnel of N . V, not H . V | stage 5, 6 of 7 | strip 2 a little too bright |
| b09 | 39 | G of the [[view]]'s cosine only: G1(N . V) | stage 5, 3 of 7 | every [[reflection]] too bright |
| b10 | 39 | the weight G F only, without vh / (nv cosH) | stage 5, 5 of 7 | the rough strips too dark |
| b11 | 124 | the camera rays traced with record stride 1, not the plan's 2 ray types | stage 5, 5 of 7 | strips 1 and 3 black, running lobe-ray records; strip 2 sharper, with strip 1's roughness |
| b12 | 124 | the lobe rays traced with record offset 0, the camera's ray type | stage 5, 3 of 7 | the [[reflections]] dim: the lobe rays run the camera's records |
| b13 | 124 | the bars' [[instances]] with binding table offset 0, not the plan's | stage 5, 6 of 7 | the bars nearly black: they run the floor's record |
| b14 | 124 | each strip's data written into its lobe-ray record, not its camera-ray record | stage 5, 4 of 7 | the camera-ray records' data never written: strips 0 and 1 sharp as mirrors, 2 and 3 black (the same in five runs here; what unwritten bytes hold is this run's, not a rule) |
| b15 | 124 | each strip's data written at the record's start, over its [[handle]] | stage 5, 1 of 7 | the floor one flat colour with no [[reflections]], every patch 0.0837: the [[handles]] overwritten |
| b16 | 124 | the table planned with no bytes of record data | passes, 7 of 7 | none: the same picture, 0 pixels unlike App B's |
| b17 | 124 | the plan made for one ray type, the traces left as they are | stage 5, 3 of 7 | strips 0 and 1 dark (0.0257, 0.0230), 2 and 3 flat bright green (0.3969, 0.3333): records run that the plan did not mean |
| b18 | 124 | each bar's records its own: no shared block | passes, 7 of 7 | none: the same picture, 0 pixels unlike App B's, from 24 records |
| b20 | 130 | the floor traces no lobe ray: its own colour only | stage 3 | "The floor traces its lobe rays" |
| b19 | 124 | the floor's geometries built in the other order: strip 3 first | stage 5, 5 of 7 | the rough strip's roughness on the left: the glassy [[reflections]] smeared |

Two of them, as `RunApps` captured them: App B with each strip's data written into its lobe-ray record (run b14), and
with the strips built in the other order, so that the glassy strip reads the rough one's record (run b19).

@image 130-b14-data-in-lobe-records.png,130-b19-strips-reversed.png Left: App B with the strips' data in the lobe-ray records (run b14). Right: with the strips built in the other order (run b19).

Pixel counts against the finished app's picture, the five runs of b14, and the means of checks that pass come from
`renders/kept.sh` (its output `renders/kept.out`) and `renders/bandmean.py` (`renders/bandmean.out`): `RunApps` prints a
patch's mean only when its check fails.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4.

Three mistakes pass, each for a reason measured and said where the code is written: every pixel drawing the same random
numbers (b05: the rough strips' grain turns into streaks, 56,444 pixels change, but every patch stays inside its band,
Step 19); the table planned with no bytes of record data (b16: 0 pixels changed on this GPU, though each strip's data
went over the next record's [[handle]], Step 18); and the bars' records not shared (b18: 24 records in place of 10, 0 pixels
changed, Step 15).

# Part 2 · Where the code goes

## Step 7 · Two apps, seven files and eight {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/130a/Source/` (new) | `main.cpp`, `Mirrors.hpp`, `Mirrors.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/floor.rchit`, `Shaders/mirror.rchit` | 8 to 13 |
| `Apps/130b/Source/` (new) | `main.cpp`, `Neon.hpp`, `Neon.cpp`, `Shaders/camera.rgen`, `Shaders/night.rmiss`, `Shaders/floor.rchit`, `Shaders/neon.rchit`, `Shaders/seen.rchit` | 14 to 19 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its option, its checks) and
`expected.spec` (the checks). Both READMEs give the shaders' contract: the bindings, the push constants, the payloads
and, in App B, the record's data, which a shader and its app must agree on.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses older lessons, where it needs them:

- App A uses [Lesson 38](lesson:38) (Schlick's Fresnel: how much of what a mirror ray sees shows, F0 at a square look,
  all of it at a grazing one, with a colour for a metal) and [Lesson 123](lesson:123) (the binding table:
  `QuerySbtLimits`, `PlanSbt`, `ValidateSbt`, `FillSbt` and `StridedRegion`; each [[instance]]'s binding table offset
  choosing its hit record). Its [[pipeline]] is built with Lesson 119's `RtPipelineBuilder`.
- App B uses [Lesson 39](lesson:39) (the microfacet BRDF: GGX's a, Smith's G with Karis's k, Schlick's F of the facet's
  angle) and [Lesson 124](lesson:124) (hit records planned for every [[instance]], geometry and ray type with
  `PlanHitRecords`, checked with `ValidateHitPlan`, laid out by `HitGroupsFor`, and found with `RecordFor` to write
  each strip's data).

`RunApps 130` runs both apps, App A and then App B, each through the five stages; `RunApps 130a` runs only App A. Run
`RunApps.bat 130a` (Linux: `./RunApps.sh 130a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, a device that can trace, and how deep {think}

@job
The three C++ files of App A in a first form that runs: `main.cpp`, `Mirrors.hpp` and `Mirrors.cpp`. The class
`Apps::Mirrors` has one option of its own, `--bounces`, the most mirror rays one camera ray may lead to, 4 unless the
command line says otherwise. `Setup` makes a device that can build acceleration structures and run a ray tracing
[[pipeline]], then checks that the GPU allows a recursion as deep as the bounces need. Each frame clears the target to
the horizon's colour and leaves it in the layout the framework expects. Its result: a frame of one colour, and a log
line that says how deep; `RunApps` does not run the app to show them until Step 12, since stage 3 stops it first. A GPU that does not allow `--bounces` + 1 levels ends `Setup` with `InvalidArgument`; a
GPU without one of the extensions or features is not chosen.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and the
   frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to `FRG::Framework::Run`,
   which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **An option, declared in the constructor.** `AddOption` ([Lesson 37](lesson:37#step-17), Step 17) ties `--bounces` to a member; `Run`
   parses the command line before `Setup`, so the member already holds the value when `Setup` reads it.
3. **A device for a [[pipeline]].** A ray tracing [[pipeline]] needs `VK_KHR_ray_tracing_pipeline` and its feature
   `rayTracingPipeline`; the structures it traces need `VK_KHR_acceleration_structure`, the
   `VK_KHR_deferred_host_operations` it requires, `accelerationStructure`, and Vulkan 1.2's `bufferDeviceAddress`. No ray
   queries: every ray of this app is traced by `traceRayEXT`. The course's GPU has all of them.
4. **How deep the GPU lets a ray go.** The camera's ray is level 1 of the recursion; a hit shader that traces a mirror
   ray makes level 2, and so on. With `--bounces` mirror rays the [[pipeline]] needs `--bounces` + 1 levels, and a
   [[pipeline]] may ask for no more than the GPU's `maxRayRecursionDepth`
   (`VUID-VkRayTracingPipelineCreateInfoKHR-maxPipelineRayRecursionDepth-03589`). The property is read by chaining
   `VkPhysicalDeviceRayTracingPipelinePropertiesKHR` behind `VkPhysicalDeviceProperties2`. GPUs differ; the course's
   allows 31.
5. **A frame of one colour.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` fills it with
   the horizon's colour, (0.92, 0.86, 0.78); it goes on to its `FinalLayout()`. Step 11 replaces the clear with the
   traced picture.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Mirrors.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Mirrors`.
2. `Mirrors.hpp`: the class `Mirrors`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the overrides `Setup` and `ExecuteIteration`, a private function `CheckBounces`, and a member
   `bounces_`, a `uint32_t` of `4u`.
3. `Mirrors.cpp`: in an unnamed namespace, `kHorizon`, a `VkClearColorValue` of `0.92f`, `0.86f`, `0.78f` and `1.f`.
   The constructor passes the name `"Mirrors"` and a one-line brief to `App`, and calls `AddOption()` with
   `"bounces"`, a sentence of help, and `bounces_`.
4. `Setup`: return `RunSteps()` of two steps. `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`;
   `RequireExtension()` of `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`,
   `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME` and `VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME`; `Require()` of
   `accelerationStructure`, `rayTracingPipeline` and `bufferDeviceAddress`; return `CreateDevice()` given the set,
   moved in. `"bounces"`: return `CheckBounces()`.
5. `CheckBounces`: a `VkPhysicalDeviceRayTracingPipelinePropertiesKHR` with its `sType`, chained as the `pNext` of a
   `VkPhysicalDeviceProperties2`; `vkGetPhysicalDeviceProperties2()` of the device's `PhysicalHandle()`.
6. If `bounces_` + 1 is more than `maxRayRecursionDepth`, return `Failed()` with `ErrorCode::InvalidArgument` and a
   sentence that names both numbers. Otherwise log the README's line and return `Ok()`.
7. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission; the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage()`; clear it with
   `vkCmdClearColorImage()` to `kHorizon`, over its one level and one layer.
8. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::Mirrors`, derived from `FRG::Framework::App`, in `Source/Mirrors.hpp` and `Source/Mirrors.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the three extensions and the three features | the app builds structures and traces them with a ray tracing [[pipeline]]. Each feature was measured left out in an earlier lesson, and each time stage 4 stopped: `accelerationStructure` and `bufferDeviceAddress` by Lesson 115 (its runs a08 and a11), `rayTracingPipeline` by Lesson 120 (its run a26).
`--bounces` + 1 no more than `maxRayRecursionDepth`, or `InvalidArgument` | "maxPipelineRayRecursionDepth must be less than or equal to VkPhysicalDeviceRayTracingPipelinePropertiesKHR::maxRayRecursionDepth" (`VUID-VkRayTracingPipelineCreateInfoKHR-maxPipelineRayRecursionDepth-03589`). Checked only by reading it: the checks run with 4, and this GPU allows 31.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()` | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame.
one `Submit` a frame | `Framework/App.hpp`, `Frame::Submit`'s "What must hold": a second `Submit` is refused by `Submit` itself, `InvalidArgument` "Frame::Submit called twice in frame N: a frame submits once", and submits nothing; none is reported by `ExecuteIteration`'s caller, "ExecuteIteration must Submit exactly once; frame N submitted 0 times". No run of this lesson makes either mistake.

@checks Stage 3 first looks for `Source/Shaders/mirror.rchit`, which Step 10 writes: no check is read until then.

@hint
`Require` takes a pointer to a member, `&VkPhysicalDeviceRayTracingPipelineFeaturesKHR::rayTracingPipeline`, and
every setter of the set returns the set, so the calls chain. A Vulkan structure in a chain starts with its `sType`, and
the second member of `VkPhysicalDeviceProperties2` is its `pNext`: both can be given in braces where it is made.
`std::to_string` writes a number into the sentence.

@pseudo
main(argc, argv): return Run<Apps::Mirrors>(argc, argv)

Mirrors(): App("Mirrors", "Four mirror balls ...")
    AddOption("bounces", "How many mirror rays ...", bounces_)

Setup: return RunSteps("Setup", {
    "device":  features = DeviceFeatureSet; ComputeOperations()
               RequireExtension x 3: structures, deferred, pipeline
               Require x 3: accelerationStructure, rayTracingPipeline,
                            bufferDeviceAddress (Vulkan 1.2)
               return CreateDevice(move(features))
    "bounces": return CheckBounces() })

CheckBounces:
    rt = {RAY_TRACING_PIPELINE_PROPERTIES}; p = {PROPERTIES_2, &rt}
    vkGetPhysicalDeviceProperties2(physical, &p)
    if bounces_ + 1 > rt.maxRayRecursionDepth:
        return Failed(InvalidArgument, "--bounces N needs ...")
    log "bounces: N, a recursion depth of N + 1 of the M ..."; Ok

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target: UNDEFINED -> TRANSFER_DST; clear it to kHorizon
    target: TRANSFER_DST -> FinalLayout(); end cb; return Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · A floor and four balls: two numbers for each {think}

@job
A step of `Setup`, `"scene"`, and the function it calls, `BuildScene`: two bottom levels, the floor's square and a
ball's sphere, and a top level of five [[instances]], the floor and the four balls of the README's table. Each
[[instance]] carries two numbers: its **binding table offset**, which chooses the hit shader its rays run, and its
**custom index**, which tells the mirror shader which ball it is. Its result: three `RayTracing::AccelerationStructure`s
kept as members, and a log line with the top level's size. A mesh the build cannot read, or an [[instance]]
`MakeInstance` refuses, ends `Setup` with `InvalidArgument`; a build that fails comes back as it was.

@idea
1. **Two meshes, built in one call each.** `Common::MakePlane(1, 1)` and `Common::MakeSphere(1, 64, 32)` go into
   `HostBuffer`s with the usages a build reads from and a device address; `TriangleMeshDesc`, `ValidateTriangles` and
   `DescribeTriangles` ([Lesson 114](lesson:114#step-8), Step 8) describe each; `BuildBottomLevel`
   ([Lesson 118](lesson:118#step-10), Step 10) builds it and waits. One lambda does both meshes. The sphere has 64
   slices and 32 stacks, so that its flat facets stay small: a mirror's [[reflection]] bends where two facets meet (not measured
   here).
2. **The offset chooses the shader.** A [[pipeline]] runs the hit record at the hit region's start plus the
   [[instance]]'s offset, plus the geometry's index times the ray's stride, plus the ray's own offset
   ([Lesson 123](lesson:123#step-1), Step 1). Every ray of this app gives stride 0 and offset 0, so the [[instance]]'s
   offset alone picks the record: 0 the floor's, 1 the mirror's. Step 11 fills the records in that order.
3. **The custom index says which ball.** All four balls run the same mirror shader; it reads
   `gl_InstanceCustomIndexEXT` and takes that ball's F0: 1 chrome, 2 gold, 3 copper, 4 black glass. The floor's is 0,
   read by nobody.
4. **Five records.** `MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9) packs an `AsInstanceDesc`: the
   transform, column by column as glm keeps it; `customIndex`; `sbtOffset`; the bottom level's address. A ball is the
   unit sphere scaled by its radius, then [[moved]] to its centre: read the product from the right. `BuildTopLevel`
   (Lesson 118, Step 10) builds over the records and waits; the structures are members, since every frame traces them.

@plan
1. `Mirrors.hpp`: a private function `BuildScene`; members `floor_`, `ball_` and `scene_`, each an `std::optional` of
   `RayTracing::AccelerationStructure`.
2. `Mirrors.cpp`, in the unnamed namespace: `kFloor`, `0u`, the floor's custom index; `kFloorRecord` and
   `kMirrorRecord`, `0u` and `1u`, the binding table offsets; a struct `BallDesc` of four floats, `x`, `y`, `z` and
   `radius`; an array `kBalls` of the README's four rows, in its order.
3. `Setup`: a third step, `"scene"`, that calls `BuildScene()`.
4. `BuildScene`: a lambda that takes a `Common::Mesh`, a name and the member to fill: two `HostBuffer()`s with the
   usages `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR` and
   `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`; their `DeviceAddress()`es; a `TriangleMeshDesc` with a stride of the
   size of `Common::Vertex3D`; `ValidateTriangles()`, whose first problem ends it with `ErrorCode::InvalidArgument`;
   `BuildBottomLevel()` of `DescribeTriangles()` of it, moved into the member. Each failure comes back as it is.
5. Call it for `MakePlane()` of `1.f` and `1u` into `floor_`, then for `MakeSphere()` of `1.f`, `64u` and `32u` into
   `ball_`.
6. A second lambda that makes an `AsInstanceDesc` from a matrix, a custom index, a record and a structure, gives it to
   `MakeInstance()`, and keeps the record in a vector, or returns `Failed()` with `ErrorCode::InvalidArgument`.
7. The floor first: scaled by `40.f`, `kFloor`, `kFloorRecord`. Then ball k of `kBalls`: scaled by its radius, then
   [[moved]] to its centre (the product translate times scale); custom index k plus 1; `kMirrorRecord`.
8. `BuildTopLevel()` of the records, moved into `scene_`; log the README's line with the top level's `Size()`.

@rules
== The two numbers
the floor's binding table offset 0 and every ball's 1 | the [[pipeline]] picks a hit record by it (Step 11). Measured with the balls' offset 0: the balls were drawn by the floor's hit shader, checkered, 4 of 8 (run a15).
the balls' custom indices 1 to 4, in the README's order | the mirror shader takes each ball's F0 by it (Step 12): the checks read the gold ball's colour and the black glass ball's edge where these numbers put them.
== The scene
the floor scaled by 40; each ball the sphere scaled by its radius, then [[moved]] to its centre | the checks read the balls and their [[reflections]] where these numbers put them. The floor reaches 20 from the middle each way, far enough that the camera sees floor up to its horizon.
a stride of the size of `Common::Vertex3D`, 32 bytes | the build reads a position every 32 bytes; Lesson 115 measured a stride of 12 on its meshes: the build took normals and uvs for positions, and the spheres were splinters (its run b12).

@checks Still stage 3.

@hint
`std::copy_n(glm::value_ptr(place), 16, desc.transform.begin())` copies a `glm::mat4` into an `AsInstanceDesc`.
`glm::translate(one, centre) * glm::scale(one, glm::vec3{radius})` scales first and moves second. `BuildBottomLevel`
takes a span of geometries, `std::span(&triangles, 1u)` for one. The trap: `customIndex` and `sbtOffset` are two
fields; set both.

@pseudo
bottom(mesh, name, out):
    vertices = HostBuffer(mesh.vertices, usage); indices likewise
    their addresses                         (each failure: return it)
    desc = TriangleMeshDesc: addresses, counts, stride sizeof(Vertex3D)
    if ValidateTriangles(desc) not empty: Failed(InvalidArgument, ...)
    return BuildBottomLevel(..., span(&DescribeTriangles(desc), 1),
                            name) into out
bottom(MakePlane(1, 1), "floor", floor_)
bottom(MakeSphere(1, 64, 32), "ball", ball_)
add(place, customIndex, record, mesh): AsInstanceDesc of them;
    MakeInstance; keep the record, or Failed(InvalidArgument, ...)
add(scale(40), kFloor, kFloorRecord, floor_)
for k, b in kBalls: add(translate(b.x, b.y, b.z) * scale(b.radius),
                        k + 1, kMirrorRecord, ball_)
BuildTopLevel(records) into scene_; log its size

@mine

@seen Still stage 3: the shader is Step 10's, and the picture waits for Step 12's mirror rays. The new step runs from
Step 12 on; its log line is then in `Output/RunApps/Mirrors.log`: `the scene: a floor and 4 mirror balls, a top level of 880 bytes`.

## Step 10 · Four shaders, a picture, and the pipeline {think}

@job
The [[pipeline]]'s half of the work, all but the table: the four shaders, `camera.rgen`, `sky.rmiss`, `floor.rchit` and
`mirror.rchit`, the last two in a first form that traces nothing yet; the **picture**, an image of the app's own that
the trace writes; the set the shaders share; and the ray tracing [[pipeline]] itself, by Lesson 119's builder, with its
four groups in the order the table will name them, a recursion depth of `--bounces` + 1, and 4 bytes of push constants
for the hit shaders. Its result: the [[pipeline]], the picture, the set. Nothing traces yet: the frame is still Step 8's
one colour (`RunApps` runs the app from Step 12 on).

@idea
1. **Four shaders, one job each.** As Lesson 120's App A ([Lesson 120](lesson:120#step-13), Steps 10 to 13): the
   ray generation shader sends one camera ray a pixel and stores what comes back in its payload; a ray that meets
   nothing runs the miss record, the sky; one that hits runs the closest-hit shader its record names, the floor's or
   the mirror's. Here the floor is a checkerboard of squares 1 wide, and each ball for now shows its own F0 as a flat
   colour: Step 12 makes the balls mirrors, Step 13 polishes the floor.
2. **A payload with a depth.** The payload is a struct, the colour the ray saw and its **depth**, how many mirror rays
   came before it: 0 for the camera's. Steps 12 and 13 read it to stop: a hit shader at depth `bounces` traces no
   further. Every shader declares the same struct, since the payload is one block of memory handed from the shader that
   traces to the shader that runs.
3. **The groups, in the table's order.** `RtPipelineBuilder` ([Lesson 119](lesson:119#step-9), Steps 8 and 9) adds each
   stage, then a group for each: two general groups, the camera (0) and the sky (1), then two triangle hit groups, the
   floor (2) and the mirror (3). The numbers are what Step 11 fills the table with.
4. **As deep as the bounces.** Each mirror ray is traced from inside the trace that hit, one level deeper: the camera's
   ray is level 1, its mirror ray level 2, and `--bounces` mirror rays need `--bounces` + 1 levels.
   `SetMaxRecursionDepth` (Lesson 119, Step 10) says so; Step 8 checked the GPU allows it.
5. **The bounces, pushed.** The hit shaders read `bounces` from 4 bytes of push constants, a range for the closest-hit
   stage; Step 11 pushes the value in every frame.
6. **The picture, and one set.** With `--window` the target is a swapchain image made only to be copied from and
   into ([Lesson 37](lesson:37#step-16), Step 16), and a shader cannot store into it. So the trace writes an image of
   the app's own, the target's size, `R8G8B8A8_UNORM`, usages storage and transfer source, and Step 11 blits it onto
   the target, headless or not. The set: binding 0 the top level, for the ray generation and closest-hit stages (the hit shaders
   trace from Step 12); binding 1 the picture, for ray generation.

@figure bounces

@plan
1. The four shaders, as the README gives them: the contract lines, the `Ray` struct and the payloads; the camera; the
   sky and its sun; the floor's squares, the colour of its square; each ball's F0 from the README's table by
   `gl_InstanceCustomIndexEXT` less 1, its colour for now.
2. `Mirrors.hpp`: members `picture_`, an image; `setLayout_`, `sets_` and `set_`; `pipeline_`, a
   `Pipelines::Pipeline`; functions `MakeResources` and `MakePipeline`.
3. `Mirrors.cpp`: in the unnamed namespace the four group numbers, `kRaygenGroup` to `kMirrorGroup`. Two more steps,
   `"resources"` and `"ray tracing pipeline"`.
4. `MakeResources`: the picture by `ImageBuilder()`, the target's width and height, `R8G8B8A8_UNORM`,
   `VK_IMAGE_USAGE_STORAGE_BIT` and `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, into `picture_`.
5. The set layout: binding 0, `VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR`, for the ray generation and closest-hit
   stages; binding 1, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, ray generation. An allocator of one set, one descriptor of
   each type; the set; written with `WriteAccelerationStructure()` and `WriteImage()` in `GENERAL`.
6. `MakePipeline`: an `RtPipelineBuilder`; `AddShader()` of each of the four by `ShaderPath()`;
   `AddGeneralGroup()` of the camera and the sky; `AddTriangleHitGroup()` of the floor and the mirror.
7. Build it with `SetMaxRecursionDepth()` of `bounces_` plus 1, the set's [[layout]], and `AddPushConstantRange()` for
   `VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR`, 4 bytes from 0; moved into `pipeline_`.

@rules
== The [[pipeline]]
the groups in the order camera, sky, floor, mirror | the table's records name groups by these numbers (Step 11). Checked only by reading it: no run builds the groups in another order (run a14 swapped the records, not the groups).
a recursion depth of `--bounces` + 1 | a trace "must not cause a shader call instruction to be executed from a shader invocation with a recursion depth greater than the value of maxPipelineRayRecursionDepth used to create the bound ray tracing [[pipeline]]" (`VUID-vkCmdTraceRaysKHR-maxPipelineRayRecursionDepth-03679`). Measured with 1: the app crashed, exit code 139, and stage 4 stopped (run a06). Lessons 120 and 127 measured a depth of 1 for one level too few and saw nothing wrong; here the mirror rays go four levels too deep.
a push constant range of 4 bytes for the closest-hit stage | the hit shaders read `bounces` from it, from Step 12.
== The shaders
the `Ray` struct, a `vec3` and a `uint`, in every shader that traces or receives a ray | the payload is handed from the shader that traces to the one that runs as one block: both must declare the same [[layout]].
the camera, the sky, the floor's squares and each ball's F0 exactly as the README gives them | the checks read the colours these numbers make.

@checks Still stage 3: `mirror.rchit` exists now, and stage 3 looks for its mirror ray, which Step 12 writes.

@hint
The payloads are declared by location: `rayPayloadEXT` in the shader that traces, `rayPayloadInEXT` in the one that
receives. `traceRayEXT`'s arguments, in order: the top level, the flags, the cull mask, the record offset, the record
stride, the miss index, the origin, tmin, the direction, tmax, and the payload's location. A GLSL array of constants:
`const vec3 kF0[4] = vec3[4](...)`.

@pseudo
struct Ray { vec3 colour; uint depth; }      (in every shader)
camera.rgen: dir from gl_LaunchIDEXT and gl_LaunchSizeEXT, as the README
    ray.depth = 0
    traceRayEXT(scene, opaque, 0xFF, 0, 0, 0, kEye, 0.001, dir, 100, 0)
    imageStore(picture, pixel, (ray.colour, 1))
sky.rmiss: ray.colour = the sky of gl_WorldRayDirectionEXT, or the sun
floor.rchit: point = origin + dir * gl_HitTEXT
    ray.colour = light or dark by (floor(x) + floor(z)) & 1
mirror.rchit: ray.colour = kF0[gl_InstanceCustomIndexEXT - 1]  (for now)

MakePipeline: rt.AddShader x 4; AddGeneralGroup camera, sky;
    AddTriangleHitGroup floor, mirror
    return rt.SetMaxRecursionDepth(bounces_ + 1)
             .AddDescriptorSetLayout(set)
             .AddPushConstantRange(closest hit, 0, 4).Build(Device())

@mine

@seen Still stage 3. Setup now compiles the four shaders and builds the [[pipeline]]; nothing traces yet.

## Step 11 · The binding table, and the trace {think}

@job
`MakeTable`, a step of `Setup`: the shader binding table of one ray generation record, one miss record and two hit
records, laid out, checked and filled with Lesson 123's functions, and the four regions `vkCmdTraceRaysKHR` takes. Then
the frame: the picture to `GENERAL`, the [[pipeline]] bound with the set and `bounces` pushed, one trace of a ray a pixel
of the target, and the picture blitted onto the target in place of Step 8's clear. Its result: the picture drawn, for
now a checkerboard and four flat discs (`RunApps` runs the app from Step 12 on, so you see it drawn then). A table that `ValidateSbt` or `FillSbt` refuses ends `Setup` with
`InvalidArgument`. Logged: `the binding table: B bytes; the miss record at M, hit records at H, S bytes apart`.

@idea
1. **The table's plan.** `QuerySbtLimits` reads the device's handle size and alignments; `PlanSbt` lays out the four
   regions for 1 miss and 2 hit records ([Lesson 123](lesson:123#step-8), Steps 8 and 9). On this GPU, [[handles]] of 32
   bytes and regions on multiples of 32: 128 bytes, the miss record at byte 32, the hit records from byte 64, 32 bytes
   apart. The figure shows it.
2. **Each group's handle.** `vkGetRayTracingShaderGroupHandlesKHR`, through `Functions()`, copies the four groups'
   [[handles]], one after another, in group order: what each record starts with.
3. **A buffer on the base alignment.** Every region's address must be a multiple of `baseAlignment`. The buffer is made
   that much larger, and the table starts at its address rounded up with `AlignUp` ([Lesson 114](lesson:114#step-10),
   Step 10). `ValidateSbt` ([Lesson 123](lesson:123#step-10), Step 10) checks the plan at that address.
4. **Filling.** `FillSbt` ([Lesson 123](lesson:123#step-11), Step 11) writes the camera's handle into the ray generation
   record, the sky's into the miss record, and the floor's and the mirror's into the two hit records, in that order, so
   that offset 0 is the floor and 1 the mirror. Then `Flush`, and `StridedRegion` turns each planned region into what
   the trace takes.
5. **The trace, and the picture onto the target.** The picture to `GENERAL`; bind the [[pipeline]], the set at the ray
   tracing bind point, push `bounces`; `vkCmdTraceRaysKHR` of the target's width by its height by 1. The picture to
   `TRANSFER_SRC_OPTIMAL`, the target to `TRANSFER_DST_OPTIMAL`, and a blit of the whole picture onto it, pixel for
   pixel.

@figure table

@plan
1. `Mirrors.hpp`: a function `MakeTable`; members `table_`, a buffer, and four `VkStridedDeviceAddressRegionKHR`,
   `raygenRegion_`, `missRegion_`, `hitRegion_` and `callableRegion_`. `Mirrors.cpp`: `kGroups`, `4u`; a step for the
   binding table after the [[pipeline]]'s.
2. `MakeTable`: the limits by `QuerySbtLimits()`; the [[layout]] by `PlanSbt()` of 1, 2 and 0; a vector of `kGroups`
   times the handle size bytes, filled by `vkGetRayTracingShaderGroupHandlesKHR()` through
   `Core::Call()` of the call's name and a lambda that makes the call.
3. A `BufferBuilder()` buffer of the table's size plus `baseAlignment`, the usages
   `VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR` and `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`, host-visible, into
   `table_`; its `DeviceAddress()`; the start, `AlignUp()` of it to `baseAlignment`.
4. `ValidateSbt()` of the [[layout]] at the start: its first problem ends it, `ErrorCode::InvalidArgument`.
5. `FillSbt()` into the mapped bytes from the start: `kRaygenGroup`; the miss group `kSkyGroup`; the hit groups
   `kFloorGroup` and `kMirrorGroup`; no callables. Refused: `ErrorCode::InvalidArgument`. Then `Flush()`; the four
   regions by `StridedRegion()`; the README's log line.
6. `ExecuteIteration`, in place of the clear: the picture to `GENERAL`; `Bind()` the [[pipeline]];
   `vkCmdBindDescriptorSets()` at `VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR`; `vkCmdPushConstants()` of `bounces_` for
   the closest-hit stage; `vkCmdTraceRaysKHR()` of the four regions and the target's width, height and 1; the picture
   to `TRANSFER_SRC_OPTIMAL`.
7. The target to `TRANSFER_DST_OPTIMAL`, then `vkCmdBlitImage()` of the whole picture onto the whole target,
   `VK_FILTER_NEAREST`; the target to its `FinalLayout()` as before.

@rules
the hit records in the order floor, mirror | an [[instance]]'s offset counts records in the hit region. Measured with the hit records the other way round: the floor was drawn by the mirror shader and the balls by the floor's, 0 of 8 (run a14).
the hit region made from the plan's hit region | `StridedRegion` of `layout.hit`. Measured with the miss region's plan in its place: the trace read its hit records from the miss region, and the picture came out wrong, 0 of 8 (run a18).
a plan for as many hit records as there are hit groups to fill | `FillSbt` refuses a region given more groups than it has records. Measured with a plan of 1 hit record: `Setup` failed, "FillSbt refused the table", and stage 4 stopped (run a16).
the table's start on a multiple of `baseAlignment`, and `ValidateSbt` before the trace | "pRayGenShaderBindingTable->deviceAddress must be a multiple of VkPhysicalDeviceRayTracingPipelinePropertiesKHR::shaderGroupBaseAlignment" (`VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682`). Measured with the start 16 bytes past the buffer's address: `ValidateSbt` said "the ray generation region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32", `Setup` failed and stage 4 stopped (run a17).
`bounces` pushed before the trace | the hit shaders read it from Step 12 on: "If a bound shader was created with a pipeline layout or specified push constant ranges and statically uses a push constant value, that value must have been set for the same pipeline bind point" (`VUID-vkCmdTraceRaysKHR-None-08601`, Vulkan 1.4.357, whose text reads "a a bound shader", a typo left out here). Measured without the push, with Step 12's shaders, under validation layer 1.4.357: the layer reported it at the trace, twice. The framework's own messenger lets a reported call go on, so the trace ran and the frame was captured; the run then ended with "The validation layer reported 2 error(s)", exit code 1, and stage 4 stopped (run a19).
the picture in `GENERAL` while the shaders write it, then `TRANSFER_SRC_OPTIMAL` for the blit; the target in `TRANSFER_DST_OPTIMAL` | a storage image is written in `GENERAL`; a blit reads and writes in the transfer layouts. Checked only by reading it: no run of this lesson changes a layout.

@checks Still stage 3.

@hint
`std::span<std::byte>` over the mapped memory from the start: `MappedData()` plus the start less the address, for the
plan's `totalSize` bytes. `FillSbt` takes spans of group numbers: a `const uint32_t miss[] = {kSkyGroup};` converts to
one. The trace's last three arguments are the launch's width, height and depth.

@pseudo
limits = QuerySbtLimits(physical); layout = PlanSbt(limits, 1, 2, 0)
handles = kGroups * handleSize bytes
Core::Call("vkGetRayTracingShaderGroupHandlesKHR", a lambda returning
    vkGetRayTracingShaderGroupHandlesKHR(device, pipeline, 0,
                                         kGroups, handles))
a failure: return it
table_ = BufferBuilder: totalSize + baseAlignment, SBT | address,
         host-visible
start = AlignUp(table_.DeviceAddress(), baseAlignment)
if ValidateSbt(layout, limits, start) not empty: Failed(...)
FillSbt(mapped from start, layout, limits, handles, raygen,
        {sky}, {floor, mirror}, {}) or Failed(...)
Flush; the four regions = StridedRegion(layout.x, start); log

each frame, after begin:
    picture: UNDEFINED -> GENERAL
    bind pipeline, set (ray tracing), push bounces_ (closest hit)
    vkCmdTraceRaysKHR(regions, width, height, 1)
    picture: GENERAL -> TRANSFER_SRC
    target: UNDEFINED -> TRANSFER_DST; blit picture -> target, whole
    target: -> FinalLayout()

@mine

@seen Still stage 3. The trace runs from now on, but `RunApps` does not run the app until the mirror shader traces
its ray (Step 12).

## Step 12 · The balls become mirrors {think}

@job
`mirror.rchit`, whole: the topic of this lesson. A ball that a ray hits sends a second ray, in the **mirror
direction**, and shows what that ray meets, tinted by **Schlick's Fresnel** with the ball's F0: chrome, gold and copper
reflect most of what they see, black glass 4% of it looking square on and more towards its edge. The mirror ray is one
level deeper than the ray that hit; at depth `bounces` the shader traces nothing and the ball is black. Its result: the
balls shine, show the sky, the floor and each other; the floor is still Step 10's plain checkerboard.

@idea
1. **The point and its normal.** The hit point is the ray's origin plus its direction times `gl_HitTEXT`. A ball is a
   sphere: its normal points from its centre to the point, and the centre is where the [[instance]] put the unit
   sphere's middle, the last column of its object-to-world matrix, `gl_ObjectToWorldEXT[3]`.
2. **The mirror direction.** GLSL's `reflect(d, n)` is `d - 2 dot(d, n) n` (Step 1): the part of the arriving direction
   along the normal turned round, the rest kept. `d` is the direction the ray arrived along, `gl_WorldRayDirectionEXT`:
   not the way back to the camera.
3. **Where it starts.** A point worked out as origin plus direction times distance is on the ball's mesh only to
   within a rounding, and may be a hair inside it. The mirror ray starts from the point [[moved]] 0.001 along the
   normal, with tmin 0. Every coordinate in this scene is under 20, where a float step is under 0.000002, so 0.001 is
   hundreds of steps clear; far from the origin it would not be, and Lesson 129's offset by float steps is what to use there
   ([Lesson 129](lesson:129#step-8), Step 8).
4. **How much shows.** Schlick's Fresnel, Lesson 38's: `F = F0 + (1 - F0)(1 - c)^5`, with c the cosine between the
   normal and the way back to the camera, `-dir`, kept at 0 or more ([Lesson 38](lesson:38#step-9), Step 9). For a
   mirror the facet that sends light to the eye is the [[surface]] itself, so Lesson 38's H is the normal (Lesson 38,
   Step 3).
   F0 is a colour: a metal tints its [[reflection]], chrome a little, gold and copper strongly, and at a grazing angle every
   metal goes white. A metal has no diffuse part to add, and black glass's is black: the colour is F times what the
   mirror ray saw.
5. **Counting down.** The mirror ray carries `depth + 1`. A hit shader whose ray already has `depth` equal to `bounces`
   traces nothing and returns black: so a camera ray leads to `bounces` mirror rays at most, the depth the [[pipeline]]
   was made for. Without the count, no ray ever reaches depth `bounces`, so every hit traces again: measured, the app crashed, exit code 139
   (run a05). Why it crashed is inferred, not measured: rays between two balls go deeper than the [[pipeline]] was
   made for, and nothing on the GPU stops them.

@plan
1. `mirror.rchit`: declare the scene at binding 0, the `Bounces` push constants, and a second payload, `bounce`, a
   `Ray` at location 1, for the mirror ray.
2. In `main`, first: if the ray's depth is `bounces` or more, the colour is black; return.
3. The direction, `gl_WorldRayDirectionEXT`; the point, the ray's origin plus the direction times `gl_HitTEXT`; the
   normal, `normalize()` of the point less the last column of `gl_ObjectToWorldEXT`.
4. F0, the README's colour of this ball by `gl_InstanceCustomIndexEXT` less 1; c, `max()` of `dot()` of the reversed
   direction and the normal, and 0; F, F0 plus one less F0 times `pow()` of one less c, 5.
5. The mirror ray: `bounce`'s depth one more than the ray's; `traceRayEXT()` opaque, mask 0xFF, record offset 0, stride
   0, miss index 0, from the point plus the normal times 0.001, tmin 0, in the direction `reflect()` of the direction
   and the normal, tmax 100, payload location 1.
6. The colour: F times what `bounce` saw.

@rules
== The mirror ray
the direction `reflect(dir, normal)`, with `dir` the ray that arrived | measured with `reflect(-dir, normal)`: the ray pointed into the ball, and the balls went black, 4 of 8 (run a01).
the normal from the ball's centre, `gl_ObjectToWorldEXT[3]`, to the point | measured from the world's origin: the [[reflections]] turned to smears, 4 of 8 (run a07).
from the point [[moved]] 0.001 along the normal, tmin 0 | measured from the point itself with tmin 0: some mirror rays met the ball they left, by rounding, and the balls turned to grain, 4 of 8 (run a03).
a mirror ray traced, `traceRayEXT` in this shader | stage 3's check "The mirror balls trace their own mirror rays" looks for it. Measured with the shader returning F0 alone: stage 3 stopped (run a20).
== Depth
the mirror ray's depth one more than the ray's; nothing traced at depth `bounces` or more | measured with the depth never counted up, in this shader and the floor's: the app crashed, exit code 139: stage 4 (run a05). That rays between two balls went on past the [[pipeline]]'s depth is the inferred cause; the run shows only the crash.
== How much shows
F = F0 + (1 - F0)(1 - c)^5 for each channel, c = max(dot(-dir, normal), 0) | the black glass ball's top edge, the check's band, shows the sky at 0.077 of full brightness (0.0769, `renders/bandmean.out`). Measured with F0 at every angle: 0.0225, as dark as its middle, 7 of 8 (run a09). With the first power of (1 - c) in place of the fifth: the whole ball grey, the band's mean 0.358, 4 of 8 (run a13).
the colour F times what the mirror ray saw | a metal's [[reflection]] is all it shows; F0 tints it. Checked only by reading it: no run makes this mistake alone (the checks' colours on the chrome and gold balls are this product).

@checks "The floor's mirror rays do not hit the floor they leave" passes from here only because the floor sends no mirror rays yet: Step 13 is where it is earned.

@hint
`const vec3 f0 = kF0[gl_InstanceCustomIndexEXT - 1];` and `pow(1.0 - facing, 5.0)` with a `vec3` F0 make F a `vec3`:
one Fresnel a channel. The trap: the incoming payload is location 0 and the mirror ray's must be another, here 1, or
the trace would write over the payload this shader must still fill.

@pseudo
layout(location = 1) rayPayloadEXT Ray bounce

main:
    if ray.depth >= limit.bounces: ray.colour = 0; return
    dir = gl_WorldRayDirectionEXT; point = origin + dir * gl_HitTEXT
    normal = normalize(point - gl_ObjectToWorldEXT[3])
    f0 = kF0[gl_InstanceCustomIndexEXT - 1]
    F = f0 + (1 - f0) * pow(1 - max(dot(-dir, normal), 0), 5)
    bounce.depth = ray.depth + 1
    traceRayEXT(scene, opaque, 0xFF, 0, 0, 0, point + normal * 0.001,
                0.0, reflect(dir, normal), 100.0, 1)
    ray.colour = F * bounce.colour

@mine

@seen Stage 3 passes, and from here on the app runs. The balls are mirrors; the floor is still plain squares, and
the four checks of its polish fail until Step 13.

## Step 13 · The floor, polished {think}

@job
`floor.rchit`, whole: the floor keeps its squares and gains a polish. Where a ray meets the floor, a mirror ray goes up
in the mirror direction, and **Schlick's Fresnel with F0 = 0.04** says how much of what it sees covers the square: a
little where you look down on the floor, nearly all of it far off, where you see it at a grazing angle. At depth
`bounces` the floor is its plain square. Its result: the finished app; the balls stand on their [[reflections]] and the far
floor fades into the sky.

@idea
1. **The same mirror ray, a flat [[surface]].** The floor's normal is up, (0, 1, 0), everywhere; the mirror direction
   is `reflect(dir, normal)` as the balls'; the ray starts 0.001 above the point, tmin 0, one level deeper.
2. **A dielectric's Fresnel.** Glass and most plastics: about 4% square on, F0 = 0.04, the same for every colour,
   rising to all of it at a grazing angle (Lesson 38, Steps 1 and 2; water is lower, 0.020). The polished floor takes
   0.04. c is the cosine between the normal and the way back
   to the camera, `-dir`: `dir` points down into the floor, so `dot(dir, normal)` is negative for every ray that meets
   it.
3. **Split, not added.** What the [[surface]] [[reflects]] does not also go in: F of the light is the [[reflection]] and 1 - F
   the square's own colour ([Lesson 38](lesson:38#step-4), Step 4). `mix(square, seen, F)` is exactly
   `(1 - F) square + F seen`.
4. **What it shows.** Worked out from the camera's numbers (not measured): down the picture's middle, at its bottom
   row the camera looks down at the floor at 31 degrees and F is 0.065, the squares faintly shining; at row 248, under
   the balls, 17.5 degrees and 0.20; above that the chrome ball hides the floor. At the far check's pixel, (620, 212),
   10.4 degrees and 0.39; towards the horizon F nears 1, and the dark squares
   show the sky as much as the light ones do: the checkerboard fades out before the horizon. Under each ball, its
   [[reflection]].

@plan
1. `floor.rchit`: declare the scene, the `Bounces` push constants, the second payload `bounce` at location 1, and
   `kF0`, `0.04`.
2. In `main`, after the square's colour: the normal, (0, 1, 0); if the ray's depth is `bounces` or more, the colour is
   the square's; return.
3. c, `max()` of `dot()` of the reversed direction and the normal, and 0; F, `kF0` plus one less `kF0` times `pow()` of
   one less c, 5.
4. The mirror ray as the balls': `bounce`'s depth one more, from the point plus the normal times 0.001, tmin 0, in
   `reflect()` of the direction and the normal, payload location 1.
5. The colour: `mix()` of the square, what `bounce` saw, and F.

@rules
== The mirror ray
the direction `reflect(dir, normal)` | measured with `reflect(-dir, normal)`: every floor ray went down into the floor, and the floor showed only its squares, 4 of 8 (run a02).
from the point [[moved]] 0.001 up, tmin 0 | measured from the point itself with tmin 0: some mirror rays met the floor at once, and a far dark square that shows the sky evenly turned to grain, 7 of 8 (run a04).
a mirror ray traced from the floor | measured without it: the floor plain, no [[reflections]], 4 of 8 (run a08).
== How much shows
F = 0.04 + 0.96 (1 - c)^5, c = max(dot(-dir, normal), 0) | measured with 0.04 at every angle: the far floor stayed dark, 4 of 8 (run a10). With c taken against `dir`: c was 0 everywhere, F was 1, and the floor was a perfect mirror, 4 of 8 (run a11); fixit 130a is this mistake.
the colour `mix(square, seen, F)` | measured the other way round, `mix(seen, square, F)`: the near floor showed mostly its [[reflection]], 4 of 8 (run a12).

@checks And "The floor's mirror rays do not hit the floor they leave", passing since Step 12 only because the floor traced nothing: from here its mirror rays could meet the floor they leave (run a04).

@hint
`mix(a, b, t)` is `a (1 - t) + b t`: t is the share of b. The trap: c is taken with `-dir`, the way back to the camera,
not with `dir`.

@pseudo
layout(location = 1) rayPayloadEXT Ray bounce; const float kF0 = 0.04

main, after base:
    normal = (0, 1, 0)
    if ray.depth >= limit.bounces: ray.colour = base; return
    F = kF0 + (1 - kF0) * pow(1 - max(dot(-dir, normal), 0), 5)
    bounce.depth = ray.depth + 1
    traceRayEXT(scene, opaque, 0xFF, 0, 0, 0, point + normal * 0.001,
                0.0, reflect(dir, normal), 100.0, 1)
    ray.colour = mix(base, bounce.colour, F)

@mine

@seen


## Step 14 · App B: the app, its option, and a device {think}

@job
The three C++ files of App B in a first form that runs: `main.cpp`, `Neon.hpp` and `Neon.cpp`. The class `Apps::Neon`
has one option, `--rays`, the rays each floor pixel sends into its lobe, 64 unless the command line says otherwise.
`Setup` refuses 0 rays before anything else, then makes a device that can build acceleration structures and run a ray
tracing [[pipeline]], as App A's. Each frame clears the target to the night's colour at the horizon and leaves it in the
layout the framework expects. Its result: a frame of one colour (`RunApps` runs the app from Step 19 on, since stage 3
stops it first). `--rays 0` ends `Setup` with `InvalidArgument` before any device is made.

@idea
1. **The same skeleton as App A's.** The class, `main`'s one line, an option declared in the constructor, `Setup` as
   steps, and a frame that clears the target: Step 8's, with other names.
2. **An option checked before the device.** Every floor pixel divides by the number of rays, so 0 is refused at once,
   in a first step of its own: an option that cannot work is said before anything is made.
3. **The same device.** A ray tracing [[pipeline]] and the structures it traces: three extensions and three features,
   as App A's (Step 8). This app's rays go two levels deep, the camera's and the lobe's, always: it assumes the GPU
   allows 2 and does not read the limit as App A does; the course's GPU allows 31.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Neon.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Neon`.
2. `Neon.hpp`: the class `Neon`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the overrides `Setup` and `ExecuteIteration`, and a member `rays_`, a `uint32_t` of `64u`.
3. `Neon.cpp`: in an unnamed namespace, `kNight`, a `VkClearColorValue` of `0.06f`, `0.07f`, `0.12f` and `1.f`. The
   constructor passes the name `"Neon"` and a one-line brief to `App`, and calls `AddOption()` with `"rays"`, a
   sentence of help, and `rays_`.
4. `Setup`: return `RunSteps()` of two steps. `"rays"`: if `rays_` is 0, return `Failed()` with
   `ErrorCode::InvalidArgument` and a sentence; otherwise `Ok()`. `"device"`: as App A's.
5. `ExecuteIteration`: as App A's Step 8, with `kNight` as the clear colour.

@rules
the class `Apps::Neon`, derived from `FRG::Framework::App`, in `Source/Neon.hpp` and `Source/Neon.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program, and the README asks for these names.
`--rays 0` refused with `InvalidArgument`, before the device | Step 19 divides by it. Checked only by reading it: the checks run with 64.
the three extensions and the three features | as App A's (Step 8).

@checks Stage 3 first looks for `Source/Shaders/floor.rchit`, which Step 17 writes: no check is read until then.

@hint
App A's Step 8 is all of this but the option's check. A step's lambda may return `Failed(...)` in one place and `Ok()`
in another: both give a `Result<void>`, so it needs no return type written.

@pseudo
main(argc, argv): return Run<Apps::Neon>(argc, argv)
Neon(): App("Neon", "Neon bars over a wet floor ...")
    AddOption("rays", "Rays into the lobe ...", rays_)
Setup: return RunSteps("Setup", {
    "rays":   if rays_ == 0: return Failed(InvalidArgument, "--rays ...")
    "device": as App A's })
ExecuteIteration(frame): as App A's Step 8, cleared to kNight

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 17 writes.

## Step 15 · Hit records for every geometry and ray type {think}

@job
A step of `Setup`, `"hit records"`, and the function it calls, `PlanRecords`: Lesson 124's plan of this scene's hit
records, made before anything is built, since the [[instances]] need its offsets. Two ray types, the camera's (0) and the
lobe rays' (1); nine [[instances]], in instance order: the floor, whose bottom level will hold four geometries, one a
strip, its records its own; then the eight bars, one geometry each, sharing one block. Its result: the requests and the
plan, kept as members, and a log line. A plan `ValidateHitPlan` refuses ends `Setup` with `InvalidArgument`.

@idea
1. **Two ray types, because two rays see differently.** A camera ray that meets the floor runs the floor's shader,
   which sends 64 lobe rays; a lobe ray that meets anything needs only a colour. A camera ray that meets a bar draws the
   tube with its white-hot middle; a lobe ray that meets a bar takes its plain glow, one of 64 averaged into a blur.
   Every trace passes record stride 2 and record offset its ray type, and the table holds a record for each pair
   ([Lesson 124](lesson:124#step-1), Step 1).
2. **A block for the floor's four geometries.** The floor is one [[instance]], but each strip is a geometry of its own
   and needs its own record, since each will hold its own roughness (Step 18): 4 geometries times 2 ray types, a block
   of 8 records, geometry g's ray type r at 2g + r inside it.
3. **One shared block for the eight bars.** Eight copies of one box, shaded one way: they share a key, so the plan
   gives the first a block of 1 x 2 records and the other seven the same block (Lesson 124, Step 8; its Step 5
   measures it).
4. **The plan.** `PlanHitRecords` ([Lesson 124](lesson:124#step-8), Step 8) of the nine requests and 2 ray types:
   offsets 0 for the floor and 8 for every bar, 10 records in all. `ValidateHitPlan` (Step 9) checks it. The figure
   shows the ten records.

@figure records

@plan
1. `Neon.hpp`: a function `PlanRecords`; members `requests_`, a vector of `RayTracing::InstanceHitRequest`, and
   `plan_`, a `RayTracing::HitRecordPlan` (both are in `RayTracing/HitRecordPlan.hpp`).
2. `Neon.cpp`, in the unnamed namespace: `kCameraRay`, `kLobeRay` and `kRayTypes`, `0u`, `1u` and `2u`; `kStrips`,
   `4u`; `kBars`, `8u`.
3. `Setup`: a step `"hit records"` after the device's, that calls `PlanRecords()`.
4. `PlanRecords`: empty `requests_`; add the floor's request, `kStrips` geometries and `RayTracing::kUniqueBlock`; then
   `kBars` times a request of 1 geometry and share key `1u`.
5. `plan_` is `PlanHitRecords()` of the requests and `kRayTypes`; if `ValidateHitPlan()` of the plan and the requests
   has a problem, return `Failed()` with `ErrorCode::InvalidArgument` and the first one.
6. Log the README's line: the record count, the number of requests, the ray types, and the offsets of [[instances]] 0
   and 1.

@rules
the floor first, then the eight bars: the plan's order is the top level's | an [[instance]]'s offset is read by its place (Step 16 gives [[instance]] i offset i of the plan).
the floor's request of 4 geometries, its own block | each strip has its own record, and so its own roughness. Checked only by reading it: no run changes the request (run b19, Step 16, changes the order the strips are built in).
the bars sharing one key | eight copies need one block. Measured with each bar's records its own: the plan grew to 24 records and the table to 1,280 bytes, and the picture did not change: 0 pixels unlike App B's (`renders/kept.out`); all five stages passed, 7 of 7 (run b18): sharing saves records; it changes nothing that is drawn.
2 ray types in the plan | the traces pass stride 2 (Steps 17 and 19). Measured with a plan of 1 ray type and the traces left as they were: the bars' records at 4, and records run that the plan did not mean: strips 0 and 1 dark, patch means 0.0257 and 0.0230, and strips 2 and 3 a flat bright green, 0.3969 and 0.3333, 3 of 7 (run b17).

@checks Still stage 3.

@hint
`requests_.push_back({kStrips, RayTracing::kUniqueBlock})` makes a request from its two fields, in order. The
plan's `instanceOffsets` holds one offset an [[instance]].

@pseudo
PlanRecords:
    requests_ = {{4, kUniqueBlock}}
    for k in 0 .. 7: requests_.push_back({1, 1})
    plan_ = PlanHitRecords(requests_, 2)
    if ValidateHitPlan(plan_, requests_) not empty: Failed(...)
    log "hit records: 10 for 9 instances and 2 ray types; the floor's
         at 0, the bars' at 8"

@mine

@seen Still stage 3. `RunApps` runs the app from Step 19 on; the plan's line is then in `Output/RunApps/Neon.log`:
`hit records: 10 for 9 instances and 2 ray types; the floor's at 0, the bars' at 8`.

## Step 16 · A floor of four strips, and eight bars {think}

@job
A step `"scene"` and `BuildScene`: the floor's bottom level of four geometries, one a strip; the bar's bottom level, a
cube; and a top level of nine [[instances]], each with the binding table offset the plan gave it and a custom index
that is its place, 0 the floor and 1 to 8 the bars, by which the shaders colour the bars. Its result: three structures,
and a log line. A geometry `ValidateTriangles` refuses, or an [[instance]] `MakeInstance` refuses, ends `Setup` with
`InvalidArgument`; a build that fails comes back as it was.

@idea
1. **Four geometries in one bottom level.** A bottom level is built from a list of geometries, and each keeps its
   place in it: the geometry index a hit reports, which the record formula multiplies by the ray's stride
   ([Lesson 123](lesson:123#step-1), Step 1). So strip g must be geometry g, in the order the plan counted.
2. **One buffer, four windows.** The four strips' 16 vertices go in one buffer and their 24 indices in another. Each
   geometry reads the same vertices but its own 6 indices: its index address is the buffer's plus 24 bytes times g, 6
   indices of 4 bytes. `ValidateTriangles` checks each.
3. **The buffers live until both builds are done.** Both bottom levels are built from `HostBuffer`s made in this
   function; a build waits until it has run, so the buffers may go when the function ends, after the last one.
4. **The offsets are the plan's.** [[Instance]] i's `sbtOffset` is `plan_.instanceOffsets[i]`: 0 for the floor and 8 for
   each bar. Its custom index is i, which tells `neon.rchit` and `seen.rchit` which bar it is.
5. **The bars.** Eight, two over each strip: the cube scaled to 0.18 by 2.4 by 0.18 and stood on the floor at z = -2.5,
   x from -3.5 to 3.5, 1 apart.

@plan
1. `Neon.hpp`: a function `BuildScene`; members `floor_`, `bar_` and `scene_`, each an `std::optional` of
   `RayTracing::AccelerationStructure`.
2. `Neon.cpp`: in the unnamed namespace, `kStripWidth`, `kFloorNear` and `kFloorFar`, `2.f`, `8.f` and minus `8.f`; `kBarZ`,
   `kBarHeight` and `kBarSide`, minus `2.5f`, `2.4f` and `0.18f`. A step `"scene"` after the plan's.
3. `BuildScene`: a `Common::Mesh` of the four strips, each four `Vertex3D`s and six indices as the README gives them;
   `MakeCube()` of `1.f`. Four `HostBuffer()`s, the strips' and the cube's vertices and indices, with the usages of App
   A's; each one's `DeviceAddress()`.
4. A lambda that makes a `TriangleMeshDesc` of a vertex address and count and an index address and count, refuses with
   `ValidateTriangles()`'s first problem, and adds `DescribeTriangles()` of it to a vector.
5. The floor: for strip g, the strips' vertices, all 16, and the indices from 24 times g bytes on, 6 of them;
   `BuildBottomLevel()` of the four into `floor_`. The bar: one geometry of the cube's, into `bar_`.
6. A lambda that adds an [[instance]] of a matrix, a place i and a structure: custom index i, `sbtOffset` the plan's
   offset of i, through `MakeInstance()`.
7. The floor, as it is, at 0; bar k at k + 1: scaled by the side, the height, the side, then [[moved]] to x, half the
   height, `kBarZ` (the product translate times scale). `BuildTopLevel()`; the README's log line.

@rules
strip g the floor's geometry g, in the README's order | a hit's geometry index chooses its record (Step 18 puts strip g's roughness in record 2g). Measured built in the other order: 5 of 7 (run b19).
each [[instance]]'s `sbtOffset` the plan's offset of its place | measured with the bars' offset 0: the bars ran the floor's records, 6 of 7 (run b13).
the bars' custom indices 1 to 8 | `neon.rchit` and `seen.rchit` colour bar k by `(k - 1) % 4`; the checks read the colours.

@checks Still stage 3.

@hint
Address arithmetic is plain addition on a `VkDeviceAddress`: `*indexAddress + g * 6u * sizeof(uint32_t)`.
`BuildBottomLevel` takes a `std::span<const RayTracing::BlasGeometry>` of the vector.

@pseudo
strips: for g in 0 .. 3: x0 = (g - 2) * 2, x1 = x0 + 2
    vertices (x0, 0, -8), (x1, 0, -8), (x0, 0, 8), (x1, 0, 8)
    indices base + 0, 2, 1, 1, 2, 3
box = MakeCube(1); four HostBuffers and their addresses
describe(vertexAddress, vertexCount, indexAddress, indexCount, out)
for g: describe(strips' vertices, 16, indices + g * 24, 6, floorGeoms)
floor_ = BuildBottomLevel(floorGeoms); bar_ = BuildBottomLevel(box)
add(place, i, mesh): customIndex i, sbtOffset plan_.instanceOffsets[i]
add(identity, 0, floor_)
for k in 0 .. 7: x = (k + 0.5 - 4) * 1
    add(translate(x, 1.2, -2.5) * scale(0.18, 2.4, 0.18), k + 1, bar_)
scene_ = BuildTopLevel(instances); log

@mine

@seen Still stage 3. Its log line, from Step 19 on: `the scene: a floor of 4 strips and 8 bars, a top level of 1608 bytes`.

## Step 17 · Five shaders, the picture, and the pipeline {think}

@job
The five shaders, `camera.rgen`, `night.rmiss`, `neon.rchit`, `seen.rchit` and `floor.rchit`, the last in a first form
that is only the floor's own dark colour; the picture and the set, as App A's; and the [[pipeline]]: five groups in the
order the table will name them, a recursion depth of 2, and 4 bytes of push constants for the hit shaders. Its result:
the [[pipeline]]. Nothing traces yet, and `RunApps` runs the app from Step 19 on.

@idea
1. **The camera passes stride 2.** Its ray is ray type 0: record offset 0, **record stride 2**, the plan's ray types
   (Step 15), miss index 0. With stride 2, a hit on the floor's geometry g runs record 0 + 2g + 0 = 2g, the strip's own;
   with stride 0, every strip would run record 0, strip 0's.
2. **Three hit shaders, one job each.** `neon.rchit` is a bar seen by the camera: the tube's colour, white towards the
   middle of the face you see, worked out from the hit point in the box's own space (`gl_ObjectRayOriginEXT` and
   `gl_ObjectRayDirectionEXT`, where the box runs from -0.5 to 0.5). `seen.rchit` is anything a lobe ray meets: a bar's
   plain glow, 4 times its colour, since a neon tube is far brighter than a picture's white and its [[reflection]] must
   still shine after a dark floor's F takes its share; or, custom index 0, the floor's own colour. `floor.rchit` will
   send the lobe rays (Step 19); for now, the floor's own colour.
3. **The groups.** Camera (0), night (1), then three triangle hit groups: floor (2), neon (3), seen (4). Step 18 tells
   the table which record runs which.
4. **Two levels.** The camera's ray is level 1; the lobe rays, traced by the floor's hit shader, level 2. A lobe ray's
   hit shaders trace nothing.

@plan
1. The five shaders, as the README gives them; `floor.rchit` for now declares only its incoming payload and sets the
   colour to (0.015, 0.015, 0.02).
2. `Neon.hpp` and `Neon.cpp`: the picture, the set, `MakeResources` and the steps as App A's Step 10; the five group
   numbers `kRaygenGroup` to `kSeenGroup`.
3. `MakePipeline`: `AddShader()` of the five; `AddGeneralGroup()` of the camera and the night;
   `AddTriangleHitGroup()` of the floor, the neon and the seen, in that order; `SetMaxRecursionDepth()` of `2u`, the
   set's [[layout]], `AddPushConstantRange()` of 4 bytes for `VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR`.

@rules
== The traces
the camera's ray with record offset 0 and record stride 2 | ray type 0, the plan's stride (Step 15). Measured with stride 1: strip g's camera rays ran record g, the wrong strips' and the wrong ray type's records, 5 of 7 (run b11).
== The shaders
`neon.rchit` and `seen.rchit` colour bar k by `(k - 1) % 4` of the README's four colours; `seen.rchit` 4 times as bright | the checks read the bars and their [[reflections]].
the groups in the order camera, night, floor, neon, seen | Step 18 names them by these numbers. Checked only by reading it: no run builds the groups in another order.
a recursion depth of 2 | the floor's hit shader traces the lobe rays, one level below the camera's: a trace must not go deeper than the depth the [[pipeline]] was made with (`VUID-vkCmdTraceRaysKHR-maxPipelineRayRecursionDepth-03679`). Checked only by reading it: Lessons 120 and 127 measured a depth of 1 for one level too few and saw nothing wrong, so no run here tries it.

@checks Still stage 3: stage 3 looks for the lobe rays in `floor.rchit`, which Step 19 traces.

@hint
`gl_ObjectRayOriginEXT + gl_ObjectRayDirectionEXT * gl_HitTEXT` is the hit point in the [[instance]]'s own space: the
unit cube's, before it was scaled. `%` on an `int` works as in C++.

@pseudo
camera.rgen: dir as App A's, kEye (0, 1.1, 4.2), kLookAt (0, 0.8, -2.5)
    traceRayEXT(scene, opaque, 0xFF, 0, 2, 0, kEye, 0.001, dir, 100, 0)
night.rmiss: colour = mix(horizon, zenith, sqrt(clamp(dir.y, 0, 1)))
neon.rchit:  local = objectOrigin + objectDirection * gl_HitTEXT
             across = 1 - 2 |local.x|
             colour = mix(kNeon[(index - 1) % 4], white, across^3)
seen.rchit:  colour = index == 0 ? kFloor : 4 * kNeon[(index - 1) % 4]
floor.rchit: colour = kFloor                      (until Step 19)
MakePipeline: five AddShader; groups camera, night, floor, neon, seen
    SetMaxRecursionDepth(2), the set, push 4 bytes for closest hit

@mine

@seen Still stage 3.

## Step 18 · The table, each strip's roughness in its record, and the trace {think}

@job
`MakeTable`: the binding table of one ray generation record, one miss record and the plan's 10 hit records, each record
a handle and then 8 bytes of the app's own data, a `StripRecord` of two floats. The hit list comes from Lesson 124's
`HitGroupsFor`; then each strip's roughness and F0 are written after the handle of its camera-ray record, the record
`RecordFor` names. Then the frame: the trace and the blit, as App A's. Its result: the table and a frame that traces;
`RunApps` still stops at stage 3, so the app first runs at Step 19. Logged: `the binding table: B bytes; R hit records at H, S bytes apart`.

@idea
1. **Room for data in every record.** `PlanSbt`'s last argument is the bytes of data each record carries after its
   handle ([Lesson 123](lesson:123#step-9), Step 9): 8 here, so each stride is 32 + 8 rounded up to the handle
   alignment, 16: 48 bytes. On this GPU the table is 608 bytes, its hit records from byte 128.
2. **Which group each record runs.** `HitGroupsFor` ([Lesson 124](lesson:124#step-10), Step 10) asks a function for
   each [[instance]], geometry and ray type, and lays the answers out in record order: ray type 1, the seen group,
   whatever was hit; ray type 0, the floor's group for [[instance]] 0 and the neon group for the bars. `FillSbt` writes
   their [[handles]].
3. **A strip's data, where its shader reads it.** A closest-hit shader reads the data of the record that ran it through
   a `shaderRecordEXT` buffer: the bytes after the handle. Strip g's camera-ray record is `RecordFor(plan, 0, g, 0)`,
   2g; its bytes start at the hit region's offset, plus the record times the stride, plus the handle's 32. The lobe-ray
   records' data are never written: `seen.rchit` reads none of them.
4. **The trace.** As App A's Step 11, with `rays_` pushed.

@plan
1. `Neon.hpp`: a public struct `StripRecord` of two floats, `roughness` and `f0`; `MakeTable`; `table_` and the four
   regions. `Neon.cpp`: `kGroups`, `5u`; `kStripRecords`, the README's four rows; a step for the table.
2. `MakeTable`: the limits; the [[layout]] by `PlanSbt()` of 1 miss record, the plan's `recordCount`, 0 callables, and
   the size of `StripRecord`; the [[handles]]; the buffer and its start, `ValidateSbt()`, as App A's.
3. The hit list: `HitGroupsFor()` of the plan, the requests, and a lambda of an [[instance]], a geometry and a ray type
   that gives `kSeenGroup` for `kLobeRay`, and otherwise `kFloorGroup` for [[instance]] 0, `kNeonGroup` for the others.
4. `FillSbt()` with `kRaygenGroup`, the miss group `kNightGroup`, the hit list, no callables; refused:
   `ErrorCode::InvalidArgument`.
5. For each strip g: the record, `RecordFor()` of the plan, 0, g and `kCameraRay`; `std::memcpy()` of
   strip g's entry of `kStripRecords` to the table's bytes from the hit region's offset, plus the record times the hit stride, plus
   the handle size.
6. `Flush()`; the four regions; the README's log line.
7. `ExecuteIteration`: the trace and the blit as App A's Step 11, `rays_` pushed for the closest-hit stage.

@rules
each strip's data after the handle of its camera-ray record | measured written into the lobe-ray records instead: the camera-ray records' data were never written: strips 0 and 1 came out sharp as mirrors and strips 2 and 3 black, 4 of 7 (run b14). Those records hold whatever the buffer's memory held, since nothing zeroes it: five runs here drew the same picture (`renders/kept.out`), but that is this GPU's memory, not a rule. Measured written at the record's start, over the handle: the floor came out one flat colour with no reflections, the same mean, 0.0837, in every patch, 1 of 7 (run b15).
`PlanSbt` with 8 bytes of record data | "A record is a handle followed by recordDataBytes of your own data" (the header). Measured with none: the stride was 32, and each strip's 8 bytes went over the first 8 bytes of the next record's handle: records 1, 3, 5 and 7, the strips' lobe-ray records. No ray runs those: a lobe ray leaves 0.001 above the flat floor going up, so it never meets the floor, and the camera's rays use record offset 0. So the broken [[handles]] cannot show on any GPU. What can is the read: each strip's shader read its 8 bytes past the end of its own 32-byte record, where they had been written. On this GPU the picture did not change, 0 pixels unlike App B's (`renders/kept.out`), and all five stages passed, 7 of 7 (run b16). That such a read works elsewhere is checked only by reading it.
the hit list from `HitGroupsFor`, the lobe rays' records the seen group | the plan's records in its order: a record no [[instance]] reaches keeps group 0 (Lesson 124, Step 10).

@checks Still stage 3.

@hint
The bytes of a record: `table.data() + layout.hit.offset + record * layout.hit.stride + limits.handleSize`, where
`table` is the span from the table's start. A lambda given to `HitGroupsFor` returns a `uint32_t` and takes three.

@pseudo
layout = PlanSbt(limits, 1, plan_.recordCount, 0, sizeof(StripRecord))
handles, table_, start, ValidateSbt as App A's
hit = HitGroupsFor(plan_, requests_, (instance, geometry, rayType) ->
          rayType == kLobeRay ? kSeenGroup
          : instance == 0 ? kFloorGroup : kNeonGroup)
FillSbt(table, layout, limits, handles, raygen, {night}, hit, {})
for g in 0 .. 3:
    record = RecordFor(plan_, 0, g, kCameraRay)
    memcpy(table + hit.offset + record * hit.stride + handleSize,
           &kStripRecords[g], 8)
Flush; regions; log
each frame: as App A's, push rays_

@mine

@seen Still stage 3: stage 3 waits for the lobe rays, and the app first runs at Step 19.

## Step 19 · The lobe: rough reflections {think}

@job
`floor.rchit`, whole: the topic of this lesson, rough. Each camera ray that meets the floor sends `rays` lobe rays.
Each draws a **facet normal** h from GGX's distribution for its strip's roughness, mirrors the camera's ray in it, and
traces that ray, ray type 1; what each sees is weighted by Lesson 39's microfacet BRDF times the cosine, over the
chance of drawing that direction, and the weighted colours are averaged. The strip's roughness and F0 come from its own
record. Its result: the finished app; the bars' [[reflections]], sharp on the glassy strip, long and soft on the rough.

@idea
1. **A rough [[surface]] is many tiny mirrors.** Lesson 39's microfacets: each facet is a mirror, turned its own way. The
   light a pixel sends to the eye is the sum over every direction l it can come from, of the BRDF f(l) times what
   arrives from l times the cosine `n . l`. A mirror has one such l; a rough floor has a whole **lobe** of them.
2. **The sum, by averaging rays.** Trace rays in directions drawn at random, each with a known chance `pdf(l)`, and
   average `f(l) (n . l) seen(l) / pdf(l)`: the average tends to the sum as the rays grow many. Rays drawn where f is
   large waste less: the facets that matter are those near n for a smooth strip, spread wide for a rough one.
3. **Draw the facet, mirror the ray.** GGX's D says how densely the facets face each direction h. With two numbers u and
   v from 0 to 1, `cos h = sqrt((1 - u) / (1 + (a² - 1) u))` and the angle round the normal `2 pi v` draw h with chance
   D(h) times `n . h`; l is the camera's ray mirrored in h, `reflect(dir, h)`, and the chance of l is
   `D (n . h) / (4 (v . h))`. The figure shows a narrow lobe and a wide one.
4. **The weight: D and the 4 cancel.** Lesson 39's specular part is `f = D G F / (4 (n . l)(n . v))`
   ([Lesson 39](lesson:39#step-9), Step 9). Times `n . l`, over the chance: `G F (v . h) / ((n . v)(n . h))`. D shapes
   which rays are traced; G and F weigh them. a is the roughness squared and k is `(roughness + 1)² / 8`, as in
   Lesson 39; F is Schlick's of `v . h`, the facet's own angle. Lesson 39 (Step 5) notes that Karis keeps this k for
   lights alone: on light from the surroundings, as the lobe rays gather here, "the results at glancing angles will be
   much too dark". App B keeps it all the same, so that its BRDF is Lesson 39's, term for term; the checks' bands are
   measured with it.
5. **Below the floor, nothing.** A facet tilted far enough mirrors the ray down into the floor: `n . l` is 0 or less,
   and that ray adds nothing, but still counts in the average, since its chance was part of the draw.
6. **Numbers that look random, the same everywhere.** u and v come from PCG's hash of the pixel and the ray's number:
   different for every pixel and every ray. The integers are the same on every run and every GPU; the float maths
   after them (the conversion, `sqrt`, `cos`) may differ in the last bits from GPU to GPU.
7. **Ray type 1.** Each lobe ray passes record offset 1 and stride 2: whatever it meets runs `seen.rchit`, the plain
   glow. It starts 0.001 above the floor, tmin 0, as App A's mirror rays.

@figure lobe

@plan
1. `floor.rchit`: declare the scene, the `Lobe` push constants, the `Strip` record buffer, and a second payload,
   `seen`, a `vec3` at location 1. `kPi`; `kFloor`; the README's `Hash`; `G1` of a cosine and k.
2. In `main`: the direction, the point, the normal (0, 1, 0), v the reversed direction, `nv` the larger of their dot
   and 0.0001, a the roughness squared, k as Lesson 39's.
3. A sum, 0. For each s below `rays`: the seed, nested: `Hash()` of s, added to the pixel's y and hashed again, then
   added to its x and hashed again; u and v, `Hash()` of the seed and of the seed plus 1, over 2 to the 32.
4. cos h from u and a as the README gives; sin h; h from them and 2 pi times v; l, `reflect()` of the direction and h.
5. If `dot()` of the normal and l is 0 or less, go on to the next ray. Otherwise `vh`; G, `G1()` of n . l times
   `G1()` of `nv`; F, Schlick's of `vh` with the strip's F0; the weight, G F `vh` over `nv` times cos h.
6. `traceRayEXT()` opaque, 0xFF, record offset 1, stride 2, miss 0, from the point plus the normal times 0.001, tmin
   0, along l, tmax 100, payload location 1; add the weight times `seen` to the sum.
7. The colour: `kFloor` plus the sum over `rays`.

@rules
== The lobe
l = `reflect(dir, h)`, the camera's ray mirrored in the facet | measured with `reflect(v, h)`: every lobe ray pointed down, and the floor showed nothing, 2 of 7 (run b02).
h drawn from GGX's D: `cos h = sqrt((1 - u) / (1 + (a² - 1) u))` | the weight assumes this chance. Measured with the facets' heights drawn evenly, `cos h = 1 - u`: the glassy strips lost their [[reflections]], 1 of 7 (run b04).
the sum divided by `rays`, every ray counted | measured divided by the rays that left above the floor: the rough strips too bright, 5 of 7 (run b03).
from the point [[moved]] 0.001 up, tmin 0, record offset 1 and stride 2 | measured from the point itself: some lobe rays met the floor they left, and the [[reflections]] came out streaked and dimmer, 3 of 7 (run b01). With record offset 0: the lobe rays ran the camera's records, 3 of 7 (run b12).
a lobe ray traced from the floor | stage 3's check looks for it. Measured with the floor adding its own colour in place of each ray's: stage 3 stopped (run b20).
the seed from the pixel and the ray's number | measured with the ray's number alone: every pixel drew the same directions, and the rough strips' grain turned into streaks; 56,444 pixels changed, but every patch stayed inside its band, and all five stages passed, 7 of 7 (run b05, `renders/kept.out`). Checked only by reading it, and by looking.
== Lesson 39's terms
a = roughness² | measured with a = roughness: every strip rougher than it should be, its [[reflections]] wider and dimmer, 3 of 7 (run b06).
G = G1(n . l) G1(n . v) | measured with no G: every [[reflection]] far too bright, 1 of 7 (run b07); with the [[view]]'s G1 only: too bright, 3 of 7 (run b09).
F of `v . h` | measured of `n . v`: strip 2's [[reflection]] too bright, 6 of 7 (run b08).
the weight G F (v . h) / ((n . v)(n . h)) | measured as G F alone: the rough strips too dark, 5 of 7 (run b10).

@checks

@hint
`float(Hash(seed)) / 4294967296.0` is a number from 0 to 1: a float holds 24 bits, so the top 128 hash values may
round up to 2 to the 32, and u is then 1, cos h 0, a facet lying flat; its l points down, and the code skips it. A `shaderRecordEXT` buffer is declared
like a storage buffer, `layout(shaderRecordEXT, std430) buffer Strip { float roughness; float f0; } strip;`, with no
set or binding. The trap: `continue` for a ray into the floor, not `break`, and the average still over every ray.

@pseudo
for s in 0 .. rays - 1:
    seed = Hash(px + Hash(py + Hash(s)))
    u = Hash(seed) / 2^32; v = Hash(seed + 1) / 2^32
    cosH = sqrt((1 - u) / (1 + (a*a - 1) * u)); sinH = sqrt(1 - cosH^2)
    h = (sinH cos(2 pi v), cosH, sinH sin(2 pi v))
    l = reflect(dir, h); nl = dot(n, l); if nl <= 0: continue
    vh = max(dot(view, h), 0); G = G1(nl, k) * G1(nv, k)
    F = f0 + (1 - f0) * (1 - vh)^5
    traceRayEXT(scene, opaque, 0xFF, 1, 2, 0, point + n * 0.001, 0, l,
                100, 1)
    sum += G * F * vh / (nv * cosH) * seen
colour = kFloor + sum / rays

@mine

@seen

# Run it

## Step 20 · Run it {quick}

```
REM Linux: ./RunApps.sh 130
RunApps.bat 130
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or on a
hardware GPU, and no window was opened: this machine has no display. The checks' colours are lavapipe's; App B's
patches are means over many pixels, so that a GPU whose sums round a little differently still lands inside them, but no
other GPU was run.

An earlier form of this lesson's app, one compute shader with ray queries (Part 1 measures a later form of its
shader), was run on Windows with an AMD Radeon RX 9070 XT on 10 November, and passed. These two apps have not been.

Then play; each of these was run here (`renders/kept.out`). App A: `--bounces 0` (no mirror rays: the balls black, the
floor plain squares; 1 of 8 checks pass), `--bounces 1` (each ball shows the others black, and so does the floor below
each ball; 7 of 8) and `--bounces 12` (hardly a change: 1,068 pixels, by at most 27 of 255; 8 of 8). App B: `--rays 1`
(one lobe ray a pixel: the reflections turn to grain; 5 of 7) and `--rays 256` (smoother, from four times the rays; 7 of
7). The checks are made for the defaults, so a run with another number may fail some of them.

@box At work
Renderers trace [[reflections]] where a rasterised [[reflection]] cannot see: what is off screen, behind the camera, or under
an object. They start from the rasterised [[surface]], trace one ray a pixel or fewer, often at a lower resolution, and
denoise; rough [[surfaces]] scatter their [[reflection]] rays and need more of them, which is why App B's rough strips are
grainy at 64. The shading of what a [[reflection]] ray hits is usually simpler than the camera's, since only a share of it
shows: App B's second ray type is that choice.
@end

# Where this shows up next

- [Lesson 131](lesson:131) is traced ambient occlusion.
