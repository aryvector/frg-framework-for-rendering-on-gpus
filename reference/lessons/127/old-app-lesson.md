lesson: 127
title: When inline beats a pipeline
emoji: ⚖️
kind: Shader
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then three steps and a run.

# Warm-up

One fixit from Lesson 126, about ten minutes. A colleague's occlusion rays stop short of their radius. Before you open a
hint, say what `r² + z²` must be for a direction to be one long.

@fixit 126a

# Before you start

@outcome
One scene traced two ways: by a ray tracing pipeline of seven stages, seven groups and a binding table, and **inline**,
by one compute shader with ray queries. Measured first, on the course's GPU: the two frames compared pixel for pixel,
what each way is made of, and how long each took to make and to run, with what those times can and cannot say. Then you
write the inline way, all of it: the app, Lesson 126's with this scene, and its shader, in two steps.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then three steps and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One scene, two ways {background}

The scene: two [[instances]] of Lesson 114's arrow, a bottom level of two geometries, head and shaft, and a backdrop behind
them that asks, at each point, whether anything lies between it and a light at (0.8, 0.6, 2.0). Lesson 124 laid out
exactly this kind of table: two ray types, the camera's and the shadow's; the two arrows sharing one block of four
records at offset 0; the backdrop's block at 4.

Through a [[pipeline]]: a ray generation shader, a sky miss and a shadow miss, hit groups for the head, the shaft, the
backdrop (whose closest-hit shader traces the shadow ray) and the shadow, and a binding table of one ray generation, two
miss and six hit records. Inline, the shader you write (Steps 8 and 9) does all of it in one compute shader: the
camera's query, then a branch on what it committed, the custom index for the [[instance]] and the geometry index for the
part, and for the backdrop a second query, in a function of its own.

A geometry index counts the geometries of one bottom level, not of the scene: the arrow's head is 0 and its shaft 1, and
the backdrop's only geometry is 0 as well. So the branch asks the custom index first, which [[instance]] was hit, and
only then the geometry index, which part of it, as the binding table's record offset chose the [[instance]]'s block
first.

What the shader shares with the app is fixed by the app's set (Step 7), as in Lesson 126: the frame at set 0, binding
0, and the scene at set 0, binding 1. That is the contract, given here and in the README; the names are yours:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
```

@figure mapping

## Step 2 · Measured: the same frame {background}

The scene traced both ways on one device, the [[pipeline]]'s shaders from `renders/shaders`, the inline shader the
reference app's (`renders/measure127.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-7

@image 127-pipeline.png,127-inline.png Left: through the [[pipeline]]. Right: inline.

Not one of the 4,096 pixels differs. Seven stages became one, seven groups none, the table none: 288 bytes on this
device, whose group [[handles]] are 32 bytes, aligned to 16, in regions aligned to 32 (another GPU's sizes give another
table). The SPIR-V went from 1,763 words over seven modules to 1,027 in one. The same rays, against the same structures, make the same
decisions, whichever code makes them.

## Step 3 · Measured: the time to make each, and to run it {background}

The same comparison, three sets of eighteen runs, each run on a device made afresh: the time to make each way's shader
modules and [[pipeline]], the [[pipeline]]'s table included, on the CPU's clock (the GLSL is compiled before the clock starts);
and one frame's time on the GPU, from timestamps around the trace or the dispatch. The order alternates: in odd runs the
[[pipeline]] is made first, in even runs the inline way (written by `renders/make.sh` to `renders/timing.out`; the first set's
first six runs, then what the sets came to):

@terminal renders/timing.out 1-7

@terminal renders/timing.out 20-25

The order matters as much as the way. Made after the [[pipeline]], the inline way was made faster in 8, 9 and 9 runs of 9;
made first, in only 6, 4 and 5 of 9. In the first set it took 5.7 to 17.2 ms made second and 6.7 to 12.0 made first,
against the [[pipeline]]'s 8.3 to 22.0 and 7.6 to 13.2. A comparison that always makes the same one first measures the order
as well as the way, which is why the order alternates. A frame took 1.14 to 3.34 ms inline and 1.24 to 5.97 through the
[[pipeline]] in the first set; the inline frame was the faster in 16, 12 and 13 of the 18 runs, not in all.

These runs are on llvmpipe, a CPU pretending to be a GPU: its times change from run to run, and they say nothing of a
GPU's. On a real GPU the way to know is the same measurement, timestamps around the work, on that GPU. The timings
were measured on 8 November, before this lesson's shader [[moved]] into the reference app; it is the same shader, byte for byte, and compiles to the same 1,027 words of SPIR-V today (Step 2).

