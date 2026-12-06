lesson: 125
title: Ray queries from a fragment shader
emoji: 🔦
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 124, about ten minutes. A colleague's offsets give the second arrow a shaft for a head. Before you
open a hint, say how many records an instance of two geometries needs with two ray types.

@fixit 124a

# Before you start

@outcome
Two raster apps of yours, on your framework, whose fragment shaders ask **ray queries**: no ray tracing [[pipeline]],
no binding table, and `RunApps` checks both. App A is a courtyard at night: crates, a pillar and two trellis screens
under one lamp, and every surface's fragment shader asks whether anything lies between it and the lamp. The trellises
are not opaque, so the shader decides, candidate by candidate, which of their triangles block the light, and their
shadows are lattices; the yard's painted lines lie in the paving's own plane and need a depth bias to be seen. App B is
five glossy balls on a floor of polished black and white tiles: the floor's fragment shader asks what it mirrors, mixes
it in by Schlick's Fresnel term, and its tiles have bevelled edges from a normal map. Measured first, on the course's
GPU, with a small program in plain Vulkan: a backdrop that asks whether an arrow shadows it, and the mistakes no one
reports.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A ray asked from any shader {background}

Lessons 119 to 124 traced rays through a [[pipeline]]: a ray generation shader, hit groups, a binding table. Lesson 115
traced them the other way, with a ray query from a compute shader. Any stage can ask one, a fragment shader too: the
query is a variable, `rayQueryEXT q`, and four calls.

- `rayQueryInitializeEXT(q, scene, flags, 0xFF, origin, tmin, direction, tmax)`: the ray, with `traceRayEXT`'s
  arguments, less the binding table's three (`sbtRecordOffset`, `sbtRecordStride` and `missIndex`) and the payload:
  what the query found is read from `q` itself.
- `rayQueryProceedEXT(q)`: the traversal runs until it meets a triangle it cannot decide alone. An **opaque** triangle
  it decides itself, and commits as a hit if it is the nearest so far. A triangle that is **not opaque** becomes a
  **candidate**: Proceed returns true, and the shader decides. It returns false when the traversal is done.
- `rayQueryConfirmIntersectionEXT(q)`: the shader's "this candidate is a hit". Left unconfirmed, the candidate is not
  one: Lesson 121's `ignoreIntersectionEXT`, by leaving it.
- `rayQueryGetIntersectionTypeEXT(q, true)`: what was committed in the end; `false` asks about the candidate in hand.

@figure loop

Part 1 measures with a small program of its own, in plain Vulkan, of three shaders. The backdrop's, `shader.frag`, asks
for each of its points whether anything lies between it and a light at (0.3, 1.6, 2.0); the ray ends at the light, its
tmax the distance to it, and is flagged `gl_RayFlagsTerminateOnFirstHitEXT`, since a shadow only needs to know one hit
happened. For a candidate it works out where the ray crossed it, in object space, and confirms it where
`fract(o.x * 10.0) >= 0.5`: the rule by which `arrow.frag` keeps the shaft's fragments, so the shadow's stripes are the
arrow's. `scene.vert` draws both, with the [[view]]-projection and the model matrix in 128 bytes of push constants.

What the shaders share is fixed by the program and by one another: the vertex shader's inputs and outputs, the push
constants, and the backdrop shader's binding. `shader.frag` also needs `#extension GL_EXT_ray_query : require`, as
Lesson 115's compute shader did:

```
scene.vert   layout(location = 0) in vec3 inPos;
             layout(push_constant) uniform PC { mat4 viewProj; mat4 model; } pc;
             layout(location = 0) out vec3 worldPos;
             layout(location = 1) out vec3 objectPos;
arrow.frag   layout(location = 0) in vec3 worldPos;
             layout(location = 1) in vec3 objectPos;
             layout(location = 0) out vec4 colour;
shader.frag  layout(location = 0) in vec3 worldPos;
             layout(location = 0) out vec4 colour;
             layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
```

@figure side

## Step 2 · Measured: the frame the three shaders draw {background}

The backdrop, a square 2.6 wide at z -0.6; Lesson 114's arrow, scaled by 2 and [[moved]] to (0.3, 0.35, 0), drawn in front
of it, and in the top level as one instance of a bottom level of three geometries: the head, opaque; the shaft, not
opaque; and two **panes**, not opaque either and never drawn. Both panes are out of the camera's [[view]] and there for
the measurements. The near pane, at z 1.0, lies between part of the shaft and the light, so some shadow rays meet two
candidates, where without it none met more than one (Step 4). The far pane, at z 2.5, lies beyond the light, where no
shadow ray should reach. A camera from (0, 0, 3); 128 by 128 (`renders/measure125.cpp` with its shaders in
`renders/shaders/`, run by `renders/make.sh`; everything it printed is in `renders/make.out`, and the specification's
words for each rule the layer named, once each, in `renders/words.out`). Measured on 19 November
with the validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). The program has a messenger
of its own: it takes the layer's validation errors, prints each, and returns `VK_FALSE`, so a call the layer reports
still goes on to the driver. "layer: nothing" below means the layer reported no error. Where it reports one (Step 4),
the picture beside it is what this driver made of a call the specification forbids:

@terminal renders/make.out 1-6

@image 125-right.png The frame, twice as large: the arrow, and its shadow on the backdrop, striped where the shaft is cut; one gap filled by the near pane.

1,174 of the backdrop's pixels are in shadow. To count the candidates, the loop was made to count its turns and write
the count as the colour: 308 backdrop pixels were handed a candidate, and 45 of them a second: the shaft's cut stripe, then
the near pane behind it. A ray whose first candidate is confirmed ends there, since it is flagged to stop at the first
hit, so a solid stripe in front of the pane is the only candidate its ray is handed. Those 45 are the near pane's shadow: the one gap in the shaft's shadow that comes out dark.

## Step 3 · Measured: three mistakes no one reports {background}

@terminal renders/make.out 7-15

@image 125-noconfirm.png,125-opaque.png Left: candidates never confirmed, the shaft and the near pane casting no shadow. Right: the ray flagged opaque, the stripes' gaps filled.

Never confirmed, every candidate was left, and neither the shaft nor the near pane cast a shadow: 185 shadow pixels
lost. The head's stayed: it is opaque, and the traversal committed it without asking. Flagged `gl_RayFlagsOpaqueEXT`
in place of `gl_RayFlagsTerminateOnFirstHitEXT`, the ray treated every triangle as opaque: the loop never had a
candidate, and the shaft's cut stripes shaded the backdrop too, 123 pixels more.

@figure origin

With the origin `vec3(worldPos.xy, 0.0)`, every ray began in the arrow's plane, z 0: 0.6 nearer the light than its
backdrop point. Only the origin changed. The direction and the tmax were still worked out from the backdrop point, so
each ray ran parallel to its true ray, passed beside the light, and ended at z 2.6. A ray that starts in a plane and
leaves it can meet that plane only where it starts, at distance 0, and that is under the ray's `tmin` of 0.001: no ray
met the arrow. The two panes are not in that plane, and such a ray may meet either; the count shows that neither
shadowed a pixel: 0 shadowed. That is where these panes happen to stand, not a rule. The layer reported nothing for any
of the three: each is a valid query.

## Step 4 · Measured: one call, a ray past the light, and three more {background}

@terminal renders/make.out 16-21

@image 125-once.png,125-tmax.png Left: rayQueryProceedEXT called once, the near pane's shadow lost. Right: the ray's tmax 100, the far pane's shadow where there should be none.

`rayQueryProceedEXT` called once instead of in a loop decided only the first candidate each ray was handed. Behind a cut
stripe, that was the shaft's on this GPU, left unconfirmed, and the near pane behind it was never asked about: its 45
shadow pixels came out lit. Without the panes, no ray was handed more than one candidate, and one call drew exactly the
loop's frame (cases 8 and 9, below): that is what the near pane is for. With a tmax of 100 the shadow rays went on past
the light and met the far pane: 169 pixels shadowed by something beyond the light.

@terminal renders/make.out 22-37

The shaft built opaque, the framework's default for `TriangleMeshDesc::opaque`, gave the opaque ray's counts, 1297
shadowed and 123 unlike as written (the two frames were not compared with each other): an opaque shaft hands the loop
no candidates. The structure visible to the vertex stage only: the backdrop's shader read a binding its stage cannot
see, and the layer reported it: "If a resource variable is declared in a shader and
[[layout]] is not VK_NULL_HANDLE, the corresponding descriptor set in [[layout]] must match the shader stage"
(`VUID-VkGraphicsPipelineCreateInfo-layout-07988`). The program's messenger let the call go on, and on this driver
every shadow vanished. The `rayQuery` feature not enabled: the layer reported the shader's ray query capability
without its feature (`VUID-VkShaderModuleCreateInfo-pCode-08740`), and on this driver the picture was unchanged, so
only the layer tells of this mistake.

## Step 5 · Two apps: a courtyard at night, and balls on a polished floor {background}

Steps 1 to 4 measured a ray query from a fragment shader with a program in plain Vulkan. Now two apps of yours each ask
one, on your framework. Both are ordinary raster apps: a depth image, graphics pipelines from your
`GraphicsPipelineBuilder` ([Lesson 21](lesson:21)), draws with push constants. Each builds its structures with Lesson
118's `BuildBottomLevel` and `BuildTopLevel`, and puts the top level in a set for the **fragment** stage. Neither has a
ray tracing [[pipeline]], a binding table, or a storage image: the rays are asked inside a fragment shader, and their
answer is that fragment's colour.

