lesson: 130
title: Traced reflections
emoji: 🪞
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 129, about ten minutes. A colleague's check says a scene may reach 4,096 before the shadow-ray
offset swallows a 0.1 contact shadow. Before you open a hint, say how far 256 float steps move a coordinate just under
4,096.

@fixit 129a

# Before you start

@outcome
Two apps of yours on your framework, and `RunApps` checks both. App A, **mirror balls**: chrome, gold, copper and
black glass balls over a polished checkerboard, drawn by a ray tracing [[pipeline]]. Every [[surface]] a ray meets
sends a second ray in the mirror direction and shows what it meets, as much of it as **Schlick's Fresnel** says. The
balls show each other, up to four mirror rays deep. App B, **neon**: eight neon bars at night over a wet floor of four
strips, from glassy to rough. Each floor pixel sends 64 rays into its strip's lobe, the shape of its BRDF
([Lesson 35](lesson:35#step-3), Step 3): here the directions round the mirror one that the strip's tiny facets send
light into. The bars' [[reflections]] run down the floor, sharp on the glassy strip and smeared on the rough. Measured
first, on the course's GPU, with a program in plain Vulkan: one [[reflection]] ray from a polished floor, and what
each mistake in it does.

**Time:** about four hours. Ten minutes of warm-up, forty of reading with measurements, then twelve steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A second ray, in the mirror direction {background}

Lesson 129's second ray went towards a light and asked only whether anything was in the way. A [[reflection]] ray asks
what is there. Part 1 measures one, with a program in plain Vulkan (`renders/measure130.cpp`) and one compute shader
with ray queries (`renders/part1/shader.comp`). It traces the camera's ray from (0, -2.4, 0.6) towards (0, 0, -0.4), a
60-degree [[view]], z up. Where it meets the floor, custom index 0, it traces a second ray in the mirror direction. It
colours the floor by what that ray meets: the arrow's head or shaft, the sky, or, if it meets the floor, the floor's
own dark grey, 0.1. Your two apps (Step 5) do the same with a ray tracing [[pipeline]], where a hit shader traces the
second ray itself.

@figure mirror

GLSL's `reflect(d, n)` is `d - 2 dot(d, n) n`: the part of the incoming direction along the normal turned round, the
rest kept. The ray leaves from Lesson 129's offset origin of the hit point, ported to GLSL, with `tmin` 0. Both queries
go through one function, which reads the committed hit's distance, custom index and geometry index only after
`rayQueryGetIntersectionTypeEXT` has said there is one.

## Step 2 · How much of it shows: Schlick's Fresnel {background}

A polished [[surface]] [[reflects]] little of what is in front of it when seen from above, and nearly all of it at a
grazing angle. [Lesson 38](lesson:38#step-2) (Step 2) gave Schlick's approximation of that share:
`F = F0 + (1 - F0) * pow(1 - cos(angle), 5)`. F0 is the share looking straight down, square on. Here `F0` is 0.3, and
the angle is between the floor's normal and the way back to the camera, `-dir` (Lesson 38, Step 3). The pixel is the
floor's 0.1 grey blended toward what the [[reflection]] ray saw, by `F`.

@figure fresnel

## Step 3 · Measured: the frame as Part 1's shader writes it {background}

The floor, a square 6 wide at z -0.6. Lesson 114's arrow, here two geometries, head and shaft, scaled by 2 and stood
upright, its object y the world's z, its lowest point 0.1 above the floor. It is stored first in the top level, so its
place there, 0, is not its custom index, 1 (case 6 of Step 4 shows what that order is for). The frame: 128 by 128. The
program (`renders/measure130.cpp`, built with MSVC 19.51 by `renders/make.py`; everything it printed is in
`renders/make.out`) listens to the validation layer, version 1.4.357, on lavapipe (llvmpipe, a software GPU), for
errors only. Its messenger lets every call go on to the driver (`renders/make.out`, its last two lines). For the frame
as written it printed:

@terminal renders/make.out 1-5

@image 130-right.png The frame, twice as large: the arrow, and its [[reflection]] in the floor below it.

At (54, 87) the floor shows the arrow's head at (89, 33, 33). It mixes the floor's 0.1, 26 of 255, and the head's red,
230 at (56, 52), by an F of 0.31 looking down there. Arithmetic from those printed bytes gives F:
(89 - 26) / (230 - 26). At (70, 46), far off, the floor shows the sky at (68, 75, 95). No floor pixel saw the floor.

## Step 4 · Measured: four mistakes, one of them a crash {background}

@terminal renders/make.out 6-23

@image 130-wrong.png,130-surface.png Left: reflect(-dir, n). Right: the [[reflection]] ray from the hit point, tmin 0.

`reflect(-dir, n)` mirrors the way back to the camera instead of the way in: every [[reflection]] ray went down into
the floor, and 9,890 floor pixels showed the floor's own grey. From the hit point with `tmin` 0, {os|4,409|3,547} floor pixels
met the floor they started on, scattered over the whole floor, and the arrow's [[reflection]] broke up. A constant
reflectance of 0.3 in place of Fresnel left the near floor nearly as it was, (87, 33, 33) at (54, 87). It dimmed the
far floor from (68, 75, 95) to (52, 56, 68). The validation layer said nothing of any of them.

@image 130-flat.png A constant reflectance: the far floor darker.

Reading a committed hit's distance, custom index and geometry index when there was none crashed the process in each of
five runs. {os|The exception was 0xC0000005, an access violation: Windows' name|The signal was 11, SIGSEGV, a segmentation fault: Linux's name} for a program touching memory it may not.
The layer said nothing, and no rule of the 1.4.357 registry (`validusage.json`) covers such a read;
[Lesson 115](lesson:115) measured the same crash in an app (its run a21). Here it was a crash; no other GPU was run.

Then the [[instance]]'s own index, which changes the frame, and what changed nothing on it, against the frame as
written:

@terminal renders/make.out 24-59

With the arrow stored first, its place in the top level is 0 and the floor's 1, the other way from their custom
indices. A shader that reads the place draws them the wrong way round (case 6). Stored floor first, the same shader
would pass (case 7). Both queries ended at their first hit and drew the same frame, since this GPU found the closest
hit first, in either order of the [[instances]]; another GPU may not. A start at the hit point with `tmin` 0.001 drew
the same frame pixel for pixel: every coordinate of this floor is small, and 0.001 is many float steps there.
[Lesson 129](lesson:129) measured where it is not. And three parts of the shader change nothing here:

- the floor's own grey for a [[reflection]] that meets the floor, since none does;
- the sky's clamp, since a direction of length 1 needs none;
- the cosine kept at 0 or more, since the camera is above the floor.

## Step 5 · Two apps: mirror balls, and neon on a wet floor {background}

Steps 1 to 4 traced one [[reflection]] ray with a query from a compute shader. Your two apps trace them with a ray
tracing [[pipeline]], where the [[reflection]] ray is traced by the hit shader that needs it. The shader that runs
when a ray hits a mirror sends the mirror ray itself. What that ray meets runs a hit shader of its own, which may send
another. Both apps build their acceleration structures with [Lesson 118](lesson:118#step-10)'s `BuildBottomLevel` and
`BuildTopLevel` (Step 10).

**App A, mirror balls.** Four balls over a polished checkerboard: chrome, gold, copper and black glass. Every
[[surface]] a ray meets sends a ray in the mirror direction and shows what it meets, as much of it as Schlick's
Fresnel says. The floor has F0 = 0.04, as polished stone. The metals have F0 a colour, which tints what they reflect.
The black glass has 0.04 and nothing of its own, so it is black square on and bright at its edge. A mirror ray that
meets a ball sends another, so the balls show each other, again and again, up to `--bounces`, 4.

@figure bounces

**App B, neon.** Eight neon bars stand at night over a wet floor of four strips, glassy on the left and rough on the
right. A rough [[surface]] has no single mirror direction: it is made of tiny facets, each a mirror turned a little its
own way, [Lesson 39](lesson:39#step-1)'s microfacets (Step 1). So each floor pixel sends 64 rays, each mirrored in a
facet drawn at random for its strip's roughness, and averages what they see. Each strip keeps its roughness in its own
hit record, and the camera's rays and the 64 rays are two ray types, with records of their own
([Lesson 124](lesson:124#step-1), Step 1).

@figure records

@image 130-reference-a.png,130-reference-b.png The two finished apps, as `RunApps` captures them, each 640 by 360.

In App A, look at the chrome ball: the sky and the sun, the checkerboard curving round it, and the gold, copper and
black glass balls. Each is a mirror too, with its own small [[reflections]], rays three and four deep. And the floor
fading into the sky far off, where it is seen at a grazing angle and Fresnel makes it nearly a mirror. In App B, look
at the second strip from the right. Each bar's [[reflection]] is a soft column, wider than the bar, and grainy, since
64 rays a pixel are a sample of the lobe, not all of it.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the [[reference]] framework and the
validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what each run printed is
in `renders/appvariants.out`. The framework's messenger logs what the layer reports and lets the call go on (it returns
`VK_FALSE`). So a mistake shows in one of three ways:

- **Stage 3** stops: a shader the spec checks is missing an instruction it looks for.
- **Stage 4** stops: the app refused to run in `Setup`, crashed, or ran and failed at its end on the count of the
  layer's errors.
- **Stage 5** fails some of the checks of the picture (eight for App A, seven for App B), and names them.

One run, a20, the balls tracing no mirror ray, stopped at stage 3:

@terminal renders/appvariants.out 488-497

The By-hand answers name the runs; the table has all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (130), or an older one the apps use (38 and 123 in App A,
39 and 124 in App B). A run named a.. changes App A, b.. App B. Patch means: `renders/kept.out` and
`renders/bandmean.out`; `RunApps` prints a patch's mean only when its check fails.

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 130 | the balls' mirror ray `reflect(-dir, normal)` | stage 5, 4 of 8 | the balls black: their mirror rays point into them |
| a02 | 130 | the floor's mirror ray `reflect(-dir, normal)` | stage 5, 4 of 8 | the floor plain squares: its mirror rays point down |
| a03 | 130 | the balls' mirror ray from the hit point itself, tmin 0 | stage 5, 4 of 8 | the balls grainy: some mirror rays meet the ball they leave |
| a04 | 130 | the floor's mirror ray from the hit point itself, tmin 0 | stage 5, {os|7|4} of 8 | the {os|far floor|floor} grainy |
| a05 | 130 | the depth never counted up, `bounce.depth = ray.depth`, in both hit shaders | stage 4 | an access violation |
| a06 | 130 | the pipeline made with a recursion depth of 1, not bounces + 1 | stage 4 | an access violation |
| a07 | 130 | the ball's normal from the world's origin, not the ball's centre | stage 5, 4 of 8 | the [[reflections]] in the balls smeared |
| a08 | 130 | the floor traces no mirror ray: its own colour only | stage 5, 4 of 8 | the floor plain squares |
| a19 | 130 | the bounces never pushed: no `vkCmdPushConstants` | stage 4 | `VUID-vkCmdTraceRaysKHR-None-08601`, exit code 1 |
| a20 | 130 | the balls trace no mirror ray: each shows its F0 | stage 3 | "The mirror balls trace their own mirror rays" |
| a09 | 38 | the balls' reflectance F0 at every angle | stage 5, 7 of 8 | the black glass ball's edge as dark as its middle |
| a10 | 38 | the floor's reflectance 0.04 at every angle | stage 5, 4 of 8 | the far floor dark |
| a11 | 38 | the floor's cosine with the ray's own direction, `dot(dir, normal)` | stage 5, 4 of 8 | the floor a perfect mirror |
| a12 | 38 | the floor's blend the other way round, `mix(seen, square, F)` | stage 5, 4 of 8 | the near floor mostly [[reflection]] |
| a13 | 38 | the balls' Fresnel with the first power of (1 - c), not the fifth | stage 5, 4 of 8 | the black glass ball grey all over |
| a14 | 123 | the hit records in the other order: the mirror first | stage 5, 0 of 8 | the floor drawn by the mirror shader, the balls by the floor's |
| a15 | 123 | the balls' [[instances]] with binding table offset 0 | stage 5, 4 of 8 | the balls checkered: the floor's shader |
| a16 | 123 | the table planned for one hit record, not two | stage 4 | "FillSbt refused the table" |
| a17 | 123 | the table's start not [[moved]] up to a multiple of `baseAlignment` | stage 4 | `ValidateSbt` names `VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682` |
| a18 | 123 | the hit region made from the [[layout]]'s miss region | stage 5, 0 of 8 | the hit records read from the miss region |
| b01 | 130 | the lobe rays from the hit point itself, tmin 0 | stage 5, 3 of 7 | the [[reflections]] dimmer: four patches under their bands |
| b02 | 130 | the lobe ray `reflect(view, h)`, not `reflect(dir, h)` | stage 5, 2 of 7 | no [[reflections]] at all |
| b03 | 130 | the sum divided by the rays that left above the floor | stage 5, 5 of 7 | the rough strips too bright |
| b04 | 130 | the facet normals' heights drawn evenly, not from GGX's D | stage 5, 1 of 7 | the glassy strips lose their [[reflections]] |
| b05 | 130 | the seed without the pixel: every pixel the same numbers | passes, 7 of 7 | streaks in the rough strips' grain; every patch inside its band |
| b20 | 130 | the floor traces no lobe ray: its own colour only | stage 3 | "The floor traces its lobe rays" |
| b21 | 130 | the pipeline made with a recursion depth of 1, not 2 | passes, 7 of 7 | none the checks see; the layer silent |
| b06 | 39 | GGX's a taken as the roughness, not its square | stage 5, 3 of 7 | every strip rougher |
| b07 | 39 | G left out | stage 5, 1 of 7 | every [[reflection]] far too bright |
| b08 | 39 | Fresnel of n . v, not v . h | stage 5, 6 of 7 | strip 2 a little too bright |
| b09 | 39 | G of the [[view]]'s cosine only, G1(n . v) | stage 5, 3 of 7 | every [[reflection]] too bright |
| b10 | 39 | the weight G F only, without vh / (nv cosH) | stage 5, 5 of 7 | the rough strips too dark |
| b11 | 124 | the camera rays with record stride 1, not 2 | stage 5, 5 of 7 | strips 1 and 3 black |
| b12 | 124 | the lobe rays with record offset 0 | stage 5, 3 of 7 | the [[reflections]] dim: the lobe rays run the camera's records |
| b13 | 124 | the bars' [[instances]] with binding table offset 0 | stage 5, 6 of 7 | the bars nearly black: they run the floor's record |
| b14 | 124 | each strip's data written into its lobe-ray record | stage 5, 4 of 7 | strips 0 and 1 sharp as mirrors, 2 and 3 black |
| b15 | 124 | each strip's data written at the record's start, over its [[handle]] | stage 5, 1 of 7 | the floor one flat colour; five patches 0.0837, the rough strip's {os|0.0673|0.0837} in one run, {os|0.0712|0.0745} in another |
| b16 | 124 | the table planned with no bytes of record data | passes, 7 of 7 | none: 0 pixels unlike App B's |
| b17 | 124 | the plan made for one ray type, the traces left as they are | stage 5, 3 of 7 | strips 0 and 1 dark, 2 and 3 flat bright green |
| b18 | 124 | each bar's records its own: no shared block | passes, 7 of 7 | none: 0 pixels unlike App B's, from 24 records |
| b19 | 124 | the floor's geometries built in the other order: strip 3 first | stage 5, 5 of 7 | the rough strip's roughness on the left |

Four mistakes pass, each for a reason said where its code is written: b05 (Step 19), b16 (Step 18), b18 (Step 15)
and b21 (Step 17).

@image 130-b14-data-in-lobe-records.png,130-b19-strips-reversed.png Left: App B with the strips' data in the lobe-ray records (run b14). Right: with the strips built in the other order (run b19).
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, seven files and eight {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/130a/Source/` (new) | `main.cpp`, `Mirrors.hpp`, `Mirrors.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/floor.rchit`, `Shaders/mirror.rchit` | 8 to 13 |
| `Apps/130b/Source/` (new) | `main.cpp`, `Neon.hpp`, `Neon.cpp`, `Shaders/camera.rgen`, `Shaders/night.rmiss`, `Shaders/floor.rchit`, `Shaders/neon.rchit`, `Shaders/seen.rchit` | 14 to 19 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its option, its checks), and
`expected.spec` (the checks). Both READMEs give the shaders' contract: the bindings, the push constants, the payloads
and, in App B, the record's data, which a shader and its app must agree on.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. App A also uses [Lesson 38](lesson:38) and
[Lesson 123](lesson:123), App B [Lesson 39](lesson:39) and [Lesson 124](lesson:124), each where a step needs it.

`RunApps.bat 130` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 130a` runs only App A. Run `RunApps.bat 130a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, a device that can trace, and how deep {think sim=8}

App A's first form runs. It makes a device that can build acceleration structures and run a ray tracing [[pipeline]],
and checks that the GPU lets a ray go as deep as `--bounces` needs. It clears every frame to the horizon's colour
until the rays draw (Step 11).

One thing from [Lesson 119](lesson:119#step-5) (Step 5): the recursion depth counts how deep rays are traced from
inside shaders. The ray generation shader is at depth 0, a shader its ray runs at depth 1, and a shader run by a ray
traced from there at depth 2. A hit shader that traces a ray waits inside the trace for the shaders that ray runs, as a
function waits for the one it calls. Here the camera's ray runs a hit shader at depth 1 and its mirror ray one at
depth 2, so `--bounces` mirror rays need a depth of `bounces + 1`. A [[pipeline]] states the deepest it will go
([Lesson 119](lesson:119#step-10), Step 10, `SetMaxRecursionDepth`), and the GPU caps that number at its own
`maxRayRecursionDepth`:

```
uint32_t bounces = 4u;                   // --bounces: the most mirror rays one camera ray leads to
uint32_t levels = bounces + 1u;          // 5: the camera's ray, then 4 mirror rays, each one level deeper
uint32_t allowed = 31u;                  // maxRayRecursionDepth: what the course's GPU allows
bool refused = levels > allowed;         // false: Setup goes on, and logs the depth
```

**The contract.** `Setup` runs `"device"` (the three extensions and three features below, and a queue family that
computes), then `"bounces"`: `bounces + 1` more than `maxRayRecursionDepth` ends it with `InvalidArgument`, otherwise it
logs `bounces: 4, a recursion depth of 5 of the 31 this GPU allows`. Each frame clears the target to `kHorizon`, (0.92,
0.86, 0.78), leaves it in `FinalLayout()`, and submits once.

The extensions: `VK_KHR_acceleration_structure`, `VK_KHR_ray_tracing_pipeline` and `VK_KHR_deferred_host_operations`,
which the first requires. The features: `accelerationStructure`, `rayTracingPipeline` and Vulkan 1.2's
`bufferDeviceAddress`. A `DeviceFeatureSet` asks for each with `RequireExtension` and `Require`
([Lesson 06](lesson:6#step-16), Step 16). `maxRayRecursionDepth` is a field of
`VkPhysicalDeviceRayTracingPipelinePropertiesKHR`, filled when that structure is chained behind
`VkPhysicalDeviceProperties2` and given to `vkGetPhysicalDeviceProperties2`. The target starts every frame in
`UNDEFINED`: it goes to `TRANSFER_DST_OPTIMAL` for the clear ([Lesson 26](lesson:26#step-14), Step 14), then to
`FinalLayout()`.

@byhand
Q: `--bounces 30` on the course's GPU?
A: A depth of 31, exactly the 31 allowed: accepted. Run here: logged "a recursion depth of 31 of the 31 this GPU allows", 8 of 8 (`renders/kept.out`, App A with `--bounces 30`). Only more than `maxRayRecursionDepth` is refused.
Q: `--bounces 31`?
A: 32 levels: `Setup` fails at its step `"bounces"` with `InvalidArgument` and a sentence naming 32 and 31 (`renders/kept.out`, App A with `--bounces 31`). A [[pipeline]] asked for more would break "maxPipelineRayRecursionDepth must be less than or equal to VkPhysicalDeviceRayTracingPipelinePropertiesKHR::maxRayRecursionDepth" (`VUID-VkRayTracingPipelineCreateInfoKHR-maxPipelineRayRecursionDepth-03589`).
Q: `--bounces 0`?
A: One level, the camera's ray only: accepted, logged "a recursion depth of 1 of the 31". Once the shaders are written, every hit shader is already at its limit and traces nothing: the balls black and the floor plain squares, 1 of 8 checks (`renders/kept.out`).

**Also required.** The class `Apps::Mirrors`, final, in `Source/Mirrors.hpp` and `Source/Mirrors.cpp`, its option
`--bounces` declared in the constructor with `AddOption` ([Lesson 37](lesson:37#step-17), Step 17), and `main.cpp` only
running it through `FRG::Framework::Run` ([Lesson 37](lesson:37#step-21), Step 21). Each feature was measured left out
in an earlier lesson, and each time stage 4 stopped: `accelerationStructure` and `bufferDeviceAddress` in
[Lesson 115](lesson:115) (its runs a08 and a11), `rayTracingPipeline` in [Lesson 120](lesson:120) (its run a26). The
course's GPU has one queue family, which does everything, so `ComputeOperations()` is checked only by reading.

**Write** `main.cpp`, `Mirrors.hpp` and `Mirrors.cpp`.

@details Need a reminder? std::to_string
`std::to_string(31u)` is the text `"31"`. Joined with `+` to `std::string`s, it puts a number into a sentence:
`"needs " + std::to_string(n)`.
@end

@nudge
The properties structure is filled only if Vulkan can find it. What does `VkPhysicalDeviceProperties2` point at?

@nudge
`--bounces` is read from the command line before `Setup` runs. Where must `AddOption` be called, then?

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · A floor and four balls: two numbers for each {think sim=9}

A step of `Setup`, `"scene"`, builds what the rays meet: two bottom levels, the floor's square and a ball's sphere.
And a top level of five [[instances]], the floor and the four balls of the README's table. The chrome ball's
transform, and which hit record its rays run:

```
glm::mat4 one(1.f);
glm::mat4 place = glm::translate(one, {0.f, 0.7f, 0.f}) * glm::scale(one, glm::vec3{0.7f});   // the chrome ball
glm::vec4 top = place * glm::vec4(0.f, 1.f, 0.f, 1.f);          // (0, 1.4, 0): the unit sphere's top, scaled, then moved
glm::vec4 bottom = place * glm::vec4(0.f, -1.f, 0.f, 1.f);      // (0, 0, 0): the ball stands on the floor
uint32_t record = RayTracing::HitRecordIndex(1u, 0u, 0u, 0u);   // 1: the instance's offset 1, geometry 0, stride and offset 0
uint32_t customIndex = 1u;                                      // chrome: the mirror shader reads its F0 by this, less 1
```

Each [[instance]] carries two numbers. Its **binding table offset** chooses the hit record its rays run: the record is
the offset, plus the geometry's index times the ray's stride, plus the ray's own offset
([Lesson 123](lesson:123#step-1), Step 1, `HitRecordIndex`). Every ray of this app gives stride 0 and offset 0, so the
offset alone picks the record: 0 the floor's, 1 the mirror's. Its **custom index** is a number the hit shader reads,
`gl_InstanceCustomIndexEXT`: all four balls run the same mirror shader, and it takes each ball's F0 by this, 1 chrome to
4 black glass.

**The contract.** `"scene"` builds a bottom level of `Common::MakePlane(1, 1)` and one of `Common::MakeSphere(1, 64,
32)`, then a top level of five records. The floor scaled by 40, custom index 0, offset 0. Ball k of the README's
table, scaled by its radius, then [[moved]] to its centre, custom index k + 1, offset 1. It logs `the scene: a floor
and 4 mirror balls, a top level of 880 bytes`; a failed build, a mesh `ValidateTriangles` refuses or a record
`MakeInstance` refuses ends `Setup`.

The tools are older lessons': a bottom level is [Lesson 118](lesson:118#step-10)'s `BuildBottomLevel` (Step 10) of
[Lesson 114](lesson:114#step-8)'s `TriangleMeshDesc`, `ValidateTriangles` and `DescribeTriangles` (Step 8). These name
the mesh by device addresses, so the mesh must be in `HostBuffer`s first. A record is
[Lesson 114](lesson:114#step-9)'s `MakeInstance` (Step 9). The three structures are members: every frame traces them.

@byhand
Q: Where are the floor's corners?
A: At x and z of 20 and -20: the square from -0.5 to 0.5, scaled by 40. The camera sees floor up to its horizon.
Q: The gold ball, the README's second row: its custom index, and the hit record its rays run?
A: 2, and record 1, the mirror's, as every ball's.
Q: The chrome ball scaled after it is [[moved]], `scale * translate`?
A: The [[move]] is scaled too: its centre at (0, 0.49, 0), radius 0.7, so its lowest point is at -0.21, under the floor. Checked only by reading: no run here changed the order.
Q: The balls' offset 0, the floor's?
A: Their rays run the floor's record: the balls are checkered, 4 of 8 (run a15).

**Also required.** The meshes' buffers with the usages
`VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR` and `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`
([Lesson 115](lesson:115), runs a07 and a12: stage 4 stopped without either). The vertex stride
`sizeof(Common::Vertex3D)`, 32 bytes: Lesson 115 measured a stride of 12 on its meshes, and the spheres were splinters
(its run b12). A `MakeInstance` refusal ends `Setup` with `InvalidArgument`: no run here made it refuse, so that is
checked only by reading.

**Write** the step `"scene"`, `BuildScene`, and the members `floor_`, `ball_` and `scene_`.

@details Need a reminder? A lambda that is called twice
`auto bottom = [&](const Common::Mesh& mesh, const char* name) -> Result<void> { ... };` names a function inside a
function. `[&]` lets it use the members and locals around it; `-> Result<void>` says what it returns, since its returns
differ in type. Call it once per mesh.
@end

@nudge
The floor and the ball differ only in their mesh, their name and the member they fill. How many times do you need to
write the buffers and the description?

@nudge
glm keeps a `mat4` column by column, as an `AsInstanceDesc`'s 16 floats are. Which glm function gives a pointer to the
first of them?

@mine

@seen Still stage 3: the shader is Step 10's, and the picture waits for Step 12's mirror rays. The scene is first built
when the app first runs, at Step 12, and logged in `Output/RunApps/Mirrors.log`.

## Step 10 · Four shaders, a picture, and the pipeline {think sim=10}

The [[pipeline]]'s half of the work, all but the table. The four shaders, `camera.rgen`, `sky.rmiss`, `floor.rchit`
and `mirror.rchit`, the last two in a first form that traces nothing yet. The **picture**, an image of the app's own
that the trace writes. The set the shaders share, and the ray tracing [[pipeline]]. The camera is
[Lesson 120](lesson:120)'s (its Step 10), aimed with a look-at point. The bottom row's pixel 346, worked through the
camera and onto the floor:

```
glm::vec3 eye{0.f, 1.35f, 5.4f}, look{0.f, 0.55f, 0.f};                           // the README's camera
glm::vec3 forward = glm::normalize(look - eye);                                    // (0, -0.147, -0.989)
glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.f, 1.f, 0.f)));  // (1, 0, 0)
glm::vec3 up = glm::cross(right, forward);                                         // (0, 0.989, -0.147)
glm::vec2 screen = (glm::vec2(346.f, 359.f) + 0.5f) / glm::vec2(640.f, 360.f) * 2.f - 1.f;   // (0.083, 0.997)
glm::vec3 dir = glm::normalize(forward + screen.x * 0.42f * (640.f / 360.f) * right - screen.y * 0.42f * up);   // (0.057, -0.516, -0.854)
float t = -eye.y / dir.y;                                                          // 2.61: where it reaches y = 0
glm::vec3 point = eye + dir * t;                                                   // (0.149, 0, 3.167)
int square = (int(std::floor(point.x)) + int(std::floor(point.z))) & 1;            // (0 + 3) & 1 = 1: a dark square
```

The floor's first form colours a hit by its square, (0.85, 0.85, 0.82) for 0 and (0.10, 0.10, 0.12) for 1. The
mirror's first form shows each ball's F0 as a flat colour, by `gl_InstanceCustomIndexEXT - 1`. The sky is the README's
blend from the horizon's colour up to the zenith's, and the sun. Each shader leaves its colour in the **payload**, the
block of memory a trace hands to the shader that runs for its ray (Lesson 120, Step 10). Here the payload is a struct,
`Ray`: the colour and a **depth**, how many mirror rays came before this one, 0 for the camera's. Every shader that
traces or receives a ray declares the same `Ray`.

**The contract.** `Setup` runs `"resources"` and `"ray tracing pipeline"` after `"scene"`. The [[pipeline]] holds the
four shaders in four groups, in the order the table will name them: 0 the camera and 1 the sky, general groups. Then 2
the floor and 3 the mirror, triangle hit groups ([Lesson 119](lesson:119#step-9), Step 9). Its recursion depth is
`bounces + 1` (Step 8), with the set's [[layout]] and 4 bytes of push constants for the closest-hit stage, which the
hit shaders read `bounces` from from Step 12 on.

What `"resources"` must make: the picture, the target's size, `R8G8B8A8_UNORM`, with storage and transfer-source usage.
With a window the target is a swapchain's image, made without storage usage ([Lesson 37](lesson:37#step-16), Step 16),
so the rays write an image of their own and Step 11 copies it onto the target. One set: binding 0 the top level, for the
ray generation and closest-hit stages (the hit shaders trace from Step 12), and binding 1 the picture, for ray
generation.

@byhand
Q: The point (2.3, 0, -0.6): which square?
A: `floor(2.3)` is 2 and `floor(-0.6)` is -1: (2 + -1) & 1 = 1, a dark square. `floor` rounds down, so -0.6 is in the row from -1 to 0.
Q: `--bounces 4`: the recursion depth the [[pipeline]] is made with?
A: 5, as the reference run logs: "bounces: 4, a recursion depth of 5 of the 31 this GPU allows" (`renders/appvariants.out`). Made with 1, the app crashes once the mirror shader traces: exit code -1073741819, which is 0xC0000005, an access violation; stage 4 (run a06). A trace "must not cause a shader call instruction to be executed from a shader invocation with a recursion depth greater than the value of maxPipelineRayRecursionDepth used to create the bound ray tracing pipeline" (`VUID-vkCmdTraceRaysKHR-maxPipelineRayRecursionDepth-03679`). The layer said nothing first.
Q: The groups added in another order, floor before sky?
A: The table's numbers (Step 11) would name the wrong groups. Checked only by reading: no run builds the groups in another order.

**Also required.** The camera, the sky, the floor's squares and each ball's F0 exactly as the README gives them: the
checks read the colours these numbers make. The `Ray` struct, a `vec3` and a `uint`, the same in every shader.

**Write** the four shaders in their first forms, `MakeResources`, `MakePipeline`, their steps and the members
`picture_`, `setLayout_`, `sets_`, `set_` and `pipeline_`.

@details Need a reminder? A GLSL array of constants
`const vec3 kF0[4] = vec3[4](vec3(0.95, 0.93, 0.88), ...);` is four `vec3`s known when the shader is compiled. Index it
with any integer: `kF0[i]`, i from 0 to 3.
@end

@nudge
The custom index runs from 1 to 4 for the balls. Which index of a four-entry array does ball 1 need?

@nudge
A ray's payload is declared `rayPayloadEXT` in the shader that traces it. What is it in the shaders that receive it?

@mine

@seen Stage 3 now finds `mirror.rchit`, and stops: its check looks for a mirror ray, which Step 12 traces. Nothing
traces yet: the frame is still Step 8's one colour.

## Step 11 · The binding table, and the trace {think sim=11}

`MakeTable`, a step of `Setup`, lays out the shader binding table with Lesson 123's functions; then the frame traces one
ray a pixel into the picture and copies it onto the target. The table, worked with this GPU's numbers:

```
RayTracing::SbtLimits limits;
limits.handleSize = 32u;                                                     // this GPU's handle: 32 bytes
limits.handleAlignment = 16u;                                                // records a multiple of 16 apart
limits.baseAlignment = 32u;                                                  // regions on a multiple of 32
RayTracing::SbtLayout layout = RayTracing::PlanSbt(limits, 1u, 2u, 0u);      // 128 bytes: the miss record at 32, hit records at 64 and 96
VkDeviceAddress address = 0x10010;                                           // a buffer at an address 16 past a multiple of 32
VkDeviceAddress start = RayTracing::AlignUp(address, limits.baseAlignment);  // 0x10020: the table starts 16 bytes in
```

A trace finds each shader through a record: a group's [[handle]], which `vkGetRayTracingShaderGroupHandlesKHR` copies
for every group, one after another, in group order ([Lesson 123](lesson:123#step-1), Step 1). `PlanSbt` lays out the
regions ([Lesson 123](lesson:123#step-9), Step 9); `ValidateSbt` checks them at the table's start (Step 10); `FillSbt`
writes each record's handle (Step 11); `StridedRegion` turns each region into what `vkCmdTraceRaysKHR` takes. Every
region's address must be a multiple of `baseAlignment`, so the buffer is that much larger and the table starts at its
address rounded up with [Lesson 114](lesson:114#step-10)'s `AlignUp` (Step 10).

@figure table

**The contract.** `"binding table"` runs after the [[pipeline]]'s step. One ray generation record (group 0), one miss
record (group 1), two hit records (groups 2 and 3, in that order, so offset 0 is the floor and 1 the mirror). All in a
host-visible buffer with binding-table and device-address usage. It logs `the binding table: 128 bytes; the miss
record at 32, hit records at 64, 32 bytes apart`; a table `ValidateSbt` or `FillSbt` refuses ends `Setup` with
`InvalidArgument`. Each frame: the picture to `GENERAL`, the [[pipeline]] and the set bound at the ray tracing bind
point, `bounces` pushed, one trace of the target's width by height by 1. Then the picture to `TRANSFER_SRC_OPTIMAL`,
blitted onto the target in `TRANSFER_DST_OPTIMAL` pixel for pixel, in place of Step 8's clear.

@byhand
Q: A GPU whose handle is 64 bytes, the alignments 32 and 64: where do the hit records start, and how far apart?
A: At 128, 64 apart: the ray generation region is one record, 64; the miss record at 64; the hit region on the next multiple of 64 after it, 128. The table is laid out from the device's own numbers, never from 32.
Q: The hit records the other way round, the mirror's group first?
A: Offset 0 runs the mirror shader and offset 1 the floor's: the floor is drawn as a mirror and the balls checkered, 0 of 8 (run a14).
Q: The table planned for one hit record, two groups given to `FillSbt`?
A: `FillSbt` refuses a region given more groups than it has records: `Setup` fails, "FillSbt refused the table", stage 4 (run a16).
Q: The table at the buffer's address plus 16?
A: `ValidateSbt` says "the ray generation region starts 16 bytes past a multiple of shaderGroupBaseAlignment, 32" and names `VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682`; `Setup` fails, stage 4 (run a17).
Q: The hit region made from the plan's miss region?
A: The trace reads its hit records from the miss region: a picture of the wrong shaders, 0 of 8 (run a18).
Q: No `vkCmdPushConstants` (with Step 12's shaders)?
A: The layer, 1.4.357, reports `VUID-vkCmdTraceRaysKHR-None-08601` at the trace: "If a a bound shader was created with a pipeline layout or specified push constant ranges and statically uses a push constant value, that value must have been set for the same pipeline bind point" (the doubled "a" is the layer's and the specification's). The framework's messenger lets the trace run; the run ends with exit code 1 on the count of errors, stage 4 (run a19).

**Also required.** The picture in `GENERAL` while the shaders write it, then `TRANSFER_SRC_OPTIMAL` for the blit, and
the target in `TRANSFER_DST_OPTIMAL`. A storage image is written in `GENERAL`, and a blit reads and writes in the
transfer layouts. No run here changes a layout, so that is checked only by reading.

**Write** `MakeTable`, its step and the members `table_` and the four regions, and the frame's trace and blit in place
of the clear.

@details Need a reminder? std::span over raw bytes
`std::span<std::byte>(p, n)` is a [[view]] of n bytes from the pointer p, nothing copied. The mapped memory starts at
the buffer's address, so the table's bytes start `start - address` bytes into it.
@end

@nudge
The [[handles]] came back in group order, 32 bytes each. Which groups does `FillSbt` need for the miss region, and
which for the hit region, in record order?

@nudge
`vkCmdTraceRaysKHR` takes the four regions by pointer. Where must they live, so that every frame can use them?

@mine

@seen Still stage 3. The trace runs from now on, but `RunApps` does not run the app until the mirror shader traces its
ray (Step 12).

## Step 12 · The balls become mirrors {think sim=12}

`mirror.rchit`, whole: the topic of this lesson. A ball that a ray hits sends a second ray, in the mirror direction, and
shows what that ray meets, tinted by Schlick's Fresnel with the ball's F0.

**The maths, whole.** The hit point is the ray's origin plus its direction times `gl_HitTEXT`. A ball is a sphere: its
normal points from its centre to the point, and the centre is where the [[instance]] put the unit sphere's middle, the
last column of its object-to-world matrix, `gl_ObjectToWorldEXT[3]`. The mirror direction is `reflect(dir, normal)`
(Step 1), `dir` being the direction the ray arrived along, `gl_WorldRayDirectionEXT`. The mirror ray starts from the
point [[moved]] 0.001 along the normal, with tmin 0. Every coordinate in this scene is under 20, where a float step is
under 0.000002, so 0.001 is hundreds of steps clear. [Lesson 129](lesson:129#step-8), Step 8, is what to use far from
the origin.

How much shows is Schlick's Fresnel, `F = F0 + (1 - F0)(1 - c)^5`, c the cosine between the normal and the way back to
the camera, `-dir`, kept at 0 or more ([Lesson 38](lesson:38#step-9), Step 9). For a mirror the facet that sends light
to the eye is the [[surface]] itself, so Lesson 38's H is the normal. F0 is a colour, one F a channel: a metal tints its
[[reflection]], and at a grazing angle every F goes to 1, white. A metal has nothing of its own to add, and black
glass's is black: the colour is F times what the mirror ray saw.

The mirror ray carries `depth + 1` in a second payload, at location 1: the incoming one, location 0, is still to be
filled. A hit shader whose ray already has `depth` equal to `bounces` (pushed, Step 11) traces nothing and returns
black. So a camera ray leads to `bounces` mirror rays at most, the depth the [[pipeline]] was made for. The chrome
ball's top, worked on a true sphere:

```
glm::vec3 dir{-0.0174f, -0.0275f, -0.9995f};             // the camera's ray through pixel (312, 128), as in Step 10
glm::vec3 point{-0.0857f, 1.2144f, 0.4670f};             // where it meets the chrome ball
glm::vec3 centre{0.f, 0.7f, 0.f};                        // gl_ObjectToWorldEXT[3]: the chrome ball's centre
glm::vec3 normal = glm::normalize(point - centre);       // (-0.122, 0.735, 0.667): up and towards the camera
glm::vec3 mirror = glm::reflect(dir, normal);            // (-0.185, 0.979, -0.086): nearly straight up
float c = std::max(glm::dot(-dir, normal), 0.f);         // 0.685
glm::vec3 f0{0.95f, 0.93f, 0.88f};                       // chrome's, kF0[0]
glm::vec3 F = f0 + (1.f - f0) * std::pow(1.f - c, 5.f);  // (0.950, 0.930, 0.880): (1 - c)^5 is 0.003
glm::vec3 seen{0.2274f, 0.4247f, 0.78f};                 // the mirror ray meets the sky: sky.rmiss's colour along mirror
glm::vec3 colour = F * seen;                             // (0.216, 0.395, 0.687): stored 55, 101, 175
```

The spec's "The chrome ball shows the sky above it" reads that pixel: 55, 101, 175, within 4. The app's ball is a mesh
of 64 by 32 facets, not a true sphere, and the check passes.

@question 0.8 0
**The mirror direction.** A ray arriving along (0.6, -0.8, 0) meets a [[surface]] whose normal is (0, 1, 0). What is
the mirror direction's y?
@hint
`dot(d, n)` is -0.8; `d - 2 dot(d, n) n` adds 1.6 to y.
@worked
-0.8 + 1.6 = 0.8: the direction is (0.6, 0.8, 0). The part along the normal turned round, the rest kept.
@end

@question 0.607 0.001
**Black glass at its edge.** Black glass's F0 is 0.04. Seen side on, at its top edge, c is 0.1. What is F?
@hint
`0.04 + 0.96 × (1 - 0.1)^5`.
@worked
0.9 to the fifth is 0.590, so F = 0.04 + 0.96 × 0.590 = 0.607, fifteen times its 0.04 square on. The black glass ball
is black in its middle and bright at its rim.
@end

@question 0.342 0.001
**Gold's blue.** Gold's F0 is (1.00, 0.78, 0.34). At the trace's c, 0.685, what is gold's F in blue?
@hint
`(1 - c)^5` is 0.315 to the fifth, 0.0031.
@worked
0.34 + 0.66 × 0.0031 = 0.342. Gold keeps only a third of the sky's blue there: the sky in it is tinted gold, the spec's
"The gold ball is drawn by the mirror's hit group".
@end

@question 5 0
**How deep.** With `--bounces 4`, how many hit shaders can one camera ray run, one inside the other, at most?
@hint
The camera ray's own hit shader reads a payload `depth` of 0; each mirror ray adds one.
@worked
5, by arithmetic: payload `depth` 0 to 4, recursion depths 1 to 5. The one at `depth` 4 traces nothing and returns
black. Five levels, the [[pipeline]]'s `bounces + 1`.
@end

**Write** `mirror.rchit` whole, as the README declares it. Its edge cases:

- `reflect` of the direction that arrived, not of the way back;
- the normal from the ball's centre, not the world's origin;
- the mirror ray from 0.001 off the point, along the normal, tmin 0;
- c kept at 0 or more;
- one F a channel;
- nothing traced, black, at depth `bounces` or more;
- the mirror ray's payload at location 1, its depth one more.

@byhand
Q: `reflect(-dir, normal)`?
A: The mirror ray points into the ball: the balls black, 4 of 8 (run a01).
Q: The normal from the world's origin, `normalize(point)`?
A: Every ball's normal is tilted: the [[reflections]] in the balls smeared, 4 of 8 (run a07).
Q: The mirror ray from the point itself, tmin 0?
A: Some mirror rays meet the ball they leave, by rounding: the balls grainy, 4 of 8 (run a03).
Q: F0 at every angle, no Fresnel?
A: The black glass ball's edge as dark as its middle: the check's band reads 0.0225 where the finished app's is 0.0769, 7 of 8 (run a09; `renders/bandmean.out`).
Q: The first power of (1 - c), not the fifth?
A: F rises far too soon: the black glass ball grey all over, its band 0.358, 4 of 8 (run a13).
Q: The depth never counted up, `bounce.depth = ray.depth`, here and in the floor's shader?
A: No ray ever reaches depth `bounces`, so every hit traces again. Measured: the app crashed, exit code -1073741819, an access violation, stage 4 (run a05). That rays between two balls went past the [[pipeline]]'s depth is the inferred cause; the run shows only the crash.
Q: The shader returning F0 alone, no mirror ray?
A: Stage 3's check "The mirror balls trace their own mirror rays" looks for `traceRayEXT`, and stops (run a20).

@nudge
`point - gl_ObjectToWorldEXT[3]` mixes a `vec3` and a `vec4`. Which part of the column is the centre?

@nudge
If the mirror ray used payload location 0, which payload would its hit shader write into?

@mine

@seen Stage 3 passes, and from here on the app runs. The balls are mirrors; the floor is still plain squares, and four
checks fail until Step 13: far off, close up, the gold ball's [[reflection]], and the floor's own hit group.

## Step 13 · The floor, polished {think sim=13}

`floor.rchit`, whole: the floor keeps its squares and gains a polish. Where a ray meets the floor, a mirror ray goes up,
and Fresnel with F0 = 0.04 says how much of what it sees covers the square.

**The maths, whole.** The floor's normal is (0, 1, 0) everywhere; the mirror ray is the balls': `reflect(dir,
normal)`, from 0.001 above the point, tmin 0, one level deeper. Glass and most plastics reflect about 4% square on, F0
= 0.04, the same for every colour (Lesson 38, Step 2): one F, a `float`. Here c is the cosine between the normal and
`-dir`: `dir` points down into the floor, so `dot(dir, normal)` is negative for every ray that meets it. What the
[[surface]] [[reflects]] does not also go in: F of the light is the [[reflection]] and 1 - F the square's own colour
([Lesson 38](lesson:38#step-4), Step 4). `mix(square, seen, F)` is exactly `(1 - F) square + F seen`. At depth
`bounces` or more the floor is its plain square. Step 10's pixel, at the bottom of the picture:

```
glm::vec3 dir{0.0569f, -0.5165f, -0.8544f};              // the camera's ray through pixel (346, 359), Step 10's
glm::vec3 normal{0.f, 1.f, 0.f};                          // the floor's, everywhere
float c = std::max(glm::dot(-dir, normal), 0.f);          // 0.5165: the ray 31 degrees above the floor
float F = 0.04f + 0.96f * std::pow(1.f - c, 5.f);         // 0.065: a little of the reflection
glm::vec3 square{0.10f, 0.10f, 0.12f};                    // the dark square, Step 10's 1
glm::vec3 seen{0.4169f, 0.5438f, 0.78f};                  // the mirror ray meets the sky
glm::vec3 colour = glm::mix(square, seen, F);             // (0.121, 0.129, 0.163): stored 31, 33, 42
```

That pixel is the spec's "Close up, the floor shows its own dark square": 31, 33, 42, within 4. Down the picture's
middle the camera looks more and more flatly at the floor: 17.5 degrees at row 248, under the balls, where F is 0.20.
Towards the horizon F nears 1, and the dark squares show the sky as much as the light ones.

@question 0.394 0.001
**Far off.** The ray through pixel (620, 212) meets a dark square with `dir.y` = -0.1811. What is F there?
@hint
c is 0.1811; 1 - c is 0.819, to the fifth.
@worked
0.819 to the fifth is 0.369, so F = 0.04 + 0.96 × 0.369 = 0.394: the ray is 10.4 degrees above the floor.
@end

@question 78 0
**The far pixel's red.** There the mirror ray sees the sky at (0.622, 0.673, 0.780). Which red byte is stored?
@hint
`(1 - F) × 0.10 + F × 0.622`, times 255.
@worked
0.606 × 0.10 + 0.394 × 0.622 = 0.306, and 0.306 × 255 = 78: the spec's "Far off, the polished floor shows the sky",
78, 83, 97.
@end

@question 1 0
**The other sign.** c taken as `max(dot(dir, normal), 0)`, the ray's own direction: what is F, at any floor pixel?
@hint
`dot(dir, normal)` is `dir.y`, negative for every ray that meets the floor.
@worked
c is 0, so F = 0.04 + 0.96 = 1: the floor a perfect mirror everywhere, 4 of 8 (run a11). Fixit 130a is this mistake.
@end

@question 31 0
**No Fresnel.** F left at 0.04 at every angle: which red byte at (620, 212)?
@hint
`0.96 × 0.10 + 0.04 × 0.622`.
@worked
0.096 + 0.025 = 0.121, 31: the far floor stays dark where the spec wants 78. Run a10 measured it: "Far off, the polished
floor shows the sky" fails, 4 of 8.
@end

**Write** `floor.rchit` whole, as the README declares it. Its edge cases:

- the normal (0, 1, 0);
- c with `-dir`, kept at 0 or more;
- the square's colour alone, nothing traced, at depth `bounces` or more;
- the mirror ray as the balls', from 0.001 above the point;
- `mix(square, seen, F)`, the square first.

@byhand
Q: `reflect(-dir, normal)`?
A: Every floor ray goes down into the floor: the floor shows only its squares, 4 of 8 (run a02).
Q: The mirror ray from the point itself, tmin 0?
A: Some mirror rays meet the floor at once. A far dark square that should show the sky evenly turns to grain, and "The floor's mirror rays do not hit the floor they leave" fails, {os|7 of 8|and so do three checks of the floor's colours, 4 of 8} (run a04). It passed since Step 12 only because the floor traced nothing.
Q: No mirror ray from the floor?
A: The floor plain, no [[reflections]], 4 of 8 (run a08).
Q: `mix(seen, square, F)`, the other way round?
A: The near floor shows mostly its [[reflection]], 4 of 8 (run a12).

@nudge
`dir` points into the floor. Which way does the camera lie from the point, and so which vector goes into the cosine?

@nudge
`mix(a, b, t)` is `a` at t = 0. Which of the two should the floor be when F is 0, looking straight down?

@mine

@seen

## Step 14 · App B: the app, its option, and a device {quick sim=14}

App B's first form: `main.cpp`, `Neon.hpp` and `Neon.cpp`, Step 8's skeleton with its own option, `--rays`, the rays
each floor pixel sends into its lobe, 64 by default. Every floor pixel will divide by it (Step 19), so 0 is refused
first:

```
uint32_t rays = 0u;                     // --rays 0 on the command line
bool refused = rays == 0u;              // true: Setup ends at its first step, "rays", before any device
```

**The contract.** `Setup` runs `"rays"`, which ends it with `InvalidArgument` for 0, then `"device"`, App A's. Each
frame clears the target to `kNight`, (0.06, 0.07, 0.12), leaves it in `FinalLayout()`, and submits once.

**Also required.** The class `Apps::Neon`, final, in `Source/Neon.hpp` and `Source/Neon.cpp`; `main.cpp` only runs it.
This app's rays go two levels deep, the camera's and the lobe's, always. It assumes the GPU allows 2 and does not read
the limit as App A does (the course's GPU allows 31). So another GPU's limit is checked only by reading. `--rays 0`
was run here: `Setup` failed at its step `"rays"` (`renders/kept.out`).

**Write** `main.cpp`, `Neon.hpp` and `Neon.cpp`.

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 17 writes.

## Step 15 · Hit records for every geometry and ray type {think sim=15}

A step of `Setup`, `"hit records"`, plans the scene's hit records with [Lesson 124](lesson:124#step-8)'s
`PlanHitRecords` (Step 8), before anything is built, since the [[instances]] need its offsets:

```
std::vector<RayTracing::InstanceHitRequest> requests{{4u, RayTracing::kUniqueBlock}};   // the floor: 4 geometries, its own block
for (uint32_t k = 0u; k < 8u; ++k) requests.push_back({1u, 1u});                       // 8 bars: 1 geometry each, share key 1
RayTracing::HitRecordPlan plan = RayTracing::PlanHitRecords(requests, 2u);            // 10 records: the floor's at 0, every bar's at 8
uint32_t strip2 = RayTracing::RecordFor(plan, 0u, 2u, 0u);                            // 4: the floor's strip 2, a camera ray: 0 + 2 x 2 + 0
uint32_t barLobe = RayTracing::RecordFor(plan, 5u, 0u, 1u);                           // 9: bar 4's lobe ray: 8 + 0 + 1
```

Two **ray types**, because two rays see differently. A camera ray, type 0, that meets the floor runs the floor's
shader, which sends 64 lobe rays; one that meets a bar draws the tube with its white-hot middle. A lobe ray, type 1,
needs only a colour: one of 64 averaged into a blur. Every trace passes record stride 2, the ray types, and record
offset its type, so the table holds a record for each pair (Lesson 124, Step 1). The floor is one [[instance]] of four
geometries, one a strip, each needing its own record for its own roughness: a block of 4 × 2. The eight bars are copies
of one box, shaded one way: they share a key, so all eight use one block of 1 × 2.

@figure records

**The contract.** `"hit records"` runs after `"device"`: the floor's request first, 4 geometries and
`RayTracing::kUniqueBlock`, then eight requests of 1 geometry and share key 1, in the top level's order. The plan for
2 ray types, checked with `ValidateHitPlan` (Lesson 124, Step 9), whose first problem ends `Setup` with
`InvalidArgument`. Both are members. It logs `hit records: 10 for 9 instances and 2 ray types; the floor's at 0, the
bars' at 8`.

@byhand
Q: Bar 0's camera-ray record?
A: 8: its offset 8, geometry 0, ray type 0.
Q: Each bar's records its own, no shared key?
A: 8 + 8 × 2 = 24 records, and the table 1,280 bytes. The picture does not change, 0 pixels unlike App B's, and all five stages pass, 7 of 7 (run b18, `renders/kept.out`): sharing saves records; it changes nothing that is drawn.
Q: The plan made for 1 ray type, the traces left at stride 2?
A: The bars' block at 4, and the traces run records the plan did not mean: strips 0 and 1 dark, 2 and 3 a flat bright green, 3 of 7 (run b17).

**Also required.** The floor first, then the bars: an [[instance]]'s offset is read by its place in the top level
(Step 16). No run changes the floor's request, so it is checked only by reading.

**Write** `PlanRecords`, its step, and the members `requests_` and `plan_`.

@details Need a reminder? push_back of braces
`v.push_back({1u, 1u})` makes the element from its fields, in the order the struct declares them, and adds it at the
end: here an `InstanceHitRequest` of `geometryCount` 1 and `shareKey` 1.
@end

@nudge
The plan's `instanceOffsets` holds one offset an [[instance]]. Which two do the log line name?

@mine

@seen Still stage 3. `RunApps` runs the app from Step 19 on; the plan's line is then in `Output/RunApps/Neon.log`.

## Step 16 · A floor of four strips, and eight bars {think sim=16}

A step `"scene"` and `BuildScene`: the floor's bottom level of four geometries, one a strip; the bar's, a cube; and a
top level of nine [[instances]]. Strip 2's index window, and bar 5's place:

```
float x0 = (2.f - 4.f / 2.f) * 2.f;                                 // 0: strip 2 runs from x = 0 to 2
VkDeviceAddress indices = 0x20000;                                   // the index buffer's address
VkDeviceAddress strip2 = indices + 2u * 6u * sizeof(uint32_t);       // 0x20030: 48 bytes in, its six indices
float x = (5.f + 0.5f - 8.f / 2.f) * (4.f * 2.f / 8.f);              // 1.5: bar 5, two to a strip, 1 apart
glm::mat4 one(1.f);
glm::mat4 place = glm::translate(one, {x, 1.2f, -2.5f}) * glm::scale(one, {0.18f, 2.4f, 0.18f});
glm::vec4 top = place * glm::vec4(0.f, 0.5f, 0.f, 1.f);              // (1.5, 2.4, -2.5): the cube's top, 2.4 up
```

A bottom level is built from a list of geometries, and each keeps its place in it: the geometry index a hit reports,
which the record formula multiplies by the ray's stride. So strip g must be geometry g, in the order the plan counted.
The four strips' 16 vertices go in one buffer and their 24 indices in another; each geometry reads all the vertices
but its own 6 indices, from 24 bytes times g on. [[Instance]] i's binding table offset is `plan_.instanceOffsets[i]`,
and its custom index is i: 0 the floor, 1 to 8 the bars, by which the shaders colour them.

**The contract.** `"scene"` runs after `"hit records"`: the floor's bottom level of the four strips the README gives,
strip g geometry g, and the bar's of `Common::MakeCube(1)`. The top level holds the floor, as it is, then bar k (0 to
7) scaled by (0.18, 2.4, 0.18) and [[moved]] to ((k + 0.5 - 4) × 1, 1.2, -2.5). Each has the plan's offset and custom
index its place. It logs `the scene: a floor of 4 strips and 8 bars, a top level of 1608 bytes`; a geometry
`ValidateTriangles` refuses or a record `MakeInstance` refuses ends `Setup` with `InvalidArgument`.

@byhand
Q: Strip 0's x range, and the byte its indices start at?
A: From -4 to -2, and byte 0. Strip 3: from 2 to 4, byte 72.
Q: The strips built in the other order, strip 3 first?
A: The glassy strip's hits report geometry 3 and read the rough strip's record: the rough strip's roughness on the left, the glassy [[reflections]] smeared, 5 of 7 (run b19). The other strips swap their data too, strip 1 reading 0.3 and strip 2 reading 0.12, and their checks still pass: only the two checks on strip 0 see it.
Q: The bars with offset 0, not the plan's 8?
A: They run the floor's records: the bars nearly black, 6 of 7 (run b13).

**Also required.** All four buffers live until both builds are done: a build waits until it has run, so they may go
when the function ends. Each `MakeInstance` refusal is checked only by reading: no run made one refuse.

**Write** `BuildScene`, its step, and the members `floor_`, `bar_` and `scene_`.

@details Need a reminder? Address arithmetic
A `VkDeviceAddress` is a plain 64-bit number of bytes. Adding `g * 6u * sizeof(uint32_t)` to it names the byte where
geometry g's indices begin, inside the same buffer.
@end

@nudge
`BuildBottomLevel` takes a span of geometries. How many go in the floor's, and in what order?

@nudge
The custom index and the offset are two fields of the record. Which comes from the plan, and which from the place?

@mine

@seen Still stage 3. Its log line is written from Step 19 on, when the app first runs.

## Step 17 · Five shaders, the picture, and the pipeline {think sim=17}

The five shaders, `camera.rgen`, `night.rmiss`, `neon.rchit`, `seen.rchit` and `floor.rchit`, the last in a first form
that is only the floor's own dark colour, (0.015, 0.015, 0.02). The picture and the set, as App A's; and the
[[pipeline]]. What each ray runs, and the bar's colours:

```
uint32_t strip1 = RayTracing::HitRecordIndex(0u, 1u, 2u, 0u);   // 2: strip 1, a camera ray, stride 2: its own record
uint32_t wrong = RayTracing::HitRecordIndex(0u, 1u, 1u, 0u);    // 1: with stride 1, strip 0's lobe-ray record
glm::vec3 pink{1.f, 0.15f, 0.6f};                                // bar 0's colour, the README's first
float across = 1.f - 2.f * std::abs(0.25f);                      // 0.5: a hit at x = 0.25, half way from the middle to the edge
glm::vec3 tube = glm::mix(pink, glm::vec3(1.f), across * across * across);   // (1, 0.256, 0.65): mostly pink
glm::vec3 glow = 4.f * pink;                                     // (4, 0.6, 2.4): what a lobe ray brings back from bar 0
```

The camera's ray is ray type 0: record offset 0, record stride 2, the plan's ray types (Step 15). `neon.rchit` is a
bar seen by the camera, white towards the middle of the face you see, worked out from the hit point in the box's own
space, `gl_ObjectRayOriginEXT + gl_ObjectRayDirectionEXT × gl_HitTEXT`. The box runs from -0.5 to 0.5. `seen.rchit` is
anything a lobe ray meets. A bar gives its plain glow, 4 times its colour, since a neon tube is far brighter than a
picture's white and its [[reflection]] must still shine after a dark floor's F takes its share. Or, custom index 0,
the floor's own colour. Both colour bar k, custom index k + 1, by `(gl_InstanceCustomIndexEXT - 1) % 4` of the
README's four colours, so bar k takes colour k % 4.

**The contract.** `Setup` runs `"resources"` and `"ray tracing pipeline"` after `"scene"`. Five groups, in the order the
table will name them: 0 the camera and 1 the night, general; 2 the floor, 3 the neon and 4 the seen, triangle hit
groups. Recursion depth 2: the floor's hit shader traces the lobe rays, one level below the camera's, and a lobe ray's
hit shaders trace nothing. 4 bytes of push constants for the closest-hit stage, `rays`.

@byhand
Q: The camera's ray with stride 1?
A: Strip g's camera rays run record g, the wrong strips' and the wrong ray type's: strips 1 and 3 black, running lobe-ray records, 5 of 7 (run b11).
Q: A hit at the face's middle, x = 0: `across`, and the colour?
A: 1, and white: `mix` at 1 is its second colour. At the edge, x = 0.5: 0, the bar's own colour.
Q: The recursion depth 1?
A: The floor's hit shader traces, which a depth of 1 does not allow: with 1, only the ray generation shader traces ([Lesson 119](lesson:119#step-5), Step 5). Here nothing showed it: all five stages passed, 7 of 7, and the layer said nothing (run b21), as in Lesson 120's run a16; App A made with 1 crashed (run a06). That App B is wrong with 1 is checked only by reading.

**Also required.** The groups in the order camera, night, floor, neon, seen: Step 18 names them by these numbers, and
no run builds them in another order, so that is checked only by reading. `seen.rchit` 4 times as bright as the bar's
colour: the checks read the [[reflections]].

**Write** the five shaders in their first forms, `MakeResources`, `MakePipeline`, their steps and members.

@details Need a reminder? glm::mix
`glm::mix(a, b, t)` is `a × (1 - t) + b × t`, channel by channel: `a` at t = 0, `b` at t = 1. GLSL's `mix` is the same.
@end

@nudge
The camera passes stride 2. What record does a camera ray that meets strip 3 run?

@nudge
A lobe ray and a camera ray can meet the same bar. Which of them sees the white middle?

@mine

@seen Stage 3 now finds `floor.rchit`, and stops: its check looks for the lobe rays, which Step 19 traces.

## Step 18 · The table, each strip's roughness in its record, and the trace {think sim=18}

`MakeTable`: the binding table of one ray generation record, one miss record and the plan's 10 hit records. Each
record a handle and then 8 bytes of the app's own data, a `StripRecord` of two floats, roughness and F0. Strip 1's
data, with Step 11's `limits` and Step 15's `plan`:

```
RayTracing::SbtLayout layout = RayTracing::PlanSbt(limits, 1u, 10u, 0u, 8u);   // 608 bytes: hit records at 128, 48 apart
uint32_t record = RayTracing::RecordFor(plan, 0u, 1u, 0u);                    // 2: strip 1's camera-ray record
VkDeviceSize at = layout.hit.offset + record * layout.hit.stride + limits.handleSize;   // 256: 128 + 2 x 48 + 32
```

`PlanSbt`'s last argument is the bytes of data each record carries after its handle ([Lesson 123](lesson:123#step-9),
Step 9): 32 + 8 is 40, rounded up to the handle alignment, 16: 48 bytes a record. A closest-hit shader reads the data
of the record that ran it through a `shaderRecordEXT` buffer: the bytes after the handle. `HitGroupsFor`
([Lesson 124](lesson:124#step-10), Step 10) gives the group of every record, in record order, from a function of the
[[instance]], the geometry and the ray type. Ray type 1: the seen group, whatever was hit. Ray type 0: the floor's
group for [[instance]] 0 and the neon group for the bars.

**The contract.** `"binding table"` runs after the [[pipeline]]'s step: the table as App A's, with the plan's records
and 8 bytes of record data. The hit list from `HitGroupsFor`. Then each strip's `StripRecord`, the README's four rows,
copied after the handle of its camera-ray record, `RecordFor(plan_, 0, g, 0)`. It logs `the binding table: 608 bytes;
10 hit records at 128, 48 bytes apart`. Each frame traces and blits as App A's, with `rays` pushed.

@byhand
Q: Strip 3's data: at which byte?
A: Record 6: 128 + 6 × 48 + 32 = 448.
Q: Each strip's data written into its lobe-ray record instead?
A: The camera-ray records' data are never written: strips 0 and 1 came out sharp as mirrors and strips 2 and 3 black, 4 of 7 (run b14). Those bytes hold whatever the buffer's memory held, since nothing zeroes it: five runs here drew the same picture (`renders/kept.out`), but that is this GPU's memory, not a rule.
Q: Written at the record's start, over its handle?
A: The floor one flat colour with no [[reflections]], 1 of 7 (run b15). The five small patches came out 0.0837 in every run; the rough strip's wide one, which takes in the bars' feet, {os|0.0673|0.0837} in one run and {os|0.0712|0.0745} in another (`renders/appvariants.out`, `renders/kept.out`). A handle written over is not a handle: what the GPU runs for it is not defined.
Q: The table planned with no bytes of record data, the copies as they are?
A: The stride is 32, and each strip's 8 bytes go over the first 8 bytes of the next record's handle. The next records, 1, 3, 5 and 7, are the strips' lobe-ray records, which no ray runs (a lobe ray leaves 0.001 above the flat floor going up). Each strip's shader reads its 8 bytes past the end of its own 32-byte record, where they were written. Here the picture did not change, 0 pixels unlike App B's, 7 of 7 (run b16, `renders/kept.out`); that such a read works on another GPU is checked only by reading.

**Also required.** The lobe-ray records' data are never written: `seen.rchit` reads none.

**Write** `MakeTable`, its step and members, and the frame's trace and blit in place of the clear.

@details Need a reminder? std::memcpy
`std::memcpy(to, from, n)` copies n bytes from one place in memory to another, whatever they hold: here a
`StripRecord`'s 8 bytes into the mapped table.
@end

@nudge
The `table` span starts at the table's first byte. What three numbers add up to a strip's data?

@nudge
A lambda given to `HitGroupsFor` is asked about every record. What does it answer for ray type 1?

@mine

@seen Still stage 3: stage 3 waits for the lobe rays, and the app first runs at Step 19.

## Step 19 · The lobe: rough reflections {think sim=19}

`floor.rchit`, whole: the topic of this lesson, rough. Each camera ray that meets the floor sends `rays` lobe rays and
averages what they bring back.

**The maths, whole.** A rough [[surface]] is many tiny mirrors (Lesson 39, Step 1). The light a pixel sends to the eye
is the sum over every direction l it can come from of the BRDF f(l), times what arrives from l, times the cosine
`n . l`. A mirror has one such l; a rough floor has a whole lobe of them,
the BRDF's shape ([Lesson 35](lesson:35#step-3), Step 3). Trace rays in directions drawn at random,
each with a known chance `pdf(l)`, and average `f(l) (n . l) seen(l) / pdf(l)`: the average tends to the sum as the rays
grow many. That is a **Monte Carlo estimate**; [Lesson 136](lesson:136) and [Lesson 137](lesson:137) tell its full
story.

GGX's D says how densely the facets face each direction h (Lesson 39, Step 2). With two numbers u and v from 0 to 1,
`cos h = sqrt((1 - u) / (1 + (a² - 1) u))` and the angle round the normal `2 pi v` draw h with chance D(h) times `n .
h`. And l is the camera's ray mirrored in h, `reflect(dir, h)`, and its chance is `D (n . h) / (4 (v . h))`. Lesson
39's specular part is `f = D G F / (4 (n . l)(n . v))` ([Lesson 39](lesson:39#step-9), Step 9). Times `n . l`, over
the chance, D and the 4 cancel: the weight is `G F (v . h) / ((n . v)(n . h))`. Here a is the roughness squared, k is
`(roughness + 1)² / 8`. G is `G1(n . l) G1(n . v)` with `G1(c) = c / (c (1 - k) + k)`, and F is Schlick's of `v . h`,
the facet's own angle. Lesson 39 (Step 5) notes that Karis keeps this k for lights alone, and that on light from the
surroundings "the results at glancing angles will be much too dark". App B keeps it, so its BRDF is Lesson 39's, term
for term, and the checks' bands are measured with it.

A facet tilted far enough mirrors the ray into the floor: `n . l` is 0 or less. That ray adds nothing, but still
counts in the average, since its chance was part of the draw. Both u and v come from PCG's `Hash`, the README's, of
the pixel and the ray's number: different for every pixel and every ray, and the same integers on every run and every
GPU. The lobe rays are ray type 1, record offset 1 and stride 2, from 0.001 above the floor, tmin 0. Ray 0 of pixel
(223, 243), on strip 1, roughness 0.12:

```
glm::vec3 dir{-0.2174f, -0.1861f, -0.9582f};                        // the camera's ray through pixel (223, 243)
uint32_t seed = Hash(223u + Hash(243u + Hash(0u)));                  // 716937888: the pixel's x and y, and ray 0
float u = float(Hash(seed)) / 4294967296.f;                          // 0.2511
float v = float(Hash(seed + 1u)) / 4294967296.f;                     // 0.1596
float a = 0.12f * 0.12f;                                             // 0.0144: strip 1's roughness, squared
float cosH = std::sqrt((1.f - u) / (1.f + (a * a - 1.f) * u));       // 0.99997: a facet barely tilted
float sinH = std::sqrt(std::max(1.f - cosH * cosH, 0.f));            // 0.0083
glm::vec3 h{sinH * std::cos(2.f * kPi * v), cosH, sinH * std::sin(2.f * kPi * v)};   // (0.0045, 1.0000, 0.0070)
glm::vec3 l = glm::reflect(dir, h);                                  // (-0.216, 0.202, -0.955): up, nearly the mirror's
float nv = -dir.y;                                                   // 0.186: n . v, the floor's normal being y
float vh = std::max(glm::dot(-dir, h), 0.f);                         // 0.194
float k = (0.12f + 1.f) * (0.12f + 1.f) / 8.f;                       // 0.157
float G = G1(l.y, k) * G1(nv, k);                                    // 0.366: n . l is l.y, 0.202
float F = 0.06f + 0.94f * std::pow(1.f - vh, 5.f);                   // 0.380: strip 1's F0, 0.06
float weight = G * F * vh / (nv * cosH);                             // 0.1448
```

The bars' [[reflections]] on strip 0 are nearly a mirror's; on strip 3, roughness 0.55, the same u tilts the facet far
more, and the [[reflection]] spreads.

@question 0.300 0.001
**The rough strip's k.** Strip 3's roughness is 0.55. What is k?
@hint
`(roughness + 1)² / 8`.
@worked
1.55² = 2.4025, over 8 is 0.300.
@end

@question 0.957 0.001
**A facet on the rough strip.** On strip 3, a = 0.3025. With u = 0.5, what is cos h?
@hint
`a²` is 0.0915; the denominator is 1 + (0.0915 - 1) × 0.5.
@worked
0.5 / 0.546 = 0.916, and its square root is 0.957: the facet tilted 17 degrees. On strip 1, the same u gives 0.9999.
@end

@question 0.752 0.001
**Ray 1.** At the same pixel, ray 1's u is 0.99973. On strip 1, what is cos h?
@hint
Close to 1, `1 - u` is small: 0.00027.
@worked
1 + (0.000207 - 1) × 0.99973 = 0.000477; 0.00027 / 0.000477 = 0.565, and its square root is 0.752: even a glassy
strip draws a steep facet now and then, rarely, as D says.
@end

@question 64 0
**The average.** Of the 64 rays of a pixel, 10 point into the floor and add nothing. What does the sum divide by?
@hint
Each ray's chance was part of the draw, whether or not it was traced.
@worked
64, every ray drawn. Divided by the 54 that were traced, the rough strips come out too bright, 5 of 7 (run b03).
@end

**Write** `floor.rchit` whole, as the README declares it. Its edge cases:

- the seed from the pixel and the ray's number;
- `continue`, not `break`, for a ray into the floor, and the sum still over `rays`;
- a the roughness squared;
- G of both cosines;
- F of `v . h`;
- the lobe ray with record offset 1 and stride 2, from 0.001 above the point, tmin 0;
- the strip's roughness and F0 read from the `shaderRecordEXT` buffer;
- the floor's own colour plus the sum over `rays`.

@details Deeper: a hash value that rounds up to 1
`float(Hash(seed)) / 4294967296.0` is from 0 to 1. A float holds 24 bits, so the top 128 hash values round up to 2 to
the 32 (a trace's arithmetic on the CPU). Then u is 1: cos h is 0, a facet standing on its edge, its normal lying
along the floor. Then l is `dir` mirrored sideways, still pointing down, and the code skips it. No check can see it.
@end

@byhand
Q: `l = reflect(view, h)`, the way back mirrored?
A: Every lobe ray points down: the floor shows nothing, 2 of 7 (run b02).
Q: The facets' heights drawn evenly, `cos h = 1 - u`?
A: The weight assumes GGX's chance; drawn otherwise, the glassy strips lose their [[reflections]], 1 of 7 (run b04).
Q: The lobe rays from the point itself, tmin 0?
A: Some meet the floor they leave: the [[reflections]] dimmer, all four patches under their bands (bar 0's 0.2021 where the check wants 0.34 to 0.44), 3 of 7 (run b01). With record offset 0 they run the camera's records, 3 of 7 (run b12).
Q: The seed from the ray's number alone?
A: Every pixel draws the same directions: the rough strips' grain turns into streaks, 56,444 pixels change, but every patch stays inside its band, 7 of 7 (run b05, `renders/kept.out`). Checked only by reading, and by looking.
Q: a = roughness, not its square?
A: Every strip rougher: its [[reflections]] wider and dimmer, 3 of 7 (run b06).
Q: No G; or G of the [[view]]'s cosine only?
A: Every [[reflection]] far too bright, 1 of 7 (run b07); too bright, 3 of 7 (run b09).
Q: F of `n . v`; or the weight G F alone?
A: Strip 2's [[reflection]] too bright, 6 of 7 (run b08); the rough strips too dark, 5 of 7 (run b10).
Q: The floor adding its own colour in place of each ray?
A: Stage 3's "The floor traces its lobe rays" looks for the trace, and stops (run b20).

@nudge
For a ray into the floor, which of two loop words keeps counting it in the average?

@nudge
The strip's roughness is in the record that ran this shader. How does the shader declare that buffer, with no set or
binding?

@mine

@seen

# Run it

## Step 20 · Run it {quick}

```
RunApps.bat 130
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here, on Windows
with lavapipe, with the course's [[reference]] framework in place of yours. These apps ran only on lavapipe: App B's
patches are means over many pixels, so a GPU whose sums round a little differently still lands inside them, but no
other GPU was run.

Then play; each of these was run here (`renders/kept.out`):

- App A, `--bounces 0`: no mirror rays. The balls black, the floor plain squares; 1 of 8 checks pass.
- `--bounces 1`: a mirror ray's hit shader traces nothing, so a ball it meets is black. Under the gold ball the floor
  shows (20, 20, 24) where the check wants the ball's (68, 57, 40); 7 of 8.
- `--bounces 12`: hardly a change, 1,068 pixels, by at most 27 of 255; 8 of 8.
- App B, `--rays 1`: one lobe ray a pixel. 63,250 pixels unlike the default's, and strip 2's and the rough strip's
  patches fall under their bands; 5 of 7.
- `--rays 256`: 59,671 pixels unlike the default's, by at most 72 of 255; 7 of 7.

The checks are made for the defaults, so a run with another number may fail some of them.

@box At work
Renderers trace [[reflections]] where a [[reflection]] drawn by rasterising cannot see: what is off screen, behind the
camera, or under an object. They start from the rasterised [[surface]], trace one ray a pixel or fewer, often at a
lower resolution, and then smooth the grain away with a filter, a denoiser. Rough [[surfaces]] scatter their
[[reflection]] rays and need more of them, which is why App B's rough strips are grainy at 64. The shading of what a
[[reflection]] ray hits is usually simpler than the camera's, since only a share of it shows: App B's second ray type
is that choice.
@end

# Where this shows up next

- [Lesson 131](lesson:131) is traced ambient occlusion.
- [Lesson 136](lesson:136) and [Lesson 137](lesson:137) take the lobe's average further: Monte Carlo estimation and
  importance sampling.