What the two ways give is clearer than their times:

@figure when

When each way is the better one was not measured here: the times above are a CPU's. Microsoft's announcement of the
same two ways in Direct3D (DXR Tier 1.1, the DirectX Developer Blog, 6 November 2019) gives this advice:
"very minimal shading complexity and/or very few shaders might run better with inline raytracing", while "scenarios with
many complex shaders will run better with dynamic-shader-based raytracing", and developers "need to test real content to
find the right balance among tools". So inline suits work already in a compute or fragment shader whose hits need only a
few branches: shadows, ambient occlusion, this lesson's scene. A second ray from a hit is no reason for a [[pipeline]]: the
backdrop's shadow ray is one, and inline it is a function call. A [[pipeline]] earns its pieces when hits need many different
shaders, hundreds of materials chosen by the table instead of one shader with a branch for each, or when the any-hit,
intersection and callable stages are wanted.

## Step 4 · Measured: a branch on the wrong index, and the two queries changed {background}

@terminal renders/make.out 8-10

@image 127-branch.png The backdrop's branch taken for custom index 0: the first arrow drawn as backdrop, the backdrop as an arrow's head.

Inline, the custom index is what the binding table's record offset was. Branch on the wrong one and 3,270 pixels
change: the first arrow takes the backdrop's branch, and the backdrop falls to the arrows' and comes out red. The layer
said nothing: a branch is a branch.

Then the two queries' flags and ranges, each changed alone, against the inline frame as written:

@terminal renders/make.out 11-22

The camera's query ended at its first hit drew 94 pixels of the second arrow as backdrop: there the traversal met the
backdrop before the arrow in front of it, and stopped. "Unless the ray was traced with the TerminateOnFirstHitKHR ray
flag, the implementation must track the closest confirmed hit" (the specification, "Ray Closest Hit Determination"):
a camera needs the closest. On this GPU, the shadow query from a `tmin` of 0 met the backdrop it starts on at 260 scattered points,
66 of them in the lit region a check reads. The shadow query without its first-hit flag changed nothing: any hit says shadowed, so the flag saves work and cannot change the answer. And a shadow query that goes on past the light changed nothing either: here nothing lies beyond the light.

## Step 5 · What the app does, and its mistakes {background}