**App A, a courtyard at night.** A paved yard against a wall, lit by one lamp under a little hood: an orange crate, a
small blue one, a red one in front, a pillar, and two green trellis screens, one behind the other. Every [[surface]]'s
fragment shader asks a ray query whether anything lies between its point and the lamp; where something does, the lamp's
light is left out. Three bottom levels, used by ten [[instances]] ([Lesson 115](lesson:115), one mesh many times): the
cube, opaque, for the crates, the pillar, the lamp and its hood; the square, opaque, for the paving and the wall; and
the same square again, **not opaque**, for the trellises, so their triangles come to the shader as candidates and it
confirms a candidate only where the ray crossed a bar, by the rule that cuts the trellis's holes when it is drawn. The
two trellises stand one behind the other, so a ray can cross a hole of the near one and a bar of the far one: two
candidates, which only a loop decides. The lamp's own cube is in the top level with mask 0x02, and the shadow rays'
cull mask is 0x01 ([Lesson 115](lesson:115#step-3), Step 3): without that, every ray to the lamp would stop at the lamp.

The yard's white lines are painted on the paving: thin squares in the paving's own plane, drawn after it. Their depths
are the paving's to within rounding, so the depth test picks between the two by chance:
[Lesson 25](lesson:25#step-6)'s z-fighting, Step 6. A **depth bias** [[moves]] the paint towards the eye. And the shadow ray
has a trouble of the same kind: it starts on the [[surface]] whose fragment asks, at a point rounded a hair one way or the
other, and can meet that very [[surface]] at a distance of almost nothing. Its own bias is the ray's tmin. App A has both,
and Step 6 measures both.

@figure twins

**App B, balls on a polished floor.** Five glossy balls on a floor of black and white tiles, under a pale sky. The
floor's fragment shader asks what it mirrors: a ray from its point along the eye's ray turned about its normal, through
a top level of the five balls (one bottom level, the ball, five [[instances]]), and brings back the first ball it meets,
lit, or the sky. Which ball it was, the shader reads from the [[instance]]'s custom index, any 24 bits the app chooses
([Lesson 115](lesson:115#step-1), Step 1): here the ball's colour, 0xRRGGBB. How much the floor mirrors is Schlick's
Fresnel term ([Lesson 38](lesson:38#step-2), Step 2): little seen from above, much seen at a slant, and taken from the
floor's own colour. For a mirror the angle is between the normal and the eye ([Lesson 38](lesson:38#step-3), Step 3).
Each tile's edges are bevelled: a normal map in tangent space, worked out from the tile coordinate, turned into the
world by a frame from derivatives ([Lesson 33](lesson:33#step-5), Steps 5 and 6).

@figure mirror

@image 125-reference-a.png,125-reference-b.png The two finished apps, as `RunApps` captures them: App A, 512 by 512, and App B, 640 by 400.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
check's result, each app's own log lines and every VUID the layer named are in `renders/appvariants.out`; the
validation layer is 1.4.357, the GPU lavapipe). A run named a.. changes
App A, b.. App B:

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 125 | the candidates never confirmed | stage 3 | "It confirms the candidates that block the lamp" |
| a25 | 125 | no `rayQueryProceedEXT`: the committed type read straight after `rayQueryInitializeEXT` | stage 3 | both checks: no Proceed, no Confirm |
| a14 | 125 | `scene.frag` at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| a02 | 125 | the shadow ray flagged `gl_RayFlagsOpaqueEXT` as well | stage 5, 7 of 8 | every hole casts a shadow |
| a03 | 125 | the trellises' bottom level built opaque | stage 5, 7 of 8 | the same |
| a09 | 125 | after the loop, the candidate's type read in place of the committed one | stage 5, 7 of 8 | the same |
| a04 | 125 | `rayQueryProceedEXT` called once, not in a loop | stage 5, 7 of 8 | the far trellis's bar behind a hole of the near one: lit |
| a05 | 125 | the ray's tmax 100, past the lamp | stage 5, 5 of 8 | the rays go on past the lamp: the paving in the lamp's light dark, a trellis's hole and the painted line too |
| a06 | 125 | the ray's direction the vector to the lamp, not made of length 1 | stage 5, 5 of 8 | the same |
| a07 | 125 | the ray's tmin 0 | stage 5, 7 of 8 | shadow acne, a [[surface]] shadowing itself in specks (Step 11): the wall, the crates and the pillar speckled |
| a08 | 125 | the candidate's point found in world space, not the trellis's own | stage 5, 6 of 8 | the trellises' shadows other bars than theirs |
| a12 | 125 | the trellis drawn with its bars cut and its holes kept | stage 5, 7 of 8 | the trellis on the screen not the one that casts the shadow |
| a13 | 125 | `objectPosition` written as the world position | stage 5, 7 of 8 | the same |
| a10 | 125 | the top level's binding for the vertex stage only | stage 4 | `VUID-VkGraphicsPipelineCreateInfo-layout-07988` |
| a11 | 125 | the `rayQuery` feature not asked for | stage 4 | `VUID-VkShaderModuleCreateInfo-pCode-08740` |
| a15 | 25 | the paint drawn without depth bias | stage 5, 7 of 8 | the painted lines broken |
| a16 | 25 | the depth bias the other way, away from the eye: 1 and 1 | stage 5, 7 of 8 | the same |
| a17 | 25 | the depth bias a constant only: -1 and 0 | stage 5, 7 of 8 | the same |
| a19 | 25 | no depth bias; the paint tested with `LESS_OR_EQUAL` | stage 5, 7 of 8 | the same |
| a18 | 25 | the depth bias the slope only: 0 and -1 | passes, 8 of 8 | none |
| a20 | 115 | the lamp's [[instance]] given the mask 0x01, as every other | stage 5, 4 of 8 | every shadow ray stops at the lamp: the yard dark |
| a21 | 115 | the shadow ray's cull mask 0xFF | stage 5, 4 of 8 | the same |
| a22 | 115 | each [[instance]]'s transform given row by row (transposed) | stage 5, 4 of 8 | the shadows of objects that stand elsewhere |
| a23 | 115 | each [[instance]] placed by its scale and move only, without its turns | stage 5, 4 of 8 | the trellises lie flat, the crates unturned |
| a24 | 115 | the trellises' [[instances]] given the paving's bottom level | stage 5, 7 of 8 | every hole casts a shadow |
| b20 | 125 | no `rayQueryProceedEXT`: the committed type read straight after `rayQueryInitializeEXT` | stage 3 | "It asks a ray query what the floor mirrors" |
| b21 | 125 | the colour read from the [[instance]]'s [[id]], its place in the top level | stage 3 | "It reads the ball's colour from the [[instance]] hit" |
| b02 | 125 | the ray sent along `reflect(V, n)`, V not turned round | stage 5, 2 of 7 | every [[reflection]] the sky |
| b03 | 125 | the [[reflection]] ray's tmax 2 | stage 5, 6 of 7 | the green ball's [[reflection]] gone |
| b05 | 125 | the ball's normal from the world's origin, not its centre | stage 5, 5 of 7 | the mirrored balls wrongly lit |
| b06 | 125 | the custom index's bytes read as blue, green, red | stage 5, 6 of 7 | the red ball mirrored blue |
| b08 | 125 | the top level's binding for the vertex stage only | stage 4 | `VUID-VkGraphicsPipelineCreateInfo-layout-07988` |
| b01 | 125 | the [[reflection]] ray flagged `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 7 of 7 | none |
| b04 | 125 | `rayQueryProceedEXT` called once, not in a loop | passes, 7 of 7 | none |
| b07 | 125 | the hit's distance read from the candidate after the loop | passes, 7 of 7 | none |
| b09 | 115 | the custom index left at 0 | stage 5, 5 of 7 | every ball's [[reflection]] black |
| b10 | 38 | F the constant F0: no Fresnel | stage 5, 1 of 7 | the far floor as dark as the near |
| b12 | 38 | Schlick's cosine taken between n and the sun, not n and V | stage 5, 1 of 7 | the same |
| b11 | 38 | Schlick's term without (1 - F0): F0 plus the whole fifth power | stage 5, 6 of 7 | the far bevel brighter than the horizon: F above 1 |
| b13 | 38 | the floor's own colour not multiplied by (1 - F) | stage 5, 5 of 7 | a far white tile brighter than it should be |
| b14 | 38 | Schlick's cosine taken with the floor's flat N, not the mapped n | stage 5, 4 of 7 | each bevel's F the flat floor's |
| b15 | 33 | B = cross(N, T), never turned round | stage 5, 5 of 7 | the near and far bevels swapped |
| b17 | 33 | the frame written mat3(B, T, N): u and v the other way round | stage 5, 4 of 7 | the side bevels and the end bevels swapped |
| b16 | 33 | the map's normal used as the world's, without the frame | stage 5, 1 of 7 | the floor's normal towards +z, the eye, everywhere |
| b18 | 33 | the floor's flat N, the map never read | stage 5, 4 of 7 | no bevels |
| b19 | 33 | the map leaning in, towards the tile's middle | stage 5, 4 of 7 | every bevel the wrong way |

The lessons are those each mistake belongs to: this lesson's (125), and the older ones the apps use.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4. Four mistakes pass, each for a reason of its own, said
again where the code is written:

- a18, the paint's bias as the slope alone: on this slanted paving the slope is what wins (Step 12).
- b04, Proceed called once: the balls are opaque, so the traversal hands the shader nothing and finishes in its first
  call (Step 16).
- b01, the [[reflection]] ray flagged to end at its first hit: the traversal is then not asked for the nearest hit, and
  on this GPU the first it found was the nearest wherever a check looks (Step 16).
- b07, the distance read from the candidate after the loop: there is no candidate then, and what came back is this
  GPU's answer (below, and Step 16).

@image 125-a07-tmin-zero.png,125-a15-no-depth-bias.png Left: App A with the shadow ray's tmin 0 (run a07): the wall, the crates and the pillar speckled with shadow acne. Right: the paint without its depth bias (run a15): the lines broken where the paving wins.

@image 125-b10-fresnel-constant.png,125-b15-no-handedness.png Left: App B with F the constant F0 (run b10): the far floor as dark as the near. Right: B never turned round (run b15): each tile's near and far bevels swapped.

One run that fails and one that passes (a09, b07) read what Vulkan does not promise: the candidate after
`rayQueryProceedEXT` has returned false, when there is none in hand. What came back is this GPU's answer.

# Part 2 · Where the code goes

## Step 7 · Two apps, five and six files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/125a/Source/` (new) | `main.cpp`, `Courtyard.hpp`, `Courtyard.cpp`, `Shaders/scene.vert`, `Shaders/scene.frag` | 8 to 12 |
| `Apps/125b/Source/` (new) | `main.cpp`, `Atrium.hpp`, `Atrium.cpp`, `Shaders/scene.vert`, `Shaders/ball.frag`, `Shaders/floor.frag` | 13 to 18 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its checks; App A's table of the yard's
objects and lines, App B's of the balls) and `expected.spec` (the checks). Both READMEs give their shaders' declarations
and constants: the bindings, the push block and the locations are the contract between the shaders and the app, and
between one shader and the next, and the checks read colours made from those constants.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Neither app needs a `Cleanup`: everything it makes is an object
of the framework's, the acceleration structures too ([Lesson 118](lesson:118#step-10), Step 10), which gives back what
it holds when the app is destroyed. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 25](lesson:25) (the painted lines' depth bias, a constant factor and a slope factor, towards the
  eye) and [Lesson 115](lesson:115) (three bottom levels used by ten [[instances]] of one top level, each placed by the
  matrix it is drawn with, and the lamp's mask).
- App B uses [Lesson 38](lesson:38) (Schlick's Fresnel term at the angle between the normal and the eye, and the floor's
  own colour times one minus it) and [Lesson 33](lesson:33) (the tiles' normal map in tangent space, turned into the
  world by a frame from derivatives, B by the frame's handedness).

`RunApps 125` runs both apps, App A and then App B, each through the five stages; `RunApps 125a` runs only App A. Run
`RunApps.bat 125a` (Linux: `./RunApps.sh 125a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can ask ray queries {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Courtyard.hpp` and `Courtyard.cpp`. The class
`Apps::Courtyard` makes a device that can build acceleration structures and ask ray queries from any shader, and each
frame clears the whole target to the night's colour and leaves it in the layout the framework expects. A GPU without
one of the three extensions or the three features is not chosen, and a device that cannot be made comes back from
`Setup` as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The framework's start.** The class and one line of `main`; a `DeviceFeatureSet`, its setters called, then moved
   into `CreateDevice` ([Lesson 37](lesson:37#step-16), Step 16); a frame of one command buffer that clears the target
   and leaves it in `FinalLayout()`. `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) records each change
   of the target's layout as a barrier, and returns nothing.
2. **A device for ray queries, and for drawing.** Lesson 115's apps asked their ray queries from a compute shader, so
   their device was made with `ComputeOperations()`. Here the shader that asks is a fragment shader: `GraphicsOperations()`.
   The extensions are Lesson 115's three: acceleration structures, the deferred host operations they need, and
   `VK_KHR_ray_query`, which gives shaders of every stage `rayQueryEXT`; the features are its three:
   `accelerationStructure`, `rayQuery` and `bufferDeviceAddress`. `RequireExtension` and `Require`
   ([Lesson 06](lesson:6#step-16), Step 16) each take one thing, an extension's name or a pointer to a feature's
   member, and return the set, so the six calls chain. No ray tracing [[pipeline]] extension: there is no
   `traceRayEXT` and no binding table.
3. **A stand-in for the picture.** Until the yard is drawn (Step 10), the target is cleared to `kNight`, so a run has a
   picture to capture from the start.

@plan
1. `main.cpp`: only `main`, which returns what `FRG::Framework::Run` gives for `Apps::Courtyard`.
2. `Courtyard.hpp`: the class `Courtyard`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Courtyard.cpp`: the constructor passes the name `"Courtyard"` and a one-line brief to `App`. In an unnamed
   namespace, `kNight`, `0x0B0E1Au`.
4. `Setup`: return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `GraphicsOperations()`;
   `RequireExtension()` three times, once for each of `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`,
   `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME` and `VK_KHR_RAY_QUERY_EXTENSION_NAME`; `Require()` three times,
   once for each of `accelerationStructure`, `rayQuery` and `bufferDeviceAddress`; return `CreateDevice()` given that
   set, moved in.
5. `ExecuteIteration`: begin the frame's command buffer for one submission; the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage()`;
   `vkCmdClearColorImage()` to `kNight`, as `Common::Colour::FromHex()` makes it and `AsClearColor()` gives it; the
   target to its `FinalLayout()`; end; return what `Submit()` returns.

@rules
the class `Apps::Courtyard`, derived from `FRG::Framework::App`, in `Source/Courtyard.hpp` and `Source/Courtyard.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the three extensions and the three features | the shaders' ray queries need `rayQuery`. Without it in the app (run a11), the layer reported the shader's capability without its feature, `VUID-VkShaderModuleCreateInfo-pCode-08740`, and `RunApps` stopped at stage 4. Part 1's program measured the same mistake (Step 4, case 10): this driver's picture was unchanged, so only the layer tells. The other two extensions and two features have no run here: checked only by reading it.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, and left in `FinalLayout()`; one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework captures the target from its final layout. A second `Submit` in one frame is refused by `Submit` itself, `InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once"; none is reported by `ExecuteIteration`'s caller (`Framework/App.hpp`, "What must hold").

@checks Stage 3 first looks for `Source/Shaders/scene.frag`, which Step 10 writes: no check is read until then.

@hint
Lesson 115's apps' first step ([Lesson 115](lesson:115#step-8), Step 8), with `GraphicsOperations()` in place of
`ComputeOperations()`, and without its options: this app declares none. The trap: a `DeviceFeatureSet` cannot be
copied, so make it, call its setters, then `std::move` it into `CreateDevice`. Where the names live: `Run` in
`Framework/Run.hpp`, `RunSteps` in `Framework/Steps.hpp`, `FromHex` in `Common/Colour.hpp`, `TransitionImage` in
`Resources/Image.hpp`.

@pseudo
main(argc, argv): return Run<Apps::Courtyard>(argc, argv)

Courtyard(): App("Courtyard", "A lamp at night over a yard: ...")

Setup: return RunSteps("Setup", {
    "device": features.GraphicsOperations()
                  .RequireExtension(acceleration structure)
                  .RequireExtension(deferred host operations)
                  .RequireExtension(ray query)
                  .Require(accelerationStructure)
                  .Require(rayQuery)
                  .Require(bufferDeviceAddress)
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    TransitionImage(target, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(target, FromHex(kNight), the whole image)
    TransitionImage(target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · The yard: three bottom levels, ten instances {think}

@job
`Courtyard.hpp` and `Courtyard.cpp` again: two more steps of `Setup`, `"meshes"` and `"scene"`. The cube and the
square from Common, each in a vertex buffer and an index buffer that the builds and the draws both read; three bottom
levels, the cube, the square, and the square again, not opaque; and one top level of the README's ten objects, each an
[[instance]] placed by its model matrix, its bottom level chosen by its kind and shape, its mask by whether it is the
lamp. Logged: `10 objects: a top level of N bytes`. A buffer, an address, a build or a record that fails comes back
from `Setup` as its error.

@idea
1. **Two meshes, each read two ways.** `Common::MakeCube(1)` and `Common::MakePlane(1)`. A build reads a mesh's
   vertices and indices by their device addresses; a draw (Step 10) binds them as a vertex and an index buffer. So one
   pair of buffers a mesh, each with both kinds of usage, and the two addresses kept beside them. `HostBuffer`
   ([Lesson 15](lesson:15#step-19), Step 19), given the app's `Device()` and `Allocator()`, a span of the data, the
   usage and a name, makes a host-visible buffer that holds the data, or an error; the buffer's `DeviceAddress()`
   (Lesson 15, Step 18) gives its address, or an error.
2. **Opaque is a geometry's flag, so a bottom level's.** `TriangleMeshDesc`'s `opaque` is true unless set
   ([Lesson 114](lesson:114#step-8), Step 8), and `DescribeTriangles` gives an opaque mesh `VK_GEOMETRY_OPAQUE_BIT_KHR`.
   The trellises must hand their triangles to the shader as candidates; the paving, the wall and the cubes need not.
   So the square is built twice: `slab`, opaque, for the paving and the wall, and `lattice`, not opaque, for the
   trellises. Each with Lesson 118's `BuildBottomLevel` ([Lesson 118](lesson:118#step-10), Step 10), which builds and
   waits: given the app's `Device()`, `Allocator()`, `SetupPool()` and `Functions()`, then a span of the geometries
   and a name, it returns the structure, or an error. `BuildTopLevel` takes the same first four, then the records.
3. **One matrix, two uses.** A row's model matrix, read from the right: the scale by `size`, the turn of `stand`
   degrees about x (90 stands a square up, its normal from +y to +z), the turn of `turn` degrees about y, the move to
   `at`. It is the [[instance]]'s transform here and the draw's push constant in Step 10, so the shape
   each shadow ray meets is the shape on the screen. An `AsInstanceDesc` takes the 16 floats column by column, as glm
   keeps them; `MakeInstance` packs them into the record's three rows ([Lesson 114](lesson:114)).
4. **The lamp out of the shadow rays' way.** Every object of the yard is in the top level, the lamp's cube too, as a
   renderer keeps one top level for every question it asks. But the lamp's cube sits around the very point each shadow
   ray aims at, so each would stop on it. Its mask is 0x02, every other 0x01, and the shadow rays' cull mask (Step 11)
   is 0x01: "The [[instance]] may only be hit if Cull Mask & [[instance]].mask != 0", in the specification's words
   (Vulkan-Docs 1.4.357; [Lesson 115](lesson:115#step-1), Step 1). Lesson 115's App B did the same with its lamp.

@plan
1. `Courtyard.hpp`: a private struct `Mesh`: `vertices` and `indices`, each a `std::optional` of `FRG::Resources::Buffer`;
   `vertexCount` and `indexCount`; `vertexAddress` and `indexAddress`, each a `VkDeviceAddress`. Private `MakeMeshes()`,
   `BuildScene()`, `Upload()` of a `Common::Mesh`, a name and a `Mesh` to fill, and `Describe()` of a `Mesh` and
   whether it is opaque. The members `cube_` and `square_`, each a `Mesh`; and `box_`, `slab_`, `lattice_` and
   `scene_`, each a `std::optional` of `FRG::RayTracing::AccelerationStructure`.
2. `Courtyard.cpp`, the unnamed namespace: `kSolid`, `kLattice` and `kLamp`, `0u`, `1u` and `2u`; `kCasts`, `0x01u`,
   and `kLampMask`, `0x02u`, both `uint8_t`; `kLight`, a `glm::vec3` of `-1.4f`, `2.8f` and `-0.9f`; an enum class
   `Shape` of `Cube` and `Square`; a struct `Object` of `shape`, `at`, `size`, `stand`, `turn`, `colour` and `kind`;
   `kObjects`, the README's ten rows in its order; `Place()` of an object: a translate to `at`, times a turn of `turn`
   degrees about y, times a turn of `stand` degrees about x, times a scale by `size`. `glm::rotate()` takes radians:
   `glm::radians()` of each angle.
3. `Upload()`: the two counts from the mesh; `HostBuffer()` of the vertices with
   `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR`, `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT` and
   `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT`, moved into `vertices`; of the indices with the first two and
   `VK_BUFFER_USAGE_INDEX_BUFFER_BIT`, moved into `indices`; each buffer's `DeviceAddress()` moved into its address; any
   failure returned as it is.
4. `MakeMeshes()`: `Upload()` of `Common::MakeCube()` of `1.f` as `"cube"` into `cube_`; then of
   `Common::MakePlane()` of `1.f` and `1u` as `"square"` into `square_`.
5. `Describe()`: a `TriangleMeshDesc` of the mesh's two addresses and two counts, the stride `sizeof()` of
   `Common::Vertex3D`, and `opaque` as given; return its `DescribeTriangles()`.
6. `BuildScene()`: `Describe()` of the cube, opaque; of the square, opaque; of the square, not opaque. A
   `BuildBottomLevel()` of each one alone, named `"box"`, `"slab"` and `"lattice"`, moved into `box_`, `slab_` and
   `lattice_`; a failure returned.
7. For each row of `kObjects`: an `AsInstanceDesc`; its transform, the 16 floats of `Place()` of the row; its mask,
   `kLampMask` for the lamp and `kCasts` for every other; its `blas`, `lattice_`'s `Address()` for a trellis, else
   `box_`'s for a cube and `slab_`'s for a square; `MakeInstance()`; if it refuses, return `Failed()` with
   `ErrorCode::InvalidArgument`; otherwise push the record.
8. `BuildTopLevel()` of the records, named `"yard"`, moved into `scene_`; log the number of records and the top level's
   `Size()`. `Setup`: after `"device"`, a step `"meshes"` returning `MakeMeshes()` and a step `"scene"` returning
   `BuildScene()`.

@rules
the trellises' bottom level built not opaque; the other two opaque | only a triangle of geometry that is not opaque is handed to the shader as a candidate. The trellises' built opaque (run a03), or given the paving's bottom level (run a24): every hole cast a shadow, "Light through a trellis's hole" failed, 7 of 8.
each [[instance]]'s transform the matrix the object is drawn with, its 16 floats column by column | the shadow must be the drawn object's. Given row by row (run a22): 4 of 8: the orange crate's shadow, two of the trellises' and the painted line. Placed by its scale and move only, without its turns (run a23): 4 of 8.
the lamp's mask 0x02, every other 0x01 | with the shadow rays' cull mask 0x01, the lamp is never in their way. Given 0x01 like the rest (run a20): every ray to the lamp stopped on the lamp's own cube, the whole yard fell dark, 4 of 8.
each mesh's two buffers with build input and device address usage, and vertex or index buffer usage | the builds read them by their addresses, and Step 10's draws bind them: your `BindAsVertexBuffer` and `BindAsIndexBuffer` assert the usage ([Lesson 21](lesson:21#step-26), Step 26).

@checks Still stage 3: `Shaders/scene.frag` is Step 10's.

@hint
Two short functions save repeating yourself: one that uploads a mesh into its two buffers and keeps their addresses,
one that describes a mesh as a geometry, opaque or not. `std::span(&geometry, 1u)` is a span of one; `std::copy_n` of
`glm::value_ptr` of the matrix fills the `AsInstanceDesc`'s transform. The trap: `TriangleMeshDesc`'s `opaque` is true
until you set it, and nothing reports a trellis left opaque. Where the names live: `MakeCube` and `MakePlane` in
`Common/Shapes.hpp`, `Vertex3D` in `Common/Vertices.hpp`, `HostBuffer` in `Resources/Buffer.hpp`, `TriangleMeshDesc`,
`DescribeTriangles`, `AsInstanceDesc` and `MakeInstance` in `RayTracing/AccelerationInputs.hpp`, the two builds in
`RayTracing/AsBuild.hpp`.

@pseudo
Upload(mesh, name, out):
    usage = BUILD_INPUT_READ_ONLY | DEVICE_ADDRESS
    out.vertices = HostBuffer(mesh.vertices, usage | VERTEX_BUFFER)
    out.indices  = HostBuffer(mesh.indices, usage | INDEX_BUFFER)
    out's addresses = each buffer's DeviceAddress()
Describe(mesh, opaque): DescribeTriangles(TriangleMeshDesc{addresses,
    counts, stride sizeof(Vertex3D), opaque})

box_     = BuildBottomLevel({Describe(cube_, true)}, "box")
slab_    = BuildBottomLevel({Describe(square_, true)}, "slab")
lattice_ = BuildBottomLevel({Describe(square_, false)}, "lattice")
for o in kObjects:
    desc.transform = Place(o)'s 16 floats
    desc.mask = kLampMask if o is the lamp, else kCasts
    desc.blas = lattice_ if a trellis, box_ if a cube, else slab_
    record = MakeInstance(desc); none: Failed(InvalidArgument, ...)
scene_ = BuildTopLevel(records, "yard")
log records.size() " objects: a top level of " scene_->Size() " bytes"

@mine

@seen Still stage 3. The yard is built when the app first runs, at Step 11.

## Step 10 · The camera, the pipelines and the draws {think}

@job
Everything that draws, and the two shaders, without the shadows yet. `Courtyard.hpp` and `Courtyard.cpp`: three more
steps of `Setup`, `"camera"` (the [[view]]-projection in a uniform buffer, and a depth image), `"set"` (the top level for
the fragment stage, the camera for the vertex stage) and `"pipelines"` (two graphics pipelines of the same two shaders,
`solid` and `paint`, the same for now); and the real frame: the ten objects, then the five painted lines. New:
`Shaders/scene.vert` and `Shaders/scene.frag`, which lights each point by the lamp and cuts the trellises' holes.
Anything that fails comes back from `Setup` as its error.

@idea
1. **A raster app, as ever.** The camera's matrix, `Common::Perspective` times `Common::LookAt`, in a uniform buffer;
   a depth image of `D32_SFLOAT`; dynamic rendering into the target and the depth image; your
   `GraphicsPipelineBuilder` ([Lesson 21](lesson:21)). `HostBuffer` (Step 9) holds the matrix; `ImageBuilder`
   ([Lesson 26](lesson:26#step-19), Step 19) makes the depth image with its memory and its [[view]], or an error. The
   ray query will hide inside the fragment shader: the app's only part in it is the set bound for the draws, binding 0
   the top level, for the fragment stage. `DescriptorSetLayoutBuilder` ([Lesson 30](lesson:30#step-14), Step 14)
   makes the set's [[layout]] from the two bindings, and `DescriptorAllocatorBuilder` (Lesson 30, Step 18) the
   allocator the one set comes from; each returns its object, or an error. `DescriptorWriter`
   ([Lesson 31](lesson:31#step-11), Step 11) writes the top level and the buffer into the set.
2. **Why a uniform buffer for the camera.** Each draw pushes its own model matrix, colour and kind: 84 bytes. The
   [[view]]-projection is 64 more, and 148 is past the 128 bytes of push constants that Vulkan 1.0 to 1.3 promise and your
   builder allows ([Lesson 21](lesson:21#step-5), Step 5). The camera is the same for every draw, so it lives in a
   buffer, read by the vertex stage.
3. **Two pipelines of the same shaders.** The paint is drawn with a pipeline of its own because Step 12 gives it a
   depth bias, which is pipeline state. For now both are the same, and the lines z-fight with the paving.
4. **One shader for every [[surface]], by kind.** The lamp's cube is its colour; everything else is lit by the lamp,
   `colour × (kAmbient + lambert × fall)`; a trellis first discards its holes, by the rule of the README, on the position
   as the vertex came in, `objectPosition`: the trellis's own space, the space the shadow rays will judge it in.

@plan
1. `Courtyard.hpp`: a public struct `Draw`: `model`, a `glm::mat4`; `colour`, a `glm::vec4`; `kind`, a `uint32_t`.
   Private `MakeCamera()`, `MakeSet()` and `MakePipelines()`; the members `camera_` (a buffer), `depth_` (an image),
   `setLayout_`, `sets_`, `solid_` and `paint_`, each optional as Lesson 115's apps kept theirs; and `set_`, a plain
   `VkDescriptorSet` that starts as `VK_NULL_HANDLE`.
2. `Courtyard.cpp`: in the unnamed namespace,
   `kDepthFormat`, `VK_FORMAT_D32_SFLOAT`; `kEye` and `kLookAt`, the README's; a struct `Line` of `x`, `z`, `w` and
   `d`; `kLines`, the README's five; `kPaint`, `0xE0DCCBu`.
3. `MakeCamera()`: the [[view]]-projection, `Common::Perspective()` of `glm::radians()` of 45 degrees (it takes
   radians), the target's aspect, `0.1f`
   and `30.f`, times `Common::LookAt()` of `kEye` and `kLookAt`; a `HostBuffer()` of that one matrix with
   `VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT`, moved into `camera_`; an `ImageBuilder()` of the target's extent,
   `kDepthFormat` and `VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT`, moved into `depth_`.
4. `MakeSet()`: a `DescriptorSetLayoutBuilder` with `AddBinding()` of 0, `VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR`
   for `VK_SHADER_STAGE_FRAGMENT_BIT`, and of 1, `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER` for `VK_SHADER_STAGE_VERTEX_BIT`,
   built into `setLayout_`; a `DescriptorAllocatorBuilder` of one set a pool and one descriptor of each of the two
   types a set, built into `sets_`; the set, its `Allocate()` of the [[layout]], into `set_`; a `DescriptorWriter`:
   `WriteAccelerationStructure()` of 0 and `scene_`'s `Handle()`, `WriteBuffer()` of 1 and the camera, whole;
   `Update()`. A failure of either build or of the allocation returned.
5. `MakePipelines()`: for `paint` false, then true: a `GraphicsPipelineBuilder` with `AddShader()` of `ShaderPath()` of
   `"Shaders/scene.vert"` and of `"Shaders/scene.frag"`; `AddVertexBinding()` of 0 and `sizeof()` of
   `Common::Vertex3D`; `AddVertexAttribute()` of location 0, the position, and 1, the normal, both
   `VK_FORMAT_R32G32B32_SFLOAT` at their `offsetof()`; `SetCullMode()` of `None`; `SetColorFormat()` of
   `TargetFormat()`; `SetDepthFormat()`; `SetDepthTest()` with `VK_COMPARE_OP_LESS`; `SetDepthWrite()`;
   `AddDescriptorSetLayout()`; `AddPushConstantRange()` for the vertex and fragment stages, 0, `sizeof()` of `Draw`;
   `Build()`, moved into `paint_` or `solid_`; a failure returned.
6. `ExecuteIteration`: the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` and the depth image to
   `DEPTH_ATTACHMENT_OPTIMAL`; `vkCmdBeginRendering()` with the target cleared to `kNight` and stored, the depth
   cleared to 1; `SetViewportAndScissor()`; `solid_` bound and the set bound at the graphics point; for each row of
   `kObjects`: `vkCmdPushConstants()` of its `Draw` (`Place()`, its colour's `AsVec4()`, its kind), its mesh's buffers
   bound, `vkCmdDrawIndexed()` of its index count. Then `paint_` and the set; for each line, a `Draw` of a translate to
   (x, 0, z) times a scale by (w, 1, d), `kPaint`, `kSolid`, and the square drawn. `vkCmdEndRendering()`; the target
   to its `FinalLayout()`. `Setup`: the steps `"camera"`, `"set"` and `"pipelines"`.
7. `scene.vert`: the README's declarations; the world position, `model` times the vertex with w 1; the normal,
   `mat3()` of `model` times the normal; `objectPosition`, the vertex untouched; `gl_Position`, the camera's matrix
   times the world position.
8. `scene.frag`: GLSL version 460; the README's declarations and constants, all but the top level and `kStart`; a
   function `OnBar()` of a point, the README's rule; `main`: the lamp's kind writes its colour and returns; a trellis
   discards where `objectPosition` is not on a bar; `lambert`, `fall` and the colour, as the README gives them, with
   nothing shadowed yet.

@rules
binding 0, the top level, for the fragment stage | the fragment shader asks the query (Step 11). For the vertex stage only (run a10): "uses descriptor [Set 0, Binding 0, variable "scene"] (VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_VERTEX_BIT" (`VUID-VkGraphicsPipelineCreateInfo-layout-07988`), and stage 4 stopped.
the push block 84 bytes, for both stages; the camera in a uniform buffer | 148 bytes of push constants is past the 128 Vulkan 1.0 to 1.3 promise, and your builder's `Validate` refuses a range past 128 ([Lesson 21](lesson:21#step-5), Step 5). Not run here: this GPU allows 256.
the trellis cut by `OnBar()` of `objectPosition`, the vertex as it came in | the shadow rays judge a trellis in its own space (Step 11), and the README's rule must cut the same bars both ways. Cut on the world position (run a13): "The trellis drawn with its bars, and its holes cut out" failed, 7 of 8. Its bars cut and its holes kept (run a12): 7 of 8.
the objects first, then the paint, each the README's order, depth test `LESS` with depth write | the order of the [[instances]] is the order of the rows; the paint lies on the paving, drawn after it (Step 12 says why the order alone is not enough). No run changes the order: checked only by reading it.

@checks Stage 3 now reads `Shaders/scene.frag`, and both its checks fail: there is no ray query in it yet. The app is not run.

@hint
Lesson 111's and Lesson 115's apps hold every piece: a camera from `Common::Perspective` and `Common::LookAt`, a depth
image and dynamic rendering, a pipeline with push constants and a set. A small loop over `false` and `true` builds the
two pipelines from one chain of setters. In the shader, `fract()` of the scaled coordinate tells you where in its cell a
point is. Where the names live: `Perspective` and `LookAt` in `Common/Maths.hpp`, `ImageBuilder` in
`Resources/Image.hpp`, the three descriptor classes in `Descriptors/DescriptorSetLayout.hpp`, the pipeline in
`Pipelines/Pipeline.hpp` and its builder in `Pipelines/GraphicsPipelineBuilder.hpp`.

@pseudo
MakeCamera: camera_ = HostBuffer({Perspective(radians(45), aspect,
                                              0.1, 30)
                                  * LookAt(kEye, kLookAt)}, UNIFORM)
            depth_ = image(target's extent, D32_SFLOAT, DEPTH_STENCIL)
MakeSet: binding 0 AS for FRAGMENT, binding 1 UNIFORM for VERTEX;
         write scene_ and camera_
MakePipelines: for paint in {false, true}:
    builder: scene.vert, scene.frag; binding 0 of 32 bytes; position at
    0, normal at 1; no culling; colour and depth formats; LESS, write;
    the set's layout; push range VERTEX | FRAGMENT, 0, sizeof(Draw)
    paint_ or solid_ = builder.Build()

ExecuteIteration: target -> COLOR_ATTACHMENT, depth_ -> DEPTH_ATTACHMENT
    begin rendering: clear kNight, depth 1; viewport and scissor
    solid_, the set; for o in kObjects: push {Place(o), colour, kind};
        bind o's mesh; vkCmdDrawIndexed(index count)
    paint_, the set; for l in kLines: push {translate(l.x, 0, l.z)
        * scale(l.w, 1, l.d), kPaint, kSolid}; draw the square
    end rendering; target -> FinalLayout()

scene.frag main:
    lamp: colour, return
    trellis and not OnBar(objectPosition): discard
    toLight = kLight - worldPosition
    lambert = max(dot(N, normalize(toLight)), 0)
    fall = 9 / (1 + dot(toLight, toLight))
    outColour = colour * (kAmbient + lambert * fall), alpha 1

@mine

@seen Stage 3 checks `Shaders/scene.frag` and stops: it asks no ray query yet, so neither of its two checks passes. Step 11 writes the query.

## Step 11 · The shadow query {think}

@job
`scene.frag` again: a function `Shadowed()` of a point, which asks one ray query whether anything in the top level
lies between the point and the lamp, decides each trellis triangle the traversal hands it, and says whether a triangle
was committed; `main` leaves the lamp's light out where it says so. Its result is the yard with every hard shadow:
the crates', the pillar's, the hood's, and the trellises' lattices.

@idea
1. **One question, and one hit is enough.** From the point towards the lamp, the direction made of length 1, the
   tmax the distance to the lamp: anything beyond the lamp, the hood above it, must not count. Flagged
   `gl_RayFlagsTerminateOnFirstHitEXT`: a shadow needs to know that something is in the way, not what is nearest.
   Cull mask 0x01, which the lamp's 0x02 does not share (Step 9).
2. **A tmin above 0.** The ray starts on the [[surface]] whose fragment asks. Its start is that [[surface]]'s point as the
   rasteriser interpolated it, rounded: a hair in front of the [[surface]], or a hair behind. From behind, the ray meets
   its own [[surface]] at a distance of almost nothing, and the point shadows itself: **shadow acne**, the ray's version
   of Step 12's z-fighting. A tmin of 0.001 says: a hit nearer than that is not a hit.
3. **The loop, and the candidates.** `rayQueryProceedEXT` runs the traversal. The opaque triangles it settles itself;
   a trellis's triangle it hands over, Proceed returns true, and the shader decides: confirmed where the ray crossed a
   bar, left where it crossed a hole. Keep asking until Proceed returns false: one ray can cross a hole of the near
   trellis and a bar of the far one, two candidates, in no fixed order.
4. **The candidate's point, in the trellis's own space.** The query hands over the candidate's ray in the object's own
   space: its origin, its direction, and the distance to the triangle. Origin plus direction times distance is the
   point crossed, in the square's coordinates, where `OnBar()` was written: the same rule, in the same space, as the
   holes cut on the screen (Step 10).
5. **The answer.** After the loop: shadowed when the committed intersection is a triangle.

@figure loop

@plan
1. `scene.frag`: the extension `GL_EXT_ray_query`, required, after the version; the top level's declaration and `kStart`,
   as the README gives them.
2. `Shadowed()` of a point: `toLight`, the lamp less the point; `reach`, its `length()`; a `rayQueryEXT`;
   `rayQueryInitializeEXT()` of it, the top level, `gl_RayFlagsTerminateOnFirstHitEXT`, the cull mask `0x01`, the
   point, `kStart`, `toLight` divided by `reach`, and `reach`.
3. While `rayQueryProceedEXT()` returns true: if `rayQueryGetIntersectionTypeEXT()` of the candidate (`false`) is
   `gl_RayQueryCandidateIntersectionTriangleEXT`, the point crossed is
   `rayQueryGetIntersectionObjectRayOriginEXT()` plus `rayQueryGetIntersectionObjectRayDirectionEXT()` times
   `rayQueryGetIntersectionTEXT()`, all three of the candidate; if `OnBar()` of it, `rayQueryConfirmIntersectionEXT()`.
4. Return whether `rayQueryGetIntersectionTypeEXT()` of the committed intersection (`true`) is
   `gl_RayQueryCommittedIntersectionTriangleEXT`.
5. `main`: lit is `lambert` times `fall` where `lambert` is above 0 and `Shadowed()` of the world position is false,
   else 0. A point that faces away from the lamp is unlit anyway, and asks nothing.

@rules
the ray from the world position towards the lamp: the direction made of length 1, tmax the distance to the lamp | nothing beyond the lamp may count. tmax 100 (run a05), or the direction not made of length 1 with tmax the distance (run a06, the ray then reaches as far as the distance squared): the rays went on past the lamp, and the paving in the lamp's light came out dark, 5 of 8. By where it stands, what they met there is the lamp's hood: that is reasoned, not measured, as the runs show only the pixels that failed.
GLSL version 460, with `GL_EXT_ray_query` required | `rayQueryEXT` is the extension's type. At version 450 with the extension still required (run a14), the shader did not compile, "'rayQueryEXT' : undeclared identifier", and stage 3 stopped.
tmin `kStart`, 0.001 | the ray must leave the [[surface]] it starts on. tmin 0 (run a07): speckled shadow on the wall, the crates and the pillar, "The wall is evenly lit: no shadow acne" failed, 7 of 8.
the flags `gl_RayFlagsTerminateOnFirstHitEXT` only, cull mask 0x01 | one hit is enough; the lamp's 0x02 is skipped. Flagged opaque as well (run a02): the trellises' candidates became hits, every hole cast a shadow, 7 of 8. Cull mask 0xFF (run a21): every ray stopped at the lamp's cube, 4 of 8.
`rayQueryProceedEXT` in a loop, until it returns false | stage 3's check "It lets the traversal run" looks for `OpRayQueryProceedKHR`: without it (run a25), stage 3 stopped. Called once (run a04): a bar of the far trellis behind a hole of the near one was never asked about, "Behind both trellises, a bar of the far one" failed, 7 of 8. Which candidate comes first is the GPU's own order; on another GPU, one call may lose other bars, and fail another check.
the candidate's point in the trellis's own space: its object-space origin plus its object-space direction times its distance; confirmed where `OnBar()` | stage 3's check "It confirms the candidates that block the lamp" looks for `OpRayQueryConfirmIntersectionKHR`: never confirmed (run a01), stage 3 stopped. Found in world space (run a08): the bars the rays met were not the bars on the screen, 6 of 8.
shadowed when the committed intersection's type, asked with `true`, is a triangle | after the loop, the candidate (`false`) is not the answer. Read in its place (run a09): the holes cast shadows, "Light through a trellis's hole" failed, 7 of 8.

@checks The app now runs (stage 4), and every check of the picture passes but the painted line's: the lines lie in the paving's plane, and Step 12 gives them their bias.

@hint
Step 1's four calls, and Step 2's program, which asks the same question of the arrow. The candidate's object-space ray:
`rayQueryGetIntersectionObjectRayOriginEXT(q, false)`, `rayQueryGetIntersectionObjectRayDirectionEXT(q, false)` and
`rayQueryGetIntersectionTEXT(q, false)`. After the loop, `rayQueryGetIntersectionTypeEXT(q, true)` gives the committed
type, `gl_RayQueryCommittedIntersectionTriangleEXT` for a hit.

@pseudo
#extension GL_EXT_ray_query : require
layout(set 0, binding 0) uniform accelerationStructureEXT scene
kStart = 0.001

Shadowed(from):
    toLight = kLight - from; reach = length(toLight)
    rayQueryInitializeEXT(q, scene, TerminateOnFirstHit, 0x01,
                          from, kStart, toLight / reach, reach)
    while rayQueryProceedEXT(q):
        if the candidate's type is a triangle:
            p = candidate object origin + object direction * candidate t
            if OnBar(p): rayQueryConfirmIntersectionEXT(q)
    return the committed type is a triangle

main: lit = lambert * fall if lambert > 0 and not Shadowed(worldPosition)
            else 0

@mine

@seen Stages 3 and 4 pass, and the picture shows every shadow. One check fails: "The painted line is whole". The lines are drawn in the paving's plane with no bias, and the paving wins much of the depth test.

## Step 12 · The paint: a depth bias {quick}

@job
`Courtyard.cpp` again: the paint's pipeline gets a depth bias, a constant factor of -1 and a slope factor of -1, so
every fragment of a painted line lies nearer the eye than the paving under it, and wins the depth test.

@idea
1. **Two [[surfaces]] in one plane.** The paint's squares and the paving are the same plane, y 0, but not the same
   triangles: each fragment's depth is interpolated from its own triangle's corners and rounded, and which of the two
   comes out nearer is chance ([Lesson 25](lesson:25#step-6), Step 6). With `LESS`, the paint wins only where its
   rounding happens to be nearer.
2. **A bias towards the eye.** Vulkan adds to each fragment's depth the slope factor times the triangle's depth slope,
   plus the constant factor times r, one step of the depth image at that depth ([Lesson 25](lesson:25#step-7), Steps
   7 and 8). Negative is towards the eye, in this app's depth of 0 near and 1 far.
3. **The slope is what matters here.** The paving is seen at a slant, so its depth changes fast from one pixel to the
   next, and a rounding of a fraction of a pixel in where a triangle is sampled is a large step in depth. Lesson 25
   reasoned that a constant may not be enough at a slant, without measuring it; this app measures it: the constant
   alone left the lines broken, the slope alone made them whole (Step 6, runs a17 and a18).
4. **The same trouble as the shadow ray's.** Step 11's tmin and this bias answer one problem: a [[surface]] meeting itself,
   decided by rounding. The ray is [[moved]] off its [[surface]] by a distance along the ray; the paint, off the paving by a
   distance in depth.

@figure twins

@plan
1. In `MakePipelines()`, after the chain of setters: for the paint's pipeline only, `SetDepthBias()` of `-1.f` and
   `-1.f`, the constant factor and the slope factor.

@rules
the paint's pipeline with `SetDepthBias(-1, -1)`, the solid one without | Without it (run a15), and with the bias away from the eye, 1 and 1 (run a16): "The painted line is whole" failed, 7 of 8. A constant alone, -1 and 0 (run a17): 7 of 8, the same. No bias and `LESS_OR_EQUAL` (run a19): 7 of 8, the same. The slope alone, 0 and -1 (run a18): every check passed; the constant factor is checked only by reading it.

@checks Every check passes.

@hint
`GraphicsPipelineBuilder::SetDepthBias(constantFactor, slopeFactor)` ([Lesson 21](lesson:21#step-17), Step 17; Lesson
25 explains its two factors) turns depth bias on and sets both factors; the third argument, a clamp, stays 0, which
needs no feature.

@pseudo
MakePipelines: ... after the setters:
    if paint: builder.SetDepthBias(-1, -1)

@mine

@seen All five stages pass: 8 of 8 checks of the picture.

## Step 13 · App B: the app, and the same device {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Atrium.hpp` and `Atrium.cpp`. The class
`Apps::Atrium` makes App A's device, and each frame clears the target to the sky's colour at the horizon, `0xB8C8DC`,
as App A's did at Step 8.

@idea
1. **App A's start, renamed.** The same class shape, the same `"device"` step with the same three extensions and
   three features, the same frame of one clear. Only the names and the colour differ.

@plan
1. `main.cpp`, `Atrium.hpp` and `Atrium.cpp` as App A's at Step 8, with `Courtyard` renamed `Atrium`, the name
   `"Atrium"`, and `kHorizon`, `0xB8C8DCu`, in place of `kNight`.

@rules
the class `Apps::Atrium`, in `Source/Atrium.hpp` and `Source/Atrium.cpp`; `main.cpp` only runs it | the README asks for these names; `RunApps` builds every `.cpp` of `Source/`.
the device and the frame of App A's Step 8 | the same reasons as there.

@checks Stage 3 first looks for `Source/Shaders/floor.frag`, which Step 15 writes.

@hint
Copy App A's three files as they stood after Step 8, and rename.

@pseudo
main(argc, argv): return Run<Apps::Atrium>(argc, argv)
Atrium(): App("Atrium", "Five balls on a polished floor: ...")
Setup: the "device" step of App A
ExecuteIteration: App A's at Step 8, clear to kHorizon

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/floor.frag`, Step 15's.

## Step 14 · Five balls, one bottom level, a colour each {think}

@job
`Atrium.hpp` and `Atrium.cpp` again: the `"meshes"` and `"scene"` steps of `Setup`. The ball, a sphere of radius 1,
in a vertex and an index buffer that its build and its draws read; the floor's square in buffers its draw reads; one
bottom level of the ball, and one top level of the README's five balls, each an [[instance]] scaled by its radius,
stood on the floor, and carrying its colour in its custom index. Logged: `5 balls: a top level of N bytes`.

@idea
1. **Only what a ray can meet is built.** The floor is flat: a ray that leaves it upwards never meets it again, so it is
   drawn and never built. Its buffers have no build usage. The ball is both drawn and built.
2. **One ball, five times.** One bottom level of `Common::MakeSphere(1, 48, 24)`, and five [[instances]], each a scale
   by its radius and a move to (x, radius, z), standing on the floor ([Lesson 115](lesson:115), one mesh many times).
3. **The colour in the custom index.** The floor's shader must know which ball its ray met, to colour the [[reflection]].
   The query tells it which [[instance]] was committed, and an [[instance]]'s custom index is "a 24-bit
   application-specified index value" (Vulkan-Docs 1.4.357; [Lesson 115](lesson:115#step-1), Step 1): a colour of
   three bytes, 0xRRGGBB, is exactly 24 bits.
   `MakeInstance` refuses a custom index of 2^24 or more, and every colour is below it.
4. **One matrix, two uses**, as in App A: the [[instance]]'s transform here, the draw's push constant in Step 15.

@plan
1. `Atrium.hpp`: a private struct `Mesh` of `vertices`, `indices`, `vertexCount` and `indexCount` (no addresses: only
   the ball is built, once); private `Upload()` of a `Common::Mesh`, a name, a `VkBufferUsageFlags` and a `Mesh` to
   fill, `MakeMeshes()` and `BuildScene()`; members `ball_`, `floor_`, `sphere_` and `scene_`.
2. `Atrium.cpp`: in the unnamed namespace, a struct `Ball` of `x`, `z`, `radius` and `colour`; `kBalls`, the README's
   five in its order; `Place()` of a ball: a translate to (x, radius, z) times a scale by the radius.
3. `Upload()`: the counts; `HostBuffer()` of the vertices with the given usage and `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT`,
   of the indices with the given usage and `VK_BUFFER_USAGE_INDEX_BUFFER_BIT`; a failure returned.
4. `MakeMeshes()`: `Upload()` of `Common::MakeSphere()` of `1.f`, `48u` and `24u` as `"ball"`, with
   `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR` and
   `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`; then of `Common::MakePlane()` of `1.f` and `1u` as `"floor"`, with
   `0u`.
5. `BuildScene()`: the ball's two `DeviceAddress()`es, a failure returned; a `TriangleMeshDesc` of them, the counts,
   and the stride `sizeof()` of `Common::Vertex3D`, opaque; `BuildBottomLevel()` of its `DescribeTriangles()`, named
   `"ball"`, into `sphere_`.
6. For each ball: an `AsInstanceDesc` of the 16 floats of `Place()`, its `customIndex` the ball's colour, its `blas`
   `sphere_`'s `Address()`; `MakeInstance()`, refused as App A's; `BuildTopLevel()` of the five, named `"balls"`, into
   `scene_`; log the count and `Size()`. `Setup`: the steps `"meshes"` and `"scene"`.

@rules
each ball's custom index its colour, 0xRRGGBB | the floor's shader reads the colour there (Step 16). Left at 0 (run b09): every ball's [[reflection]] came out black, "The red ball, mirrored in a black tile" and "The green ball, far behind, mirrored too" failed, 5 of 7.
the [[instances]]' transforms the matrices the balls are drawn with | the [[reflection]] must be of the ball on the screen; the ball's centre, which the floor's shader reads from the transform (Step 16), is its move. No run changes the balls' transforms: checked only by reading it.
the floor not built | a flat floor cannot meet a ray that leaves it upwards; checked only by reading it.

@checks Still stage 3: `Shaders/floor.frag` is Step 15's.

@hint
App A's Step 9 with one mesh built where it had two, and no mask: nothing here needs hiding from the rays. A colour
written `0xD2402Eu` is a `uint32_t`, and `AsInstanceDesc::customIndex` is one. The names live where App A's Step 9
found them; `MakeSphere` is in `Common/Shapes.hpp` too.

@pseudo
MakeMeshes:
    Upload(MakeSphere(1, 48, 24), "ball", BUILD_INPUT | DEVICE_ADDRESS)
    Upload(MakePlane(1, 1), "floor", 0)
BuildScene:
    desc = TriangleMeshDesc{ball's addresses and counts,
                            stride sizeof(Vertex3D)}
    sphere_ = BuildBottomLevel({DescribeTriangles(desc)}, "ball")
    for b in kBalls:
        record = MakeInstance({Place(b)'s 16 floats,
                               customIndex b.colour, blas sphere_})
    scene_ = BuildTopLevel(records, "balls"); log count and Size()

@mine

@seen Still stage 3. The balls are built when the app first runs, at Step 16.

## Step 15 · The camera, the pipelines, the draws, and a plain floor {think}

@job
Everything that draws, and the three shaders, the floor without its [[reflections]] yet. `Atrium.hpp` and `Atrium.cpp`:
the steps `"camera"` (the [[view]]-projection and the eye in a uniform buffer, and a depth image), `"set"` and
`"pipelines"` (two graphics pipelines, the floor's and the balls'); and the frame: the floor, then the five balls.
New: `Shaders/scene.vert`, `Shaders/ball.frag`, and `Shaders/floor.frag`, which for now draws the tiles black and
white, lit by the sun.

@idea
1. **App A's frame, with two fragment shaders.** The same depth image and dynamic rendering. The floor and the balls
   share `scene.vert`, and each has its own fragment shader, so two pipelines.
2. **The eye goes with the camera.** The floor's shader will need the direction to the eye (Step 16), so the uniform
   buffer holds the [[view]]-projection and the eye's position, and binding 1 is for the vertex and the fragment stages.
3. **Tiles from the coordinate.** The floor's uv runs 0 to 1 across its 30 units; times `kTiles`, 30, it counts tiles,
   one a unit. A tile is dark where the sum of the two whole parts is even.

@plan
1. `Atrium.hpp`: public structs `Camera` (`viewProjection`, a `glm::mat4`, and
   `eye`, a `glm::vec4`) and `Draw` (`model` and `colour`); private `MakeCamera()`, `MakeSet()` and `MakePipelines()`;
   the members `camera_`, `depth_`, `setLayout_`, `sets_`, `set_`, `floorPipeline_` and `ballPipeline_`.
2. `Atrium.cpp`: `kDepthFormat`; `kFloor`, `30.f`; `kEye` and `kLookAt`, the README's. `MakeCamera()`: a `Camera` of
   `Common::Perspective()` of `glm::radians()` of 45 degrees, the aspect, `0.1f` and `60.f`, times `Common::LookAt()`, and `kEye` with w
   1; a `HostBuffer()` of it with uniform buffer usage; the depth image as App A's.
3. `MakeSet()`: App A's, binding 1 for the vertex and the fragment stages.
4. `MakePipelines()`: one function that builds a pipeline from a fragment shader's path, App A's chain of setters with
   a third attribute, location 2, the uv, `VK_FORMAT_R32G32_SFLOAT` at its `offsetof()`, and no depth bias; into
   `floorPipeline_` with `"Shaders/floor.frag"`, then `ballPipeline_` with `"Shaders/ball.frag"`.
5. `ExecuteIteration`: App A's, cleared to `kHorizon`; the floor's pipeline and the set, a `Draw` of a scale by
   (`kFloor`, 1, `kFloor`) and white, the floor drawn; the balls' pipeline and the set, the ball's buffers bound, and
   for each ball a `Draw` of `Place()` and its colour's `AsVec4()`, the ball drawn.
6. `scene.vert`: App A's, with the uv passed on at location 2 in place of the object's position.
7. `ball.frag`: the README's declarations, `kSun` and `kAmbient`; `Shade()` as the README gives it; the colour, `Shade()`
   of the push constants' colour, the normal made of length 1, and the direction to the camera's eye.
8. `floor.frag`: GLSL version 460; the inputs, the output, `kSun`, `kAmbient`, `kTiles`, `kWhite` and `kBlack`; `Lit()`
   as the README gives it; `main`: N, the normal made of length 1; the tile, `uv` times `kTiles`; dark as the README
   says; the colour, `Lit()` of the tile's colour and N.

@rules
binding 0, the top level, for the fragment stage; binding 1, the camera, for the vertex and the fragment stages | the floor's fragment shader asks the query and reads the eye. The top level for the vertex stage only (run b08): the layer reported "uses descriptor [Set 0, Binding 0, variable "scene"] (VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_VERTEX_BIT" (`VUID-VkGraphicsPipelineCreateInfo-layout-07988`), and `RunApps` stopped at stage 4, before any check of the picture.
the camera's buffer the [[view]]-projection, then the eye: 80 bytes | the shaders' block `Camera` is a `mat4` then a `vec4`, at offsets 0 and 64, std140; the C++ struct must match it byte for byte. Checked only by reading it.

@checks Stage 3 now reads `Shaders/floor.frag`, and both its checks fail: no ray query yet. The app is not run.

@hint
App A's Step 10 holds every piece, and names where each tool lives. A pipeline built by a small function of the
fragment shader's path keeps the two alike.

@pseudo
MakeCamera: camera_ = HostBuffer({Perspective(radians(45), aspect,
                                              0.1, 60)
                                  * LookAt(kEye, kLookAt), (kEye, 1)},
                                 UNIFORM)
MakePipelines: pipeline(fragment) = App A's chain, a third attribute
               (location 2, uv, R32G32_SFLOAT); floor.frag, ball.frag
ExecuteIteration: App A's, clear kHorizon
    floor: push {scale(kFloor, 1, kFloor), white}; draw the square
    balls: bind the ball's buffers; for b in kBalls:
        push {Place(b), b's colour}; draw the ball

floor.frag main:
    N = normalize(worldNormal); tile = uv * kTiles
    dark = (floor(tile.x) + floor(tile.y)) is even
    outColour = (Lit(dark ? kBlack : kWhite, N), 1)

@mine

@seen Stage 3 checks `Shaders/floor.frag` and stops: it asks no ray query yet. Step 16 writes it.

## Step 16 · The reflection query {think}

@job
`floor.frag` again: a function `Mirrored()` of a point and a direction, which asks one ray query through the balls'
top level and brings back what the ray meets first: the ball, lit as `ball.frag` lights it, or the sky. `main` sends it
along the eye's ray turned about the floor's normal, and mixes it in at a fixed share, F0, taken from the floor's own
colour.

@idea
1. **The mirrored ray.** V is the direction from the point to the eye; the ray that would arrive along -V is turned
   about the normal: `reflect(-V, N)`. Sent from the point, it meets what the floor mirrors.
2. **The nearest hit, this time.** A [[reflection]] needs what is nearest, not merely whether something is there: no
   `gl_RayFlagsTerminateOnFirstHitEXT`. The balls are opaque, so the traversal decides every triangle itself and
   `rayQueryProceedEXT` hands nothing over; the loop is still how a query is run, and it ends at once.
3. **What was committed.** After the loop, the committed intersection: if a triangle, its distance gives the point hit,
   `rayQueryGetIntersectionObjectToWorldEXT` gives the [[instance]]'s transform, whose fourth column is its move,
   the ball's centre; the normal there runs from the centre to the point. And the committed [[instance]]'s custom index
   is the ball's colour (Step 14). The ball is lit as `ball.frag` lights it, seen from the floor, towards `-r`.
4. **The sky where nothing is met.** The same sky the clear colour starts: `kHorizon` at the horizon, towards
   `kZenith` as the direction climbs.
5. **A fixed share, for now.** The floor's own colour times 1 - F0 plus the [[reflection]] times F0, 0.04: the share a
   polished floor mirrors seen square on. Step 17 makes it depend on the angle.

@figure mirror

@plan
1. `floor.frag`: the extension `GL_EXT_ray_query`, required; the top level and the camera, as the README declares them;
   `kHorizon`, `kZenith`, `kF0` and `kStart`.
2. `Sky()` of a direction and `Shade()` of an albedo, a normal and a direction to the eye, as the README gives them.
3. `Mirrored()` of `from` and `r`: a `rayQueryEXT`; `rayQueryInitializeEXT()` of it, the top level,
   `gl_RayFlagsNoneEXT`, `0xFF`, `from`, `kStart`, `r` and `100.0`; `rayQueryProceedEXT()` in a loop until it returns
   false. If the committed type is not `gl_RayQueryCommittedIntersectionTriangleEXT`, return `Sky()` of `r`.
4. Otherwise: the point hit, `from` plus `r` times the committed `rayQueryGetIntersectionTEXT()`; the centre, the fourth
   column of the committed `rayQueryGetIntersectionObjectToWorldEXT()`; the committed
   `rayQueryGetIntersectionInstanceCustomIndexEXT()`, its three bytes divided by 255, red the highest; return
   `Shade()` of that colour, the normal from the centre to the point made of length 1, and r turned round.
5. `main`: V, the eye less the world position, made of length 1; the colour, `Lit()` of the tile's colour and N times
   one less `kF0`, plus `Mirrored()` of the world position and `reflect()` of V turned round, about N, times `kF0`.

@rules
the ray along `reflect(-V, N)`, V from the point to the eye | `reflect` turns an incoming direction about the normal; the eye's ray comes in along -V. Along `reflect(V, N)` (run b02): on the flat tiles the rays went into the floor and met nothing, so every [[reflection]] there was the sky below the horizon, `kHorizon`. On a far bevel the wrong ray pointed up instead (its y is +0.66 at the check's pixel, `renders/bevel.out`) and brought back the sky high above, rgb(64, 107, 191) where the horizon's rgb(184, 200, 220) was expected. 2 of 7.
tmax 100, past everything | a ball far behind the tiles that mirror it must be reached. tmax 2 (run b03): "The green ball, far behind, mirrored too" failed, 6 of 7.
`rayQueryProceedEXT` in a loop | stage 3's check "It asks a ray query what the floor mirrors" looks for `OpRayQueryProceedKHR`: without it (run b20), stage 3 stopped. Called once (run b04): every check passed, since with opaque balls the traversal finishes in the first call; the loop is checked only by reading it here.
no `gl_RayFlagsTerminateOnFirstHitEXT` | the first hit found need not be the nearest. Flagged (run b01): every check passed; on this GPU the first found was the nearest wherever a check looks. Checked only by reading it.
the committed intersection's distance, transform and custom index (`true`) | the candidate's after the loop is not the answer; read for the distance (run b07), every check passed on this GPU: checked only by reading it.
the ball's normal from its centre, the fourth column of the committed object-to-world matrix | the ball's own transform puts its centre there. From the world's origin (run b05): the mirrored balls lit from the wrong side, 5 of 7.
the colour from the custom index, red the highest byte | Step 14 stored 0xRRGGBB. Bytes reversed (run b06): 6 of 7, the red ball mirrored blue. Read from the [[instance]]'s [[id]], its place in the top level, in its place (run b21): stage 3's check "It reads the ball's colour from the [[instance]] hit" failed, and stage 3 stopped.

@checks The app now runs (stage 4); the [[reflections]] of the balls and the sky are there, at the fixed share F0, too faint for the checks that read them. One check passes, "A tile's near bevel faces the eye, dark": the floor is flat and dark at its pixel for now. Step 17 makes it fail, until Step 18.

@hint
The program of Part 1 asks a shadow; this asks a [[reflection]], and the difference is in the flags and in what is read
after the loop. `rayQueryGetIntersectionObjectToWorldEXT(q, true)` is a `mat4x3`: four columns of three, the last the
move.

@pseudo
Mirrored(from, r):
    rayQueryInitializeEXT(q, scene, None, 0xFF, from, kStart, r, 100)
    while rayQueryProceedEXT(q): nothing
    committed type not a triangle: return Sky(r)
    hit = from + r * committed t
    centre = committed object-to-world [3]
    c = committed custom index
    albedo = ((c >> 16) & 255, (c >> 8) & 255, c & 255) / 255
    return Shade(albedo, normalize(hit - centre), -r)

main: V = normalize(eye - worldPosition)
      outColour = Lit(tile colour, N) * (1 - kF0)
                  + Mirrored(worldPosition, reflect(-V, N)) * kF0

@mine

@seen All five stages run, 1 of 7 checks of the picture: the balls are mirrored in the black tiles, faintly, at the same 4 per cent near and far. Every check that reads how much the floor mirrors waits for Step 17, and the far and side bevels for Step 18. The one check that passes is "A tile's near bevel faces the eye, dark": with so little mirrored, the flat black tile is dark at its pixel. It will fail at Step 17, when Schlick's term makes the flat floor mirror more there, and pass for good at Step 18.

## Step 17 · How much the floor mirrors: Schlick's term {think}

@job
`floor.frag` again: the fixed share F0 becomes Schlick's Fresnel term of the angle between the normal and the eye, so
the floor mirrors little where it is seen from above and much where it is seen at a slant; the floor's own colour is
taken down by the same share.

@idea
1. **Schlick's term.** `F = F0 + (1 - F0)(1 - cos θ)^5` ([Lesson 38](lesson:38#step-2), Step 2): 0.04 square on, rising
   steeply past 60 degrees towards 1 at a glancing angle.
2. **Which angle.** For a mirror, the light that reaches the eye comes along V mirrored about the normal, so the part
   of the [[surface]] that sends it faces the normal itself: the cosine is N · V ([Lesson 38](lesson:38#step-3), Step 3),
   not the angle to the sun.
3. **Taken from the floor's colour.** What the floor mirrors it does not scatter: its own colour times (1 - F)
   ([Lesson 38](lesson:38#step-4), Step 4). Added on top instead, a far white tile comes out brighter than it should:
   rgb(193, 197, 200) where rgb(159, 163, 168) was expected (run b13).

@plan
1. `main`: F, `kF0` plus one less `kF0` times `pow()` of one less `max()` of `dot()` of N and V and 0, to the fifth;
   the colour, `Lit()` of the tile's colour and N times one less F, plus `Mirrored()` times F.

@rules
the cosine N · V, kept from going below 0 | for a mirror, the angle between the normal and the eye (Lesson 38, Step 3). F the constant F0 (run b10) and the cosine to the sun (run b12): "A far black tile mirrors the sky" and five more failed, 1 of 7.
F0 plus (1 - F0) times the fifth power | the term is 1 at a glancing angle, never more. F0 plus the whole fifth power (run b11): "A tile's far bevel mirrors the horizon" failed, 6 of 7, where F came out above 1.
the floor's own colour times (1 - F) | Lesson 38, Step 4. Not taken down (run b13): "A white tile gives up the light it mirrors" failed, 5 of 7.

@checks The far tiles now mirror the sky: 4 of 7. The three bevel checks fail until Step 18. One of them, "A tile's near bevel faces the eye, dark", passed at Step 16 and fails now: Schlick's term makes the flat floor mirror more at its pixel, rgb(36, 42, 53) where rgb(14, 16, 22) is expected, until Step 18 bevels it.

@hint
Lesson 38's own shader has the line; here the half vector is the normal itself, so `dot(H, V)` becomes `dot(N, V)`.

@pseudo
F = kF0 + (1 - kF0) * pow(1 - max(dot(N, V), 0), 5)
outColour = Lit(tile colour, N) * (1 - F)
            + Mirrored(worldPosition, reflect(-V, N)) * F

@mine

@seen All five stages run. Seen at a slant, the far tiles mirror the sky and the balls strongly, the near ones barely. The three bevel checks fail now, the near bevel's among them: it passed at Step 16, when the flat floor was still dark there.

## Step 18 · Bevelled tiles: a normal map in tangent space {think}

@job
`floor.frag` again: each tile's edges are bevelled. A normal map, worked out from the tile coordinate, gives a normal in
tangent space: flat inside the tile, leaning out towards the edge on each bevel. A frame from the derivatives turns it
into the world, and the turned normal n takes N's place in the [[reflection]], in Schlick's term and in the floor's own
light.

@idea
1. **The map.** In tangent space, x runs along u, y along v and z out of the floor. Where `fract()` of the tile
   coordinate is within `kBevel` of an edge, the normal leans by `kSlope` out towards that edge; inside, it is (0, 0, 1).
2. **The frame from derivatives** ([Lesson 33](lesson:33#step-5), Step 5). From one pixel to the next, the point [[moves]] by
   `dFdx` and `dFdy` of the world position, and the coordinate by `dFdx` and `dFdy` of uv: two equations for dP/du
   and dP/dv. T is dP/du with its part along N taken away, made of length 1.
3. **Which way B points** ([Lesson 33](lesson:33#step-6), Step 6). `cross(N, T)` or its opposite: the one that points
   the way v grows. On this floor v grows towards the eye and `cross(N, T)` points away, so B is turned round. Wrong,
   the near and far bevels swap: the near one leans away and mirrors the horizon.
4. **One normal for all three.** n turns the [[reflection]], sets Schlick's cosine, and lights the floor's own colour. A
   bevel leaning towards the eye is seen less at a slant than the flat tile, and mirrors less. A far bevel leans away
   from the eye, and here it leans past the eye's line of sight: measured at the check's pixel, (265, 273), n · V is
   -0.19 (`renders/bevel.sh`, its output `renders/bevel.out`). The cosine is kept at 0, so F is 1: the bevel is all
   mirror. Its mirrored ray points below the horizon (its y is -0.66 there), where `Sky()` gives `kHorizon`. That is
   the horizon the check reads.

@plan
1. `floor.frag`: `kBevel` and `kSlope`, as the README gives them. A function `TileNormal()` of the tile coordinate: f,
   its `fract()`; a `vec2` of the lean, x minus `kSlope` where f.x is below `kBevel`, `kSlope` where it is above one
   less `kBevel`, else 0, and y the same from f.y; return the `vec3` of the lean and 1, made of length 1.
2. `main`, first: `dFdx()` and `dFdy()` of the world position and of uv; `det`; dP/du and dP/dv, each divided by `det`;
   T; B, `cross()` of N and T, turned round where its `dot()` with dP/dv is below 0.
3. n, `normalize()` of `mat3()` of T, B and N times `TileNormal()` of the tile. In the [[reflection]]'s direction, in F's
   cosine and in `Lit()`, n in place of N.

@rules
B `cross(N, T)`, turned round where it does not point the way dP/dv does | Lesson 33, Step 6. Never turned (run b15): "A tile's far bevel mirrors the horizon" and "A tile's near bevel faces the eye, dark" failed, 5 of 7.
the frame's columns `mat3(T, B, N)`: the map's x along T, y along B, z along N | written `mat3(B, T, N)` (run b17): 4 of 7, the side bevels and the end bevels swapped. The map's normal used as the world's, without the frame (run b16): 1 of 7.
each bevel leaning out, towards the tile's edge | the map's own rule. Leaning in (run b19): 4 of 7. No map, N alone (run b18): 4 of 7.
n, not N, in Schlick's cosine | the bevel's own angle to the eye decides how much it mirrors. N there (run b14): 4 of 7, each bevel's F the flat floor's.

@checks Every check passes.

@hint
Lesson 33's answer is the frame, line for line; its map was a texture, this one is a function of the tile coordinate.
The trap: on this floor B must be turned round, and nothing reports it but the bevels.

@pseudo
TileNormal(tile):
    f = fract(tile)
    lean.x = -kSlope if f.x < kBevel, kSlope if f.x > 1 - kBevel, else 0
    lean.y = the same from f.y
    return normalize((lean, 1))

main:
    dpdx, dpdy = dFdx, dFdy of worldPosition; duvdx, duvdy of uv
    det = duvdx.x * duvdy.y - duvdx.y * duvdy.x
    dpdu = (dpdx * duvdy.y - dpdy * duvdx.y) / det
    dpdv = (dpdy * duvdx.x - dpdx * duvdy.x) / det
    T = normalize(dpdu - N * dot(N, dpdu))
    B = cross(N, T), turned round if dot(cross(N, T), dpdv) < 0
    n = normalize(mat3(T, B, N) * TileNormal(tile))
    F and the colour as before, with n for N

@mine

@seen All five stages pass: 7 of 7 checks of the picture.

# Run it

## Step 19 · Run it {quick}

```
REM Linux: ./RunApps.sh 125
RunApps.bat 125
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or
on a hardware GPU, and no window was opened: this machine has no display. The nearest it comes: both finished apps ran
on the window path with `--headless_surface` (the framework's log line names its target a "headless surface"), and
passed every check of their `expected.spec`, with no error from the validation layer:

@terminal renders/window.out

The earlier app of this lesson, one program in plain files, was run on Windows with an AMD Radeon RX 9070 XT on 10
November, and passed; that run was before the two panes and their three checks were added to that program. These two
apps have not been. On another GPU, the order in which the traversal hands a ray its
candidates may differ: App A's loop decides each candidate by itself, so its picture does not depend on that order, and
the one mistake that would (one call to `rayQueryProceedEXT`) may fail a different check there. Where two triangles
fight in depth, another GPU's rounding may pick other winners; the paint's bias is there so that it does not depend on
them, but it has been run only here.

Then play. App A: [[move]] the lamp (`kLight` in both the app and the shader) and watch the trellises' lattices swing
across the paving; take the bias off the paint and see which lines break. App B: lower the eye towards the floor, and
the floor turns into a mirror as Schlick's term climbs.

@box At work
Ray queries are how a rasterising renderer adds traced effects without a ray tracing [[pipeline]]: a shadow query per
light in the lighting pass, a [[reflection]] ray from a glossy floor, a few short ambient occlusion rays per pixel, a
visibility test for a game's logic. They need the same acceleration structures, built and kept up to date; what they
save is the [[pipeline]] and its binding table, and their cost is the traversal, paid in the shader that asks, by every
fragment that asks, including those a later draw will cover.
@end

# Where this shows up next

- [Lesson 126](lesson:126) is ray queries from a compute shader.
- [Lesson 132](lesson:132) comes back to where a shadow ray should start, on curved [[surfaces]] made of flat triangles.