Lesson 126's app, with this scene: the arrow's bottom level of two geometries; the backdrop's; three [[instances]], custom
indices 0, 1 and 2; a 64 by 64 frame. The finished app changed one way at a time, through `RunApps` with the reference
engine (`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 7 of 7 | |
| the backdrop's branch for custom index 0 | stage 5, 3 of 7 | the first arrow grey, the backdrop red |
| the custom indices left 0 | stage 5, 5 of 7 | (40, 20) red: the backdrop drawn as an arrow |
| the branch on the geometry index first | stage 5, 5 of 7 | (40, 20) red: the backdrop's geometry 0 taken for a head |
| the [[instance]]'s own index for its custom index | stage 3 | "It asks which instance was hit": no custom index read |
| the camera's query ended at its first hit | stage 5, 6 of 7 | (40, 37) the backdrop's grey |
| no shadow query: the backdrop lit everywhere | stage 5, 6 of 7 | (15, 30) rgb(153, 153, 153) |
| the shadow query from a `tmin` of 0 | stage 5, 6 of 7, on this GPU | the lit backdrop speckled: spread 0.1115 |
| the pipeline without the set layout | stage 4 | a crash, exit code 139, after `VUID-VkComputePipelineCreateInfo-layout-07988` |
| the shadow query without its first-hit flag | passes, 7 of 7 | |

One mistake passes, and it cannot be seen on any GPU: the shadow query without `gl_RayFlagsTerminateOnFirstHitEXT`
looks on for the nearest blocker, but a blocker is a blocker (Step 4). The flag saves work.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson127/main.cpp` (new) | Lesson 126's app, this scene | 7 |
| `apps/lesson127/shader.comp` (new) | the camera's query and the branch; then the shadow query | 8, 9 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 127`
(Linux: `./RunApps.sh 127`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new, from your Lesson 126 app: the same device, frame, set, pipeline and dispatch, with this scene. The
arrow's bottom level is Lesson 126's; the floor becomes a backdrop; there are three [[instances]] in the top level, two
of the arrow and the backdrop; and the frame is 64 by 64. Its result is the frame in `--out` and exit code 0; anything
that fails is logged and ends the program with another code. Until there is a shader, `RunApps` stops before it runs
the app, so for now it only has to build. `main.cpp` includes the engine headers whose names it uses (`<Module/X.hpp>`,
Lesson 05, Step 7), `../common/WritePng.hpp`, and the standard headers it uses, since an app has no `Pch.hpp`.

@idea
Nothing in the app knows that a [[pipeline]] could have drawn this: there is no binding table, no group and no ray type.
What a [[pipeline]] chose by the record offset of each [[instance]], the shader will choose by its custom index, so the
custom indices are the app's whole share of the decision. One mesh, two [[instances]]: the arrow's bottom level is built
once, and both arrows point at it, each with its own move and custom index. The figure is the scene as the camera
faces it.

@figure scene

@rules
== From Lesson 126
Lesson 126's app, renamed: the log category `Lesson127`, the program `lesson127`, the title "When inline beats a pipeline"; a 64 by 64 frame | the checks read a 64 by 64 picture of this scene.
the device, the functions, the build of a list of geometries and its barrier to the compute shader stage, the command pool for the graphics queue's family, the frame and its read-back, the set, the pipeline with the set's [[layout]], the groups and the commands, all as Lesson 126's | the shader is a compute shader with ray queries, as Lesson 126's, and reads the same two bindings (Step 1). Without the set's [[layout]] in the pipeline, the layer reported `VUID-VkComputePipelineCreateInfo-layout-07988` and the app crashed: stage 4, "Your app exited with code 139" (`renders/variants.out`, lines 196 to 210). The pool's family is checked only by reading it: this GPU has one queue family (Lesson 126, Step 7).
== The scene
the arrow's bottom level as Lesson 126's: two geometries, the head (indices 0, 1, 2) and then the shaft (3, 4, 5 and 5, 4, 6) | the shader colours geometry 0 as the head and geometry 1 as the shaft.
the backdrop's bottom level: (-1.3, -1.3, -0.5), (1.3, -1.3, -0.5), (1.3, 1.3, -0.5) and (-1.3, 1.3, -0.5), the indices 0, 1, 2 and 0, 2, 3 | Lesson 126's floor [[moved]] up to z -0.5: a square 2.6 wide behind the arrows, which lie at z 0.
three [[instances]] by `MakeInstance`, each neither scaled nor turned: the arrow [[moved]] to (-0.35, 0.25, 0), custom index 0; the arrow [[moved]] to (0.3, -0.2, 0), custom index 1; the backdrop as it is, custom index 2; all with the default mask, 0xFF | the shader's branch reads the custom index: left 0 for all three, the backdrop came out an arrow's red, 5 of 7 (lines 57 to 83). Unscaled, each arrow is a third of the frame long to this camera.

@checks `RunApps` stops at stage 3 after this step: there is no `shader.comp` yet. The app first runs at Step 8.

@hint
Your Lesson 126 app has every function this needs. The second arrow is a second `AsInstanceDesc` with the same `blas`
address as the first; only its transform and custom index differ. The translation of a column-major transform is its
last column.

@pseudo
from your Lesson 126 app: rename to Lesson127 / "lesson127",
    Arguments("lesson127", "When inline beats a pipeline"); W = H = 64
arrow = Lesson 126's bottom level: {head 0, 1, 2}, {shaft 3, 4, 5, 5, 4, 6}
backdrop = build(BOTTOM, {geometry(bv, 4, {0, 1, 2, 0, 2, 3})}, {2}),
    its vertices the square 2.6 wide at z -0.5
instances, in this order:
    arrow, translation (-0.35, 0.25, 0), customIndex 0
    arrow, translation (0.3, -0.2, 0), customIndex 1
    backdrop, identity, customIndex 2
top level = build(TOP, {instances}, {3})
the frame, the set, the pipeline, the dispatch and the end as Lesson 126

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes
`shader.comp`.

## Step 8 · The camera's query, and the branch {think}

@job
`shader.comp`, new, beside `main.cpp`: a compute shader, one invocation a pixel, that does inline what the
[[pipeline]]'s ray generation, miss and hit shaders did. It sends the camera's ray through its pixel, asks a ray query for
the closest hit, and then branches as the binding table chose: nothing hit is the miss shader's sky; the backdrop, custom
index 2, is the backdrop's hit shader, for now a plain grey; anything else is an arrow, whose geometry index picks the
head's red or the shaft's yellow. Step 9 gives the backdrop its shadow. Its declarations are Step 1's contract.

@idea
The camera and the query are Lesson 126's, and the sky is Lesson 120's miss shader: what changes is where the decisions
are. The binding table chose a record by the [[instance]]'s offset, then by the geometry; the shader asks the same two
questions in the same order, custom index first (Step 1). Reading the [[instance]]'s place in the top level instead would
say nothing of what the app meant: here the place and the custom index happen to agree, and stage 3 checks that the
custom index is the one read.

@figure mapping

@rules
== The shader
`#version 460` and the extension `GL_EXT_ray_query`, required; the group 8 by 8; the declarations of Step 1; the file `shader.comp` beside `main.cpp` | as Lesson 126's shader (Lesson 126, Step 8): the app loads `shader.comp`, counts its groups from the size it declares, and binds the frame at 0 and the scene at 1.
the pixel: the global invocation [[id]]'s x and y; an invocation outside the image returns before anything else | 64 is a multiple of 8, so none is outside here: checked only by reading it.
== The camera's query
the camera of Lesson 126: the point (pixel + 0.5) / size times 2 less 1; the origin (0, 0, 2); the direction (p.x times k, -p.y times k, -1), normalised, k = 0.57735027 | the checks read the arrows where this camera sees them (Lesson 126, Step 8).
the query: `gl_RayFlagsOpaqueEXT` and no other flag, cull mask 0xFF, tmin 0.001, tmax 100.0, proceeded until it returns false | the closest hit. Ended at its first hit, it met the backdrop first behind part of the second arrow, and (40, 37) came out the backdrop's grey: 6 of 7 (lines 114 to 134). Stage 3's first check, "The compute shader traces its own rays", looks for `OpRayQueryInitializeKHR`.
== The branch
nothing committed: the sky, as Lesson 120's miss shader: a weight of the direction's y times 0.5 plus 0.5, and the colour (0.85, 0.75, 0.6) blended toward (0.2, 0.35, 0.7) by it | the miss shader, as the else of a hit. The check at (2, 2) expects rgb(99, 119, 171).
otherwise the custom index and the geometry index of the committed intersection | stage 3 checks both are read: "It asks which instance was hit" (`OpRayQueryGetIntersectionInstanceCustomIndexKHR`) and "And which geometry" (`OpRayQueryGetIntersectionGeometryIndexKHR`). Measured: reading the [[instance]]'s own index instead, stage 3 stopped on the first (lines 135 to 149).
custom index 2: the backdrop, for now (0.6, 0.6, 0.6) | the backdrop's branch; the check at (40, 20) expects rgb(153, 153, 153). A stand-in: Step 9 shades it.
any other custom index, an arrow: geometry 0 the head, (0.9, 0.2, 0.2); geometry 1 the shaft, (0.9, 0.8, 0.2) | the checks expect rgb(230, 51, 51) at (20, 24) and (40, 37), and rgb(230, 204, 51) at (12, 24). Custom index first: asked for the geometry first, the backdrop's geometry 0 came out a head, (40, 20) red, 5 of 7 (lines 169 to 195). For custom index 0 in place of 2, the first arrow and the backdrop swapped branches: 3 of 7 (lines 11 to 56).
the colour into the frame at the pixel, alpha 1 | one write a pixel, after the branch.

@checks Only the shadow's check, at (15, 30), still fails: the backdrop is lit everywhere until Step 9.

@hint
The calls are Lesson 126's: `rayQueryInitializeEXT`, `rayQueryProceedEXT`, `rayQueryGetIntersectionTypeEXT` against
`gl_RayQueryCommittedIntersectionNoneEXT`, then `rayQueryGetIntersectionInstanceCustomIndexEXT` and
`rayQueryGetIntersectionGeometryIndexEXT` with `true`. GLSL's `mix(a, b, w)` is a + (b - a) times w. The trap: the
sky's branch must not read the hit's values; there is no hit.

@pseudo
#version 460, extension GL_EXT_ray_query : require
local size 8 x 8; the two declarations of Step 1

main:
    px = the global invocation id's x and y; outside imageSize: return
    p = (vec2(px) + 0.5) / vec2(size) * 2.0 - 1.0; k = 0.57735027
    origin = (0, 0, 2); dir = normalize((p.x * k, -p.y * k, -1.0))
    q: rayQueryInitialize(scene, Opaque, 0xFF, origin, 0.001, dir, 100.0)
    while Proceed(q): nothing
    if the committed type is none:
        up = dir.y * 0.5 + 0.5
        colour = mix((0.85, 0.75, 0.6), (0.2, 0.35, 0.7), up)
    else:
        inst = the committed custom index
        geom = the committed geometry index
        if inst is 2: colour = (0.6, 0.6, 0.6)        (until Step 9)
        else: colour = (0.9, 0.2, 0.2) if geom is 0, else (0.9, 0.8, 0.2)
    imageStore(frame, px, (colour, 1.0))

@mine

@seen Stage 3 passes: the shader starts a query and reads both indices. The app runs, and six of the seven picture
checks pass; at (15, 30), where the first arrow's shadow falls, the backdrop is still lit, rgb(153, 153, 153).

## Step 9 · The shadow, as a function {quick}

@job
`shader.comp` again: the backdrop's branch asks the shadow question. A function of its own takes a point of the
backdrop and says whether anything lies between it and the light at (0.8, 0.6, 2.0), by a second ray query from the
point toward the light; the backdrop's colour is its grey where nothing does and 35 per cent of it where something
does. This is what the [[pipeline]]'s second ray type did, and the check at (15, 30) is the one that fails without it:
measured, with no shadow query that pixel came out lit, rgb(153, 153, 153) (`renders/variants.out`, lines 150 to 168).

@idea
Through a [[pipeline]], the backdrop's closest-hit shader traced a shadow ray, which found its own miss shader by a miss
index and its own hit group by a record offset. Inline there is nothing to find: the question is a function call that
returns true or false. The shadow ray only asks whether something is there, not what or how far, so it ends at the
first hit and goes only as far as the light. The point it starts from is the camera ray's hit on the backdrop.

@rules
the point: the camera ray's origin plus its direction times the committed hit's distance | the camera's query committed the backdrop; the distance is along the direction, so the point is on the backdrop, to within a rounding.
the shadow query: from that point toward the light, the direction normalised, tmin 0.001, tmax the distance to the light | anything beyond the light does not shadow; here nothing lies beyond it (everything is at z 0 or below, the light at z 2): a tmax of 100 drew the same frame (`renders/make.out`, case 6), so no check can see a longer ray, and it is checked only by reading it. On this GPU, from tmin 0 the query met the backdrop it starts on at 260 points, and the check "The lit backdrop is one even grey" failed, spread 0.1115: 6 of 7 (lines 94 to 113).
its flags `gl_RayFlagsOpaqueEXT` and `gl_RayFlagsTerminateOnFirstHitEXT`, cull mask 0xFF, proceeded until it returns false | any hit means shadowed, so the first ends it. Without the first-hit flag all seven passed (lines 84 to 93): the flag saves work, and no check can see it on any GPU (Step 4).
shadowed when the query committed a triangle | a committed hit between the point and the light.
the backdrop's colour: (0.6, 0.6, 0.6), times 0.35 where shadowed | the checks expect rgb(54, 54, 54) at (15, 30), in the first arrow's shadow, and rgb(153, 153, 153) at (40, 20) and over the lit region (31, 5) to (59, 31).

@checks

@hint
`rayQueryGetIntersectionTEXT` with `true` for the distance; `length` and `normalize` of the vector to the light give
tmax and the direction. A `rayQueryEXT` is a local variable like any other, so the function declares its own; the
scene is a global the function can read.

@pseudo
InShadow(p), before main:
    toLight = (0.8, 0.6, 2.0) - p
    s: rayQueryInitialize(scene, Opaque | TerminateOnFirstHit, 0xFF,
                          p, 0.001, normalize(toLight), length(toLight))
    while Proceed(s): nothing
    return: the committed type is a triangle

in main's backdrop branch, in place of Step 8's grey:
    hit = origin + dir * the committed distance
    colour = (0.6, 0.6, 0.6) * (0.35 if InShadow(hit) else 1.0)

@mine

@seen

# Run it

## Step 10 · Run it {quick}

```
RunApps.bat 127           # Linux: ./RunApps.sh 127
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 7 of 7 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates this lesson's changes (the seventh check, on the lit backdrop, and the shader [[moved]] out of the folder for you to write), so it has not been repeated on Windows.

@box At work
Renderers use both. Shadows, ambient occlusion and reflections that only need what was hit can be traced inline,
from the compute or fragment shaders the frame already runs; path tracers and scenes of many materials keep a [[pipeline]]
and its table. The choice is measured, on the GPUs that will run it, with timestamps around both ways.
@end

# Where this shows up next

- [Lesson 128](lesson:128) is hybrid pass orchestration.
